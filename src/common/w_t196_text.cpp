// Wave t196, common: drawing a line of Shift JIS text with the two fonts (the fixed width ASCII page and the uploaded
// kanji glyph). Name descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sx196x(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x00110c78, mugen-1 0x00110ce0, mugen-2 0x00110cf8, eigou-1 0x00110ce0, eigou-2 0x00110ce0; cluster C00276
//
// Draws `text` from (x, y), `size` pixels per full width character, in the colour 0xAABBGGRR, and returns the x after it.
// A full width space (81 40) and unprintable single bytes only advance. With `proportional` 0 an ASCII advance is its
// glyph width + 1 (10 units for an unprintable byte) in 1/18 of the size; otherwise at least half the size.
float Common_DrawSjisText_C00276(uint32_t target, int32_t size, uint32_t color, int32_t proportional,
                                 gptr<const uint8_t> text, float x, float y)
{
    ::ga2::GuestFrame frame(0x80u);
    ::ga2::store<uint32_t>(frame.addr(), static_cast<uint32_t>(proportional));
    const float height = static_cast<float>(size);
    const float unit = height * 0x1.c71c7p-5f; // 0x3d638e38, about 1/18
    Axl_SetRecordBytes_2cf4a0(color & 0xffu, (color >> 8) & 0xffu, (color >> 16) & 0xffu, color >> 24);
    uint32_t at = text.addr;
    uint32_t bound = 0u; // the texture last set (s6)
    while (::ga2::load<uint8_t>(at) != 0u)
    {
        const uint32_t byte = ::ga2::load<uint8_t>(at);
        if (byte - 0x81u < 0x1fu || byte - 0xe0u < 0x1du)
        {
            if (byte == 0x81u && ::ga2::load<uint8_t>(at + 1u) == 0x40u)
            {
                x += height;
                at += 2u;
                continue;
            }
            const gptr<void> record =
                Sjis_FindGlyphRecord(gptr<const uint8_t>(at), gptr<void>(kData_Tab_GlyphKanji_t196));
            (void)AxlTexMgrAddUploadImagePacket(::ga2::load<uint32_t>(kData_Word_GlyphUploadDbp_t196), 2u, 0x14u, 0u, 0u,
                                                0x18u, 0x18u, record.addr);
            if (bound != ::ga2::load<uint32_t>(kData_Word_GlyphTexture_t196))
            {
                (void)Axl_SetRasterTextureState_C04711(sx196x(::ga2::load<uint32_t>(kData_Word_GlyphTexture_t196)), 0);
                Axl_SetRect(0, 0, 0x18, 0x18);
                bound = ::ga2::load<uint32_t>(kData_Word_GlyphTexture_t196);
            }
            else
                (void)Gs_WriteRegister(0x3fu, 0u); // TEXFLUSH: the same texture holds a new image
            Axl_SetRecordCorners4_2cf4a0(target, x, y, x + height, y + height);
            (void)Axl_CopyRecordTail_C04798();
            x += height;
            at += 2u;
            continue;
        }
        const int32_t c = static_cast<int8_t>(byte);
        int32_t advance = 10;
        if (static_cast<uint32_t>(c - 0x21) < 0x5eu)
        {
            const uint32_t entry = kData_Tab_GlyphAscii_t196 + static_cast<uint32_t>(c - 0x20) * 12u;
            const uint32_t seen = ::ga2::load<uint32_t>(kData_Word_AsciiTextureSeen_t196);
            const uint32_t width = ::ga2::load<uint32_t>(entry + 8u);
            const uint32_t u = ::ga2::load<uint32_t>(entry);
            const uint32_t v = ::ga2::load<uint32_t>(entry + 4u);
            // CLAMP: region clamp on both axes to the glyph's 18 lines
            const uint64_t clamp = 0xaull | (sx196x(u) << 4) | (sx196x(u + width - 1u) << 14) | (sx196x(v) << 24) |
                                   (sx196x(v + 0x11u) << 34);
            advance = static_cast<int32_t>(width + 1u);
            if (bound != seen)
            {
                (void)Axl_SetRasterTextureStateModified_C04712(
                    sx196x(::ga2::load<uint32_t>(kData_Word_AsciiTexture_t196)), 0, 8u, 0u, 0u, 0u, clamp);
                bound = ::ga2::load<uint32_t>(kData_Word_AsciiTexture_t196);
            }
            else
                (void)Gs_SetClamp(0u, clamp);
            Axl_SetRect(static_cast<int32_t>(u), static_cast<int32_t>(v), static_cast<int32_t>(width), 0x12);
            const float right = x + static_cast<float>(static_cast<int32_t>(width)) * unit;
            const float bottom = y + unit * 18.0f;
            Axl_SetRecordCorners4_2cf4a0(target, x, y, right, bottom);
            (void)Axl_CopyRecordTail_C04798();
        }
        const float wide = static_cast<float>(advance) * unit;
        if (::ga2::load<uint32_t>(frame.addr()) != 0u && wide < height * 0.5f)
            x += height * 0.5f;
        else
            x += wide;
        at += 1u;
    }
    return x;
}
GA2_END_DISC_NS
