// t60, game: copy constructors of arrays of std::vector headers (16 byte entries: +4 start, +8 finish, +0xc end of storage) whose
// elements are 0x28 byte RA:RevivalUnitParam (C06340, eigou-1 only) and 0x2a byte RA:RollText (C06644, C06645) records. The
// allocation tags are the program's strings; the file string is common/repalloc.h and the line 0x7b (as in C06064).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // ldl/ldr, sdl/sdr, lwl/lwr ... pairs: unaligned little endian accesses
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v) { std::memcpy(&at<uint8_t>(addr), &v, 8); }
    uint16_t load16(uint32_t addr)
    {
        uint16_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 2);
        return v;
    }
    void store16(uint32_t addr, uint16_t v) { std::memcpy(&at<uint8_t>(addr), &v, 2); }

    // A word made by ADDIU/ADDU/SLL or loaded with LW lives sign-extended in its 64 bit register.
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The element block of one destination vector: `src` is the source vector header, `d` the destination header.
    // kShift: the listing counts the source bytes in units of 1 << kShift bytes (sra by kShift; the allocation is that count shifted
    // back); kInverse is the multiplicative inverse (mod 2^32) of the element size in those units (the listing's mult), so s1 is
    // the element count; kElement is the element size in bytes (s1 * it is the end of storage offset); kHalf: a 0x2a byte element
    // (the last two bytes are a halfword) instead of 0x28.
    template <unsigned kShift, uint32_t kInverse, uint32_t kElement, bool kHalf>
    struct VectorCopy
    {
        // Constructs the destination header `d` (not null) from the vector header at `src`.
        static void construct(uint32_t d, uint32_t src, uint32_t label, uint32_t file)
        {
            const uint32_t v0 = field<uint32_t>(gptr<void>(src), 8);
            const uint32_t v1 = field<uint32_t>(gptr<void>(src), 4);
            field<uint32_t>(gptr<void>(d), 4) = 0u;
            const uint32_t diff = v0 - v1;
            field<uint32_t>(gptr<void>(d), 8) = 0u;
            const uint32_t units = static_cast<uint32_t>(static_cast<int32_t>(diff) >> kShift);
            const uint32_t s1 = units * kInverse; // mult: the low word of the product
            field<uint32_t>(gptr<void>(d), 0xC) = 0u;
            uint32_t block = 0u;
            if (s1 != 0u)
            {
                const uint32_t bytes = units << kShift;
                block = C00022(gptr<void>(kData_Heap_Default), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(label)),
                               gptr<const char>(file), 0x7bu)
                            .addr;
            }
            field<uint32_t>(gptr<void>(d), 4) = block;
            field<uint32_t>(gptr<void>(d), 8) = block;
            field<uint32_t>(gptr<void>(d), 0xC) = block + s1 * kElement;
            uint32_t cursor = field<uint32_t>(gptr<void>(src), 4);
            const uint32_t end = field<uint32_t>(gptr<void>(src), 8);
            uint32_t out = block;
            if (cursor == end)
            {
                field<uint32_t>(gptr<void>(d), 8) = out;
                return;
            }
            for (;;)
            {
                if (out != 0u)
                {
                    const uint64_t a1 = load64(cursor), a2 = load64(cursor + 8u), a3 = load64(cursor + 0x10u), t0 = load64(cursor + 0x18u);
                    store64(out, a1);
                    store64(out + 8u, a2);
                    store64(out + 0x10u, a3);
                    store64(out + 0x18u, t0);
                    const uint64_t last = load64(cursor + 0x20u);
                    if (kHalf)
                    {
                        const uint16_t tail = load16(cursor + 0x28u);
                        store64(out + 0x20u, last);
                        store16(out + 0x28u, tail);
                    }
                    else
                    {
                        store64(out + 0x20u, last);
                    }
                }
                cursor += kElement;
                out += kElement;
                if (cursor == end)
                    break;
            }
            field<uint32_t>(gptr<void>(d), 8) = out;
        }
    };
    using RevivalUnitParamCopy = VectorCopy<3, 0xCCCCCCCDu, 0x28u, false>;
    using RollTextCopy = VectorCopy<1, 0x3CF3CF3Du, 0x2au, true>;
} // namespace

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x002b2ee0; cluster C06340
// descriptive name (allocation tag string "RA:RevivalUnitParam" at the word kData_Label_RevivalUnitParamTag, common/repalloc.h):
// copy-constructs the vector headers [first, last) (16 byte entries) into the entries at dest: each non-null destination
// gets a fresh block (C00022, default heap, align 0x10, line 0x7b) of the source's byte length (units of 8 bytes, 0 when the
// count of 0x28 byte elements is 0) and the elements copied one by one (a null block is stepped over, the copy then runs on into
// address 0x28 ...). The null destination entry is skipped, the destination advances by 0x10 either way; returns the advanced
// destination. first, last and dest are whole registers (beq/beqz on them).
uint64_t Game_CopyRevivalUnitParamVectors_C06340(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t s2 = first, s0 = dest;
    if (s2 != last)
    {
        do
        {
            const uint32_t source = static_cast<uint32_t>(s2);
            if (s0 != 0u)
            {
                RevivalUnitParamCopy::construct(static_cast<uint32_t>(s0), source, kData_Label_RevivalUnitParamTag,
                                                kData_File_Repalloc_2dee68);
            }
            s2 = widen(source + 0x10u);
            s0 = widen(static_cast<uint32_t>(s0) + 0x10u);
        } while (s2 != last);
    }
    return s0;
}
#endif

// orig zettai 0x00297cd8, mugen-1 0x002b4190, mugen-2 0x002997e8, eigou-1 0x002c2200, eigou-2 0x002b5210; cluster C06644
// descriptive name (allocation tag string "RA:RollText" at the word kData_Label_RollTextTag, common/repalloc.h): the same copy of
// the vector headers [first, last) to dest for 0x2a byte elements (counted in 2 byte units: sra 1, the inverse 0x3cf3cf3d of 21,
// end of storage = block + 0x2a * count); the 0x2a bytes of an element are four doublewords, one more doubleword and a halfword.
uint64_t Game_CopyRollTextVectors_C06644(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t s2 = first, s0 = dest;
    if (s2 != last)
    {
        do
        {
            const uint32_t source = static_cast<uint32_t>(s2);
            if (s0 != 0u)
                RollTextCopy::construct(static_cast<uint32_t>(s0), source, kData_Label_RollTextTag, kData_File_Repalloc_2e6598);
            s2 = widen(source + 0x10u);
            s0 = widen(static_cast<uint32_t>(s0) + 0x10u);
        } while (s2 != last);
    }
    return s0;
}

// orig zettai 0x00297e70, mugen-1 0x002b4328, mugen-2 0x00299980, eigou-1 0x002c2398, eigou-2 0x002b53a8; cluster C06645
// descriptive name: the fill form of C06644: constructs `count` vector headers from dest on, each a copy of the one vector
// header at src (read again for every entry). count is a whole register (beqz/bnez on it, decremented by an addiu).
uint64_t Game_FillRollTextVectors_C06645(uint64_t dest, uint64_t count, gptr<const void> src)
{
    uint64_t s2 = count, s0 = dest;
    if (s2 != 0u)
    {
        do
        {
            if (s0 != 0u)
                RollTextCopy::construct(static_cast<uint32_t>(s0), src.addr, kData_Label_RollTextTag,
                                        kData_File_Repalloc_2e6598);
            s2 = widen(static_cast<uint32_t>(s2) - 1u);
            s0 = widen(static_cast<uint32_t>(s0) + 0x10u);
        } while (s2 != 0u);
    }
    return s0;
}
GA2_END_DISC_NS
