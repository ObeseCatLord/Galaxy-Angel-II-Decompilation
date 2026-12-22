// t197: two text drawers: a monospaced run from the 16 column debug font and a proportional Latin / full-width
// Shift-JIS run.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline uint64_t sx197(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00116448, mugen-1 0x00116510, mugen-2 0x001164c8, eigou-1 0x00116510, eigou-2 0x00116510; cluster C00393
// Draws the string's length in characters of 8x16 pixels from (x, y): a character's cell is 8 pixels wide at column
// ch % 16 and row ch / 16 (ch signed, truncating division) of the font texture, tinted with the colour word that
// follows the texture word. Frame 0x40: s0..s5 +0..+0x28, ra +0x30.
void Common_DrawFixedText_C00393(int32_t x, int32_t y, gptr<const char> text)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x30, w114::kRa);
    const int32_t length = static_cast<int32_t>(Libc_strlen(text));
    (void)Axl_SetRasterTextureState_C04711(sx197(at<uint32_t>(kData_Ptr_TextTexture_t197)), 0);
    const uint32_t color = at<uint32_t>(kData_Ptr_TextTexture_t197 + 4u);
    Axl_SetRecordBytes_2cf4a0(color & 0xffu, (color >> 8u) & 0xffu, (color >> 16u) & 0xffu, color >> 24u);
    if (length <= 0)
        return;
    uint32_t source = text.addr;
    int32_t left = x;
    const int32_t bottom = static_cast<int32_t>(static_cast<uint32_t>(y) + 0x10u);
    int32_t remaining = length;
    do
    {
        const int32_t ch = at<int8_t>(source++);
        const int32_t row = (ch < 0 ? ch + 15 : ch) >> 4;
        const int32_t column = static_cast<int8_t>(static_cast<uint8_t>(ch - (row << 4))) * 8;
        Axl_SetRect(column, row << 4, 8, 0x10);
        const int32_t right = static_cast<int32_t>(static_cast<uint32_t>(left) + 8u);
        --remaining;
        Common_C04796(static_cast<int16_t>(left), static_cast<int16_t>(y), static_cast<int16_t>(right),
                      static_cast<int16_t>(bottom), 0xfffff0u);
        left = right;
        (void)Axl_CopyRecordTail_C04798();
    } while (remaining != 0);
}

// orig zettai 0x00111298, mugen-1 0x00111300, mugen-2 0x00111318, eigou-1 0x00111300, eigou-2 0x00111300; cluster C00278
// Draws a Shift-JIS string from (x, y) and returns its width. Full-width characters (lead 0x81..0x9f, 0xe0..0xfc) are
// uploaded as 24x24 glyphs, drawn size x size, and advance by `advance` (the ideographic space 81 40 is not drawn).
// Other bytes use the proportional font: the glyph's x, y, width from a table, drawn size/18 per pixel; an advance of
// (width + 1) units of size/18 * advance / size, 10 units for bytes outside 0x21..0x7e. `id` goes to the corner record.
// Frame 0x90: s0..s7 +0..+0x38, fp +0x40, ra +0x48, f20..f26 +0x50..+0x80.
float Common_DrawSjisText_C00278(uint32_t id, int32_t size, int32_t advance, uint32_t color, gptr<const uint8_t> text,
                                 float x, float y)
{
    ::ga2::GuestFrame frame(0x90u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40, 30u);
    w114::save(frame, 0x48, w114::kRa);
    for (unsigned i = 0; i < 7u; ++i)
        ::ga2::store<uint32_t>(frame.addr() + 0x50u + 8u * i,
                               std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20 + i]));

    const float height = static_cast<float>(size);
    const float step = static_cast<float>(advance);
    const float unit = height * std::bit_cast<float>(0x3d638e38u); // 1/18
    const float narrow = ::ga2::fdivS(unit * step, height);
    float at_x = x;
    uint32_t source = text.addr;
    if (at<int8_t>(source) == 0)
        return 0.0f;
    Axl_SetRect(0, 0, 0x18, 0x18);
    Axl_SetRecordBytes_2cf4a0(color & 0xffu, (color >> 8u) & 0xffu, (color >> 16u) & 0xffu, color >> 24u);
    if (at<int8_t>(source) == 0)
        return at_x - x;
    uint32_t current = at<uint8_t>(source);
    uint32_t bound = 0u;
    for (;;)
    {
        const uint32_t lead = at<uint8_t>(source);
        if (lead - 0x81u < 0x1fu || lead - 0xe0u < 0x1du)
        {
            uint32_t after = bound;
            if (!(current == 0x81u && at<uint8_t>(source + 1u) == 0x40u))
            {
                const uint32_t glyph = Sjis_FindGlyphRecord(gptr<const uint8_t>(source),
                                                            gptr<void>(kData_Obj_SjisGlyphTable_t197)).addr;
                (void)AxlTexMgrAddUploadImagePacket(at<uint32_t>(kData_Word_SjisUploadDbp_t197), 2u, 0x14u, 0u, 0u,
                                                    0x18u, 0x18u, glyph);
                const uint32_t texture = at<uint32_t>(kData_Ptr_SjisBound_t197);
                if (bound == texture)
                    (void)Gs_WriteRegister(0x3fu, 0u);
                else
                {
                    (void)Axl_SetRasterTextureState_C04711(sx197(texture), 0);
                    Axl_SetRect(0, 0, 0x18, 0x18);
                    after = at<uint32_t>(kData_Ptr_SjisBound_t197);
                }
                Axl_SetRecordCorners4_2cf4a0(id, at_x, y, at_x + height, y + height);
                (void)Axl_CopyRecordTail_C04798();
            }
            bound = after;
            at_x = at_x + step;
            source += 2u;
        }
        else
        {
            const int32_t ch = static_cast<int8_t>(static_cast<uint8_t>(current));
            uint32_t after = bound;
            int32_t units = 10;
            if (static_cast<uint32_t>(ch - 0x21) < 0x5eu)
            {
                const uint32_t record = kData_Arr_FontGlyphs_t197 + 12u * static_cast<uint32_t>(ch - 0x20);
                const uint32_t width = at<uint32_t>(record + 8u);
                const uint32_t fontTexture = at<uint32_t>(kData_Ptr_FontTexture_t197);
                const uint32_t u = at<uint32_t>(record);
                const uint32_t v = at<uint32_t>(record + 4u);
                const uint64_t clamp = (sx197(u) << 4u) | (sx197(v + 0x11u) << 34u) | (sx197(u + width - 1u) << 14u)
                                       | 0xau | (sx197(v) << 24u);
                units = static_cast<int32_t>(width + 1u);
                if (bound == fontTexture)
                    (void)Gs_SetClamp(0u, clamp);
                else
                {
                    (void)Axl_SetRasterTextureStateModified_C04712(sx197(at<uint32_t>(kData_Ptr_FontState_t197)), 0, 8u,
                                                                   0u, 0u, 0u, clamp);
                    after = at<uint32_t>(kData_Ptr_FontState_t197);
                }
                Axl_SetRect(static_cast<int32_t>(u), static_cast<int32_t>(v), static_cast<int32_t>(width), 0x12);
                const float right = static_cast<float>(static_cast<int32_t>(width)) * unit + at_x;
                const float bottom = unit * 18.0f + y;
                Axl_SetRecordCorners4_2cf4a0(id, at_x, y, right, bottom);
                (void)Axl_CopyRecordTail_C04798();
            }
            bound = after;
            source += 1u;
            at_x = at_x + static_cast<float>(units) * narrow;
        }
        current = at<uint8_t>(source);
        if (current == 0u)
            break;
    }
    return at_x - x;
}
GA2_END_DISC_NS
