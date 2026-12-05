// Initialisation of the two 0x50 byte records at zettai 0x7f8e10 (wave t10, cluster 4622). The records are bit-field
// registers of 64 bits (the original builds them with mask / or sequences); the program names nothing here.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
}

// orig zettai 0x002257a8, mugen-1 0x0023f200, mugen-2 0x00227258, eigou-1 0x0024bf00, eigou-2 0x00240270; cluster 4622
// With base = zettai 0x7f8e10 (kData_Obj_7f8e10): for each of the two records r = base + 0x50 * i (i = 0, 1) it read-modify-
// writes the 64-bit words r+0 (bits 0..8 = a0, bits 16..21 = (a1 + 0x3f) >> 6, bits 24..29 = a3), r+0x10 (bits 0..8 = t0,
// bits 24..27 = t1, bit 32 cleared) and r+0x40 (bits 0..15 cleared, 0x50000 set), writes the words r+8 = i + 0x4c,
// r+0x18 = i + 0x4e, r+0x28 = i + 0x18, r+0x38 = i + 0x40, r+0x48 = i + 0x47, r+0x20 = (0x800 - a1/2) * 16 | (0x800 - a2/2) * 16
// << 32, r+0x30 = ((a1 - 1) << 16) | ((a2 - 1) << 48), the words base-0x20+0xc*i = 1, base-0x1c+0xc*i = 1, base-0x18+0xc*i = 2 and
// r+4 = 0. Then base+0xa8 = 0x45, bit 0 of base+0xa0 is set when a3 is 2 or 10 (else cleared), base+0xb8 = 0x44, base+0xb0 =
// 0x6071243571603524, the quadword at base+0xc0 = (0x1000000000008002, 0xe), base+0xd8 = 0x18, base+0xe8 = 0x19, base+0xd0 =
// (the old r+0x20 of record 0), base+0xe0 = (the old base+0x70) and the words base+0xf0..base+0x11c as the listing has them.
void Axl_InitRecordPair_7f8e10(uint32_t a0, uint32_t a1, uint32_t a2, uint64_t a3, uint32_t t0, uint32_t t1)
{
    const uint32_t base = kData_Obj_7f8e10;
    // the original's stack slots 0, 8 and 0x10
    const uint64_t slot0 = static_cast<uint64_t>(t0) & 0x1ffull;
    const uint64_t slot8 = static_cast<uint64_t>((0x800u - (a1 >> 1)) << 4) | (static_cast<uint64_t>((0x800u - (a2 >> 1)) << 4) << 32);
    const uint64_t slot10 = (static_cast<uint64_t>(a1 - 1u) << 16) | (static_cast<uint64_t>((a2 - 1u) & 0xffffu) << 48);
    const uint64_t fp = static_cast<uint64_t>(a0) & 0x1ffull;
    const uint64_t s5 = static_cast<uint64_t>(t1 & 0xfu) << 24;
    const uint64_t s6 = (a3 & 0x3full) << 24;
    const uint64_t s7 = static_cast<uint64_t>(((a1 + 0x3fu) >> 6) & 0x3fu) << 16;
    for (uint32_t i = 0; i < 2; ++i)
    {
        const uint32_t r = base + 0x50u * i;
        const uint32_t t6 = r + 0x40u;
        const uint32_t t9 = base - 0x20u + 0xcu * i;
        const uint32_t w1 = base - 0x1cu + 0xcu * i;
        uint64_t x = at<uint64_t>(t6);
        uint64_t a = at<uint64_t>(t6 - 0x40u);
        uint64_t b = at<uint64_t>(t6 - 0x30u);
        x &= ~1ull;
        x &= ~0xeull;
        x &= ~0xff0ull;
        x &= ~0x3000ull;
        x &= ~0x4000ull;
        x &= ~0x8000ull;
        a &= ~0x1ffull;
        a |= fp;
        a &= 0xffffffffffc0ffffull;
        x |= 0x10000ull;
        x &= ~0x60000ull;
        a |= s7;
        b &= ~0x1ffull;
        b |= slot0;
        b &= 0xfffffffff0ffffffull;
        a &= 0xffffffffc0ffffffull;
        x |= 0x40000ull;
        at<uint64_t>(t6) = x;
        b |= s5;
        b &= 0xfffffffeffffffffull;
        a |= s6;
        at<uint64_t>(t6 - 0x30u) = b;
        at<uint64_t>(t6 - 0x40u) = a;
        at<uint64_t>(t6 - 0x38u) = i + 0x4cu;
        at<uint64_t>(t6 - 0x28u) = i + 0x4eu;
        at<uint64_t>(t6 + 8u) = i + 0x47u;
        at<uint64_t>(t6 - 0x18u) = i + 0x18u;
        at<uint64_t>(r + 0x20u) = slot8;
        at<uint64_t>(t6 - 8u) = i + 0x40u;
        at<uint32_t>(t9) = 1u;
        at<uint64_t>(r + 0x30u) = slot10;
        at<uint32_t>(w1) = 1u;
        at<uint32_t>(t6 - 0x3cu) = 0u;
        at<uint32_t>(t9 + 8u) = 2u;
    }
    at<uint64_t>(base + 0xa8u) = 0x45u;
    uint64_t flags = at<uint64_t>(base + 0xa0u);
    if (a3 == 2u || a3 == 10u)
        flags |= 1u;
    else
        flags &= ~1ull;
    at<uint64_t>(base + 0xa0u) = flags;
    const uint64_t t2v = at<uint64_t>(base + 0x70u);
    const uint64_t t1v = at<uint64_t>(base + 0x20u);
    at<uint64_t>(base + 0xb8u) = 0x44u;
    at<uint64_t>(base + 0xb0u) = 0x6071243571603524ull;
    // sq: the quadword (lo = 0x1000000000008002, hi = 0xe) at the 16-byte aligned address base + 0xc0
    const uint32_t q = (base + 0xc0u) & ~15u;
    at<uint64_t>(q) = 0x1000000000008002ull;
    at<uint64_t>(q + 8u) = 0xeull;
    at<uint64_t>(base + 0xd8u) = 0x18u;
    at<uint64_t>(base + 0xe8u) = 0x19u;
    at<uint64_t>(base + 0xd0u) = t1v;
    at<uint64_t>(base + 0xe0u) = t2v;
    at<uint32_t>(base + 0x114u) = 1u;
    at<uint32_t>(base + 0x11cu) = 0u;
    at<uint32_t>(base + 0xf0u) = 0u;
    at<uint32_t>(base + 0xf4u) = 0u;
    at<uint32_t>(base + 0xf8u) = 0u;
    at<uint32_t>(base + 0xfcu) = 1u;
    at<uint32_t>(base + 0x100u) = 0u;
    at<uint32_t>(base + 0x104u) = 0u;
    at<uint32_t>(base + 0x108u) = 0u;
    at<uint32_t>(base + 0x10cu) = 0u;
    at<uint32_t>(base + 0x110u) = 0u;
    at<uint32_t>(base + 0x118u) = 0u;
}
GA2_END_DISC_NS
