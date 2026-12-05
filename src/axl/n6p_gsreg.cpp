// Single GS register writes of the Axl library through the GIF packet (N6 group P, fast-path natives). Gs_WriteRegister
// (C04619) allocates two quadwords from Axl_AllocPacketQwords: a GIF tag (NLOOP = 1, EOP, one register A+D) and the register
// write (data doubleword, register number doubleword). The others keep a shadow of the register (kData_SlotWords_7f8df0, 0x50
// bytes per GS context, ctx 0 at +0x20) and write it: they decline when the allocation does (ga2/axl_packet.h; the test is
// evaluated before the shadow store, the shadow lies outside the packet state: static_assert below). Names are descriptive;
// the register numbers are the GS ones (0x42 ALPHA_1, 0x47 TEST_1, 0x4c FRAME_1).
#include "ga2gen.h"

#include "ga2/axl_packet.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kShadow = kData_SlotWords_7f8df0;
    static_assert(kShadow >= kData_StateBlock_7f8d20 + 0x70u, "the register shadow block lies in the packet state");

    // The packet of C04619 (the allocation of two quadwords is the caller's predicate: allocDeclines(2)).
    uint32_t writeRegBody(uint64_t reg, uint64_t value)
    {
        const uint32_t p = axlpacket::allocBody(2);
        ::ga2::store128(p + 0x10u, _mm_set_epi64x(static_cast<int64_t>(reg), static_cast<int64_t>(value)));
        // pcpyld: high doubleword 0xe (A+D), low 0x1000000000008001 (NREG = 1, EOP, NLOOP = 1)
        ::ga2::store128(p, _mm_set_epi64x(0xe, 0x1000000000008001ll));
        return p;
    }
} // namespace

// orig zettai 0x00225670, mugen-1 0x0023f0c8, mugen-2 0x00227120, eigou-1 0x0024bdc8, eigou-2 0x00240138; cluster 4619
// Writes one GS register through a GIF A+D packet of two quadwords. Result: the packet address (v0 as the allocation left it).
gptr<void> Gs_WriteRegister(uint64_t reg, uint64_t value)
{
    if (const char *why = axlpacket::allocDeclines(2))
        ::ga2::decline(why);
    return gptr<void>(writeRegBody(reg, value));
}

// orig zettai 0x00225f98, mugen-1 0x0023f9f0, mugen-2 0x00227a48, eigou-1 0x0024c6f0, eigou-2 0x00240a60; cluster 4626
// ALPHA_1/2 of context ctx (0 or 1) set to one of four presets (0: 0x44, 1: 0x48, 2: 0x42, 3: FIX 0x80 with 0xa8). Result 1;
// 0 (nothing written) for another preset or ctx > 1.
int32_t Gs_SetAlphaPreset(uint32_t ctx, uint32_t preset)
{
    uint64_t value;
    switch (preset)
    {
    case 0:
        value = 0x44;
        break;
    case 1:
        value = 0x48;
        break;
    case 2:
        value = 0x42;
        break;
    case 3:
        value = (0x80ull << 32) | 0xa8u;
        break;
    default:
        return 0;
    }
    if (!(ctx < 2u))
        return 0;
    if (const char *why = axlpacket::allocDeclines(2))
        ::ga2::decline(why);
    writeRegBody(ctx + 0x42u, value);
    return 1;
}

// orig zettai 0x00226470, mugen-1 0x0023fec8, mugen-2 0x00227f20, eigou-1 0x0024cbc8, eigou-2 0x00240f38; cluster 4629
// Replaces the high word of the FRAME_n shadow of context ctx (FBMSK) and writes FRAME_n (0x4c + ctx). Result 1, or 0 for
// ctx > 1 (nothing written).
int32_t Gs_SetFrameMask(uint32_t ctx, uint32_t mask)
{
    if (!(ctx < 2u))
        return 0;
    if (const char *why = axlpacket::allocDeclines(2))
        ::ga2::decline(why);
    const uint32_t shadow = kShadow + 0x20u + ctx * 0x50u;
    const uint64_t value = (at<uint64_t>(shadow) & 0xffffffffull) | (static_cast<uint64_t>(mask) << 32);
    at<uint64_t>(shadow) = value;
    writeRegBody(ctx + 0x4cu, value);
    return 1;
}

// orig zettai 0x00226630, mugen-1 0x00240088, mugen-2 0x002280e0, eigou-1 0x0024cd88, eigou-2 0x002410f8; cluster 4631
// Updates the TEST_n shadow of context ctx: bit 0 ATE = enable, bits 1-3 ATST = method (< 8), bits 4-11 AREF = ref & 0xff,
// bits 12-13 AFAIL = fail (< 4), the other low 14 bits cleared; writes TEST_n (0x47 + ctx). Result 1, or 0 for ctx > 1,
// method > 7 or fail > 3 (nothing written).
int32_t Gs_SetAlphaTest(uint32_t ctx, uint32_t enable, uint32_t method, uint32_t ref, uint32_t fail)
{
    if (!(ctx < 2u))
        return 0;
    if (!(method < 8u))
        return 0;
    if (!(fail < 4u))
        return 0;
    if (const char *why = axlpacket::allocDeclines(2))
        ::ga2::decline(why);
    const uint32_t shadow = kShadow + 0x60u + ctx * 0x50u;
    const uint64_t cleared = at<uint64_t>(shadow) & 0xffffffffffffc000ull;
    const uint64_t t1 = cleared | (static_cast<uint64_t>(method) << 1);
    const uint64_t refBits = static_cast<uint64_t>(ref & 0xffu) << 4;
    const uint64_t failBits = static_cast<uint64_t>(fail) << 12;
    const uint64_t value = enable != 0u ? (t1 | (refBits | 1u) | failBits) : (t1 | (failBits | refBits));
    at<uint64_t>(shadow) = value;
    writeRegBody(ctx + 0x47u, value);
    return 1;
}

// orig zettai 0x00226bd8, mugen-1 0x00240630, mugen-2 0x00228688, eigou-1 0x0024d330, eigou-2 0x002416a0; cluster 4636
// Writes ALPHA_n (0x42 + ctx) = a | b << 2 | c << 4 | d << 6 | (fix & 0xff) << 32 (the operands are not masked). Result 1,
// or 0 for ctx > 1 (nothing written).
int32_t Gs_SetAlphaBlend(uint32_t ctx, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t fix)
{
    if (!(ctx < 2u))
        return 0;
    if (const char *why = axlpacket::allocDeclines(2))
        ::ga2::decline(why);
    const uint64_t value = static_cast<uint64_t>(a) | (static_cast<uint64_t>(b) << 2) | (static_cast<uint64_t>(c) << 4) |
                           (static_cast<uint64_t>(d) << 6) | (static_cast<uint64_t>(fix & 0xffu) << 32);
    writeRegBody(ctx + 0x42u, value);
    return 1;
}

GA2_END_DISC_NS
