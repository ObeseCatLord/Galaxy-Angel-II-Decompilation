// libgcc's unsigned 64-bit division (N6, fast-path natives, group F). The originals are gcc's __udivmoddi4 on 32-bit
// words (16-bit halves for the 64/32 steps, a count-leading-zeros byte table), with a `break 0, 7` divide trap.
#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x0027c748, mugen-1 0x00298348, mugen-2 0x0027e208, eigou-1 0x002a50c8, eigou-2 0x002993c8; cluster 6055
// __udivdi3 (SDK symbol database match): unsigned 64-bit quotient n / d, both full 64-bit registers (a0, a1), result in v0.
// Decline condition: d == 0. Every one of the original's seven divide traps is either the explicit zero test of the
// divisor (reached only with d == 0: high word 0 and low word 0) or a `divu` by a normalised 16-bit half (top bit set,
// never zero). The body computes the exact quotient by host division (the original's algorithm is exact long division).
// The original has no writes and no calls, so there is nothing to hoist.
uint64_t Libgcc_udivdi3(uint64_t n, uint64_t d)
{
    if (d == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    return n / d;
}

// orig zettai 0x0027ccc8, mugen-1 0x002988c8, mugen-2 0x0027e788, eigou-1 0x002a5648, eigou-2 0x00299948; cluster 6056
// __umoddi3 (SDK symbol database match): unsigned 64-bit remainder n % d (a0, a1, result in v0). The original keeps the
// remainder in a 16-byte frame it allocates (dead stack) and reads it back. Decline condition: d == 0 (as Libgcc_udivdi3).
uint64_t Libgcc_umoddi3(uint64_t n, uint64_t d)
{
    if (d == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    return n % d;
}

GA2_END_DISC_NS
