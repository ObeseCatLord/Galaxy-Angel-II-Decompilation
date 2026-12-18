// Axl plg packet helpers of wave t79 (gap/axl files plg_default_to_plg_multitex, plg_multitex_to_plg_multitex_clump,
// plg_skin_to_plg_skin_clump): the input flag resolver, two default blocks that copy a 16 byte constant prefix and 0x30
// bytes of a record and patch bit 20 of the words at +0x14 and +0x34 with bit 0 of the selector-3 word, and the two packet
// loops that run the vertex packet writers (Axl_BuildPlgVertexPackets_C04948 / _C04973) over the records of an object.
// Per-disc data addresses come from data_addr_wave_t79.h; siblings: Axl_BuildMultitexBlock_C04967 (wave t50).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t79.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // Two ldl/ldr doublewords first, then the two sdl/sdr stores (the unaligned doubleword is the plain 8 byte access).
    void copyPrefix(uint32_t prefix, uint32_t destination)
    {
        const uint64_t lo = at<uint64_t>(prefix);
        const uint64_t hi = at<uint64_t>(prefix + 8u);
        at<uint64_t>(destination) = lo;
        at<uint64_t>(destination + 8u) = hi;
    }

    // word = (word & 0xffefffff) | (bit0(selector word) << 20), the selector word being read from the frame each time.
    void patchBit20(uint32_t address, uint32_t selectorWord)
    {
        const uint32_t bit = (selectorWord & 1u) << 20;
        const uint32_t w = at<uint32_t>(address);
        at<uint32_t>(address) = (w & 0xffefffffu) | bit;
    }
}

// orig zettai 0x0023f3f8, mugen-1 0x00258f38, mugen-2 0x00240ea8, eigou-1 0x00265c38, eigou-2 0x00259fa8; cluster C04945
// Descriptive name: resolves an input flag word from the selector words 6, 7, 8 and 0xb (Axl_CopySelectedWord_C04624, read
// into the frame at sp + 0, 4, 8, 0xc in that order). If bit 0 of `flags` is clear, bits 0-2 are replaced by 1, or 2 when the
// word for selector 6 is 1, or 6 when that and the word for 7 are both 1. With bit 11 of `flags` set, bit 11 of the result is
// cleared and set again when the word for 8 is 1; the same for bit 8 and the word for 0xb. The result (all 64 bits, the
// upper half of `flags` kept) is stored as a word at `out`; when `codeOut` (a whole register) is not 0 the word
// Axl_MapInputCodeToIndex(result) is stored at its low 32 bits. Returns 1.
int32_t Axl_ResolveInputFlags_C04945(gptr<void> out, uint64_t flags, uint64_t codeOut)
{
    ::ga2::GuestFrame frame(0x40u); // the four selector words are at sp + 0, 4, 8, 0xc
    const uint32_t sp = frame.addr();
    Axl_CopySelectedWord_C04624(6u, gptr<void>(sp));
    Axl_CopySelectedWord_C04624(7u, gptr<void>(sp + 4u));
    Axl_CopySelectedWord_C04624(8u, gptr<void>(sp + 8u));
    Axl_CopySelectedWord_C04624(0xbu, gptr<void>(sp + 0xcu));
    const uint64_t bit8 = flags & 0x100u;
    const uint64_t bit11 = flags & 0x800u;
    uint64_t s1 = flags;
    if ((flags & 1u) == 0u)
    {
        const uint32_t w6 = at<uint32_t>(sp);
        s1 &= ~uint64_t{3};
        const uint64_t withTwo = s1 | 2u;
        const uint64_t withOne = s1 | 1u;
        s1 = withTwo;
        if (w6 != 1u)
            s1 = withOne;
        if (w6 == 1u)
        {
            const uint32_t w7 = at<uint32_t>(sp + 4u);
            if (w7 == 1u)
                s1 |= 4u;
        }
    }
    if (bit11 != 0u)
    {
        const uint32_t w8 = at<uint32_t>(sp + 8u);
        s1 &= ~uint64_t{0x800};
        if (w8 == 1u)
            s1 |= 0x800u;
    }
    if (bit8 != 0u)
    {
        const uint32_t wb = at<uint32_t>(sp + 0xcu);
        s1 &= ~uint64_t{0x100};
        if (wb == 1u)
            s1 |= 0x100u;
    }
    field<uint32_t>(out, 0) = static_cast<uint32_t>(s1);
    if (codeOut != 0u)
    {
        const uint32_t code = Axl_MapInputCodeToIndex(static_cast<uint32_t>(s1));
        at<uint32_t>(static_cast<uint32_t>(codeOut)) = code;
    }
    return 1;
}

// orig zettai 0x0023f520, mugen-1 0x00259060, mugen-2 0x00240fd0, eigou-1 0x00265d60, eigou-2 0x0025a0d0; cluster C04946
// Descriptive name: builds a 0x40 byte multitexture block at `out`: the 16 byte constant kData_Obj_7fe0d0, then 0x30 bytes
// copied from `src` (a group of four doublewords, then one of two, each group loaded before it is stored), then bit 20 of
// the word at +0x14 is replaced by bit 0 of the word Axl_CopySelectedWord_C04624 gives for selector 3 (the frame word at
// sp + 0); unless the word kData_InputWord_2cf7c8 is 5, bit 20 of the word at +0x34 is replaced the same way (the frame word
// is read again). Returns 0x10.
int32_t Axl_BuildMultitexBlockShort_C04946(gptr<void> out, gptr<void> src)
{
    ::ga2::GuestFrame frame(0x30u); // the word of selector 3 is at sp + 0
    const uint32_t sp = frame.addr();
    const uint32_t dst = out.addr;
    const uint32_t from = src.addr;
    copyPrefix(kData_Obj_7fe0d0, dst);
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
    at<uint64_t>(dst + 0x30u) = b0;
    at<uint64_t>(dst + 0x38u) = b1;
    Axl_CopySelectedWord_C04624(3u, gptr<void>(sp));
    const int32_t mode = at<int32_t>(kData_InputWord_2cf7c8);
    patchBit20(dst + 0x14u, at<uint32_t>(sp));
    if (mode != 5)
        patchBit20(dst + 0x34u, at<uint32_t>(sp));
    return 0x10;
}

// orig zettai 0x00241f20, mugen-1 0x0025bb20, mugen-2 0x002439d0, eigou-1 0x00268820, eigou-2 0x0025cb90; cluster C04990
// Descriptive name: the skin variant of Axl_BuildMultitexBlockShort_C04946: the 16 byte constant kData_Prefix_7fe1f0 at
// `out`, 0x30 bytes of `src` (four doublewords, then two) at out + 0x10, then bit 20 of the words at +0x14 and +0x34 replaced
// by bit 0 of the selector-3 word of Axl_CopySelectedWord_C04624, unconditionally. Returns 0x10.
int32_t Axl_BuildSkinBlock_C04990(gptr<void> out, gptr<void> src)
{
    ::ga2::GuestFrame frame(0x20u); // the word of selector 3 is at sp + 0
    const uint32_t sp = frame.addr();
    const uint32_t dst = out.addr;
    const uint32_t from = src.addr;
    copyPrefix(kData_Prefix_7fe1f0, dst);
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
    at<uint64_t>(dst + 0x30u) = b0;
    at<uint64_t>(dst + 0x38u) = b1;
    Axl_CopySelectedWord_C04624(3u, gptr<void>(sp));
    patchBit20(dst + 0x14u, at<uint32_t>(sp));
    patchBit20(dst + 0x34u, at<uint32_t>(sp));
    return 0x10;
}

// orig zettai 0x00240390, mugen-1 0x0025a000, mugen-2 0x00241e40, eigou-1 0x00266d00, eigou-2 0x0025b070; cluster C04963
// Descriptive name: runs the multitexture vertex packet writer over the records of `obj` (count at +0x14, record array at
// +4, 0x14 bytes each) into a packet kept in the frame: Sce_Packet_Init(pk, packetBase) (the second argument register is
// passed through), Sce_Packet_Reset, Sce_Packet_OpenTag(pk, 0). Each record runs Axl_BuildPlgVertexPackets_C04948 with
// mode 2 when the word kData_Word_2cf848 is 1 and with mode 1 when it is 2 (nothing otherwise), `flag` for the first record
// and 1 for the others; the count is read again after each call. Ends with Sce_Packet_AlignQw and returns the packet size
// in words ((write pointer - base) >> 2, signed).
int32_t Axl_BuildPlgPacketsMultitex_C04963(gptr<void> obj, uint32_t packetBase, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x60u); // the packet object is at sp + 0
    const gptr<void> pk(frame.addr());
    uint32_t row = 0;
    Sce_Packet_Init(pk, packetBase);
    (void)Sce_Packet_Reset(pk);
    (void)Sce_Packet_OpenTag(pk, 0u);
    uint32_t count = field<uint32_t>(obj, 0x14);
    if (count != 0u)
    {
        uint32_t offset = 0;
        do
        {
            const uint32_t record = field<uint32_t>(obj, 4) + offset;
            const int32_t mode = at<int32_t>(kData_Word_2cf848);
            offset += 0x14u;
            if (mode == 1)
            {
                Axl_BuildPlgVertexPackets_C04948(pk, gptr<void>(record), flag, 2);
                count = field<uint32_t>(obj, 0x14);
            }
            else if (mode == 2)
            {
                Axl_BuildPlgVertexPackets_C04948(pk, gptr<void>(record), flag, 1);
                count = field<uint32_t>(obj, 0x14);
            }
            ++row;
            flag = 1u;
        } while (row < count);
    }
    (void)Sce_Packet_AlignQw(pk);
    const uint32_t wp = field<uint32_t>(pk, 0);
    const uint32_t base = field<uint32_t>(pk, 4);
    return static_cast<int32_t>(wp - base) >> 2;
}

// orig zettai 0x00241d18, mugen-1 0x0025b918, mugen-2 0x002437c8, eigou-1 0x00268618, eigou-2 0x0025c988; cluster C04987
// Descriptive name: the skin variant of Axl_BuildPlgPacketsMultitex_C04963: the word kData_Word_2cf8c8 is read at entry,
// and each record (0x14 bytes, array at +4, count at +0x14, read again after each call) runs
// Axl_BuildPlgVertexPackets_C04973 when that word is 1, with `flag` for the first record and 1 for the others.
int32_t Axl_BuildPlgPacketsSkin_C04987(gptr<void> obj, uint32_t packetBase, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x60u); // the packet object is at sp + 0
    const gptr<void> pk(frame.addr());
    const int32_t mode = at<int32_t>(kData_Word_2cf8c8);
    uint32_t row = 0;
    Sce_Packet_Init(pk, packetBase);
    (void)Sce_Packet_Reset(pk);
    (void)Sce_Packet_OpenTag(pk, 0u);
    uint32_t count = field<uint32_t>(obj, 0x14);
    if (count != 0u)
    {
        uint32_t offset = 0;
        do
        {
            const uint32_t record = field<uint32_t>(obj, 4) + offset;
            offset += 0x14u;
            if (mode == 1)
            {
                Axl_BuildPlgVertexPackets_C04973(pk, gptr<void>(record), flag);
                count = field<uint32_t>(obj, 0x14);
            }
            ++row;
            flag = 1u;
        } while (row < count);
    }
    (void)Sce_Packet_AlignQw(pk);
    const uint32_t wp = field<uint32_t>(pk, 0);
    const uint32_t base = field<uint32_t>(pk, 4);
    return static_cast<int32_t>(wp - base) >> 2;
}
GA2_END_DISC_NS
