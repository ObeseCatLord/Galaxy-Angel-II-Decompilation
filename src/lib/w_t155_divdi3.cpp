// Wave t155, lib: libgcc signed 64-bit division and remainder (SDK symbol database: __divdi3, __moddi3).
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // The unsigned magnitude of a signed operand (two's complement negation, so the most negative value keeps its bits).
    uint64_t magnitude(int64_t value) { return value < 0 ? 0u - static_cast<uint64_t>(value) : static_cast<uint64_t>(value); }

    // Both routines test the divisor with `beql ..., zero` and `break 0, 7` in the slot before the 1 / d0 divide of the
    // libgcc code; the run goes on after the trap with the divisor taken as 0xffffffff (the unsigned routines do the same).
    void divideTrap(uint32_t trapBranch)
    {
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
            ctx->branch_pc = trapBranch;
            ctx->pc = trapBranch + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = savedPc;
        }
    }
}

// orig zettai 0x0027ba20, mugen-1 0x00297620, mugen-2 0x0027d4e0, eigou-1 0x002a43a0, eigou-2 0x002986a0; cluster C06053
// __divdi3: the unsigned quotient of the magnitudes (Libgcc_udivdi3, the same __udivmoddi4 code), negated when exactly one
// operand is negative. The temporary registers the routine leaves are not reproduced (no caller reads them).
int64_t Libgcc_divdi3(int64_t n, int64_t d)
{
    if (d == 0)
        divideTrap(kAddr_Libgcc_divdi3 + 0x23Cu);
    const uint64_t quotient = Libgcc_udivdi3(magnitude(n), magnitude(d));
    return static_cast<int64_t>((n < 0) != (d < 0) ? 0u - quotient : quotient);
}

// orig zettai 0x0027c0b8, mugen-1 0x00297cb8, mugen-2 0x0027db78, eigou-1 0x002a4a38, eigou-2 0x00298d38; cluster C06054
// __moddi3: the unsigned remainder of the magnitudes (Libgcc_umoddi3), negated when the dividend is negative. Frame 0x20
// (the remainder slot +0, s0 +0x10) lies below the entry sp.
int64_t Libgcc_moddi3(int64_t n, int64_t d)
{
    if (d == 0)
        divideTrap(kAddr_Libgcc_moddi3 + 0x17Cu);
    const uint64_t remainder = Libgcc_umoddi3(magnitude(n), magnitude(d));
    return static_cast<int64_t>(n < 0 ? 0u - remainder : remainder);
}

GA2_END_DISC_NS
