// t215: the sliding information panel of an entry (zettai and mugen-2). Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTextures = 0x002bceb0u, kShortText = 0x002dd8e0u, kNumbersFormat = 0x002dd8e8u;
#else
    constexpr uint32_t kTextures = 0x002be9b0u, kShortText = 0x002df490u, kNumbersFormat = 0x002df498u;
#endif

    void saveFloat215n(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned fpr)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[fpr]));
    }
    uint64_t sx215q(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The whole texture at (x, y); the alpha is also the ninth argument's stack word.
    void drawWhole215(uint32_t sp, float x, float y, float right, float bottom, float width, float height, float alpha)
    {
        store<float>(sp, alpha);
        Common_DrawTexturedSprite_C00198(1u, x, y, right, bottom, 0.0f, 0.0f, width, height, alpha);
    }
}

// orig zettai 0x00143888, mugen-2 0x001441a0; cluster C06744
// Nothing while the fade +0x64 is 0. Draws the frame texture (chosen by the words +0, +8, +0xC) at (+0x58, +0x5C), its
// height scaled by the fade about its middle. With a text fade +0x68 not 0: either the object's own picture (+0x54)
// centred at (197, 24), or a mark at (234, 17) followed by a short text (+0x10 set) or the two numbers +8/+0xC
// printed, the name at +0x14 and the number +4. Frame 0x70: alpha argument +0, text buffer +0x10, s0..s2 +0x20,
// ra +0x38, f20..f24 +0x40..+0x60.
void Game_DrawNoticePanel_C06744(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kRa);
    saveFloat215n(frame, 0x60u, 24u);
    saveFloat215n(frame, 0x58u, 23u);
    saveFloat215n(frame, 0x50u, 22u);
    saveFloat215n(frame, 0x48u, 21u);
    saveFloat215n(frame, 0x40u, 20u);
    const uint32_t sp = frame.addr(), s = self.addr;
    if (load<float>(s + 0x64u) == 0.0f)
        return;
    uint32_t slot;
    if (load<uint32_t>(s) != 0u)
        slot = 8u;
    else if (load<uint32_t>(s + 8u) != 0u || load<uint32_t>(s + 0xcu) != 0u)
        slot = 0u;
    else
        slot = 4u;
    uint32_t texture = load<uint32_t>(load<uint32_t>(kTextures) + slot);
    const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
    const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
    const float tall = height * load<float>(s + 0x64u);
    const float top = load<float>(s + 0x5cu) + (height - tall) * 0.5f;
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_SetRasterTextureState_C04711(sx215q(texture), 0);
    const float left = load<float>(s + 0x58u);
    drawWhole215(sp, left, top, left + width, top + tall, width, height, load<float>(s + 0x64u));
    if (load<float>(s + 0x68u) == 0.0f)
        return;
    const uint32_t picture = load<uint32_t>(s + 0x54u);
    if (picture != 0u)
    {
        const float w = static_cast<float>(Axl_GetU16_54(gptr<void>(picture)));
        const float h = static_cast<float>(Axl_GetU16_56(gptr<void>(load<uint32_t>(s + 0x54u))));
        float x = load<float>(s + 0x58u);
        float y = load<float>(s + 0x5cu);
        x = x + 197.0f;
        y = y + 24.0f;
        x = x - w * 0.5f;
        y = y - h * 0.5f;
        (void)Axl_SetRasterTextureState_C04711(sx215q(load<uint32_t>(s + 0x54u)), 0);
        drawWhole215(sp, x, y, x + w, y + h, w, h, load<float>(s + 0x68u));
        return;
    }
    texture = load<uint32_t>(load<uint32_t>(kTextures) + 0xcu);
    {
        const float w = static_cast<float>(Axl_GetU16_54(gptr<void>(texture)));
        const float h = static_cast<float>(Axl_GetU16_56(gptr<void>(texture)));
        const float x = load<float>(s + 0x58u) + 234.0f;
        const float y = load<float>(s + 0x5cu) + 17.0f;
        (void)Axl_SetRasterTextureState_C04711(sx215q(texture), 0);
        drawWhole215(sp, x, y, x + w, y + h, w, h, load<float>(s + 0x68u));
    }
    const int32_t alpha = ::ga2::cvtWS(load<float>(s + 0x68u) * 128.0f);
    const uint32_t color = (static_cast<uint32_t>(alpha) << 24u) | 0x00808080u;
    if (load<uint32_t>(s + 0x10u) != 0u)
    {
        const float x = load<float>(s + 0x58u) + 22.0f;
        const float y = load<float>(s + 0x5cu) + 14.0f;
        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x12, color, gptr<const uint8_t>(kShortText), x + 8.0f, y);
    }
    else
    {
        const uint32_t first = load<uint32_t>(s + 8u);
        const uint32_t second = load<uint32_t>(s + 0xcu);
        if (first != 0u || second != 0u)
        {
            (void)Libc_sprintf_C05663(gptr<char>(sp + 0x10u), gptr<const char>(kNumbersFormat), sx215q(first),
                                      sx215q(second), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            const float x = load<float>(s + 0x58u) + 22.0f;
            const float y = load<float>(s + 0x5cu) + 14.0f;
            (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x12, color, gptr<const uint8_t>(sp + 0x10u), x, y);
        }
    }
    {
        const float x = load<float>(s + 0x58u) + 62.0f;
        const float y = load<float>(s + 0x5cu) + 14.0f;
        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x12, color, gptr<const uint8_t>(s + 0x14u), x, y);
    }
    const float x = load<float>(s + 0x58u) + 286.0f;
    const float y = load<float>(s + 0x5cu) + 16.0f;
    (void)Common_DrawNumber_C00281(0u, 0x10, color, 0x11u, 0, static_cast<int32_t>(load<uint32_t>(s + 4u)), x + 80.0f, y);
}
GA2_END_DISC_NS
#endif
