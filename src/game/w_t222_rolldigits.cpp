// t222: one column of a rolling number (C06765), a delegate target of the zettai engine.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0014ebd0, mugen-2 0x0014f438; cluster C06765
// Descriptive name: draws the number at self+0xc0[place - 5] as digits from right to left, 15 units apart, with the ten
// digit textures at +0x14. The digits are stretched by sin(+0xbc * pi/2), which is also the alpha argument. Places past
// the count at +0xd4 are skipped; the last one draws +0xd8 digits, the others at least as many as the number has. `params`
// holds the right edge at +0x1c and the y centre at +0x18. Frame 0xa0: s0..s5 +0x10..+0x38, ra +0x40, f20..f29 +0x48..+0x90.
void Game_DrawRollingDigits_C06765(gptr<void> self, uint64_t, uint64_t, int32_t place, gptr<void> params)
{
    ::ga2::GuestFrame frame(0xa0u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t sp = frame.addr(), object = self.addr;
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    const int32_t index = static_cast<int32_t>(static_cast<uint32_t>(place) - 5u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, w114::kRa);
    for (uint32_t i = 0; i < 10u; ++i)
        store<float>(sp + 0x48u + 8u * i, ctx->f[20u + i]);

    const int32_t count = load<int32_t>(object + 0xd4u);
    if (count < index)
        return;
    int32_t digits = 1;
    if (index == count)
    {
        digits = load<int32_t>(object + 0xd8u);
        if (digits <= 0)
            return;
    }
    const float phase = load<float>(object + 0xbcu);
    const uint32_t textures = object + 0x14u;
    const float stretch = Axl_Sin(phase * ::ga2::floatFromBits(0x3fc90fdau));
    float right = load<float>(params.addr + 0x1cu);
    const uint32_t first = load<uint32_t>(textures);
    const float centre = load<float>(params.addr + 0x18u);
    const float alpha = load<float>(object + 0xbcu);
    int32_t value = load<int32_t>(static_cast<uint32_t>(index) * 4u + object + 0xc0u);
    const float width = static_cast<float>(Axl_GetU16_54(gptr<void>(first)));
    const float height = static_cast<float>(Axl_GetU16_56(gptr<void>(load<uint32_t>(textures))));
    int32_t drawn = 0;
    for (;;)
    {
        ++drawn;
        const int32_t digit = value % 10;
        value /= 10;
        (void)Axl_SetRasterTextureState_C04711(
            static_cast<uint64_t>(static_cast<int64_t>(
                load<int32_t>(static_cast<uint32_t>(digit) * 4u + textures))),
            0);
        const float top = (1.0f - stretch) * height * 0.5f + centre;
        const float bottom = (stretch + 1.0f) * height * 0.5f + centre;
        const float left = right - width, edge = right;
        right -= 15.0f;
        Common_DrawTexturedSprite_C00198(1u, left, top, edge, bottom, 0.0f, 0.0f, width, height, alpha);
        if (!(drawn < digits) && !(value > 0))
            break;
    }
}
#endif
GA2_END_DISC_NS
