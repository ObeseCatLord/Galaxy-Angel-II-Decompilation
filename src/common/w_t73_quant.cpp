// t73, common: the two colour quantisers of the image helpers (gap range qcol_to_scene_omake; neighbours of
// Common_GetImagePixel_C00982 / Common_SetImagePixel_C00983 and Common_ColourStats_C00978): C00981 maps every pixel of a
// rectangle of a true colour image to the nearest entry of a palette; C00980 does the same with an error diffusion (the
// Floyd-Steinberg weights 7, 3, 5 and 1 sixteenths) over a work buffer. Both write the palette index into a one byte image
// (format 0xff: 16 entries, 0x13: 256 entries) and read the source through C00982.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // addu / addiu: the 32 bit sum of two registers, sign extended into the 64 bit argument of the pixel routines
    int64_t sum32(int32_t a, int32_t b)
    {
        return static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b)));
    }
    int32_t add32(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b)); }
    int32_t sub32(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b)); }
    int32_t mul32(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b)); }
    uint64_t widen(int32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(word)); }
    // one palette entry (four bytes, low byte first)
    uint8_t paletteByte(uint32_t entryAddress, uint32_t index) { return at<uint8_t>(entryAddress + index); }
}

// orig zettai 0x139958, mugen-1 0x13a4d0, mugen-2 0x13a180, eigou-1 0x13a630, eigou-2 0x13b1e8; cluster C00981
// descriptive name (gap range qcol_to_scene_omake): nearest palette colour for each pixel of a width x height rectangle. The
// source image must have format 0 or 1 (unsigned below 2); the destination image format 0xff selects 16 palette entries and
// 0x13 selects 256, any other format does nothing. For every pixel (srcX + x, srcY + y) the source pixel word is read with
// C00982; the palette (four bytes per entry, `palette`) entry with the smallest sum of squared byte differences wins (the
// first one on ties; MMI PEXTLB/PEXTLH/PSUBSH/PMULTH/QFSRV/PADDUW in the original, the byte differences are at most 255 in
// magnitude so nothing saturates) and its index is written to (dstX + x, dstY + y) of the destination with C00983. The
// width is a whole register, the other numbers are the low words of their registers (stored with SW and reloaded); the
// height is the first stack argument.
void Common_QuantizeImageToPalette_C00981(gptr<void> dst, gptr<void> src, gptr<const void> palette, int32_t dstX, int32_t dstY,
                                          int32_t srcX, int32_t srcY, int64_t width, int32_t height)
{
    if (!(field<uint32_t>(src, 4) < 2u))
        return;
    const uint32_t dstFormat = field<uint32_t>(dst, 4);
    uint32_t count = 0x10u;
    if (dstFormat != 0xFFu)
    {
        if (dstFormat != 0x13u)
            return;
        count = 0x100u;
    }
    if (!(height > 0))
        return;
    int32_t y = 0;
    do
    {
        if (width > 0)
        {
            int32_t x = 0;
            do
            {
                const uint32_t pixel = Common_GetImagePixel_C00982(src, sum32(srcX, x), sum32(srcY, y));
                uint64_t bestDistance = ~uint64_t{0};
                uint64_t bestIndex = ~uint64_t{0};
                for (uint32_t index = 0; index < count; ++index)
                {
                    const uint32_t entry = palette.addr + 4u * index;
                    uint32_t distance = 0u;
                    for (uint32_t byte = 0; byte < 4u; ++byte)
                    {
                        const int32_t difference = static_cast<int32_t>(paletteByte(entry, byte)) - static_cast<int32_t>((pixel >> (8u * byte)) & 0xFFu);
                        distance += static_cast<uint32_t>(difference * difference);
                    }
                    if (static_cast<uint64_t>(distance) < bestDistance)
                    {
                        bestDistance = distance;
                        bestIndex = index;
                    }
                }
                Common_SetImagePixel_C00983(dst, sum32(dstX, x), sum32(dstY, y), static_cast<uint32_t>(bestIndex));
                ++x;
            } while (static_cast<int64_t>(x) < width);
        }
        ++y;
    } while (y < height);
}

// orig zettai 0x139428, mugen-1 0x139fa0, mugen-2 0x139c50, eigou-1 0x13a100, eigou-2 0x13acb8; cluster C00980
// descriptive name (gap range qcol_to_scene_omake): the error diffusion version of C00981. The source image must have format 0
// (exactly), the destination format 0xff (16 entries) or 0x13 (256 entries), else nothing happens. `work` is cleared first
// ((width + 2) * 32 bytes, Libc_memset): two rows of width + 2 records of four words (one word per channel; row 0 holds the
// error carried into the current row, row 1 the error for the next one; the record of pixel x is at index x + 1). For each
// pixel the source word of C00982 gets the carried error of its record (+0x10 words of the row 0 cursor, each times
// `intensity` and divided by 16 rounding towards zero) added per byte; the palette entry with the smallest squared distance
// (32 bit sums compared as sign extended 64 bit values, the first one on ties) is written with C00983 and the per channel
// error (adjusted value minus the entry's byte) is spread: 7 to the next record of row 0 (+0x20), 3, 5 and 1 to the records
// x, x + 1 and x + 2 of row 1. After every pixel the original also copies the whole of row 1 into row 0 and clears row 1
// (the loop sits inside the pixel loop), which is kept. The height, intensity and work pointer are the three stack arguments.
void Common_DitherImageToPalette_C00980(gptr<void> dst, gptr<void> src, gptr<const void> palette, int32_t dstX, int32_t dstY,
                                        int32_t srcX, int32_t srcY, int32_t width, int32_t height, int32_t intensity,
                                        gptr<void> work)
{
    if (field<uint32_t>(src, 4) != 0u)
        return;
    const uint32_t dstFormat = field<uint32_t>(dst, 4);
    uint32_t count = 0x10u;
    if (dstFormat != 0xFFu)
    {
        if (dstFormat != 0x13u)
            return;
        count = 0x100u;
    }
    const int32_t records = add32(width, 2);
    Libc_memset(work, 0, static_cast<uint32_t>(records) << 5);
    if (!(height > 0))
        return;
    const uint32_t rowBytes = static_cast<uint32_t>(records) << 4;
    const auto word = [](uint32_t address, uint32_t index) -> int32_t & { return field<int32_t>(gptr<void>(address), 4u * index); };
    int32_t y = 0;
    do
    {
        if (width > 0)
        {
            uint32_t row0 = work.addr;           // s5: the cursor of the row with the carried error
            uint32_t row1 = rowBytes + work.addr; // s4: the cursor of the next row
            int32_t x = 0;
            do
            {
                const uint32_t pixel = Common_GetImagePixel_C00982(src, sum32(srcX, x), sum32(srcY, y));
                int32_t adjusted[4];
                for (uint32_t channel = 0; channel < 4u; ++channel)
                {
                    const int32_t product = mul32(word(row0, 4u + channel), intensity);
                    const int32_t carried = (product < 0 ? add32(product, 0xF) : product) >> 4;
                    adjusted[channel] = add32(static_cast<int32_t>((pixel >> (8u * channel)) & 0xFFu), carried);
                }
                uint64_t bestDistance = ~uint64_t{0};
                uint64_t bestIndex = ~uint64_t{0};
                for (uint32_t index = 0; index < count; ++index)
                {
                    const uint32_t entry = palette.addr + 4u * index;
                    int32_t distance = 0;
                    for (uint32_t byte = 0; byte < 4u; ++byte)
                    {
                        const int32_t difference = sub32(adjusted[byte], static_cast<int32_t>(paletteByte(entry, byte)));
                        distance = add32(distance, mul32(difference, difference));
                    }
                    if (widen(distance) < bestDistance)
                    {
                        bestDistance = widen(distance);
                        bestIndex = index;
                    }
                }
                Common_SetImagePixel_C00983(dst, sum32(dstX, x), sum32(dstY, y), static_cast<uint32_t>(bestIndex));
                const uint32_t chosen = palette.addr + (static_cast<uint32_t>(bestIndex) << 2);
                int32_t error[4];
                for (uint32_t channel = 0; channel < 4u; ++channel)
                    error[channel] = sub32(adjusted[channel], static_cast<int32_t>(paletteByte(chosen, channel)));
                for (uint32_t channel = 0; channel < 4u; ++channel)
                    word(row0, 8u + channel) = add32(word(row0, 8u + channel), mul32(error[channel], 7));
                for (uint32_t channel = 0; channel < 4u; ++channel)
                {
                    word(row1, channel) = add32(word(row1, channel), mul32(error[channel], 3));
                    word(row1, 4u + channel) = add32(word(row1, 4u + channel), mul32(error[channel], 5));
                    word(row1, 8u + channel) = add32(word(row1, 8u + channel), error[channel]);
                }
                if (records > 0)
                {
                    uint32_t to = work.addr;
                    uint32_t from = rowBytes + work.addr;
                    for (int32_t left = records; left != 0; --left)
                    {
                        for (uint32_t channel = 0; channel < 4u; ++channel)
                            word(to, channel) = word(from, channel);
                        for (uint32_t channel = 0; channel < 4u; ++channel)
                            word(from, channel) = 0;
                        to += 0x10u;
                        from += 0x10u;
                    }
                }
                ++x;
                row1 += 0x10u;
                row0 += 0x10u;
            } while (x < width);
        }
        ++y;
    } while (y < height);
}
GA2_END_DISC_NS
