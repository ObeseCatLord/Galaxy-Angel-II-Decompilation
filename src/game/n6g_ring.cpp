// A ring-vertex builder (N6, group F, ordinary native: its divide trap tests the constant 6).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // One ring of 7 vertices (12 bytes each: x, y, a color word) at out: the angle of vertex i is i / 6 * 2pi, the radius is
    // the float at table + (i % 6) * 8 plus `offset` (the original adds 0.5, subtracts 0.5 or does neither); vertex =
    // (sin * r, -cos * r, color). The two loads of the radius are the original's (the first before the first store).
    // `mode`: 0 radius, 1 radius + 0.5, 2 radius - 0.5.
    void ring(uint32_t out, uint32_t table, uint32_t color, int mode, float twelve, float twoPi, float half)
    {
        for (int32_t i = 0; i < 7; ++i)
        {
            float angle = ::ga2::fdivS(static_cast<float>(i), twelve);
            angle = angle * twoPi;
            float cosv = Axl_Cos(angle);
            const float sinv = Axl_Sin(angle);
            const int32_t idx = i % 6;
            cosv = -cosv;
            const uint32_t src = table + static_cast<uint32_t>(idx) * 8u;
            float r = at<float>(src);
            if (mode == 1)
                r = r + half;
            else if (mode == 2)
                r = r - half;
            at<float>(out) = sinv * r;
            float r2 = at<float>(src);
            at<uint32_t>(out + 8u) = color;
            if (mode == 1)
                r2 = r2 + half;
            else if (mode == 2)
                r2 = r2 - half;
            at<float>(out + 4u) = cosv * r2;
            out += 0xcu;
        }
    }
} // namespace

// orig zettai 0x001495d0, mugen-1 0x0014c838, mugen-2 0x00149e38, eigou-1 0x0014dcd8, eigou-2 0x0014d450; cluster 1267
// Builds three rings of 7 vertices (12 bytes: x, y, a color word) in `out` from a table of six radii (a word pair per
// radius, floats at obj + 0xc + 8 * k): ring 0 at out + 0 with radius r and color 0x80f0f0f0, ring 1 at out + 0x54 with
// r + 0.5 and color 0x40f0f0f0, ring 2 at out + 0xa8 with r - 0.5 and the same color; vertex i has the angle
// (float)i / 6 * 2pi (2pi = 0x40c90fda), radius index i % 6, x = sin * r, y = -cos * r (Axl_Cos then Axl_Sin per vertex).
// Descriptive name. The original's divide trap tests the constant 6: unreachable.
void Game_BuildRingVertices(gptr<void> obj, gptr<float> out)
{
    const float six = 6.0f;
    const float twoPi = __builtin_bit_cast(float, 0x40c90fdau);
    const float half = 0.5f;
    ring(out.addr, obj.addr + 0xcu, 0x80f0f0f0u, 0, six, twoPi, half);
    ring(out.addr + 0x54u, obj.addr + 0xcu, 0x40f0f0f0u, 1, six, twoPi, half);
    ring(out.addr + 0xa8u, obj.addr + 0xcu, 0x40f0f0f0u, 2, six, twoPi, half);
}

GA2_END_DISC_NS
