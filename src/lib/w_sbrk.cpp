#include "ga2gen.h"

#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t word(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(low(ctx, reg));
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void put(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kBreakLui = 0x002d0000u;
    constexpr uint32_t kC06062Jr = 0x0027d6d4u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kBreakLui = 0x002f0000u;
    constexpr uint32_t kC06062Jr = 0x00299234u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBreakLui = 0x002d0000u;
    constexpr uint32_t kC06062Jr = 0x0027f194u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBreakLui = 0x00300000u;
    constexpr uint32_t kC06062Jr = 0x002a5fb4u;
#else
    constexpr uint32_t kBreakLui = 0x002f0000u;
    constexpr uint32_t kC06062Jr = 0x0029a2b4u;
#endif
}

// orig zettai 0x0026fe20, mugen-1 0x0028ba20, mugen-2 0x002718e0, eigou-1 0x002987a0, eigou-2 0x0028caa0; cluster C05801
// Newlib sbrk: masks Status.EIE while checking the requested break against EndOfHeap; SDK name from the generated symbol match.
::ga2::gptr<void> Libc_Sbrk(int32_t increment)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Libc_Sbrk;
    const uint32_t savedRa = word(*ctx, 31);
    const uint32_t entrySp = word(*ctx, 29);
    const uint32_t frame = entrySp - 0x40u;

    put(*ctx, 29, signWord(frame));
    ctx->pc = entry + 4u;
    ::ga2::store<uint64_t>(frame + 0x30u, low(*ctx, 31));
    ctx->pc = entry + 8u;
    ::ga2::store<uint64_t>(frame + 0x20u, low(*ctx, 18));
    ctx->pc = entry + 0xcu;
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, 17));
    ctx->pc = entry + 0x10u;
    ::ga2::store<uint64_t>(frame, low(*ctx, 16));

    // MFC0/AND save the original EIE bit; the BEQZ delay slot supplies the global LUI.
    ctx->pc = entry + 0x14u;
    const uint32_t savedEie = ::ga2::cop0::status() & ::ga2::cop0::kStatusEie;
    put(*ctx, 17, savedEie);
    put(*ctx, 2, ::ga2::cop0::kStatusEie);
    put(*ctx, 17, savedEie & word(*ctx, 2));
    put(*ctx, 18, kBreakLui);
    ctx->branch_pc = entry + 0x20u;
    ctx->pc = entry + 0x28u;

    if (savedEie != 0u)
    {
        // DI clears EIE immediately in the runtime model, so this stock poll has one test and exits.
        ::ga2::cop0::di();
        ::ga2::cop0::sync();
        ctx->pc = entry + 0x30u;
        put(*ctx, 2, ::ga2::cop0::status());
        put(*ctx, 3, 1u);
        put(*ctx, 2, word(*ctx, 2) & word(*ctx, 3));
        ctx->branch_pc = entry + 0x3cu;
    }

    // The branch at +0x44 and its delay load converge with the initial-EIE-clear path.
    ctx->pc = entry + 0x4cu;
    const uint32_t oldBreak = ::ga2::load<uint32_t>(kData_Word_Brk_C05801);
    put(*ctx, 2, signWord(oldBreak));
    const uint32_t candidate = oldBreak + static_cast<uint32_t>(increment); // ADDU wraps at 32 bits.
    put(*ctx, 16, signWord(candidate));

    // JAL EndOfHeap has the candidate ADDU in its delay slot and costs one 8-cycle dispatch.
    put(*ctx, 31, entry + 0x58u);
    ctx->pc = kAddr_EndOfHeap;
    ctx->branch_pc = entry + 0x50u;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const uint32_t end = EndOfHeap().addr;
    put(*ctx, 2, signWord(end));

    const bool overflow = low(*ctx, 2) < low(*ctx, 16); // SLTU compares the full sign-extended GPR values.
    put(*ctx, 2, overflow ? 1u : 0u);
    ctx->branch_pc = entry + 0x5cu;
    ctx->pc = entry + 0x60u;
    const uint32_t reloadedBreak = ::ga2::load<uint32_t>(kData_Word_Brk_C05801);
    put(*ctx, 2, signWord(reloadedBreak));

    uint32_t result = reloadedBreak;
    if (overflow)
    {
        // Overflow-only JAL C06062, followed by its JR/LW delay-slot effects.
        put(*ctx, 31, entry + 0x6cu);
        ctx->pc = kAddr_Common_ReadGlobalWord_C06062;
        ctx->branch_pc = entry + 0x64u;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const int32_t errnoAddress = Common_ReadGlobalWord_C06062();
        put(*ctx, 2, signWord(static_cast<uint32_t>(errnoAddress)));
        ctx->branch_pc = kC06062Jr;
        ctx->pc = entry + 0x6cu;
        ctx->in_delay_slot = false;

        put(*ctx, 3, 12u);
        ::ga2::store<uint32_t>(word(*ctx, 2), 12u); // BEQZ delay slot stores errno on both EIE paths.
        if (word(*ctx, 17) != 0u)
            ::ga2::cop0::ei();
        put(*ctx, 2, 0xffffffffu);
        result = 0xffffffffu;
    }
    else
    {
        put(*ctx, 2, signWord(reloadedBreak));
        ::ga2::store<uint32_t>(kData_Word_Brk_C05801, candidate); // BEQZ delay store runs on both EIE paths.
        if (word(*ctx, 17) != 0u)
            ::ga2::cop0::ei();
    }

    // Restore the callee-saved words; JR's delay slot restores SP by ADDIU.
    const uint64_t restoreRa = ::ga2::load<uint64_t>(frame + 0x30u);
    const uint64_t restoreS2 = ::ga2::load<uint64_t>(frame + 0x20u);
    const uint64_t restoreS1 = ::ga2::load<uint64_t>(frame + 0x10u);
    const uint64_t restoreS0 = ::ga2::load<uint64_t>(frame);
    put(*ctx, 31, restoreRa);
    put(*ctx, 18, restoreS2);
    put(*ctx, 17, restoreS1);
    put(*ctx, 16, restoreS0);
    put(*ctx, 29, signWord(entrySp));
    ctx->branch_pc = entry + 0xa4u;
    ctx->pc = savedRa;
    ctx->in_delay_slot = false;
    return ::ga2::gptr<void>(result);
}

// orig zettai 0x268260, mugen-1 0x283e68, mugen-2 0x269d10, eigou-1 0x290be8, eigou-2 0x284ed8; cluster C05652
// Newlib reentrant sbrk wrapper: clears the shared errno and copies a nonzero failure errno to the caller.
::ga2::gptr<void> Libc_SbrkReentrant(::ga2::gptr<void>, int32_t)
{
    constexpr uint32_t entry = kAddr_Libc_SbrkReentrant;
    // D04490, addressed by the entry's LUI/ADDIU pair.
    constexpr uint32_t errorWords[]{0x4e6600u, 0x504180u, 0x4e8280u, 0x512a00u, 0x505600u};
    constexpr uint32_t errorWord = errorWords[GA2_DISC];
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, s0 = 16u, s1 = 17u, sp = 29u, ra = 31u;

    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frame = word(*ctx, sp) - 0x20u;
    put(*ctx, sp, signWord(frame));
    put(*ctx, v0, (errorWord + 0x8000u) & 0xffff0000u);
    ::ga2::store<uint64_t>(frame, low(*ctx, s0));
    put(*ctx, s0, low(*ctx, a0));
    ::ga2::store<uint64_t>(frame + 8u, low(*ctx, s1));
    put(*ctx, s1, signWord(errorWord));
    put(*ctx, a0, low(*ctx, a1));
    ::ga2::store<uint64_t>(frame + 0x10u, low(*ctx, ra));

    put(*ctx, ra, entry + 0x28u);
    ::ga2::store<uint32_t>(errorWord, 0u);
    ctx->branch_pc = entry + 0x20u;
    ctx->pc = kAddr_Libc_Sbrk;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const auto result = Libc_Sbrk(static_cast<int32_t>(word(*ctx, a0)));
    ctx = ::ga2::g_env.ctx;

    put(*ctx, v0, signWord(result.addr));
    put(*ctx, a0, low(*ctx, v0));
    put(*ctx, v1, UINT64_MAX);
    if (low(*ctx, a0) == low(*ctx, v1))
    {
        put(*ctx, v1, signWord(::ga2::load<uint32_t>(word(*ctx, s1))));
        if (low(*ctx, v1) != 0u)
            ::ga2::store<uint32_t>(word(*ctx, s0), word(*ctx, v1));
    }

    put(*ctx, s0, ::ga2::load<uint64_t>(frame));
    put(*ctx, s1, ::ga2::load<uint64_t>(frame + 8u));
    put(*ctx, ra, ::ga2::load<uint64_t>(frame + 0x10u));
    put(*ctx, sp, signWord(frame + 0x20u));
    ctx->branch_pc = entry + 0x50u;
    ctx->pc = word(*ctx, ra);
    ctx->in_delay_slot = false;
    return result;
}

GA2_END_DISC_NS
