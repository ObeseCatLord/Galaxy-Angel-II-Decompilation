// t223: textured sprites placed from a right edge: the digits of a number, or (eigou-1, where the cluster is another
// function) one whole picture.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void saveFloatDigits223(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0014f630, mugen-2 0x0014fe98; cluster C01326
// Draws `value` in decimal, least significant digit first, one texture of `textures` per digit, each the size of the
// first texture, its right edge at x and moving left by `step`; at least `count` digits, and as long as something is
// left. The sprite is `ratio` of the texture's height, centred. Frame 0xa0: the ninth float argument at +0.
void Game_DrawNumberSprites_C01326(gptr<uint32_t> textures, int32_t count, int32_t value, float x, float y, float step,
                                   float ratio, float alpha)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    saveFloatDigits223(frame, 0x90u, 29);
    saveFloatDigits223(frame, 0x88u, 28);
    saveFloatDigits223(frame, 0x68u, 24);
    saveFloatDigits223(frame, 0x60u, 23);
    saveFloatDigits223(frame, 0x58u, 22);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    saveFloatDigits223(frame, 0x80u, 27);
    saveFloatDigits223(frame, 0x78u, 26);
    saveFloatDigits223(frame, 0x70u, 25);
    saveFloatDigits223(frame, 0x50u, 21);
    saveFloatDigits223(frame, 0x48u, 20);

    const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(load<uint32_t>(textures.addr))));
    const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(load<uint32_t>(textures.addr))));
    float right = x;
    int32_t rest = value;
    int32_t drawn = 0;
    do
    {
        const int32_t digit = rest % 10;
        rest /= 10;
        ++drawn;
        const uint32_t texture = load<uint32_t>(textures.addr + (static_cast<uint32_t>(digit) << 2));
        (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0);
        const float y0 = y + (1.0f - ratio) * height * 0.5f;
        const float y1 = y + (ratio + 1.0f) * height * 0.5f;
        const float left = right - width;
        const float edge = right;
        store<uint32_t>(frame.addr(), ::ga2::bitsOfFloat(alpha));
        right -= step;
        Common_DrawTexturedSprite_C00198(1u, left, y0, edge, y1, 0.0f, 0.0f, width, height, alpha);
    } while (drawn < count || rest > 0);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00154b78; cluster C01326
// eigou-1's function of this cluster: the whole of one texture, its right edge at x, `ratio` of its height, centred.
// The arguments keep the cluster's one signature: x and y as elsewhere, then the ratio in `step` and the alpha in
// `ratio`; `count`, `value` and `alpha` are not used. Frame 0x50: the ninth float argument at +0.
void Game_DrawNumberSprites_C01326(gptr<uint32_t> textures, int32_t count, int32_t value, float x, float y, float step,
                                   float ratio, float alpha)
{
    (void)count, (void)value, (void)alpha;
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    saveFloatDigits223(frame, 0x40u, 24);
    saveFloatDigits223(frame, 0x38u, 23);
    saveFloatDigits223(frame, 0x30u, 22);
    saveFloatDigits223(frame, 0x28u, 21);
    w114::save(frame, 0x18u, w114::kRa);
    saveFloatDigits223(frame, 0x20u, 20);
    const float shown = step, opacity = ratio;
    (void)Axl_SetRasterTextureState_C04711(
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(textures.addr))), 0);
    const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(textures.addr)));
    const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(textures.addr)));
    const float y0 = y + (1.0f - shown) * height * 0.5f;
    const float y1 = y + (shown + 1.0f) * height * 0.5f;
    store<uint32_t>(frame.addr(), ::ga2::bitsOfFloat(opacity));
    Common_DrawTexturedSprite_C00198(1u, x - width, y0, x, y1, 0.0f, 0.0f, width, height, opacity);
}
#endif
GA2_END_DISC_NS
