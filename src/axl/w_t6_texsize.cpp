// Size computation of the Axl texture module (wave t6): C04681 maps a format index (0..0x3a) and a width and height to a
// count, through one of six tables of bytes when the size is small enough and through shifts and a multiply otherwise.
// The original dispatches on the index through a 59 word jump table (inside the function; the same mapping on all five
// discs, read from each disc's table); the switch below is that table: indexes 0, 1, 27, 36, 44 -> case A, 2 -> B, 10 -> C,
// 19 -> D, 20 -> E, 48 and 49 -> F, 50 -> G, 58 -> H, every other index -> 0. The byte tables (32 bytes each, +0, +0x20,
// +0x40, +0x60, +0x80, +0xa0 from zettai 0x2ea480) are read from guest memory.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    // lbu of table[off + idx], plus 1
    uint32_t tableByte(uint32_t off, uint32_t idx)
    {
        return static_cast<uint32_t>(at<uint8_t>(kData_Table_2ea480 + off + idx)) + 1u;
    }
    // the shift-and-multiply results (srl on 32 bits, mult low word)
    uint32_t sizeA(uint32_t w, uint32_t h) { return (((w + 0x3Fu) >> 6) * ((h + 0x1Fu) >> 5)) << 5; }
    uint32_t sizeB(uint32_t w, uint32_t h) { return ((w + 0x3Fu) >> 6) * ((h + 0x3Fu) >> 6); }
    uint32_t sizeC(uint32_t w, uint32_t h) { return ((w + 0x7Fu) >> 7) * ((h + 0x3Fu) >> 6); }
    uint32_t sizeD(uint32_t w, uint32_t h) { return ((w + 0x7Fu) >> 7) * ((h + 0x7Fu) >> 7); }
} // namespace

// orig zettai 0x0022b9f8, mugen-1 0x00245450, mugen-2 0x0022d4a8, eigou-1 0x00252150, eigou-2 0x002464c0; cluster 4681
// Descriptive name: the texture size count of format index fmt (0 when w or h is 0 or fmt >= 0x3b or the index is not in the
// jump table). Small sizes (w <= 0x40 or 0x80, h <= 0x20, 0x40 or 0x80 by case) read table bytes + 1; larger ones the
// shift-and-multiply of the case.
uint32_t Axl_TexSizeCount(uint32_t fmt, uint32_t w, uint32_t h)
{
    if (w == 0)
        return 0;
    if (h == 0)
        return 0;
    if (fmt >= 0x3Bu)
        return 0;
    switch (fmt)
    {
    case 0:
    case 1:
    case 27:
    case 36:
    case 44: // A
        if (w < 0x41u && h < 0x21u)
            return tableByte(0x00, ((w - 1u) >> 3) + (((h - 1u) >> 3) << 3));
        return sizeA(w, h);
    case 2: // B
        if (w < 0x41u && h < 0x41u)
            return tableByte(0x40, ((w - 1u) >> 4) + (((h - 1u) >> 3) << 2));
        return sizeB(w, h);
    case 10: // C
        if (w < 0x41u && h < 0x41u)
            return tableByte(0x60, ((w - 1u) >> 4) + (((h - 1u) >> 3) << 2));
        return sizeB(w, h);
    case 19: // D
        if (w < 0x81u && h < 0x41u)
            return tableByte(0x00, ((w - 1u) >> 4) + (((h - 1u) >> 4) << 3));
        return sizeC(w, h);
    case 20: // E
        if (w < 0x81u && h < 0x81u)
            return tableByte(0x40, ((w - 1u) >> 5) + (((h - 1u) >> 4) << 2));
        return sizeD(w, h);
    case 48:
    case 49: // F
        if (w < 0x41u && h < 0x21u)
            return tableByte(0x20, ((w - 1u) >> 3) + (((h - 1u) >> 3) << 3));
        return sizeA(w, h);
    case 50: // G: the row index is h >> 3 (not (h - 1) >> 3), as the original has it
        if (w < 0x41u && h < 0x41u)
            return tableByte(0x80, ((w - 1u) >> 4) + ((h >> 3) << 2));
        return sizeB(w, h);
    case 58: // H
        if (w < 0x41u && h < 0x41u)
            return tableByte(0xA0, ((w - 1u) >> 4) + (((h - 1u) >> 3) << 2));
        return sizeB(w, h);
    default:
        return 0;
    }
}

GA2_END_DISC_NS
