// Wave t196, common: drawing a texture as sixteen concentric rings whose texture radius wobbles (a ripple effect). Name
// descriptive.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // the listing's unsigned to float conversion
    float toFloat196(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value >> 1) | (value & 1u)));
        return half + half;
    }
}

// orig zettai 0x00149e00, mugen-1 0x0014d128, mugen-2 0x0014a668, eigou-1 0x0014e5c8, eigou-2 0x0014dd40; cluster C01273
//
// The texture is drawn centred on (x, y): ring k of 16 spans the radii k*step..(k+1)*step on screen, with step = half the
// width * sqrt(2) / 16, and takes its texels from the same radii moved by amplitude * step * sin(phase + 1.767 * k).
void Common_DrawRippleTexture_C01273(uint32_t texture, float x, float y, float alpha, float phase, float amplitude)
{
    ::ga2::GuestFrame frame(0x400u);
    const uint32_t sp = frame.addr();
    const uint32_t vertices = sp + 0x10u;
    const auto level = static_cast<uint32_t>(::ga2::cvtWS(alpha * 128.0f));
    const float width = toFloat196(Axl_GetU16_54(gptr<void>(texture)));
    const float height = toFloat196(Axl_GetU16_56(gptr<void>(texture)));
    Axl_GetSizesFromWord(gptr<uint64_t>(texture), gptr<int32_t>(sp), gptr<int32_t>(sp + 4u));
    const float perU = ::ga2::fdivS(1.0f, toFloat196(::ga2::load<uint32_t>(sp)));
    const float perV = ::ga2::fdivS(1.0f, toFloat196(::ga2::load<uint32_t>(sp + 4u)));
    (void)Axl_GetScaledPair(0u, gptr<float>(sp + 8u), gptr<float>(sp + 0xcu));
    const float halfWidth = width * 0.5f;
    const float halfHeight = height * 0.5f;
    const float centreU = halfWidth * perU;
    const float centreV = halfHeight * perV;
    const float step = halfWidth * 0x1.6a09e6p+0f * 0.0625f; // 0x3fb504f3
    (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0);
    const uint32_t color = (level << 24) | 0x808080u;
    constexpr float kTurn = 0x1.c463aap+0f; // 0x3fe231d5
    float ring = 0.0f;
    int32_t next = 1;
    do
    {
        float wobbleIn = Axl_Sin(phase + ring * kTurn);
        wobbleIn = wobbleIn * amplitude;
        const float second = phase + static_cast<float>(next) * kTurn;
        wobbleIn = wobbleIn * step;
        const float wobbleOut = Axl_Sin(second) * amplitude * step;
        for (int32_t i = 0; i < 17; ++i)
        {
            const uint32_t at = vertices + 0x30u * static_cast<uint32_t>(i);
            const float angle = static_cast<float>(i) * 0x1.921fb4p-2f; // 0x3ec90fda
            const float s = Axl_Sin(angle);
            const float c = Axl_Cos(angle);
            const float inner = ring * step;
            const float outer = static_cast<float>(next) * step;
            ::ga2::store<uint32_t>(at + 8u, 0u);
            ::ga2::store<uint32_t>(at + 0xcu, color);
            ::ga2::store<uint32_t>(at + 0x20u, 0u);
            ::ga2::store<uint32_t>(at + 0x24u, color);
            const float texelOut = outer + wobbleOut;
            const float texelIn = inner + wobbleIn;
            ::ga2::store<float>(at, x + inner * c);
            ::ga2::store<float>(at + 4u, y + inner * s);
            ::ga2::store<float>(at + 0x10u, centreU + texelIn * c * perU);
            ::ga2::store<float>(at + 0x14u, centreV + texelIn * s * perV);
            ::ga2::store<float>(at + 0x18u, x + outer * c);
            ::ga2::store<float>(at + 0x1cu, y + outer * s);
            ::ga2::store<float>(at + 0x28u, centreU + texelOut * c * perU);
            ::ga2::store<float>(at + 0x2cu, centreV + texelOut * s * perV);
        }
        Common_DrawVertices(0x5cu, gptr<void>(vertices), 0x22, ::ga2::load<float>(sp + 8u),
                            ::ga2::load<float>(sp + 0xcu));
        ring = static_cast<float>(next);
        ++next;
    } while (ring < 16.0f);
}
GA2_END_DISC_NS
