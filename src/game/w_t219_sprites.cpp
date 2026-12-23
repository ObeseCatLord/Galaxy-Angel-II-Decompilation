// t219: two sprite drawers (groups of sprites at listed points, and a decimal number).
#include "ga2gen.h"

#include "common/w_t219_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using w219::saveF;
using w219::toFloat;

// orig zettai 0x0015c238, mugen-1 0x00162bf0, mugen-2 0x0015dcd8, eigou-1 0x00164c38, eigou-2 0x00163668; cluster C01623
// descriptive name: for each of the (+0x1c) groups draws one sprite of `width` x `height` at every point of the pair list
// at +0xc (+0x10 pairs), the pair scaled by the group's factor (array +0x14, times `scale`) and moved to (x, y); the
// group's alpha is its word of the array at +0x18 times `alphaScale`. The counts are tested as the original loads them.
void Game_DrawSpriteGroups_C01623(gptr<void> self, int64_t width, int64_t height, int64_t u1, int64_t v1, float x, float y,
                                  float scale, float alphaScale)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x50u, 22u);
    w114::save(frame, 0x58u, 23u);
    w114::save(frame, 0x60u, 30u);
    saveF(frame, 0xb0u, 28u);
    saveF(frame, 0xa8u, 27u);
    saveF(frame, 0xa0u, 26u);
    saveF(frame, 0x98u, 25u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x68u, w114::kRa);
    saveF(frame, 0x90u, 24u);
    saveF(frame, 0x88u, 23u);
    saveF(frame, 0x80u, 22u);
    saveF(frame, 0x78u, 21u);
    saveF(frame, 0x70u, 20u);
    const uint32_t object = self.addr;
    int32_t groups = load<int32_t>(object + 0x1cu);
    if (groups <= 0)
        return;
    uint32_t group = 0u;
    uint32_t alphas = load<uint32_t>(object + 0x18u);
    for (;;)
    {
        const uint32_t factors = load<uint32_t>(object + 0x14u);
        const uint32_t pairs = load<uint32_t>(object + 0xcu);
        const float factor = load<float>(factors + group * 4u);
        const float alphaWord = load<float>(alphas + group * 4u);
        const float spread = factor * scale;
        int32_t count = load<int32_t>(object + 0x10u);
        const float alpha = alphaWord * alphaScale;
        const float spriteWidth = toFloat(width);
        const float spriteHeight = toFloat(height);
        if (count > 0)
        {
            uint32_t pair = pairs;
            do
            {
                float left = load<float>(pair);
                float top = load<float>(pair + 4u);
                pair += 8u;
                left = left * spread;
                top = top * spread;
                left = left + x;
                top = top + y;
                const float right = left + spriteWidth;
                const float bottom = top + spriteHeight;
                const float texRight = toFloat(u1) + 0.5f;
                const float texBottom = toFloat(v1) + 0.5f;
                --count;
                Common_DrawSprite(1, left, top, right, bottom, 0.5f, 0.5f, texRight, texBottom, alpha);
            } while (count != 0);
            groups = load<int32_t>(object + 0x1cu);
        }
        ++group;
        if (!(static_cast<int32_t>(group) < groups))
            break;
        alphas = load<uint32_t>(object + 0x18u);
    }
}

// orig zettai 0x0014f870, mugen-2 0x001500d8; cluster C06767
// descriptive name: draws the decimal digits of the word at +0xa8 from the right, one sprite per digit with the digit's
// texture from the table at +0x14, its size that of the first texture; the right edge is rect[7], the top rect[6], and
// each further digit is 15 to the left. (The three small leaves that follow in the cluster's range are other routines.)
void Game_DrawNumber_C06767(gptr<void> self, uint64_t unused1, uint64_t unused2, uint64_t unused3, gptr<float> rect)
{
    (void)unused1;
    (void)unused2;
    (void)unused3;
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x38u, w114::kRa);
    for (unsigned number = 28u; number >= 20u; --number)
        saveF(frame, 0x40u + 8u * (number - 20u), number);
    const uint32_t object = self.addr;
    const uint32_t table = object + 0x14u;
    const uint32_t first = load<uint32_t>(table);
    const float top = load<float>(rect.addr + 0x18u);
    int32_t value = load<int32_t>(object + 0xa8u);
    float edge = load<float>(rect.addr + 0x1cu);
    const float width = toFloat(static_cast<int64_t>(w219::sx(Axl_GetU16_54(gptr<void>(first)))));
    const float height = toFloat(static_cast<int64_t>(w219::sx(Axl_GetU16_56(gptr<void>(load<uint32_t>(table))))));
    const float doubled = height + height;
    int32_t drawn = 0;
    do
    {
        const int32_t digit = value % 10;
        value = value / 10;
        ++drawn;
        (void)Axl_SetRasterTextureState_C04711(
            w219::sx(load<uint32_t>(table + static_cast<uint32_t>(digit) * 4u)), 0);
        const float shift = height * 0.0f * 0.5f;
        const float bottom = top + doubled * 0.5f;
        const float right = edge;
        const float left = edge - width;
        edge = edge - 15.0f;
        Common_DrawTexturedSprite_C00198(1u, left, top + shift, right, bottom, 0.0f, 0.0f, width, height, 1.0f);
    } while (drawn <= 0 || value > 0);
}

GA2_END_DISC_NS
