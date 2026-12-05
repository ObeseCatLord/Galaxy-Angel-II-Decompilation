// Axl texture entry creation from explicit parameters (N6, fast-path native, group F): the sibling of Axl_AllocTextureEntry
// (N5): the same pool, entry layout and list. The recompiled original runs the declined call.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The chain of unsigned compares the original runs on a size register (64-bit): the exponent of the next power of two
    // (1 for 0..2, 2 for 3..4, ..., 10 for 513..1024), 0 above 1024.
    uint32_t sizeClass(uint64_t v)
    {
        if (v < 3u)
            return 1u;
        if (v < 5u)
            return 2u;
        if (v < 9u)
            return 3u;
        if (v < 0x11u)
            return 4u;
        if (v < 0x21u)
            return 5u;
        if (v < 0x41u)
            return 6u;
        if (v < 0x81u)
            return 7u;
        if (v < 0x101u)
            return 8u;
        if (v < 0x201u)
            return 9u;
        if (v < 0x401u)
            return 10u;
        return 0u;
    }
} // namespace

// orig zettai 0x0022d1a0, mugen-1 0x00246bf8, mugen-2 0x0022ec50, eigou-1 0x002538f8, eigou-2 0x00247c68; cluster 4688
// Creates a texture entry of the given kind (a1, stored at +0x58 and in the descriptor), size (w x h) and descriptor
// parameters: takes an entry from the texture pool, sets its type byte (+0x5a) to 3, copies `name` (up to 0x1f characters,
// terminator at +0x53) to +0x34 or clears +0x34, fills the fields (+0x18 = 1, +0x24 .. +0x30, +0x54/+0x56 = w/h, +0x59 = 1,
// +0x5b = 0), builds the two descriptor doublewords at +0 and +0x10 and the flag doubleword at +8, and links the entry
// (list node at +0x1c) at the tail of the circular node list (kData_NodeList_7fb700). Returns the entry. Descriptive
// name. The doubleword layouts are the code's: +0 = p5 | h-class << 30 | p6 << 14 | a1 << 20 | w-class << 26 | 1 << 34 |
// p7 << 37 | 1 << 61; +0x10 = (w - 1) << 14 | (h - 1) << 34 | 0xa; +8 = (+0x59) << 6 | one flag bit << 5.
// Decline condition: no entry can be taken from the pool, so that the original calls the assert handler (C05648) and
// returns 0: the free count (+0xc) is 0, or the free list head (+0x10) is 0 (Alloc would then return 0 after counting
// down). Hoisting: both words are read at entry, before the Alloc call, which is the original's first effect; an entry
// address that is not RAM also declines. Everything after the Alloc follows the original's store order.
gptr<void> Axl_CreateTextureEntry(gptr<const char> name, uint32_t kind, uint64_t w, uint64_t h, uint32_t p5, uint32_t p6, uint64_t p7)
{
    const gptr<void> pool(kData_TexPool);
    if (field<int32_t>(pool, 0xc) == 0 || field<uint32_t>(pool, 0x10) == 0u)
        ::ga2::decline("assert C05648"); // UNVERIFIED: the assert (the pool is empty)
    const uint32_t first = field<uint32_t>(pool, 0x10);
    if (Ps2IsSpecialAddress(first) || Ps2IsSpecialAddress(first + 0x5fu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const gptr<void> e = AxlFixedMemPool_Alloc(pool);
    field<uint8_t>(e, 0x5a) = 3;
    if (name.addr != 0u)
    {
        Libc_strncpy(gptr<char>(e.addr + 0x34u), name, 0x1fu);
        field<uint8_t>(e, 0x53) = 0;
    }
    else
        field<uint8_t>(e, 0x34) = 0;
    field<uint8_t>(e, 0x59) = 1;
    field<uint32_t>(e, 0x18) = 1;
    field<uint32_t>(e, 0x24) = 0;
    field<uint32_t>(e, 0x28) = 0;
    field<uint16_t>(e, 0x2c) = 0;
    field<uint16_t>(e, 0x2e) = 0;
    field<uint32_t>(e, 0x30) = 0;
    field<uint8_t>(e, 0x5b) = 0;
    field<uint16_t>(e, 0x54) = static_cast<uint16_t>(w);
    field<uint16_t>(e, 0x56) = static_cast<uint16_t>(h);
    field<uint8_t>(e, 0x58) = static_cast<uint8_t>(kind);
    const uint64_t d0 = static_cast<uint64_t>(p5) | (p7 << 37) | (static_cast<uint64_t>(sizeClass(w)) << 26) | 0x400000000ull |
                        (static_cast<uint64_t>(p6) << 14) | (static_cast<uint64_t>(kind) << 20) | (static_cast<uint64_t>(sizeClass(h)) << 30) |
                        0x2000000000000000ull;
    field<uint64_t>(e, 0x0) = d0;
    const uint32_t t3 = field<uint8_t>(e, 0x59);
    uint64_t v0;
    uint64_t v1;
    if (t3 < 2u)
    {
        v0 = t3;
        v1 = static_cast<uint64_t>(t3) << 6;
    }
    else
    {
        v0 = (static_cast<uint32_t>(t3 - 2u) < 2u) ? 0u : 1u;
        v1 = static_cast<uint64_t>(t3) << 6;
    }
    field<uint64_t>(e, 0x8) = (v0 << 5) | v1;
    const uint64_t wm1 = static_cast<uint64_t>(static_cast<uint32_t>(static_cast<uint32_t>(w) - 1u)) << 14;
    const uint64_t hm1 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(h) - 1u)) << 34);
    field<uint64_t>(e, 0x10) = wm1 | hm1 | 0xau;
    const uint32_t head = kData_NodeList_7fb700;
    const uint32_t node = e.addr + 0x1cu;
    const uint32_t tail = at<uint32_t>(head + 4u);
    field<uint32_t>(e, 0x1c) = head;
    field<uint32_t>(e, 0x20) = tail;
    const uint32_t tail2 = at<uint32_t>(head + 4u);
    at<uint32_t>(tail2) = node;
    at<uint32_t>(head + 4u) = node;
    return e;
}

GA2_END_DISC_NS
