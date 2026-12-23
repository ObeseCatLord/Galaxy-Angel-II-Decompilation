// t215: drawing functions: the help lines of the save/load screen, a labelled entry between two icons, the two
// scrolling glyph rows of the staff roll panel and a layered image object. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void saveFloat215d(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned fpr)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[fpr]));
    }
}

// orig zettai 0x00155388, mugen-1 0x001592a0, mugen-2 0x00155c80, eigou-1 0x0015b268, eigou-2 0x0015a110; cluster C01412
// Copies the six help text pointers to the stack and draws them one below the other (x 320, y from 340 in steps of 18,
// size 18, colour 0x80808080). Frame 0x50: the pointers +0, s0 +0x20, s1 +0x28, ra +0x30, f20 +0x38, f21 +0x40.
void Game_DrawSaveLoadHelp_C01412()
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    saveFloat215d(frame, 0x40u, 21u);
    saveFloat215d(frame, 0x38u, 20u);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t sp = frame.addr();
    uint64_t words[3];
    for (uint32_t i = 0u; i < 3u; ++i)
        words[i] = load<uint64_t>(kData_Table_SaveLoadHelpText_t215 + 8u * i);
    for (uint32_t i = 0u; i < 3u; ++i)
        store<uint64_t>(sp + 8u * i, words[i]);
    float y = 340.0f;
    for (uint32_t i = 0u; i < 6u; ++i)
    {
        const uint32_t text = load<uint32_t>(sp + 4u * i);
        const float line = y;
        y = y + 18.0f;
        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x12, 0x80808080u, gptr<const uint8_t>(text), 320.0f, line);
    }
}

// orig zettai 0x001d1130, mugen-1 0x001e8c40, mugen-2 0x001d2bd0, eigou-1 0x001f2bf8, eigou-2 0x001e9820; cluster C03303
// Draws the icon texture of the object (+0xc4, eigou-1 +0xdc) at (x, y) in its own size, the text 18 to the right and
// the icon again 18 after the text's advance. Frame 0x70: alpha argument +0, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28,
// f20..f26 +0x30..+0x60.
void Game_DrawIconLabel_C03303(gptr<void> self, uint32_t color, gptr<const uint8_t> text, float x, float y)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIcon = 0xdcu;
#else
    constexpr uint32_t kIcon = 0xc4u;
#endif
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    saveFloat215d(frame, 0x60u, 26u);
    saveFloat215d(frame, 0x58u, 25u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    saveFloat215d(frame, 0x50u, 24u);
    saveFloat215d(frame, 0x48u, 23u);
    saveFloat215d(frame, 0x40u, 22u);
    saveFloat215d(frame, 0x38u, 21u);
    saveFloat215d(frame, 0x30u, 20u);
    const uint32_t texture = load<uint32_t>(self.addr + kIcon);
    const uint64_t handle = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture)));
    const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
    const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
    const float bottom = y + height;
    (void)Axl_SetRasterTextureState_C04711(handle, 0);
    store<float>(frame.addr(), 1.0f);
    Common_DrawTexturedSprite_C00198(1u, x, y, x + width, bottom, 0.0f, 0.0f, width, height, 1.0f);
    float left = x + 18.0f;
    const float advance = Common_DrawSjisTextNoOutline_C00288(0u, 0x12, color, text, left, y);
    left = left + advance;
    (void)Axl_SetRasterTextureState_C04711(handle, 0);
    store<float>(frame.addr(), 1.0f);
    Common_DrawTexturedSprite_C00198(1u, left, y, left + width, bottom, 0.0f, 0.0f, width, height, 1.0f);
}

// orig zettai 0x00205b10, mugen-1 0x0021f240, mugen-2 0x002075b8, eigou-1 0x0022bef8, eigou-2 0x002202b0; cluster C04195
// Draws the two glyph rows (records of 0x20 bytes from +0x10: glyph index, time, duration, scroll, ..., state +0x2c)
// whose index is not negative. The alpha is time / duration (1 without a positive duration), for the first row one
// minus that; with a positive +0x44 both scrolls lose +0x48 * +0x40 / +0x44. The result replaces the row's state.
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20, f20 +0x28.
void Game_DrawGlyphRows_C04195(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    saveFloat215d(frame, 0x28u, 20u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    const uint32_t s = self.addr;
    for (uint32_t row = 0u; row < 2u; ++row)
    {
        const uint32_t record = s + 0x14u + 0x20u * row;
        const int32_t index = load<int32_t>(record - 4u);
        if (index < 0)
            continue;
        const float duration = load<float>(record + 4u);
        float alpha = 1.0f;
        if (0.0f < duration)
            alpha = ::ga2::fdivS(load<float>(record), duration);
        if (row == 0u)
            alpha = 1.0f - alpha;
        const float divisor = load<float>(s + 0x44u);
        const uint32_t state = s + 0x2cu + 0x20u * row;
        float scroll = load<float>(s + 0x1cu + 0x20u * row);
        if (0.0f < divisor)
        {
            const float product = load<float>(s + 0x48u) * load<float>(s + 0x40u);
            scroll = scroll - ::ga2::fdivS(product, divisor);
        }
        const uint32_t next = Game_DrawScrollGlyphs_C04193(self, index, load<uint32_t>(state), scroll, alpha);
        store<uint32_t>(state, next);
    }
}

// orig zettai 0x0015ba68, mugen-1 0x00162420, mugen-2 0x0015d508, eigou-1 0x00164468, eigou-2 0x00162e98; cluster C01618
// Draws a layered image object. With flag bit 0 of +0 the layers are composed into one texture (C01617), drawn once
// over the whole area at the scaled screen offset. Without it a frame buffer copy texture of size (+4, +8) is made and
// drawn at every point of the list (+0xc, count +0x10) once per pass (+0x1c passes), pass i scaling the points by
// scale[i] (+0x14) with alpha[i] (+0x18). The texture is released. Frame 0xC0: alpha argument +0, the three Z state
// words +0x10, the offsets +0x1c and +0x20, the texture +0x24, the pass +0x28, s0..s7 +0x30, fp +0x70, ra +0x78,
// f20..f26 +0x80..+0xB0.
void Game_DrawLayeredImage_C01618(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x48u, w114::kS3);
    w114::save(frame, 0x58u, w114::kS5);
    w114::save(frame, 0x60u, 22u);
    w114::save(frame, 0x68u, 23u);
    w114::save(frame, 0x70u, 30u);
    w114::save(frame, 0x78u, w114::kRa);
    for (uint32_t i = 0u; i < 7u; ++i)
        saveFloat215d(frame, 0x80u + 8u * i, 20u + i);
    const uint32_t sp = frame.addr(), s = self.addr;
    const auto wide = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
    const uint32_t screen = Axl_GetStateMember().addr;
    (void)Axl_GetScaledPair(0u, gptr<float>(sp + 0x1cu), gptr<float>(sp + 0x20u));
    (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp + 0x10u), gptr<uint32_t>(sp + 0x18u), gptr<uint32_t>(sp + 0x14u));
    if ((load<uint32_t>(s) & 1u) != 0u)
    {
        const uint32_t texture = Game_ComposeLayeredTexture_C01617(self).addr;
        store<uint32_t>(sp + 0x24u, texture);
        (void)Axl_SetRasterTextureState_C04711(wide(texture), 0);
        (void)Gs_SetAlphaBlend(0u, 0u, 2u, 2u, 1u, 0x80u);
        (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
        const uint32_t width = load<uint32_t>(screen + 8u);
        const float x = load<float>(sp + 0x1cu);
        const float y = load<float>(sp + 0x20u);
        const float right = x + static_cast<float>(width);
        const float bottom = y + static_cast<float>(load<uint32_t>(screen + 0xcu));
        const float u = static_cast<float>(load<uint32_t>(s + 4u)) + 0.5f;
        const float v = static_cast<float>(load<uint32_t>(s + 8u)) + 0.5f;
        store<float>(sp, 128.0f);
        Common_DrawSprite(1, x, y, right, bottom, 0.5f, 0.5f, u, v, 128.0f);
        (void)Axl_ReleaseTexture_C04692(gptr<void>(load<uint32_t>(sp + 0x24u)));
    }
    else
    {
        const uint32_t width = load<uint32_t>(s + 4u);
        const uint32_t height = load<uint32_t>(s + 8u);
        store<uint32_t>(sp + 0x28u, 0u);
        const uint32_t texture =
            AxlTexCreateFrameBufferCopyTexture(gptr<const char>(0u), 1, 0u, wide(width), wide(height)).addr;
        store<uint32_t>(sp + 0x24u, texture);
        (void)Axl_SetRasterTextureState_C04711(wide(texture), 0);
        (void)Gs_SetAlphaPreset(0u, 1u);
        (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
        const uint32_t screenWidth = load<uint32_t>(screen + 8u);
        const int32_t passes = load<int32_t>(s + 0x1cu);
        const uint32_t screenHeight = load<uint32_t>(screen + 0xcu);
        const uint32_t copyWidth = load<uint32_t>(s + 4u);
        const uint32_t copyHeight = load<uint32_t>(s + 8u);
        const float x = load<float>(sp + 0x1cu);
        const float y = load<float>(sp + 0x20u);
        if (passes > 0)
        {
            int32_t next;
            do
            {
                const uint32_t offset = load<uint32_t>(sp + 0x28u) << 2u;
                uint32_t point = load<uint32_t>(s + 0xcu);
                const float scale = load<float>(offset + load<uint32_t>(s + 0x14u));
                const float alpha = load<float>(offset + load<uint32_t>(s + 0x18u));
                int32_t left = load<int32_t>(s + 0x10u);
                const float w = static_cast<float>(screenWidth);
                const float h = static_cast<float>(screenHeight);
                if (left > 0)
                {
                    do
                    {
                        const float px = load<float>(point) * scale + x;
                        const float py = load<float>(point + 4u) * scale + y;
                        point += 8u;
                        const float u = static_cast<float>(copyWidth) + 0.5f;
                        const float v = static_cast<float>(copyHeight) + 0.5f;
                        --left;
                        store<float>(sp, alpha);
                        Common_DrawSprite(1, px, py, px + w, py + h, 0.5f, 0.5f, u, v, alpha);
                    } while (left != 0);
                }
                next = static_cast<int32_t>(load<uint32_t>(sp + 0x28u) + 1u);
                store<uint32_t>(sp + 0x28u, static_cast<uint32_t>(next));
            } while (next < load<int32_t>(s + 0x1cu));
        }
        (void)Axl_ReleaseTexture_C04692(gptr<void>(load<uint32_t>(sp + 0x24u)));
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, load<uint32_t>(sp + 0x10u), load<uint32_t>(sp + 0x18u), load<uint32_t>(sp + 0x14u));
}
GA2_END_DISC_NS
