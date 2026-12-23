// t225: a list of equal sprites at scaled and offset points.
#include "ga2gen.h"

#include "game/w_t225_util.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0015c0c8, mugen-1 0x00162a80, mugen-2 0x0015db68, eigou-1 0x00164ac8, eigou-2 0x001634f8; cluster C01622
// Draws `count` sprites of width x height: the left top corner of sprite i is points[i] * scale + (dx, dy), the texture
// rectangle is (0.5, 0.5)..(u + 0.5, v + 0.5). u and v are unsigned conversions of the whole registers a2 and a3 (the
// halving arm is taken when the 64-bit value is negative). Frame 0x80; the alpha goes to the callee at sp+0.
void Game_DrawSpriteList_C01622(::ga2::gptr<const float> points, int64_t count, uint64_t u, uint64_t v, float scale,
                                float alpha, float dx, float dy, float width, float height)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w225::saveFloat(frame, 0x78u, 26u);
    w225::saveFloat(frame, 0x70u, 25u);
    w225::saveFloat(frame, 0x68u, 24u);
    w225::saveFloat(frame, 0x60u, 23u);
    w225::saveFloat(frame, 0x58u, 22u);
    w225::saveFloat(frame, 0x48u, 20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, w114::kRa);
    w225::saveFloat(frame, 0x50u, 21u);
    if (count <= 0)
        return;
    const auto toFloat = [](uint64_t value)
    {
        const uint32_t low = static_cast<uint32_t>(value);
        if (static_cast<int64_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(low));
        const float half = static_cast<float>(static_cast<int32_t>((low >> 1) | (low & 1u)));
        return half + half;
    };
    uint32_t at = points.addr;
    uint32_t left = static_cast<uint32_t>(count);
    do
    {
        const float x = load<float>(at) * scale + dx;
        const float y = load<float>(at + 4u) * scale + dy;
        at += 8u;
        const float u1 = toFloat(u) + 0.5f;
        const float v1 = toFloat(v) + 0.5f;
        --left;
        store<float>(frame.addr(), alpha);
        Common_DrawSprite(1, x, y, x + width, y + height, 0.5f, 0.5f, u1, v1, alpha);
    } while (left != 0u);
}
GA2_END_DISC_NS
