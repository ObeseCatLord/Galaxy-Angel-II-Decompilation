// Wave t35, game: particle step of the adventure effect system (cluster C03517).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // The index of the keyframe that covers `age` in the float table at `times` (v1 of the original: 1 when the count is not
    // above 1 or the age is below the first time, else the first v with count <= v or age < times[v - 1]).
    int32_t searchKeyframe(gptr<void> def, uint32_t countOffset, uint32_t timesOffset, float age)
    {
        const int32_t count = field<int16_t>(def, countOffset);
        int32_t v1 = 1;
        if (1 < count)
        {
            if (!(age < field<float>(def, timesOffset)))
            {
                uint32_t a0 = def.addr + timesOffset;
                for (;;)
                {
                    v1 += 1;
                    a0 += 4;
                    if (!(v1 < count))
                        break;
                    if (age < *gptr<float>(a0))
                        break;
                }
            }
        }
        return v1;
    }
}

// orig zettai 0x001da7e0, mugen-1 0x001f2e80, mugen-2 0x001dc288, eigou-1 0x001fd1b8, eigou-2 0x001f3a60; cluster C03517
// descriptive name: advances the particle at p (position +0, velocity +0x10, colour +0x20, size pair +0x30, age +0x38, life
// +0x3c) by dt with the definition d (colour keyframes: 16 bytes each from +0, count (halfword) +0x90, times from +0x74; size
// keyframes: 8 bytes each from +0x48, count +0x92, times from +0x84; speed scale +0x94 applied when the squared speed
// exceeds the limit float +0x98, or always when that is 0). The velocity gets the acceleration vector a (xyz), the position
// the velocity times dt, and colour and size are interpolated by the age. Returns 1; 0 (age stored only) when the life is over.
// vf4 .. vf9, ACC, $t0 and $t9 are left as the original leaves them.
int32_t Game_StepParticle_C03517(float dt, gptr<void> p, gptr<void> d, gptr<void> a)
{
    namespace t = t35vu;
    float age = field<float>(p, 0x38) + dt;
    const float life = field<float>(p, 0x3c);
    field<float>(p, 0x38) = age;
    if (life <= age)
        return 0;
    const uint32_t velocityAddr = p.addr + 0x10u;
    vu::Vec vf4 = vu::lqc2(velocityAddr);
    vu::Vec vf5 = vu::lqc2(a.addr);
    vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
    vu::sqc2(velocityAddr, vf4);
    const float limit = field<float>(d, 0x98);
    bool scale = false;
    if (limit == floatFromBits(0u))
        scale = true;
    else
    {
        vf4 = vu::lqc2(velocityAddr);
        vf4 = t::squaredLength(vf4, vf4);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        const float speedSquared = vu::lane<vu::x>(vf4);
        scale = limit < speedSquared;
    }
    if (scale)
    {
        const float factor = field<float>(d, 0x94);
        vf4 = vu::lqc2(velocityAddr);
        vf5 = t::mfc1Qmtc2(25, factor);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
        vu::sqc2(velocityAddr, vf4);
    }
    // position += velocity * dt
    vf4 = vu::lqc2(velocityAddr);
    vf5 = t::mfc1Qmtc2(25, dt);
    vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
    const vu::Vec displacement = vf4;
    vf4 = vu::lqc2(p.addr);
    vf5 = displacement;
    vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
    vu::sqc2(p.addr, vf4);
    vu::set(4, vf4);
    vu::set(5, vf5);

    age = field<float>(p, 0x38);
    // the colour keyframes
    {
        const int32_t index = searchKeyframe(d, 0x90, 0x74, age);
        const int32_t count = field<int16_t>(d, 0x90);
        if (index == count)
        {
            const __m128i copy = ::ga2::load128(d.addr + static_cast<uint32_t>(index) * 16u);
            ::ga2::setGpr128(25, copy);
            ::ga2::store128(p.addr + 0x20u, copy);
        }
        else
        {
            const uint32_t idx = static_cast<uint32_t>(index);
            const float tLow = *gptr<float>(d.addr + 0x6cu + idx * 4u);
            const float tHigh = *gptr<float>(d.addr + 0x70u + idx * 4u);
            float f1 = age - tLow;
            const float f0 = tHigh - tLow;
            f1 = ::ga2::fdivS(f1, f0);
            vf4 = vu::lqc2(d.addr + idx * 16u + 0x10u);
            vf5 = vu::lqc2(d.addr + idx * 16u);
            vu::Vec vf6 = t::mfc1Qmtc2(8, f1);
            vu::Vec vf7 = vu::reg(7);
            vf7 = vu::add<vu::X>(vf7, vu::reg(0), vu::bc<3>(vu::reg(0)));
            vu::Vec vf8 = vu::reg(8);
            vf8 = vu::sub<vu::X>(vf8, vf7, vf6);
            vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf6));
            vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf5, vu::bc<0>(vf8));
            vu::sqc2(p.addr + 0x20u, vf9);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::set(6, vf6);
            vu::set(7, vf7);
            vu::set(8, vf8);
            vu::set(9, vf9);
            vu::setAcc(acc);
        }
    }
    // the size keyframes
    {
        const int32_t index = searchKeyframe(d, 0x92, 0x84, age);
        const int32_t count = field<int16_t>(d, 0x92);
        if (index == count)
        {
            const uint32_t base = d.addr + static_cast<uint32_t>(index) * 8u;
            field<float>(p, 0x30) = *gptr<float>(base + 0x48u);
            field<float>(p, 0x34) = *gptr<float>(base + 0x4cu);
        }
        else
        {
            const uint32_t idx = static_cast<uint32_t>(index);
            const float tLow = *gptr<float>(d.addr + 0x7cu + idx * 4u);
            const float tHigh = *gptr<float>(d.addr + 0x80u + idx * 4u);
            const uint32_t base = d.addr + idx * 8u;
            float f2 = age - tLow;
            const float f3 = tHigh - tLow;
            f2 = ::ga2::fdivS(f2, f3);
            const float f4 = floatFromBits(0x3F800000u) - f2;
            const float f1 = *gptr<float>(base + 0x48u);
            const float f0 = *gptr<float>(base + 0x50u);
            field<float>(p, 0x30) = f0 * f2 + f1 * f4;
            const float g1 = *gptr<float>(base + 0x54u);
            const float g0 = *gptr<float>(base + 0x4cu);
            field<float>(p, 0x34) = g1 * f2 + g0 * f4;
        }
    }
    return 1;
}
GA2_END_DISC_NS
