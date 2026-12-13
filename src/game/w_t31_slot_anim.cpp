#include "ga2gen.h"
#include "ga2/gap_scan.h"

#include "ga2/data_addr_wave_t4.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t guestReg(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg]));
    }

    inline void setGuestReg(unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
    }

    inline uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    inline void setS32(unsigned reg, uint32_t value)
    {
        setGuestReg(reg, sign32(value));
    }

    constexpr uint32_t kFrameSize = 0x20u;
    constexpr uint32_t kC00668Call = 0x38u;
    constexpr uint32_t kC00668Return = 0x40u;
    constexpr uint32_t kC00669Call = 0x4cu;
    constexpr uint32_t kC00669Return = 0x54u;
    constexpr uint32_t kC00681Call = 0x6cu;
    constexpr uint32_t kC00681Return = 0x74u;
    constexpr uint32_t kC03313Tail = 0x94u;
    constexpr uint32_t kC03313Jal = 0xb8u;
    constexpr uint32_t kC03313JalReturn = 0xc0u;

    void publishCall(uint32_t callee, uint32_t callOffset, uint32_t returnOffset)
    {
        auto *const ctx = ::ga2::g_env.ctx;
        const uint32_t entry = kAddr_Game_UpdateSlotGapAnimation_C03414;
        setS32(31, entry + returnOffset);
        ctx->pc = callee;
        ctx->branch_pc = entry + callOffset;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u); // generated JAL/J dispatch charge and safe point
    }

    void resumeAfterCall(uint32_t returnOffset)
    {
        auto *const ctx = ::ga2::g_env.ctx;
        ctx->pc = kAddr_Game_UpdateSlotGapAnimation_C03414 + returnOffset;
        ctx->in_delay_slot = false;
    }
}

// orig mugen-1 0x001eef70, eigou-1 0x001f9028, eigou-2 0x001efb50; cluster C03414
// Updates the selected slot's elapsed time and gap result. The explicit call edges reproduce the live JAL boundary,
// including the caller's delay-slot arguments, guest frame, saved F20 and eight-cycle dispatch checkpoints.
void Game_UpdateSlotGapAnimation_C03414(gptr<void> self, float delta)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gapOff = 0x68u, idOff = 0x64u, stateOff = 0x60u, elapsedOff = 0x6cu;
#else
    constexpr uint32_t gapOff = 0x64u, idOff = 0x60u, stateOff = 0x5cu, elapsedOff = 0x68u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_UpdateSlotGapAnimation_C03414;
    const uint64_t entrySp = guestReg(29);
    const uint32_t frameSp = static_cast<uint32_t>(entrySp) - kFrameSize;
    const uint64_t entryS0 = guestReg(16);
    const uint64_t entryS1 = guestReg(17);
    const uint64_t entryRa = guestReg(31);
    const float entryF20 = ctx->f[20];
    const uint64_t rawSelf = guestReg(4);

    // Prologue, in instruction order; the guest stack is live while every nested call can checkpoint.
    setS32(29, frameSp);
    at<uint64_t>(frameSp + 0x00u) = entryS0;
    setGuestReg(16, rawSelf); // daddu s0,a0,zero
    std::memcpy(&at<uint32_t>(frameSp + 0x18u), &entryF20, sizeof(uint32_t));
    at<uint64_t>(frameSp + 0x08u) = entryS1;
    at<uint64_t>(frameSp + 0x10u) = entryRa;
    const uint32_t gap = field<uint32_t>(self, gapOff);

    auto finish = [&](bool s0AlreadyLoaded)
    {
        const uint32_t liveSp = static_cast<uint32_t>(guestReg(29));
        if (!s0AlreadyLoaded)
            setGuestReg(16, at<uint64_t>(liveSp + 0x00u));
        setGuestReg(17, at<uint64_t>(liveSp + 0x08u));
        setGuestReg(31, at<uint64_t>(liveSp + 0x10u));
        std::memcpy(&ctx->f[20], &at<uint32_t>(liveSp + 0x18u), sizeof(uint32_t));
        setS32(29, liveSp + kFrameSize); // jr ra delay slot
        ctx->in_delay_slot = false;
        ctx->branch_pc = entry + 0xd0u; // JR ra in the shared epilogue.
        ctx->pc = static_cast<uint32_t>(guestReg(31));
    };

    // lw v0,gap; beqz; delay mov.s f20,f12. The move runs on either outcome.
    setS32(2, gap);
    ctx->f[20] = delta;
    ctx->branch_pc = entry + 0x1cu;
    if (gap == 0u)
    {
        finish(false);
        return;
    }

    // lw v0,id; beqz; delay daddu a1,v0,zero.
    const int32_t id = field<int32_t>(self, idOff);
    setS32(2, static_cast<uint32_t>(id));
    setGuestReg(5, sign32(static_cast<uint32_t>(id)));
    ctx->branch_pc = entry + 0x28u;
    if (id == 0)
    {
        finish(false);
        return;
    }

    // LUI/ADDIU s1, then the JAL delay slot loads the global slot-table pointer into a0.
    setS32(2, kData_AdvTextSlotFlags_2b68e0 & 0xffff0000u);
    setS32(17, kData_AdvTextSlotFlags_2b68e0);
    const uint32_t tableObject = at<uint32_t>(static_cast<uint32_t>(guestReg(17)));
    setS32(4, tableObject);
    publishCall(kAddr_Common_IsSlotFlagSet, kC00668Call, kC00668Return);
    ctx = ::ga2::g_env.ctx;
    const uint32_t hasFlag = Common_IsSlotFlagSet(gptr<void>(static_cast<uint32_t>(guestReg(4))),
                                                  static_cast<int32_t>(guestReg(5)));
    ctx = ::ga2::g_env.ctx;
    setS32(2, hasFlag);
    resumeAfterCall(kC00668Return);
    gptr<void> liveSelf(static_cast<uint32_t>(guestReg(16)));

    if (hasFlag == 0u)
    {
        // BEQL's taken delay slot loads the target pointer.
        ctx->branch_pc = entry + 0x40u;
        const uint32_t target = field<uint32_t>(liveSelf, 0x10u);
        setS32(3, target);
        setS32(2, 0xffffffffu);
        field<int32_t>(liveSelf, stateOff) = -1;
        field<uint32_t>(liveSelf, idOff) = 0u;
        setS32(4, target); // daddu a0,v1,zero
        ctx->branch_pc = entry + 0xb0u;
        field<uint32_t>(liveSelf, gapOff) = 0u; // beqz delay slot
        if (target != 0u)
        {
            setS32(5, 0u); // JAL delay slot: daddu a1,zero,zero
            publishCall(kAddr_Game_SetBit0ClearWordA0, kC03313Jal, kC03313JalReturn);
            ctx = ::ga2::g_env.ctx;
            Game_SetBit0ClearWordA0(gptr<void>(static_cast<uint32_t>(guestReg(4))),
                                    static_cast<int64_t>(guestReg(5)));
            ctx = ::ga2::g_env.ctx;
            resumeAfterCall(kC03313JalReturn);
        }
        finish(false);
        return;
    }

    // The second JAL reloads the table object; its delay slot reloads the signed id.
    const uint32_t classifyTable = at<uint32_t>(static_cast<uint32_t>(guestReg(17)));
    const int32_t classifyId = field<int32_t>(liveSelf, idOff);
    setS32(4, classifyTable);
    setS32(5, static_cast<uint32_t>(classifyId));
    publishCall(kAddr_Common_ClassifySlot, kC00669Call, kC00669Return);
    ctx = ::ga2::g_env.ctx;
    const int32_t classification = Common_ClassifySlot(
        gptr<void>(static_cast<uint32_t>(guestReg(4))), static_cast<int64_t>(guestReg(5)));
    ctx = ::ga2::g_env.ctx;
    setS32(2, static_cast<uint32_t>(classification));
    resumeAfterCall(kC00669Return);

    // addiu v1,zero,2; bnel. Its delay slot loads saved s0 only on the mismatch branch.
    setS32(3, 2u);
    if (classification != 2)
    {
        ctx->branch_pc = entry + 0x58u;
        setGuestReg(16, at<uint64_t>(static_cast<uint32_t>(guestReg(29))));
        finish(true);
        return;
    }

    // lwc1 f12,elapsed; lw a0,gap; add.s f12,f12,f20; JAL, with the SWC1 in its delay slot.
    uint32_t gapForCall = 0u;
    {
        liveSelf = gptr<void>(static_cast<uint32_t>(guestReg(16)));
        float elapsed = field<float>(liveSelf, elapsedOff);
        gapForCall = field<uint32_t>(liveSelf, gapOff);
        setS32(4, gapForCall);
        ctx->f[12] = elapsed + ctx->f[20];
        field<float>(liveSelf, elapsedOff) = ctx->f[12];
    }
    publishCall(kAddr_Common_IsTimeInGap, kC00681Call, kC00681Return);
    ctx = ::ga2::g_env.ctx;
    bool fragmented = false;
    const uint32_t inGap = detail::scanGap(gptr<void>(static_cast<uint32_t>(guestReg(4))), ctx->f[12], fragmented);
    ctx = ::ga2::g_env.ctx;
    setS32(2, inGap);
    resumeAfterCall(kC00681Return);
    if (fragmented)
        ::ga2::abi::spin(8u); // dispatched continuation after the gap helper's JR

    // lw v1,target; daddu a1,v0,zero; beqz v1 with daddu a0,v1,zero in its delay slot.
    liveSelf = gptr<void>(static_cast<uint32_t>(guestReg(16)));
    const uint32_t target = field<uint32_t>(liveSelf, 0x10u);
    setS32(3, target);
    setS32(5, inGap);
    setS32(4, target);
    ctx->branch_pc = entry + 0x7cu;
    if (target == 0u)
    {
        finish(false);
        return;
    }

    // The successful path restores its frame before the tail J. The registered C03313 body is emitted inline,
    // so the J itself has no dispatcher charge/checkpoint; the generated call site sets PC to the target.
    const uint32_t liveSp = static_cast<uint32_t>(guestReg(29));
    setGuestReg(16, at<uint64_t>(liveSp + 0x00u));
    setGuestReg(17, at<uint64_t>(liveSp + 0x08u));
    setGuestReg(31, at<uint64_t>(liveSp + 0x10u));
    std::memcpy(&ctx->f[20], &at<uint32_t>(liveSp + 0x18u), sizeof(uint32_t));
    setS32(29, liveSp + kFrameSize);
    ctx->pc = kAddr_Game_SetBit0ClearWordA0;
    ctx->branch_pc = entry + kC03313Tail;
    ctx->in_delay_slot = false;
    ctx = ::ga2::g_env.ctx;
    Game_SetBit0ClearWordA0(gptr<void>(static_cast<uint32_t>(guestReg(4))),
                            static_cast<int64_t>(guestReg(5)));
    ctx = ::ga2::g_env.ctx;
    ctx->pc = static_cast<uint32_t>(guestReg(31));
}
#endif // MUGEN_1, EIGOU_1, EIGOU_2

GA2_END_DISC_NS
