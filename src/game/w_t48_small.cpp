// Small functions of the game proper (wave t48): a bounded word-list store, a nine-row float table fill, a text line counter and a
// reference refresh over a list of Cg objects. Names are descriptive (no symbols). Every number that differs between the discs
// is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t48.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW and used as a whole 64-bit argument register.
    [[maybe_unused]] uint64_t sx(uint32_t w)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w)));
    }
    // A guest pointer held in the word at `off` of the object.
    [[maybe_unused]] gptr<void> word(gptr<void> self, uint32_t off)
    {
        return gptr<void>(field<uint32_t>(self, off));
    }
}

// orig zettai 0x001f3498, mugen-1 0x0020c8c0, mugen-2 0x001f4f50, eigou-1 0x00218ee8, eigou-2 0x0020d620; cluster C03907
// When count (the whole register, signed) is below 0x40: copies count words from src to self + 0x1644 (nothing for count <= 0)
// and stores the low word of count at self + 0x1744.
void Game_StoreWordList_C03907(gptr<void> self, gptr<void> src, int64_t count)
{
    if (count >= 0x40)
        return;
    int64_t i = 0;
    if (count > 0)
    {
        uint32_t from = src.addr;
        uint32_t to = self.addr + 0x1644u;
        do
        {
            const uint32_t w = field<uint32_t>(gptr<void>(from), 0);
            from += 4u;
            i = static_cast<int32_t>(static_cast<uint32_t>(i) + 1u);
            field<uint32_t>(gptr<void>(to), 0) = w;
            to += 4u;
        } while (i < count);
    }
    field<uint32_t>(self, 0x1744) = static_cast<uint32_t>(count);
}

// orig zettai 0x00144bb0, mugen-1 0x00147898, mugen-2 0x001454d0, eigou-1 0x00148740, eigou-2 0x001483d8; cluster C01146
// Fills nine rows i = 0 .. 8 of the row table at the word +off(table) (rows of kStride bytes, row r = row index n - 1 + i for
// n = the count word, kept when 0 <= n - 1 + i < the limit word) from s = the float at +off(scale): rows get
// (s * 6) / 40 at +0x6c and +0x70 (+0x7c, +0x80 for the 0x8c byte rows) and at +0x74 / +0x78 the clamped pair
// max((i - 11) * (s / 20), -s * 0.5) and max((i + 3) * (s / 20), s / 5). Floats follow the listing's single-precision steps.
void Game_FillScaleRows_C01146(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kScale = 0x60, kCount = 0x44, kLimit = 0x40, kTable = 0x58, kStride = 0x7C;
    constexpr uint32_t kA = 0x6C, kB = 0x70, kC = 0x74, kD = 0x78;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kScale = 0xE4, kCount = 0xC4, kLimit = 0xC0, kTable = 0xD8, kStride = 0x8C;
    constexpr uint32_t kA = 0x7C, kB = 0x80, kC = 0x84, kD = 0x88;
#else // eigou-1
    constexpr uint32_t kScale = 0x104, kCount = 0xE4, kLimit = 0xE0, kTable = 0xF8, kStride = 0x8C;
    constexpr uint32_t kA = 0x7C, kB = 0x80, kC = 0x84, kD = 0x88;
#endif
    const float s = ::ga2::floatFromBits(field<uint32_t>(self, kScale)); // f1
    const float negHalf = -s * ::ga2::floatFromBits(0x3F000000u);         // f3
    const float sixth = ::ga2::fdivS(s * ::ga2::floatFromBits(0x40C00000u), ::ga2::floatFromBits(0x42200000u)); // f2
    const float step = ::ga2::fdivS(s, ::ga2::floatFromBits(0x41A00000u));  // f5 (or f4)
    const float fifth = ::ga2::fdivS(s, ::ga2::floatFromBits(0x40A00000u)); // f6
    const uint32_t n = field<uint32_t>(self, kCount);
    int32_t row = static_cast<int32_t>(n - 1u); // a1
    uint32_t offset = n * kStride - kStride;    // a2
    for (int32_t i = 0; i < 9; ++i)
    {
        if (row >= 0 && row < field<int32_t>(self, kLimit))
        {
            const float lowEdge = static_cast<float>(i - 11) * step;
            const float highEdge = static_cast<float>(i + 3) * step;
            float c = negHalf; // f4
            if (!(lowEdge < negHalf))
                c = lowEdge;
            float d = highEdge; // f1
            if (highEdge < fifth)
                d = fifth;
            const uint32_t base = field<uint32_t>(self, kTable) + offset;
            field<uint32_t>(gptr<void>(base), kD) = ::ga2::bitsOfFloat(d);
            field<uint32_t>(gptr<void>(base), kC) = ::ga2::bitsOfFloat(c);
            field<uint32_t>(gptr<void>(base), kA) = ::ga2::bitsOfFloat(sixth);
            field<uint32_t>(gptr<void>(base), kB) = ::ga2::bitsOfFloat(sixth);
        }
        offset += kStride;
        row += 1;
    }
}

// orig zettai 0x001ddf80, mugen-1 0x001f6438, mugen-2 0x001dfa28, eigou-1 0x00200888, eigou-2 0x001f7018; cluster C03585
// Counts the lines of a Shift-JIS text, cut at the line width maxWidth (the whole register; a width <= 0 means no cut). A line
// ends at a newline or the terminating zero; a lead byte (Sjis_IsLeadByte) skips two bytes. The cut length is min(width, maxWidth)
// for maxWidth > 0, the position advances by it and by one more over a newline, and a line is counted each time the text is
// examined, including the last one before the terminating zero. Returns the count.
int32_t Game_CountTextLines_C03585(gptr<const char> text, int64_t maxWidth)
{
    const uint32_t base = text.addr;
    uint32_t pos = 0;     // s2
    int32_t count = 0;    // s6
    uint32_t cur = base;  // s0
    uint32_t start = cur; // s1
    for (;;)
    {
        int32_t width;
        for (;;)
        {
            const int8_t c = field<int8_t>(gptr<void>(cur), 0);
            width = static_cast<int32_t>(cur - start);
            if (c == 0)
                break;
            if (Sjis_IsLeadByte(static_cast<uint32_t>(static_cast<int32_t>(c))) != 0u)
            {
                cur += 2u;
                continue;
            }
            const int8_t d = field<int8_t>(gptr<void>(cur), 0);
            cur += 1u;
            if (d != 10)
                continue;
            break;
        }
        int64_t cut = width; // v1
        if (maxWidth > 0)
        {
            cut = maxWidth;
            if (static_cast<int64_t>(width) < maxWidth)
                cut = width;
        }
        pos += static_cast<uint32_t>(cut);
        count = static_cast<int32_t>(static_cast<uint32_t>(count) + 1u);
        const uint32_t at = base + pos;
        const int8_t e = field<int8_t>(gptr<void>(at), 0);
        if (e == 0)
            return count;
        if (e != 10)
        {
            cur = at;
            start = cur;
            continue;
        }
        pos += 1u;
        cur = base + pos;
        start = cur;
    }
}

// orig zettai 0x0014d330, mugen-1 0x001508c0, mugen-2 0x0014db98, eigou-1 0x00152130, eigou-2 0x001514d8; cluster C01292
// Builds a triangle fan in out (12 byte vertices: x, y, colour word): the centre vertex (0, 0, 0x600080ff) at out + 0, then seven
// vertices at out + 0xc + 12 * i with the angle (float)i / 6 * 2pi (2pi = 0x40c90fda), radius index i % 6 (the floats at
// radii + 0x10 + 8 * (i % 6)), x = sin * r, y = -cos * r and the same colour (Axl_Cos then Axl_Sin per vertex). Descriptive name.
// The original's divide trap tests the constant 6: unreachable.
void Game_BuildFanVertices_C01292(gptr<void> radii, gptr<float> out)
{
    constexpr uint32_t kColour = 0x600080FFu;
    field<uint32_t>(out, 0) = 0u;
    field<uint32_t>(out, 4) = 0u;
    field<uint32_t>(out, 8) = kColour;
    const float six = ::ga2::floatFromBits(0x40C00000u);
    const float twoPi = ::ga2::floatFromBits(0x40C90FDAu);
    for (int32_t i = 0; i < 7; ++i)
    {
        const float angle = ::ga2::fdivS(static_cast<float>(i), six) * twoPi;
        float negCos = Axl_Cos(angle);
        const float sine = Axl_Sin(angle);
        const int32_t k = i % 6;
        negCos = -negCos;
        const uint32_t radius = radii.addr + 0xCu + static_cast<uint32_t>(k) * 8u + 4u;
        const uint32_t vertex = out.addr + 0xCu + static_cast<uint32_t>(i) * 12u;
        const float r0 = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(radius), 0));
        field<uint32_t>(gptr<void>(vertex), 0) = ::ga2::bitsOfFloat(sine * r0);
        field<uint32_t>(gptr<void>(vertex), 8) = kColour;
        const float r1 = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(radius), 0));
        field<uint32_t>(gptr<void>(vertex), 4) = ::ga2::bitsOfFloat(negCos * r1);
    }
}

// orig zettai 0x001db660, mugen-1 0x001f3d00, mugen-2 0x001dd108, eigou-1 0x001fe038, eigou-2 0x001f48e0; cluster C03522
// (source file advparticle.cpp by the program's strings.) With n = the word +0xc0 of self allocates 0x40 * n + 0x40 bytes from the
// default heap (C00022, 16 byte alignment, the name and file strings of the program, line 0x223) and builds a block: +0x10 = self,
// +0x14 = block + 0x40 (the array), the 16 bytes at src copied to +0, the array's first n - 1 elements of 0x40 bytes chained
// (word +0 = the next element, word +0xc = 0), the last element (index n - 1, or 0 when n <= 1) with +0 = +0xc = 0, then
// +0x20 = +0x28 = 0.0, +0x18 = the array, +0x24 = the float at +0xd4 of self (read after those stores), +0x1c = 0. Returns the block.
// A descriptive name.
gptr<void> Game_BuildLinkedRecordBlock_C03522(gptr<void> self, gptr<void> src)
{
    const uint32_t count = field<uint32_t>(self, 0xC0);
    const uint32_t size = (count << 6) + 0x40u;
    const gptr<void> block = C00022(gptr<void>(kData_Heap_C03522), sx(size), 0x10u, gptr<const char>(kData_Name_C03522),
                                    gptr<const char>(kData_File_C03522), 0x223u);
    field<uint32_t>(block, 0x10) = self.addr;
    field<uint32_t>(block, 0x14) = block.addr + 0x40u;
    ::ga2::store128(block.addr, ::ga2::load128(src.addr));
    int32_t left = static_cast<int32_t>(field<uint32_t>(gptr<void>(field<uint32_t>(block, 0x10)), 0xC0) - 1u);
    uint32_t i = 0;
    if (left > 0)
    {
        do
        {
            const uint32_t offset = i << 6;
            i = i + 1u;
            const uint32_t element = field<uint32_t>(block, 0x14) + offset;
            field<uint32_t>(gptr<void>(element), 0) = element + 0x40u;
            field<uint32_t>(gptr<void>(offset + field<uint32_t>(block, 0x14)), 0xC) = 0u;
            left = static_cast<int32_t>(field<uint32_t>(gptr<void>(field<uint32_t>(block, 0x10)), 0xC0) - 1u);
        } while (static_cast<int32_t>(i) < left);
    }
    const uint32_t last = i << 6;
    field<uint32_t>(gptr<void>(field<uint32_t>(block, 0x14) + last), 0) = 0u;
    field<uint32_t>(gptr<void>(last + field<uint32_t>(block, 0x14)), 0xC) = 0u;
    field<uint32_t>(block, 0x28) = 0u;
    field<uint32_t>(block, 0x20) = 0u;
    const uint32_t scale = field<uint32_t>(gptr<void>(field<uint32_t>(block, 0x10)), 0xD4);
    field<uint32_t>(block, 0x18) = field<uint32_t>(block, 0x14);
    field<uint32_t>(block, 0x24) = scale;
    field<uint32_t>(block, 0x1C) = 0u;
    return block;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1)
// orig zettai 0x0013fe18, mugen-1 0x00142120, eigou-1 0x00143370; cluster C01113
// Replaces the references of a list of objects through Common_ReplaceReference_C00617 (first argument: the word +4). The objects are
// the words from +0x18 (7 of them; 8 on eigou-1), each paired with the two values at +0x38 + 8 * i (+0x3c on eigou-1): the second
// value when the word +8 is set and the selector word (+0x8c, +0x9c on eigou-1) equals i, else the first. Then, for a selector
// >= 0 whose word at +0x70 + 4 * selector (+0x7c on eigou-1) is not zero: Cg_SetBit30(+0x34, 1) and a tail call replacing the
// reference of +0x34 by that word (result returned); otherwise Cg_SetBit30(+0x34, 0) and its result (+0x38 on eigou-1).
uint32_t Game_RefreshObjectReferences_C01113(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kCountOfObjects = 8;
    constexpr uint32_t kSelector = 0x9C, kPairs = 0x3C, kFlagObject = 0x38, kValues = 0x7C;
#else
    constexpr int32_t kCountOfObjects = 7;
    constexpr uint32_t kSelector = 0x8C, kPairs = 0x38, kFlagObject = 0x34, kValues = 0x70;
#endif
    uint32_t object = self.addr + 0x18u; // s1
    uint32_t pair = self.addr + kPairs;  // s2
    for (int32_t i = 0; i < kCountOfObjects; ++i)
    {
        const uint32_t target = field<uint32_t>(gptr<void>(object), 0); // a1, loaded in the delay slot
        uint32_t value;
        if (field<uint32_t>(self, 8) == 0u || field<int32_t>(self, kSelector) != i)
            value = field<uint32_t>(gptr<void>(pair), 0);
        else
            value = field<uint32_t>(gptr<void>(pair), 4);
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(target), sx(value));
        pair += 8u;
        object += 4u;
    }
    const int32_t selector = field<int32_t>(self, kSelector);
    if (selector >= 0 && field<uint32_t>(self, static_cast<uint32_t>(selector) * 4u + kValues) != 0u)
    {
        Cg_SetBit30(word(self, 4), word(self, kFlagObject), 1);
        return Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(field<uint32_t>(self, kFlagObject)),
                                              sx(field<uint32_t>(self, static_cast<uint32_t>(field<int32_t>(self, kSelector)) * 4u + kValues)));
    }
    return Cg_SetBit30(word(self, 4), word(self, kFlagObject), 0);
}
#endif
GA2_END_DISC_NS
