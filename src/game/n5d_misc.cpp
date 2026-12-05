// Game functions of group D (N5): a timed state update that evaluates Axl_Sin and wraps two angles, and a record
// initialiser that stores vf0 as a quadword.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;

namespace
{
    inline float fbits(uint32_t b) { return ::ga2::floatFromBits(b); }
}

// orig zettai 0x0014a1e0, mugen-1 0x0014d508, mugen-2 0x0014aa48, eigou-1 0x0014e9a8, eigou-2 0x0014e120; cluster 1274
// Per-frame update of an object with a timer (float +0x30, limit k = 0.325) and a pending value (word +4; the current value
// is word +0). With a pending value: when a value is current the timer grows by dt, and when none is current or the timer
// reaches k, the pending value becomes current (+0 = +4, +4 = 0), the 16 bytes at +0x20 are copied to +0x10 and the timer is
// set to k. Without a pending value, and with a current one, the timer falls by dt and is held at 0. Then: +0x34 = clamp(
// (k - timer) / k * 4, 0, 1) (1 for a NaN); +0x38 = Axl_Sin(min(timer / k, 1) * pi/2); and two angles are advanced and wrapped
// by Axl_WrapAngle: +0x40 += dt * 1.2566..., +0x3c += float[+0x44] * 2 pi * dt. Meanings of the members are not known
// (descriptive name); the original returns no value (f0 is a leftover).
void Game_UpdateTimedState_14a1e0(gptr<void> self, float dt)
{
    const float k = fbits(0x3ea66666u); // 0.325
    const uint32_t a0 = field<uint32_t>(self, 4);
    if (a0 != 0u)
    {
        uint32_t v1 = 0u;
        const uint32_t v0 = field<uint32_t>(self, 0);
        if (v0 == 0u)
            v1 = 1u;
        else
        {
            float f0 = field<float>(self, 0x30);
            f0 = f0 + dt;
            field<float>(self, 0x30) = f0; // the branch's delay slot: stored whether or not the limit is reached
            if (k <= f0)
                v1 = 1u;
        }
        if (v1 != 0u)
        {
            field<uint32_t>(self, 0) = a0;
            field<uint32_t>(self, 4) = 0u;
            ::ga2::store128(self.addr + 0x10u, ::ga2::load128(self.addr + 0x20u));
            field<float>(self, 0x30) = k;
        }
    }
    else
    {
        if (field<uint32_t>(self, 0) != 0u)
        {
            float f0 = field<float>(self, 0x30);
            float f1 = 0.0f;
            f0 = f0 - dt;
            if (!(f0 < f1))
                f1 = f0; // bc1fl: the delay slot runs only when taken
            field<float>(self, 0x30) = f1;
        }
    }
    float f0 = k;
    float f3 = field<float>(self, 0x30);
    const float f2in = fbits(0x40800000u); // 4.0
    float f1 = f0 - f3;
    const float f4 = fbits(0x3f800000u); // 1.0
    f1 = ::ga2::fdivS(f1, f0);
    f1 = f1 * f2in;
    field<float>(self, 0x34) = f1;
    float f2;
    if (f1 < f4)
    {
        f0 = 0.0f;
        f2 = f0;
        if (!(f1 < f2))
        {
            f2 = f4;
            if (f1 < f2)
                f2 = f1;
        }
    }
    else
    {
        f2 = f4;
        if (f1 < f2)
            f2 = f1;
    }
    f0 = k;
    f1 = fbits(0x3f800000u);
    f3 = ::ga2::fdivS(f3, f0);
    float f12 = fbits(0x3fc90fdau);
    field<float>(self, 0x34) = f2;
    if (!(f1 < f3))
    {
        f0 = fbits(0x3fc90fdau);
        f12 = f3 * f0;
    }
    f0 = Axl_Sin(f12);
    f12 = fbits(0x3fa0d97bu);
    f1 = field<float>(self, 0x40);
    f12 = dt * f12;
    field<float>(self, 0x38) = f0;
    f12 = f1 + f12;
    f0 = Axl_WrapAngle(f12);
    f12 = field<float>(self, 0x44);
    f1 = fbits(0x40c90fdau);
    f2 = field<float>(self, 0x3c);
    f12 = f12 * f1;
    field<float>(self, 0x40) = f0;
    f12 = f12 * dt;
    f12 = f2 + f12;
    f0 = Axl_WrapAngle(f12);
    field<float>(self, 0x3c) = f0;
}

// orig zettai 0x001e5c28, mugen-1 0x001fe308, mugen-2 0x001e76d0, eigou-1 0x00208b40, eigou-2 0x001feee8; cluster 3688
// Initialises a record: floats 20.0 at +0x31c and 3.25 at +0x320, words -1 at +0x318 and +0x328, zero words at +0x10, +0x314
// and +0x324, +0x14..+0x214 and +0x214..+0x314 cleared (two memsets), and the quadword at +0 set from vf0 (sqc2).
void Game_InitRecord_1e5c28(gptr<void> self)
{
    field<float>(self, 0x31c) = fbits(0x41a00000u);
    field<float>(self, 0x320) = fbits(0x40500000u);
    field<int32_t>(self, 0x328) = -1;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x314) = 0u;
    field<int32_t>(self, 0x318) = -1;
    field<uint32_t>(self, 0x324) = 0u;
    Libc_memset(gptr<void>(self.addr + 0x14u), 0, 0x200u);
    Libc_memset(gptr<void>(self.addr + 0x214u), 0, 0x100u);
    vu0::sqc2(self.addr, vu0::reg(0));
}
GA2_END_DISC_NS
