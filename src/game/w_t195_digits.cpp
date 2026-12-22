// t195: a number drawn with textured digits (mugen-1, eigou-1, eigou-2). The name is descriptive (no symbols).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx195d(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // selects the texture at object + textureAt and draws it scaled vertically about its middle, its right edge at `right`
    // (its width to the left of it); the size is read from the texture at object + sizeAt. Returns the left edge.
    float drawGlyph195(const ::ga2::GuestFrame &frame, uint32_t object, uint32_t textureAt, uint32_t sizeAt, float right,
                       float y, float scale, float alpha)
    {
        (void)Axl_SetRasterTextureState_C04711(sx195d(load<uint32_t>(object + textureAt)), 0);
        const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(load<uint32_t>(object + sizeAt))));
        const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(load<uint32_t>(object + sizeAt))));
        const float left = right - width;
        const float top = y + ((1.0f - scale) * height) * 0.5f;
        const float bottom = y + ((scale + 1.0f) * height) * 0.5f;
        store<float>(frame.addr(), alpha);
        Common_DrawTexturedSprite_C00198(1u, left, top, right, bottom, 0.0f, 0.0f, width, height, alpha);
        return left;
    }
}

// orig mugen-1 0x001514c0, eigou-1 0x00152dd8, eigou-2 0x001520d8; cluster C01315
// descriptive name: draws `number` right to left from x with the digit textures at object + 0 .. 0x24, at least `digits`
// digits; `advance` is the step per digit. After `separatorAt` digits the texture at +0x28 is drawn once (it moves x by its
// own width); with `suffix` == 1 the texture at +0x2c follows the number (size of +0x28). Frame 0xa0.
void Game_DrawNumber_C01315(gptr<void> self, int64_t digits, int64_t number, int64_t separatorAt, int64_t suffix, float x,
                            float y, float advance, float scale, float alpha)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x48u, w114::kRa);
    for (uint32_t i = 0; i < 7u; ++i)
        w114::save(frame, 0x10u + 8u * i, 16u + i);
    for (uint32_t i = 0; i < 9u; ++i)
        store<uint32_t>(frame.addr() + 0x50u + 8u * i, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20u + i]));
    const uint32_t object = self.addr;
    int64_t rest = number, mark = separatorAt;
    int64_t drawn = 0;
    do
    {
        if (drawn == mark)
        {
            x = drawGlyph195(frame, object, 0x28u, 0x28u, x, y, scale, alpha);
            mark = -1;
        }
        else
        {
            const int32_t value = static_cast<int32_t>(rest);
            const int32_t digit = value % 10;
            rest = value / 10;
            (void)drawGlyph195(frame, object, static_cast<uint32_t>(digit) << 2u, 0u, x, y, scale, alpha);
            x = x - advance;
            drawn = static_cast<int32_t>(static_cast<uint32_t>(drawn) + 1u);
        }
    } while (drawn < digits || rest > 0);
    if (suffix == 1)
        (void)drawGlyph195(frame, object, 0x2cu, 0x28u, x, y, scale, alpha);
}
#endif
GA2_END_DISC_NS
