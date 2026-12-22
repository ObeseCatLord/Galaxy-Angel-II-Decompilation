// Wave t196, common: drawing a laid out run of characters (one 8 byte record each) with the two fonts of C00276. Name
// descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sx196r(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // the advance of a single byte character in 1/18 of its size
    uint32_t units196(uint32_t code)
    {
        if (code - 0x21u < 0x5eu)
            return ::ga2::load<uint32_t>(kData_Tab_GlyphAscii_t196 + (code - 0x20u) * 12u + 8u) + 1u;
        return 10u;
    }

    // Draws the double byte character at `at` into the square of `size` at (x, y). Returns the texture now set.
    uint32_t kanji196(uint32_t target, uint32_t at, uint32_t bound, float x, float y, float size)
    {
        const gptr<void> record = Sjis_FindGlyphRecord(gptr<const uint8_t>(at), gptr<void>(kData_Tab_GlyphKanji_t196));
        (void)AxlTexMgrAddUploadImagePacket(::ga2::load<uint32_t>(kData_Word_GlyphUploadDbp_t196), 2u, 0x14u, 0u, 0u,
                                            0x18u, 0x18u, record.addr);
        if (bound != ::ga2::load<uint32_t>(kData_Word_GlyphTexture_t196))
        {
            (void)Axl_SetRasterTextureState_C04711(sx196r(::ga2::load<uint32_t>(kData_Word_GlyphTexture_t196)), 0);
            Axl_SetRect(0, 0, 0x18, 0x18);
            bound = ::ga2::load<uint32_t>(kData_Word_GlyphTexture_t196);
        }
        else
            (void)Gs_WriteRegister(0x3fu, 0u); // TEXFLUSH: the same texture holds a new image
        Axl_SetRecordCorners4_2cf4a0(target, x, y, x + size, y + size);
        (void)Axl_CopyRecordTail_C04798();
        return bound;
    }
}

// orig zettai 0x00111c70, mugen-1 0x00111cd8, mugen-2 0x00111cf0, eigou-1 0x00111cd8, eigou-2 0x00111cd8; cluster C00282
//
// Record: +1 size in pixels, +2 the character (Shift JIS with the lead byte low; 0x0A ends the line), +4 colour
// 0xAABBGGRR (alpha 0: only advance). Draws the first `shown` records; `count` bounds the measuring of a line. `align`
// & 3: 1 the line ends at x, 2 it is centred on x, else it starts there. A line's baseline is the previous one plus
// `lineGap` plus its largest size; the first one is y plus its largest size.
void Common_DrawTextRun_C00282(uint32_t target, gptr<const uint8_t> records, int32_t count, int32_t shown,
                               uint32_t align, float x, float y, float lineGap)
{
    ::ga2::GuestFrame frame(0xa0u);
    float cursor = x;
    float baseline = y - lineGap;
    uint32_t bound = 0u;
    bool newLine = true;
    for (int32_t index = 0; index < shown; ++index)
    {
        const uint32_t entry = records.addr + static_cast<uint32_t>(index) * 8u;
        if (newLine)
        {
            uint32_t tallest = 0u;
            float width = 0.0f;
            for (int32_t i = index; i < count; ++i)
            {
                const uint32_t record = records.addr + static_cast<uint32_t>(i) * 8u;
                const uint32_t size = ::ga2::load<uint8_t>(record + 1u);
                const uint32_t code = ::ga2::load<uint16_t>(record + 2u);
                if (tallest < size)
                    tallest = size;
                if (code == 0x0au)
                    break;
                if ((code & 0xff00u) != 0u)
                    width += static_cast<float>(size);
                else
                {
                    const float unit = static_cast<float>(size) * 0x1.c71c7p-5f; // 0x3d638e38
                    width += static_cast<float>(static_cast<int32_t>(units196(::ga2::load<uint16_t>(record + 2u)))) * unit;
                }
            }
            if ((align & 3u) == 1u)
                cursor = x - width;
            else if ((align & 3u) == 2u)
                cursor = x - width * 0.5f;
            else
                cursor = x;
            baseline = (baseline + lineGap) + static_cast<float>(static_cast<int32_t>(tallest));
            newLine = false;
        }
        if (::ga2::load<uint16_t>(entry + 2u) == 0x0au)
        {
            newLine = true;
            continue;
        }
        const uint32_t color = ::ga2::load<uint32_t>(entry + 4u);
        const uint32_t alpha = color >> 24;
        Axl_SetRecordBytes_2cf4a0(color & 0xffu, (color >> 8) & 0xffu, (color >> 16) & 0xffu, alpha);
        const uint32_t code = ::ga2::load<uint16_t>(entry + 2u);
        if ((code & 0xff00u) != 0u)
        {
            const uint32_t lead = code & 0xffu;
            if ((lead - 0x81u < 0x1fu || lead - 0xe0u < 0x1du) && alpha != 0u)
            {
                const float size = static_cast<float>(::ga2::load<uint8_t>(entry + 1u));
                const float top = baseline - size;
                if (!(::ga2::load<uint8_t>(entry + 2u) == 0x81u && ::ga2::load<uint8_t>(entry + 3u) == 0x40u))
                    bound = kanji196(target, entry + 2u, bound, cursor, top, size);
            }
            cursor += static_cast<float>(::ga2::load<uint8_t>(entry + 1u));
            continue;
        }
        const float unit = static_cast<float>(::ga2::load<uint8_t>(entry + 1u)) * 0x1.c71c7p-5f;
        const uint32_t glyph = ::ga2::load<uint16_t>(entry + 2u);
        const float top = baseline - unit * 18.0f;
        uint32_t advance = 10u;
        if (glyph - 0x21u < 0x5eu)
        {
            const uint32_t slot = kData_Tab_GlyphAscii_t196 + (glyph - 0x20u) * 12u;
            const uint32_t width = ::ga2::load<uint32_t>(slot + 8u);
            const uint32_t u = ::ga2::load<uint32_t>(slot);
            const uint32_t v = ::ga2::load<uint32_t>(slot + 4u);
            advance = width + 1u;
            if (alpha != 0u)
            {
                // CLAMP: region clamp on both axes to the glyph's 18 lines
                const uint64_t clamp = 0xaull | (sx196r(u) << 4) | (sx196r(u + width - 1u) << 14) | (sx196r(v) << 24) |
                                       (sx196r(v + 0x11u) << 34);
                if (bound != ::ga2::load<uint32_t>(kData_Word_AsciiTextureSeen_t196))
                {
                    (void)Axl_SetRasterTextureStateModified_C04712(
                        sx196r(::ga2::load<uint32_t>(kData_Word_AsciiTexture_t196)), 0, 8u, 0u, 0u, 0u, clamp);
                    bound = ::ga2::load<uint32_t>(kData_Word_AsciiTexture_t196);
                }
                else
                    (void)Gs_SetClamp(0u, clamp);
                Axl_SetRect(static_cast<int32_t>(u), static_cast<int32_t>(v), static_cast<int32_t>(width), 0x12);
                const float right = cursor + static_cast<float>(static_cast<int32_t>(width)) * unit;
                const float bottom = top + unit * 18.0f;
                Axl_SetRecordCorners4_2cf4a0(target, cursor, top, right, bottom);
                (void)Axl_CopyRecordTail_C04798();
            }
        }
        cursor += static_cast<float>(static_cast<int32_t>(advance)) * unit;
    }
}
GA2_END_DISC_NS
