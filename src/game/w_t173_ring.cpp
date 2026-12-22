// t173: a faded ring around a screen position (C04176).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw then the unsigned to float sequence of the listing
    float unsignedToFloat173(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value >> 1) | (value & 1u)));
        return half + half;
    }
}

// orig zettai 0x00204368, mugen-1 0x0021da98, mugen-2 0x00205e10, eigou-1 0x0022a750, eigou-2 0x0021eb08; cluster C04176
// Draws (C00192, 34 vertices, alpha preset 0) a ring of 16 segments around (x, y): the outer radius is
// scale * (radius + thickness), the inner one the outer minus the thickness. The inner edge has alpha 0 except that, when
// the inner radius would not be positive, it is clamped to 0 and takes alpha = the excess / thickness * 128. When the outer
// radius is below the distance of (x, y) to the nearest screen corner plus 32 (the screen size is at state +8/+0xc), a
// second ring of the flat colour fills from the outer radius to that distance. Descriptive name. Frame 0x400: the corners
// at +0 (and a copy at +0x20), the vertices (x, y, z, colour, u, v) at +0x40, the draw offsets at +0x370.
void Game_DrawFadeRing_C04176(uint32_t color, float x, float y, float radius, float thickness, float scale)
{
    ::ga2::GuestFrame frame(0x400u);
    const uint32_t sp = frame.addr();
    const float outer = scale * (radius + thickness);
    float inner = outer - thickness;
    const gptr<void> state = Axl_GetStateMember();
    float excess = 0.0f;
    if (inner <= 0.0f)
    {
        const float negated = -inner;
        inner = 0.0f;
        excess = ::ga2::fdivS(negated, thickness);
    }
    const float alpha = excess * 128.0f;
    uint32_t opacity;
    if (!(2147483648.0f <= alpha))
        opacity = static_cast<uint32_t>(::ga2::cvtWS(alpha));
    else
        opacity = static_cast<uint32_t>(::ga2::cvtWS(alpha - 2147483648.0f)) | 0x80000000u;
    const uint32_t edge = (color & 0x00ffffffu) | (opacity << 24);

    (void)Libc_memset(gptr<void>(sp + 0x20u), 0, 8u);
    at<float>(sp + 0x28u) = unsignedToFloat173(field<uint32_t>(state, 0x8));
    at<uint32_t>(sp + 0x2cu) = 0u;
    at<uint32_t>(sp + 0x30u) = 0u;
    at<float>(sp + 0x34u) = unsignedToFloat173(field<uint32_t>(state, 0xc));
    at<float>(sp + 0x38u) = unsignedToFloat173(field<uint32_t>(state, 0x8));
    at<float>(sp + 0x3cu) = unsignedToFloat173(field<uint32_t>(state, 0xc));
    float nearest = at<float>(kData_Word_RingFarDistance_t173);
    for (uint32_t offset = 0u; offset < 0x20u; offset += 8u)
        at<uint64_t>(sp + offset) = at<uint64_t>(sp + 0x20u + offset);
    for (uint32_t corner = 0u; corner < 4u; ++corner)
    {
        const float dx = at<float>(sp + 8u * corner) - x;
        const float dy = at<float>(sp + 8u * corner + 4u) - y;
        const float squared = dx * dx + dy * dy;
        if (squared < nearest)
            nearest = squared;
    }
    const float fill = std::sqrt(std::fabs(nearest)) + 32.0f; // sqrt.s (FPU_SQRT_S)

    const uint32_t stepBits = 0x3ec90fdau;
    float step;
    std::memcpy(&step, &stepBits, sizeof step);
    const uint32_t vertices = sp + 0x40u;
    const auto ring = [&](float from, float to, uint32_t fromColor, uint32_t toColor) {
        for (int32_t i = 0; i < 17; ++i)
        {
            const float angle = static_cast<float>(i) * step;
            const float sine = Axl_Sin(angle);
            const float cosine = Axl_Cos(angle);
            const float x1 = x + to * cosine;
            const float y0 = y + from * sine;
            const float y1 = y + to * sine;
            const float x0 = x + from * cosine;
            const uint32_t pair = vertices + 0x30u * static_cast<uint32_t>(i);
            at<uint32_t>(pair + 0x8u) = 0u;
            at<uint32_t>(pair + 0x10u) = 0u;
            at<uint32_t>(pair + 0x14u) = 0u;
            at<uint32_t>(pair + 0xcu) = fromColor;
            at<uint32_t>(pair + 0x20u) = 0u;
            at<uint32_t>(pair + 0x28u) = 0u;
            at<uint32_t>(pair + 0x2cu) = 0u;
            at<float>(pair + 0x18u) = x1;
            at<float>(pair + 0x4u) = y0;
            at<float>(pair + 0x1cu) = y1;
            at<float>(pair + 0x0u) = x0;
            at<uint32_t>(pair + 0x24u) = toColor;
        }
    };
    const auto draw = [&] {
        Common_DrawVertices(0x4cu, gptr<void>(vertices), 0x22, at<float>(sp + 0x370u), at<float>(sp + 0x374u));
    };

    ring(inner, outer, edge, color);
    (void)Axl_GetScaledPair(0u, gptr<float>(sp + 0x370u), gptr<float>(sp + 0x374u));
    (void)Gs_SetAlphaPreset(0u, 0u);
    draw();
    if (outer < fill)
    {
        ring(outer, fill, color, color);
        draw();
    }
}
GA2_END_DISC_NS
