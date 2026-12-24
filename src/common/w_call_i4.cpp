// Direct callers for the I4 scene batch. Guest-entry paths preserve the caller
// frame and explicitly model each native-call dispatch checkpoint.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t reg64(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
    }

    uint32_t reg32(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint32_t>(reg64(ctx, r));
    }

    uint64_t sx(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void set64(R5900Context &ctx, unsigned r, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[r], static_cast<int64_t>(value));
    }

    void set32(R5900Context &ctx, unsigned r, uint32_t value)
    {
        set64(ctx, r, sx(value));
    }

    struct CallCheckpoint
    {
        PS2Runtime *runtime{};
        uint64_t epoch{};
        uint32_t continuation{};
    };

    uint32_t beginFrame(R5900Context &ctx, uint32_t entry, bool saveS0 = false)
    {
        ctx.pc = entry;
        const uint32_t frame = reg32(ctx, 29u) - 0x10u;
        set32(ctx, 29u, frame);
        ::ga2::store<uint64_t>(frame + (saveS0 ? 8u : 0u), reg64(ctx, 31u));
        if (saveS0)
            ::ga2::store<uint64_t>(frame, reg64(ctx, 16u));
        return frame;
    }

    CallCheckpoint dispatchCall(R5900Context &ctx, uint32_t jalPc, uint32_t continuation, uint32_t target)
    {
        set32(ctx, 31u, continuation);
        ctx.branch_pc = jalPc;
        ctx.in_delay_slot = false;
        ctx.pc = target;
        CallCheckpoint result{::ga2::g_env.runtime, 0u, continuation};
        if (result.runtime)
        {
            result.epoch = result.runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        return result;
    }

    void resumeAfterCall(const CallCheckpoint &call)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = call.continuation;
        ctx->in_delay_slot = false;
        if (call.runtime)
        {
            auto &scheduler = call.runtime->eeScheduler();
            if (scheduler.fiberEpoch() != call.epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
        (void)::ga2::g_env.ctx;
    }

    void returnFrame(R5900Context &ctx, uint32_t entry, uint32_t jrOffset, bool savedS0 = false)
    {
        const uint32_t frame = reg32(ctx, 29u);
        const uint64_t ra = ::ga2::load<uint64_t>(frame + (savedS0 ? 8u : 0u));
        if (savedS0)
            set64(ctx, 16u, ::ga2::load<uint64_t>(frame));
        set64(ctx, 31u, ra);
        set32(ctx, 29u, frame + 0x10u);
        ctx.branch_pc = entry + jrOffset;
        ctx.in_delay_slot = false;
        ctx.pc = static_cast<uint32_t>(ra);
    }

    float loadFloat(uint32_t address)
    {
        return ::ga2::load<float>(address);
    }

    void storeFloat(uint32_t address, float value)
    {
        ::ga2::store<float>(address, value);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPosition = 0x60u;
    constexpr uint32_t kWidth = 0x70u;
    constexpr uint32_t kUpper = 0x74u;
    constexpr uint32_t kFirstWindow = 0x78u;
#else
    constexpr uint32_t kPosition = 0x70u;
    constexpr uint32_t kWidth = 0x80u;
    constexpr uint32_t kUpper = 0x84u;
    constexpr uint32_t kFirstWindow = 0x88u;
#endif
}

// orig zettai 0x001475b0, mugen-1 0x0014a3f0, mugen-2 0x00147e58, eigou-1 0x0014b720, eigou-2 0x0014afb8; cluster C01210
// Stores the supplied position and dispatches the common float-window recalculation.
void Game_C01210(gptr<void> self, float position)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C01210)
    {
        field<float>(self, kPosition) = position;
        C01138(self);
        return;
    }

    const uint32_t entry = kAddr_Game_C01210;
    const uint32_t frame = beginFrame(*ctx, entry);
    (void)frame;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t storeOffset = 0x60u;
#else
    constexpr uint32_t storeOffset = 0x70u;
#endif
    storeFloat(reg32(*ctx, 4u) + storeOffset, ctx->f[12]);
    const auto call = dispatchCall(*ctx, entry + 8u, entry + 0x10u, kAddr_C01138);
    ctx = ::ga2::g_env.ctx;
    C01138(gptr<void>(reg32(*ctx, 4u)));
    resumeAfterCall(call);
    ctx = ::ga2::g_env.ctx;
    returnFrame(*ctx, entry, 0x14u);
}

// orig zettai 0x00147608, mugen-1 0x0014a458, mugen-2 0x00147eb0, eigou-1 0x0014b788, eigou-2 0x0014b020; cluster C01212
// Advances the position only while it remains within the current float window, then recalculates the window state.
void Game_C01212(gptr<void> self, float delta)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C01212)
    {
        const float sum = FPU_ADD_S(field<float>(self, kFirstWindow), field<float>(self, kWidth));
        if (field<float>(self, kPosition) <= sum)
        {
            field<float>(self, kPosition) = FPU_ADD_S(field<float>(self, kPosition), delta);
            C01138(self);
        }
        return;
    }

    const uint32_t entry = kAddr_Game_C01212;
    beginFrame(*ctx, entry);
    set32(*ctx, 2u, reg32(*ctx, 4u));                 // daddu v0,a0,zero
    ctx->f[0] = loadFloat(reg32(*ctx, 2u) + kFirstWindow);
    ctx->f[1] = loadFloat(reg32(*ctx, 2u) + kWidth);
    ctx->f[2] = loadFloat(reg32(*ctx, 2u) + kPosition);
    ctx->f[0] = FPU_ADD_S(ctx->f[0], ctx->f[1]);
    const bool withinWindow = FPU_C_OLE_S(ctx->f[2], ctx->f[0]);
    ctx->fcr31 = (ctx->fcr31 & ~0x00800000u) | (withinWindow ? 0x00800000u : 0u);

    if (withinWindow)
    {
        const uint32_t frame = reg32(*ctx, 29u);
        set64(*ctx, 31u, ::ga2::load<uint64_t>(frame)); // BC1FL delay load runs when condition is true.
        ctx->f[0] = FPU_ADD_S(ctx->f[2], ctx->f[12]);
        const uint32_t jalPc = entry + 0x2cu;
        storeFloat(reg32(*ctx, 2u) + kPosition, ctx->f[0]);
        const auto call = dispatchCall(*ctx, jalPc, entry + 0x34u, kAddr_C01138);
        ctx = ::ga2::g_env.ctx;
        C01138(gptr<void>(reg32(*ctx, 4u)));
        resumeAfterCall(call);
    }
    ctx = ::ga2::g_env.ctx;
    returnFrame(*ctx, entry, 0x38u);
}

// orig zettai 0x001475e0, mugen-1 0x0014a420, mugen-2 0x00147e88, eigou-1 0x0014b750, eigou-2 0x0014afe8; cluster C01211
// Not translated: C05674's direct-entry packed-register residue is alignment and terminator dependent.

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00160180, eigou-1 0x00162238, eigou-2 0x00160bb8; cluster C01565
// Runs the byte-field initializer followed by the scene-byte initializer, resuming at each separate caller block.
void Game_C01565(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C01565)
    {
        (void)Game_InitByteFields_C01566(self);
        Game_InitializeSceneBytes_C01567(self);
        return;
    }

    const uint32_t entry = kAddr_Game_C01565;
    const uint32_t frame = beginFrame(*ctx, entry, true);
    (void)frame;
    set32(*ctx, 16u, reg32(*ctx, 4u));              // first JAL delay: daddu s0,a0,zero
    auto call = dispatchCall(*ctx, entry + 0x0cu, entry + 0x14u, kAddr_Game_InitByteFields_C01566);
    ctx = ::ga2::g_env.ctx;
    (void)Game_InitByteFields_C01566(gptr<void>(reg32(*ctx, 16u)));
    ctx = ::ga2::g_env.ctx;
    set32(*ctx, 2u, 1u);                             // native direct call has no call-in return thunk
    resumeAfterCall(call);                           // continuation is the second JAL block

    ctx = ::ga2::g_env.ctx;
    const uint32_t liveS0 = reg32(*ctx, 16u);
    set32(*ctx, 4u, liveS0);                         // second JAL delay: daddu a0,s0,zero
    call = dispatchCall(*ctx, entry + 0x14u, entry + 0x1cu, kAddr_Game_InitializeSceneBytes_C01567);
    ctx = ::ga2::g_env.ctx;
    Game_InitializeSceneBytes_C01567(gptr<void>(reg32(*ctx, 4u)));
    resumeAfterCall(call);                           // resumes before ld s0,ld ra,jr

    ctx = ::ga2::g_env.ctx;
    returnFrame(*ctx, entry, 0x24u, true);
}
#endif

// orig zettai 0x0016cca8, mugen-1 0x00177648, mugen-2 0x0016e748, eigou-1 0x0017b310, eigou-2 0x00178168; cluster C01895
// Returns one when the last entry predicate is false, preserving C03277's direct guest register residue.
uint32_t Game_C01895(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C01895)
        return Game_LastEntryHighByteIs80(gptr<void>(field<uint32_t>(self, 0x164u))) == 0u ? 1u : 0u;

    const uint32_t entry = kAddr_Game_C01895;
    beginFrame(*ctx, entry);
    const uint32_t child = field<uint32_t>(gptr<void>(reg32(*ctx, 4u)), 0x164u);
    set32(*ctx, 4u, child);                          // JAL delay load a0,self+0x164
    const auto call = dispatchCall(*ctx, entry + 8u, entry + 0x10u, kAddr_Game_LastEntryHighByteIs80);
    ctx = ::ga2::g_env.ctx;
    const uint32_t countBits = field<uint32_t>(gptr<void>(reg32(*ctx, 4u)), 0x1c08u);
    const int32_t count = static_cast<int32_t>(countBits);
    const uint32_t result = Game_LastEntryHighByteIs80(gptr<void>(reg32(*ctx, 4u)));
    if (count <= 0)
    {
        set32(*ctx, 3u, countBits);
        set32(*ctx, 2u, 1u);
        set32(*ctx, 5u, countBits << 3u);             // blez delay slot sll a1,v1,3
    }
    else
    {
        const uint32_t address = reg32(*ctx, 4u) + (countBits << 3u);
        set32(*ctx, 3u, address);                     // addu v1,a1,a0
        set32(*ctx, 4u, 0xff000000u);                 // lui a0,0xff00
        set32(*ctx, 5u, 0x80000000u);                 // lui a1,0x8000
        set32(*ctx, 2u, result);                      // sltiu's input after mask/xor
    }
    ctx->branch_pc = kAddr_Game_LastEntryHighByteIs80 + 8u;
    ctx->in_delay_slot = false;
    ctx->pc = entry + 0x10u;
    resumeAfterCall(call);
    ctx = ::ga2::g_env.ctx;
    const uint32_t nativeResult = reg32(*ctx, 2u);
    set32(*ctx, 2u, nativeResult == 0u ? 1u : 0u);    // sltiu v0,v0,1
    returnFrame(*ctx, entry, 0x18u);
    return nativeResult == 0u ? 1u : 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001c17a0, eigou-1 0x001c8a18, eigou-2 0x001c2338; cluster C02913
// Clears the disc-specific scene block, then returns the explicit zero left by the caller block.
uint64_t Game_C02913()
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t global = 0x002e8fbcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t global = 0x002f7070u;
#else
    constexpr uint32_t global = 0x002ea06cu;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C02913)
    {
        Game_ClearThreeWords_C01756(gptr<void>(::ga2::at<uint32_t>(global)));
        return 0u;
    }
    const uint32_t entry = kAddr_Game_C02913;
    beginFrame(*ctx, entry);
#if GA2_DISC_IS(MUGEN_1)
    set32(*ctx, 2u, 0x002f0000u);
    set32(*ctx, 4u, ::ga2::at<uint32_t>(global));
#elif GA2_DISC_IS(EIGOU_1)
    set32(*ctx, 2u, 0x002f0000u);
    set32(*ctx, 4u, ::ga2::at<uint32_t>(global));
#else
    set32(*ctx, 2u, 0x002f0000u);
    set32(*ctx, 4u, ::ga2::at<uint32_t>(global));
#endif
    const auto call = dispatchCall(*ctx, entry + 0x10u, entry + 0x18u, kAddr_Game_ClearThreeWords_C01756);
    ctx = ::ga2::g_env.ctx;
    Game_ClearThreeWords_C01756(gptr<void>(reg32(*ctx, 4u)));
    resumeAfterCall(call);
    ctx = ::ga2::g_env.ctx;
    set32(*ctx, 2u, 0u);
    returnFrame(*ctx, entry, 0x20u);
    return 0u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001c1840, eigou-1 0x001c8ab8, eigou-2 0x001c23d8; cluster C02916
// Sets bit 1 on the child flag field and returns the explicit zero from the caller block.
uint64_t Game_C02916()
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t global = 0x002e8fbcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t global = 0x002f7070u;
#else
    constexpr uint32_t global = 0x002ea06cu;
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t childOffset = 0x5e0u;
#else
    constexpr uint32_t childOffset = 0x540u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_C02916)
    {
        // the child is the object the word at manager + childOffset names
        Game_SetFlagBit1(gptr<void>(::ga2::load<uint32_t>(::ga2::at<uint32_t>(global) + childOffset)), 1);
        return 0u;
    }
    const uint32_t entry = kAddr_Game_C02916;
    beginFrame(*ctx, entry);
    set32(*ctx, 3u, 0x002f0000u);                    // lui v1,0x2f
    set32(*ctx, 5u, 1u);                             // addiu a1,zero,1
    const uint32_t manager = ::ga2::at<uint32_t>(global);
    set32(*ctx, 2u, manager);                        // lw v0,global(v1)
    const uint32_t child = ::ga2::load<uint32_t>(manager + childOffset);
    set32(*ctx, 4u, child);                          // JAL delay load a0,offset(v0)
    const auto call = dispatchCall(*ctx, entry + 0x14u, entry + 0x1cu, kAddr_Game_SetFlagBit1);
    ctx = ::ga2::g_env.ctx;
    Game_SetFlagBit1(gptr<void>(reg32(*ctx, 4u)), static_cast<int64_t>(reg64(*ctx, 5u)));
    ctx = ::ga2::g_env.ctx;
    ctx->branch_pc = kAddr_Game_SetFlagBit1 + 0x0cu; // taken path returns at its JR after delay-slot store
    ctx->in_delay_slot = false;
    ctx->pc = entry + 0x1cu;
    resumeAfterCall(call);
    ctx = ::ga2::g_env.ctx;
    set32(*ctx, 2u, 0u);                             // daddu v0,zero,zero
    returnFrame(*ctx, entry, 0x24u);
    return 0u;
}
#endif

GA2_END_DISC_NS
