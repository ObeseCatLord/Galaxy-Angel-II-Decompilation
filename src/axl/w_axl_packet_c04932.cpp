#include "ga2gen.h"
#include "runtime/ee_scheduler.h"

#include "ga2/data_addr_n1.h"

GA2_BEGIN_DISC_NS
namespace
{
    inline uint64_t reg64(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    inline void setReg(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    inline uint32_t guestSp()
    {
        return static_cast<uint32_t>(reg64(29));
    }

    inline uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kPrefix = 0x007fe0d0u;
    constexpr uint32_t kMode = 0x002cf7c8u;
    constexpr uint32_t kFlagsLui = 0x00800000u;
    constexpr uint32_t kFlagsJal = 0x0023ede0u;
    constexpr uint32_t kWordJal = 0x0023edfcu;
    constexpr uint32_t kSelectedWordLui = 0x00800000u;
    constexpr uint32_t kReturnJr = 0x0023ef44u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kPrefix = 0x0051bc10u;
    constexpr uint32_t kMode = 0x002ebdc8u;
    constexpr uint32_t kFlagsLui = 0x00520000u;
    constexpr uint32_t kFlagsJal = 0x002589f8u;
    constexpr uint32_t kWordJal = 0x00258a14u;
    constexpr uint32_t kSelectedWordLui = 0x00510000u;
    constexpr uint32_t kReturnJr = 0x00258b5cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPrefix = 0x007ffd50u;
    constexpr uint32_t kMode = 0x002d12c8u;
    constexpr uint32_t kFlagsLui = 0x00800000u;
    constexpr uint32_t kFlagsJal = 0x00240890u;
    constexpr uint32_t kWordJal = 0x002408acu;
    constexpr uint32_t kSelectedWordLui = 0x00800000u;
    constexpr uint32_t kReturnJr = 0x002409f4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPrefix = 0x0052a490u;
    constexpr uint32_t kMode = 0x002f9ec8u;
    constexpr uint32_t kFlagsLui = 0x00530000u;
    constexpr uint32_t kFlagsJal = 0x002656f8u;
    constexpr uint32_t kWordJal = 0x00265714u;
    constexpr uint32_t kSelectedWordLui = 0x00520000u;
    constexpr uint32_t kReturnJr = 0x0026585cu;
#else
    constexpr uint32_t kPrefix = 0x0051d090u;
    constexpr uint32_t kMode = 0x002ece88u;
    constexpr uint32_t kFlagsLui = 0x00520000u;
    constexpr uint32_t kFlagsJal = 0x00259a68u;
    constexpr uint32_t kWordJal = 0x00259a84u;
    constexpr uint32_t kSelectedWordLui = 0x00510000u;
    constexpr uint32_t kReturnJr = 0x00259bccu;
#endif

    // The five original ELFs have the same 35-word jump table: selector 1..35
    // reaches offsets 48,50,60,78...,58,68,...,58,70 from entry.  The seven
    // unique targets are confirmed at table bases 2ec930/30a0d0/2ee5d0/
    // 318940/30b560 respectively.  78 is the table's invalid-selector stub.
    int32_t mappedSelector(int32_t selector)
    {
        switch (selector)
        {
        case 1: return 0;
        case 2: return 1;
        case 3: return 3;
        case 18:
        case 34: return 2;
        case 19: return 4;
        case 35: return 5;
        default: return -1;
        }
    }

    void passTo(uint32_t pc, uint32_t branchPc)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = pc;
        ctx->branch_pc = branchPc;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
    }

    void copyPrefix(uint32_t destination)
    {
        // The original stages both doublewords before its SDL/SDR stores.  This
        // preserves the same result when the caller aliases the source block.
        const uint64_t low = ::ga2::load<uint64_t>(kPrefix);
        const uint64_t high = ::ga2::load<uint64_t>(kPrefix + 8u);
        ::ga2::store<uint64_t>(destination, low);
        ::ga2::store<uint64_t>(destination + 8u, high);
        setReg(3, low);
        setReg(4, high);
    }

    void writePacket(uint32_t destination, uint32_t flags, int32_t mode)
    {
        const uint32_t first = (flags << 15) | 0x30004000u;
        const uint32_t standard = ((flags & ~7u) | 5u) << 15 | 0x30004000u;
        const uint32_t words[11] = {
            0u, first, 0x412u, 0u, 0u,
            mode == 5 ? 0u : 0x30000000u,
            mode == 5 ? 0u : 0x412u,
            0u,
            mode == 5 ? 0u : 0x8000u,
            mode == 5 ? 0u : standard,
            mode == 5 ? 0u : 0x412u,
        };
        for (uint32_t i = 0; i < 11u; ++i)
            ::ga2::store<uint32_t>(destination + i * 4u, words[i]);
    }
}

// orig zettai 0x0023ed20, mugen-1 0x00258938, mugen-2 0x002407d0, eigou-1 0x00265638, eigou-2 0x002599a8; cluster C04932
// Builds the Axl default/multitexture DMA packet. Native call sites retain the original JAL PCs and argument/register state.
int32_t Axl_BuildDefaultPacket_C04932(::ga2::gptr<void> out, int32_t selector, uint64_t special)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t entry = kAddr_Axl_BuildDefaultPacket_C04932;
    const uint32_t sp = guestSp();

    // The prologue saves the callee-saved registers at the original frame offsets.
    ::ga2::store<uint64_t>(sp + 0x10u, reg64(16));
    ::ga2::store<uint64_t>(sp + 0x18u, reg64(17));
    ::ga2::store<uint64_t>(sp + 0x20u, reg64(18));
    ::ga2::store<uint64_t>(sp + 0x28u, reg64(19));
    ::ga2::store<uint64_t>(sp + 0x30u, reg64(20));
    ::ga2::store<uint64_t>(sp + 0x38u, reg64(31));

    // ADDIU a1,-1; the jump-table bounds check is unsigned on this 32-bit value.
    const uint32_t index = static_cast<uint32_t>(selector) - 1u;
    setReg(5, sign32(index));
    const int32_t selected = mappedSelector(selector);
    setReg(19, special);
    setReg(18, reg64(4)); // daddu s2,a0 preserves all 64 bits

    const bool inTable = index < 35u;
    const uint32_t caseOffset = inTable
        ? (selected == 0 ? 0x48u : selected == 1 ? 0x50u : selected == 2 ? 0x58u :
           selected == 3 ? 0x60u : selected == 4 ? 0x68u : selected == 5 ? 0x70u : 0x78u)
        : 0x78u;
    // JR v1 dispatches to a table stub, or the unsigned range branch enters the default stub.
    if (inTable)
        setReg(3, entry + caseOffset); // lw v1 from the validated jump-table word
    setReg(2, inTable ? sign32(index << 2) : 0u);
    auto *runtime = ::ga2::g_env.runtime;
    const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
    passTo(entry + caseOffset, entry + 0x28u);
    // A wake during JR dispatch resumes at the target, consuming the outer pass.
    if (inTable && (!runtime || runtime->eeScheduler().fiberEpoch() == epoch))
        passTo(entry + caseOffset, entry + 0x28u); // the outer dispatcher enters the returned JR target
    setReg(17, sign32(static_cast<uint32_t>(selected)));
    // Each split stub either branches to +7c or falls through from the +78 sentinel.
    passTo(entry + 0x7cu, inTable && caseOffset != 0x78u ? entry + caseOffset : entry + 0x28u);
    const bool invalid = selected < 0;
    setReg(3, invalid ? 1u : 0u); // addiu v1,s1,2; sltiu v1,v1,2
    setReg(2, 0u); // the BNEZ delay-slot DADDU clears v0 on both paths
    passTo(entry + (invalid ? 0x20cu : 0xc0u), entry + 0x84u);

    if (invalid)
    {
        // Invalid routes return zero without touching the packet or prefix.
        const uint64_t savedRa = ::ga2::load<uint64_t>(sp + 0x38u);
        setReg(16, ::ga2::load<uint64_t>(sp + 0x10u));
        setReg(17, ::ga2::load<uint64_t>(sp + 0x18u));
        setReg(18, ::ga2::load<uint64_t>(sp + 0x20u));
        setReg(19, ::ga2::load<uint64_t>(sp + 0x28u));
        setReg(20, ::ga2::load<uint64_t>(sp + 0x30u));
        setReg(31, savedRa);
        setReg(2, 0u);
        setReg(29, sign32(static_cast<uint32_t>(reg64(29)) + 0x40u));
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = static_cast<uint32_t>(savedRa);
        ctx->branch_pc = kReturnJr;
        ctx->in_delay_slot = false;
        return 0;
    }

    const uint32_t packet = out.addr + (special != 0u ? 0x10u : 0u);
    setReg(16, special != 0u ? sign32(packet) : reg64(18)); // branch delay slot: s0=s2
    if (special != 0u)
    {
        setReg(2, 0x00800000u);
        setReg(6, kPrefix);
        copyPrefix(out.addr);
    }

    // JAL C04770; its delay slot sets s4=-8. Preserve the actual call site across a scheduler park.
    setReg(20, sign32(0xfffffff8u));
    auto *ctx = ::ga2::g_env.ctx;
    ctx->pc = kAddr_Axl_GetFlags;
    ctx->branch_pc = kFlagsJal;
    ctx->in_delay_slot = false;
    setReg(31, kFlagsJal + 8u);
    ::ga2::abi::spin(8u);
    const uint32_t flags = Axl_GetFlags();
    setReg(2, sign32(flags));
    setReg(3, kFlagsLui); // C04770's LUI v1 is visible on return
    ctx = ::ga2::g_env.ctx;
    ctx->pc = kFlagsJal + 8u;
    ctx->branch_pc = kAddr_Axl_GetFlags + 4u;
    ctx->in_delay_slot = false;

    uint32_t packetFlags = (flags & ~7u) | (static_cast<uint32_t>(selected) & 7u);
    setReg(3, static_cast<uint32_t>(selected) & 7u);
    setReg(2, sign32(flags & 0xfffffff8u));
    setReg(17, sign32(packetFlags));

    if (special != 0u)
    {
        // JAL C04624, selector 3; its delay slot passes the guest-frame address in a1.
        setReg(4, 3u);
        setReg(5, sp);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = kAddr_Axl_CopySelectedWord_C04624;
        ctx->branch_pc = kWordJal;
        ctx->in_delay_slot = false;
        setReg(31, kWordJal + 8u);
        ::ga2::abi::spin(8u);
        const auto destination = ::ga2::gptr<void>(static_cast<uint32_t>(reg64(5)));
        const int32_t copied = Axl_CopySelectedWord_C04624(3u, destination);
        // The selected-word body reaches a registered JR epilogue after its
        // selector-3 LUI/LW and store delay slot. The JR delay then replaces v0.
        setReg(2, kSelectedWordLui);
        passTo(kAddr_Axl_CopySelectedWord_C04624 + 0x120u, kAddr_Axl_CopySelectedWord_C04624 + 0x60u);
        setReg(2, sign32(static_cast<uint32_t>(copied)));
        passTo(kWordJal + 8u, kAddr_Axl_CopySelectedWord_C04624 + 0x120u);
        const uint32_t selectedWord = ::ga2::load<uint32_t>(sp);
        packetFlags = (packetFlags & ~0x20u) | ((selectedWord & 1u) << 5);
        setReg(3, packetFlags & ~0x20u);
        setReg(2, (selectedWord & 1u) << 5);
        setReg(17, sign32(packetFlags));
        setReg(6, kPrefix);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = kWordJal + 8u;
        ctx->branch_pc = kAddr_Axl_CopySelectedWord_C04624 + 0x120u;
        ctx->in_delay_slot = false;
    }

    // The call continuation rejoins the separately registered +fc fragment.
    passTo(entry + 0xfcu, ctx->branch_pc);
    const int32_t mode = ::ga2::load<int32_t>(kMode);
    const bool type5 = mode == 5;
    setReg(2, GA2_DISC_IS(EIGOU_1) ? 0x00300000u :
                (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x002f0000u : 0x002d0000u));
    setReg(3, sign32(static_cast<uint32_t>(mode)));
    setReg(4, 0x30000000u);
    // Mode 5 branches to the +190 fragment; the other mode finishes in +fc and branches to +1f8.
    if (type5)
        passTo(entry + 0x190u, entry + 0x108u);
    writePacket(packet, packetFlags, mode);
    setReg(4, type5 ? 0x30000000u : 0x30004000u);
    if (!type5)
        setReg(5, 0x412u);
    if (type5)
    {
        setReg(16, sign32(packet + 0x2cu));
        setReg(2, 0x412u);
        setReg(3, sign32((packetFlags << 15) | 0x30004000u));
        passTo(entry + 0x1f8u, entry + 0x108u); // +190 falls through to the shared final store
    }
    else
    {
        packetFlags = (packetFlags & ~7u) | 5u;
        setReg(17, sign32(packetFlags));
        setReg(16, sign32(packet + 0x2cu));
        setReg(2, 0x8000u);
        setReg(3, sign32((((packetFlags & ~7u) | 5u) << 15) | 0x30004000u));
        passTo(entry + 0x1f8u, entry + 0x188u); // branch, with the final template word in its delay slot
    }
    ::ga2::store<uint32_t>(packet + 0x2cu, 0u);
    setReg(16, sign32(packet + 0x30u));
    const uint32_t lastPacketWord = type5 ? ((packetFlags << 15) | 0x30004000u)
                                         : ((((packetFlags & ~7u) | 5u) << 15) | 0x30004000u);
    setReg(3, sign32(lastPacketWord));
    const int32_t words = special != 0u ? 16 : 12;
    const int32_t result = words;
    setReg(2, sign32(static_cast<uint32_t>(result)));

    // Packet stores end at +20c. The default runtime observes the stock JR RA without an extra charge.
    passTo(entry + 0x20cu, type5 ? entry + 0x108u : entry + 0x188u);
    const uint64_t savedRa = ::ga2::load<uint64_t>(sp + 0x38u);
    setReg(16, ::ga2::load<uint64_t>(sp + 0x10u));
    setReg(17, ::ga2::load<uint64_t>(sp + 0x18u));
    setReg(18, ::ga2::load<uint64_t>(sp + 0x20u));
    setReg(19, ::ga2::load<uint64_t>(sp + 0x28u));
    setReg(20, ::ga2::load<uint64_t>(sp + 0x30u));
    setReg(31, savedRa);
    setReg(29, sign32(static_cast<uint32_t>(reg64(29)) + 0x40u));
    ctx = ::ga2::g_env.ctx;
    ctx->pc = static_cast<uint32_t>(savedRa);
    ctx->branch_pc = kReturnJr;
    ctx->in_delay_slot = false;
    return result;
}

GA2_END_DISC_NS
