// orig zettai 0x2061f8, mugen-1 0x21f928, mugen-2 0x207ca0, eigou-1 0x22c5e0, eigou-2 0x220998; cluster C04201
// A textured disc drawn as sixteen rings of sixteen segments, with the texture coordinates pushed outwards around a wave
// front (the same shape of ripple as C01273, but with a radial displacement).
#include "ga2gen.h"

#include "common/w_t208_support.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // one corner of the strip (x, y, z, colour, s, t)
    void vertexC04201(uint32_t at, float x, float y, uint32_t color, float s, float t)
    {
        w208::sf(at, x);
        w208::sf(at + 4u, y);
        w208::sf(at + 8u, 0.0f);
        w208::sw(at + 0xcu, color);
        w208::sf(at + 0x10u, s);
        w208::sf(at + 0x14u, t);
    }
}

// Ring r of 0..15 spans radii r*step..(r+1)*step (step = radius/16) around (cx, cy), with the texture centred on (u, v)
// (in texels). Each edge whose wave distance `distance - r*step/period` lies inside (0, range) has its texture radius
// displaced by ((range - d) / range) ^ power * sin(freq * d) * (radius * scale / 16) * (16 - r) / 16.
// Frame 0x400: two vertices per segment from +0x10 (17 pairs), s0..s6 +0x360, ra +0x398, f20..f31 +0x3a0.
void Common_DrawRippleDisc_C04201(uint32_t texture, float radius, float cx, float cy, float u, float v, float alpha,
                                  float scale, float freq, float power, float range, float period, float distance)
{
    ::ga2::GuestFrame frame(0x400u);
    w208::saveRegisters(frame, 7u, 0x398u, 0x360u);
    w208::saveFloats(frame, 12u, 0x3a0u);
    const uint32_t sp = frame.addr();
    w208::sf(sp + 0x340u, cx);
    w208::sf(sp + 0x344u, cy);
    w208::sf(sp + 0x348u, freq);
    const uint32_t color = (static_cast<uint32_t>(::ga2::cvtWS(alpha * 128.0f)) << 24u) | 0x808080u;
    Axl_GetSizesFromWord(gptr<uint64_t>(texture), gptr<int32_t>(sp), gptr<int32_t>(sp + 4u));
    const float perU = ::ga2::fdivS(1.0f, w208::toFloat(w208::lw(sp)));
    const float perV = ::ga2::fdivS(1.0f, w208::toFloat(w208::lw(sp + 4u)));
    Axl_GetScaledPair(0u, gptr<float>(sp + 8u), gptr<float>(sp + 0xcu));
    const float step = radius * 0.0625f;
    const float amplitude = step * scale;
    w208::sf(sp + 0x350u, amplitude);
    const float centreV = (v + 0.5f) * perV;
    const float centreU = (u + 0.5f) * perU;
    Axl_SetRasterTextureState_C04711(w208::sx(texture), 0u);
    float ring = 0.0f;
    int32_t index = 0;
    do
    {
        // the displacement of the edge `ring` steps out; `weight` is (amplitude * (16 - ring)) / 16
        const auto wave = [&](float edge, float weight) -> float {
            const float d = distance - edge / period;
            if (d <= 0.0f || range <= d)
                return 0.0f;
            const float p = Libc_PowfTail_C05486(::ga2::fdivS(range - d, range), power);
            return (Axl_Sin(freq * d) * weight) * p;
        };
        w208::sf(sp + 0x34cu, 0.0f);
        const float inWeight = (amplitude * static_cast<float>(16 - index)) * 0.0625f;
        w208::sf(sp + 0x34cu, wave(step * ring, inWeight));
        const int32_t next = index + 1;
        const float outWeight = (amplitude * static_cast<float>((16 - index) - 1)) * 0.0625f;
        const float outShift = wave(step * static_cast<float>(next), outWeight);
        for (int32_t i = 0; i < 17; ++i)
        {
            const float angle = static_cast<float>(i) * w208::floatOf(0x3ec90fdau);
            const float s = Axl_Sin(angle);
            const float c = Axl_Cos(angle);
            const float inner = ring * step;
            const float outer = static_cast<float>(next) * step;
            const float texIn = inner + w208::lf(sp + 0x34cu);
            const float texOut = outer + outShift;
            const uint32_t at = sp + 0x10u + 0x30u * static_cast<uint32_t>(i);
            vertexC04201(at, cx + inner * c, cy + inner * s, color, centreU + (texIn * c) * perU,
                         centreV + (texIn * s) * perV);
            vertexC04201(at + 0x18u, cx + outer * c, cy + outer * s, color, centreU + (texOut * c) * perU,
                         centreV + (texOut * s) * perV);
        }
        Common_DrawVertices(0x5cu, gptr<void>(sp + 0x10u), 0x22u, w208::lf(sp + 8u), w208::lf(sp + 0xcu));
        ring = static_cast<float>(next);
        index = next;
    } while (ring < 16.0f);
}
GA2_END_DISC_NS
