// Axl packet builders of wave t50: four routines of the plg_multitex / plg_default part of the engine library that write
// DMA / GIF / VIF words into a packet buffer. Names are descriptive (the library's own names are not known).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t50.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    // The jump table the three selector functions share (selector 1..35 -> table index 0..34; every disc has the same words:
    // targets +0x48 / +0x50 / +0x60 for selectors 1..3, +0x58 for 18 and 34, +0x68 for 19, +0x70 for 35, +0x78 otherwise).
    // Each target loads the code 0, 1, 3, 2, 4, 5 into a saved register; the default target loads -1.
    int32_t selectorCode(uint32_t index)
    {
        switch (index)
        {
        case 0: return 0;
        case 1: return 1;
        case 2: return 3;
        case 17:
        case 33: return 2;
        case 18: return 4;
        case 34: return 5;
        default: return -1;
        }
    }

    void copyPrefix(uint32_t prefix, uint32_t destination)
    {
        // ldl/ldr of both doublewords first, then the four sdl/sdr stores
        const uint64_t lo = at<uint64_t>(prefix);
        const uint64_t hi = at<uint64_t>(prefix + 8u);
        at<uint64_t>(destination) = lo;
        at<uint64_t>(destination + 8u) = hi;
    }
}

// orig zettai 0x00240700, mugen-1 0x0025a310, mugen-2 0x002421b0, eigou-1 0x00267010, eigou-2 0x0025b380; cluster C04967
// Descriptive name: builds a 0x50 byte multitexture block at `out`: the 16 byte constant kData_Prefix_7fe170, then 0x40 bytes
// copied from `src` (two groups of four doublewords), then bit 20 of the words at +0x14, +0x24, +0x34 and +0x44 is replaced by
// bit 0 of the word Axl_CopySelectedWord_C04624 gives for selector 3 (read back from the frame each time). Returns 0x14.
int32_t Axl_BuildMultitexBlock_C04967(::ga2::gptr<void> out, ::ga2::gptr<void> src)
{
    ::ga2::GuestFrame frame(0x20u); // the original's frame: the word of selector 3 is at sp + 0
    const uint32_t dst = out.addr;
    const uint32_t from = src.addr;

    copyPrefix(kData_Prefix_7fe170, dst);

    // four doubleword loads, then four stores, twice (the second group is loaded after the first group is stored)
    const uint64_t a0 = at<uint64_t>(from);
    const uint64_t a1 = at<uint64_t>(from + 0x08u);
    const uint64_t a2 = at<uint64_t>(from + 0x10u);
    const uint64_t a3 = at<uint64_t>(from + 0x18u);
    at<uint64_t>(dst + 0x10u) = a0;
    at<uint64_t>(dst + 0x18u) = a1;
    at<uint64_t>(dst + 0x20u) = a2;
    at<uint64_t>(dst + 0x28u) = a3;
    const uint64_t b0 = at<uint64_t>(from + 0x20u);
    const uint64_t b1 = at<uint64_t>(from + 0x28u);
    const uint64_t b2 = at<uint64_t>(from + 0x30u);
    const uint64_t b3 = at<uint64_t>(from + 0x38u);
    at<uint64_t>(dst + 0x30u) = b0;
    at<uint64_t>(dst + 0x38u) = b1;
    at<uint64_t>(dst + 0x40u) = b2;
    at<uint64_t>(dst + 0x48u) = b3;

    Axl_CopySelectedWord_C04624(3u, ::ga2::gptr<void>(frame.addr()));

    for (uint32_t offset = 0x14u; offset <= 0x44u; offset += 0x10u)
    {
        const uint32_t word = at<uint32_t>(dst + offset);
        const uint32_t selected = at<uint32_t>(frame.addr());
        at<uint32_t>(dst + offset) = (word & 0xffefffffu) | ((selected & 1u) << 20);
    }
    return 0x14;
}

// orig zettai 0x0023d8f0, mugen-1 0x00257370, mugen-2 0x0023f3a0, eigou-1 0x00264070, eigou-2 0x002583e0; cluster C04924
// Descriptive name: appends vertex unpack packets to the buffer whose write cursor word is at `cursor`. `rec` holds a word
// at +4 (the GIF tag word shifted by 15), the vertex array at +8 (stride 0x70) and the count at +0xc (the count is rounded
// down to an even number). The vertices go out in chunks of at most 0x4a; each chunk is a five word header (VIF unpack tag
// 0x6c008000 | (3 * (n / 2) + 1) << 16, n / 2 | 0x8000, the tag word, 0x441, 0) and 12 words for each pair of vertices
// (words +0x20..+0x2f of the first vertex, +0..+0xf of it, +0..+0xf of the next one), followed by one word: 0x17000000
// when `flag` is not 0, else 0x14000000 for the first chunk (which then sets the flag for the following ones).
void Axl_BuildVertexUnpackPackets_C04924(::ga2::gptr<void> cursor, ::ga2::gptr<void> rec, uint64_t flag)
{
    const uint32_t t1 = cursor.addr;
    const uint32_t t7 = rec.addr;
    uint32_t t2 = at<uint32_t>(t7 + 0xcu);
    t2 = t2 - (t2 & 1u);
    uint32_t t0 = 0u;
    uint64_t t8 = flag;
    if (t2 == 0u)
        return;
    do
    {
        const uint32_t t5 = t2 < 0x4bu ? t2 : 0x4au;
        uint32_t a0 = t5 >> 1;
        uint32_t v1 = at<uint32_t>(t1);
        uint32_t v0 = (((a0 << 1) + a0 + 1u) << 16) | 0x6c008000u;
        a0 |= 0x8000u;
        at<uint32_t>(v1) = v0;
        v1 += 4u;
        at<uint32_t>(v1) = a0;
        a0 = v1 + 0x10u;
        at<uint32_t>(t1) = a0;
        uint32_t t3 = t0;
        v0 = at<uint32_t>(t7 + 4u);
        uint32_t t4 = 0u;
        at<uint32_t>(v1 + 8u) = 0x441u;
        v0 <<= 15;
        at<uint32_t>(v1 + 0xcu) = 0u;
        v0 |= 0x30004000u;
        at<uint32_t>(v1 + 4u) = v0; // delay slot of the branch that skips the copy loop when t5 is 0
        if (t5 != 0u) // UNVERIFIED: t5 is never 0 (t2 is even and not 0), the original's branch to +0x23da2c is not taken
        {
            const uint32_t t6 = at<uint32_t>(t7 + 8u);
            uint32_t a3 = a0;
            t0 = (t0 * 7u) << 4; // t0 * 0x70
            uint32_t a2;
            do
            {
                uint32_t a1 = t6 + t0;
                t0 += 0xe0u;
                v0 = at<uint32_t>(a1 + 0x20u);
                t4 += 2u;
                a2 = t4 < t5 ? 1u : 0u;
                t3 += 2u;
                at<uint32_t>(a3) = v0;
                a3 += 4u;
                a0 = a3;
                v1 = at<uint32_t>(a1 + 0x24u);
                a3 = a0 + 0x2cu;
                at<uint32_t>(a0) = v1;
                v0 = at<uint32_t>(a1 + 0x28u);
                at<uint32_t>(a0 + 4u) = v0;
                v1 = at<uint32_t>(a1 + 0x2cu);
                at<uint32_t>(a0 + 8u) = v1;
                v0 = at<uint32_t>(a1);
                at<uint32_t>(a0 + 0xcu) = v0;
                v1 = at<uint32_t>(a1 + 4u);
                at<uint32_t>(a0 + 0x10u) = v1;
                v0 = at<uint32_t>(a1 + 8u);
                at<uint32_t>(a0 + 0x14u) = v0;
                v1 = at<uint32_t>(a1 + 0xcu);
                a1 += 0x70u;
                at<uint32_t>(a0 + 0x18u) = v1;
                v0 = at<uint32_t>(a1);
                at<uint32_t>(a0 + 0x1cu) = v0;
                v1 = at<uint32_t>(a1 + 4u);
                at<uint32_t>(a0 + 0x20u) = v1;
                v0 = at<uint32_t>(a1 + 8u);
                at<uint32_t>(a0 + 0x24u) = v0;
                v1 = at<uint32_t>(a1 + 0xcu);
                at<uint32_t>(a0 + 0x28u) = v1; // delay slot of the loop branch
            } while (a2 != 0u);
            at<uint32_t>(t1) = a3;
        }
        if (t8 != 0u)
        {
            v1 = at<uint32_t>(t1);
            at<uint32_t>(v1) = 0x17000000u;
            v1 += 4u;
            at<uint32_t>(t1) = v1;
        }
        else
        {
            v0 = at<uint32_t>(t1);
            t8 = 1u;
            at<uint32_t>(v0) = 0x14000000u;
            v0 += 4u;
            at<uint32_t>(t1) = v0;
        }
        t2 -= t5;
        t0 = t3;
    } while (t2 != 0u);
}

// orig zettai 0x002418a0, mugen-1 0x0025b4a0, mugen-2 0x00243350, eigou-1 0x002681a0, eigou-2 0x0025c510; cluster C04975
// Descriptive name: writes the two-part default packet for the mode code of `selector` (1, 2, 3, 18, 19, 34, 35 map to the
// codes 0, 1, 3, 2, 4, 2, 5 through the jump table; any other selector returns 0 and writes nothing). With `special` not 0 the
// 16 byte constant kData_Prefix_7fe1f0 goes first and the packet starts at out + 0x10; the flags word is Axl_GetFlags with
// its low three bits replaced by the code, and with `special` bit 5 is bit 0 of the selector-3 word of C04624. The packet is
// 12 words: 0, tag word (flags << 15 | 0x30004000), 0x412, 0, 0, 0x30000000, 0x412, 0, 0x8000, tag word with the code
// forced to 5, 0x412, 0. Returns the number of words written including the prefix (12 or 16).
int32_t Axl_BuildSelectedPacket_C04975(::ga2::gptr<void> out, int32_t selector, uint64_t special)
{
    ::ga2::GuestFrame frame(0x40u); // the word of selector 3 is at sp + 0
    const uint32_t s2 = out.addr;
    const int32_t code = selectorCode(static_cast<uint32_t>(selector) - 1u);
    if (code == -1)
        return 0;
    uint32_t s0 = s2;
    if (special != 0u)
    {
        s0 = s2 + 0x10u;
        copyPrefix(kData_Prefix_7fe1f0, s2);
    }
    const uint32_t flags = Axl_GetFlags();
    uint32_t s1 = (flags & 0xfffffff8u) | (static_cast<uint32_t>(code) & 7u);
    if (special != 0u)
    {
        Axl_CopySelectedWord_C04624(3u, ::ga2::gptr<void>(frame.addr()));
        s1 = (s1 & 0xffffffdfu) | ((at<uint32_t>(frame.addr()) & 1u) << 5);
    }
    at<uint32_t>(s0) = 0u;
    s0 += 4u;
    at<uint32_t>(s0) = (s1 << 15) | 0x30004000u;
    s0 += 4u;
    at<uint32_t>(s0) = 0x412u;
    s0 += 4u;
    at<uint32_t>(s0) = 0u;
    s0 += 4u;
    at<uint32_t>(s0) = 0u;
    s0 += 4u;
    at<uint32_t>(s0) = 0x30000000u;
    s0 += 4u;
    s1 = (s1 & 0xfffffff8u) | 5u;
    at<uint32_t>(s0) = 0x412u;
    s0 += 4u;
    at<uint32_t>(s0) = 0u;
    s0 += 4u;
    at<uint32_t>(s0) = 0x8000u;
    s0 += 4u;
    at<uint32_t>(s0) = (s1 << 15) | 0x30004000u;
    s0 += 4u;
    at<uint32_t>(s0) = 0x412u;
    s0 += 4u;
    at<uint32_t>(s0) = 0u;
    s0 += 4u;
    return static_cast<int32_t>(s0 - s2) >> 2;
}

// orig zettai 0x0023ffe0, mugen-1 0x00259c48, mugen-2 0x00241a90, eigou-1 0x00266948, eigou-2 0x0025acb8; cluster C04952
// Descriptive name: as Axl_BuildSelectedPacket_C04975 (same selector table, the prefix kData_Prefix_7fe170 with `special`),
// but the selector-3 word of C04624 is always read (bit 5 of the flags, bit 9 cleared) and the packet is four tag groups
// (16 words, 20 with the prefix): the tag word of flags | 0, flags | 0x200, then the code forced to 5 without and with
// 0x200, each tag word followed by 0x412, with the zero words of the pairs in between. Returns the word count.
int32_t Axl_BuildSelectedPacket_C04952(::ga2::gptr<void> out, int32_t selector, uint64_t special)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t s3 = out.addr;
    const int32_t code = selectorCode(static_cast<uint32_t>(selector) - 1u);
    if (code == -1)
        return 0;
    uint32_t s1 = s3;
    if (special != 0u)
    {
        s1 = s3 + 0x10u;
        copyPrefix(kData_Prefix_7fe170, s3);
    }
    const uint32_t flags = Axl_GetFlags();
    uint32_t s2 = (flags & 0xfffffff8u) | (static_cast<uint32_t>(code) & 7u);
    Axl_CopySelectedWord_C04624(3u, ::ga2::gptr<void>(frame.addr()));
    const uint32_t word = at<uint32_t>(frame.addr());
    s2 = (s2 & 0xffffffdfu) | ((word & 1u) << 5);
    at<uint32_t>(s1) = 0u;
    s2 &= 0xfffffdffu;
    s1 += 4u;
    at<uint32_t>(s1) = (s2 << 15) | 0x30004000u;
    const uint32_t v1 = s2 & 0xfffffdffu;
    s1 += 4u;
    at<uint32_t>(s1) = 0x412u;
    s1 += 4u;
    s2 = v1 | 0x200u;
    at<uint32_t>(s1) = 0u;
    const uint32_t tag1 = (s2 << 15) | 0x30004000u;
    s2 &= 0xfffffdffu;
    s1 += 4u;
    at<uint32_t>(s1) = 0u;
    s1 += 4u;
    at<uint32_t>(s1) = tag1;
    s1 += 4u;
    uint32_t v0 = s2 & 0xfffffff8u;
    at<uint32_t>(s1) = 0x412u;
    s2 = v0 | 5u;
    s1 += 4u;
    at<uint32_t>(s1) = 0u;
    s1 += 4u;
    const uint32_t tag2 = (s2 << 15) | 0x30004000u;
    const uint32_t a0 = s2 & 0xfffffdffu;
    at<uint32_t>(s1) = 0u;
    s1 += 4u;
    s2 = a0 | 0x200u;
    at<uint32_t>(s1) = tag2;
    s1 += 4u;
    const uint32_t s0 = s2 & 0xfffffff8u;
    at<uint32_t>(s1) = 0x412u;
    s2 = s0 | 5u;
    s1 += 4u;
    at<uint32_t>(s1) = 0u;
    s1 += 4u;
    const uint32_t tag3 = (s2 << 15) | 0x30004000u;
    at<uint32_t>(s1) = 0u;
    s1 += 4u;
    at<uint32_t>(s1) = tag3;
    s1 += 4u;
    at<uint32_t>(s1) = 0x412u;
    s1 += 4u;
    at<uint32_t>(s1) = 0u;
    s1 += 4u;
    return static_cast<int32_t>(s1 - s3) >> 2;
}

GA2_END_DISC_NS
