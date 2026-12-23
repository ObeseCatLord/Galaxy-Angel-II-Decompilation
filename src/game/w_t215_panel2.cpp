// t215: the sliding information panel of an entry on mugen-1, eigou-1 and eigou-2: the larger form of C06744 with up
// to three marks and a time in tenths. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTextures2 = 0x002d93b0u, kTimeFormat = 0x002fa350u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTextures2 = 0x002e7430u, kTimeFormat = 0x003086d0u;
#else
    constexpr uint32_t kTextures2 = 0x002da458u, kTimeFormat = 0x002fb640u;
#endif

    void saveFloat215m(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned fpr)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[fpr]));
    }
    uint64_t sx215m(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The whole texture at (x, y) in its own size; the alpha is also the ninth argument's stack word.
    void drawMark215(uint32_t sp, float x, float y, float width, float height, float alpha)
    {
        store<float>(sp, alpha);
        Common_DrawTexturedSprite_C00198(1u, x, y, x + width, y + height, 0.0f, 0.0f, width, height, alpha);
    }

    // The mark `texture` at (dx, dy) from the panel's position, with the text fade.
    void markAt215(uint32_t sp, uint32_t s, uint32_t texture, float dx, float dy)
    {
        const float w = static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
        const float h = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
        const float x = load<float>(s + 0x68u) + dx;
        const float y = load<float>(s + 0x6cu) + dy;
        (void)Axl_SetRasterTextureState_C04711(sx215m(texture), 0);
        drawMark215(sp, x, y, w, h, load<float>(s + 0x78u));
    }
}

// orig mugen-1 0x00145e20, eigou-1 0x00146c38, eigou-2 0x00146948; cluster C01137
// Nothing while the fade +0x74 is 0. Draws the frame texture (chosen by the words +0xC, +0x10, +0, +0x18) at (+0x68,
// +0x6C), its height scaled by the fade about its middle. With a text fade +0x78 not 0: either the object's own picture
// (+0x5C) centred at (300, 24), or the marks +0x60 at (339, 2) and +0x64 at (448, 3), a state mark at (329, 31), the
// name +0x1C, the time +8 in tenths (when not negative) and the number +4. Frame 0x60: alpha argument +0, s0..s2
// +0x10, ra +0x28, f20..f24 +0x30..+0x50.
void Game_DrawNoticePanel_C01137(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    saveFloat215m(frame, 0x50u, 24u);
    saveFloat215m(frame, 0x48u, 23u);
    saveFloat215m(frame, 0x40u, 22u);
    saveFloat215m(frame, 0x38u, 21u);
    saveFloat215m(frame, 0x30u, 20u);
    const uint32_t sp = frame.addr(), s = self.addr;
    if (load<float>(s + 0x74u) == 0.0f)
        return;
    uint32_t slot;
    if (load<uint32_t>(s + 0xcu) == 0u && load<uint32_t>(s + 0x10u) == 0u)
        slot = load<uint32_t>(s) != 0u ? 0xcu : 4u;
    else if (load<uint32_t>(s) != 0u)
        slot = 8u;
    else
        slot = load<uint32_t>(s + 0x18u) != 0u ? 0u : 0x20u;
    const uint32_t texture = load<uint32_t>(load<uint32_t>(kTextures2) + slot);
    const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
    const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
    const float tall = height * load<float>(s + 0x74u);
    const float top = load<float>(s + 0x6cu) + (height - tall) * 0.5f;
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_SetRasterTextureState_C04711(sx215m(texture), 0);
    const float left = load<float>(s + 0x68u);
    store<float>(sp, load<float>(s + 0x74u));
    Common_DrawTexturedSprite_C00198(1u, left, top, left + width, top + tall, 0.0f, 0.0f, width, height,
                                     load<float>(s + 0x74u));
    if (load<float>(s + 0x78u) == 0.0f)
        return;
    const uint32_t picture = load<uint32_t>(s + 0x5cu);
    if (picture != 0u)
    {
        const float w = static_cast<float>(Axl_GetU16_54(gptr<void>(picture)));
        const float h = static_cast<float>(Axl_GetU16_56(gptr<void>(load<uint32_t>(s + 0x5cu))));
        float x = load<float>(s + 0x68u);
        float y = load<float>(s + 0x6cu);
        x = x + 300.0f;
        y = y + 24.0f;
        x = x - w * 0.5f;
        y = y - h * 0.5f;
        (void)Axl_SetRasterTextureState_C04711(sx215m(load<uint32_t>(s + 0x5cu)), 0);
        drawMark215(sp, x, y, w, h, load<float>(s + 0x78u));
        return;
    }
    const uint32_t first = load<uint32_t>(s + 0x60u);
    if (first != 0u)
        markAt215(sp, s, first, 339.0f, 2.0f);
    const uint32_t second = load<uint32_t>(s + 0x64u);
    if (second != 0u)
        markAt215(sp, s, second, 448.0f, 3.0f);
    const uint32_t table = load<uint32_t>(kTextures2);
    uint32_t state = load<uint32_t>(table + 0x10u);
    if (load<uint32_t>(s + 0x18u) == 0u)
        state = load<uint32_t>(table + 0x24u);
    if (load<uint32_t>(s) == 1u)
        state = load<uint32_t>(table + 0x14u);
    markAt215(sp, s, state, 329.0f, 31.0f);

    const int32_t alpha = ::ga2::cvtWS(load<float>(s + 0x78u) * 128.0f);
    const uint32_t color = (static_cast<uint32_t>(alpha) << 24u) | 0x00808080u;
    {
        const float x = load<float>(s + 0x68u) + 32.0f;
        const float y = load<float>(s + 0x6cu) + 14.0f;
        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x12, color, gptr<const uint8_t>(s + 0x1cu), x, y);
    }
    const int32_t time = load<int32_t>(s + 8u);
    if (time >= 0)
    {
        const float x = load<float>(s + 0x68u) + 434.0f;
        const float y = load<float>(s + 0x6cu) + 14.0f;
        (void)Common_DrawAlignedSjisTextFormatted_C00280(
            0u, 0x10, color, 0u, 1u, gptr<const char>(kTimeFormat), static_cast<uint64_t>(time / 10),
            static_cast<uint64_t>(time % 10), x, y, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    const float x = load<float>(s + 0x68u) + 590.0f;
    const float y = load<float>(s + 0x6cu) + 14.0f;
    (void)Common_DrawNumber_C00281(0u, 0x10, color, 0x11u, 0, static_cast<int32_t>(load<uint32_t>(s + 4u)), x, y);
}
GA2_END_DISC_NS
#endif
