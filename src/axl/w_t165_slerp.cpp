// Wave t165, axl: the spherical interpolation of two quaternions (VU0 macro mode, sines evaluated inline the way
// Axl_Sin does). The five discs differ only in the address of the sine coefficients.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/bits.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // an angle outside [-pi/2, pi/2] loses whole turns (truncated quotient), is folded once more past 3 pi/2 and is then
    // reflected into the range
    float reduceToHalfPi(float x)
    {
        const float halfPi = floatFromBits(0x3fc90fdau);
        const float twoPi = floatFromBits(0x40c90fdau);
        if (halfPi < x)
        {
            const float k = static_cast<float>(::ga2::cvtWS(::ga2::fdivS(x, twoPi)));
            x = x - k * twoPi;
            if (floatFromBits(0x4096cbe3u) < x)
                x = x - twoPi;
            if (halfPi < x)
                x = floatFromBits(0x40490fdau) - x;
            return x;
        }
        const float negHalfPi = floatFromBits(0xbfc90fdau);
        if (x < negHalfPi)
        {
            const float k = static_cast<float>(::ga2::cvtWS(::ga2::fdivS(x, twoPi)));
            x = x - k * twoPi;
            if (x < floatFromBits(0xc096cbe3u))
                x = x + twoPi;
            if (x < negHalfPi)
                x = floatFromBits(0xc0490fdau) - x;
        }
        return x;
    }

    // mfc1 $t0, $fN; qmtc2 $t0, $vf6 .. qmfc2 $t0, $vf4: sin(t) = t + c.w t^3 + c.z t^5 + c.y t^7 + c.x t^9 in vf4.x
    float sine(float t)
    {
        vu::Vec vf4 = vu::reg(4);
        vu::Vec vf6 = t35vu::mfc1Qmtc2(8, t);
        const vu::Vec vf5 = vu::lqc2(kData_AxlSinCoefs);
        vf6 = vu::mr32<vu::W>(vf6, vf6);
        vf4 = vu::add<vu::X>(vf4, vu::reg(0), vu::bc<vu::x>(vf6));
        vf6 = vu::mul<vu::X>(vf6, vf6, vf6);
        vu::Vec vf7 = vu::mul<vu::XYZW>(vu::reg(7), vf5, vu::bc<vu::w>(vf6));
        vf7 = vu::mul<vu::XYZW>(vf7, vf7, vu::bc<vu::x>(vf6));
        vf7 = vu::mul<vu::XYZ>(vf7, vf7, vu::bc<vu::x>(vf6));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::w>(vf7));
        vf7 = vu::mul<vu::XY>(vf7, vf7, vu::bc<vu::x>(vf6));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::z>(vf7));
        vf7 = vu::mul<vu::X>(vf7, vf7, vu::bc<vu::x>(vf6));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::y>(vf7));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::x>(vf7));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        ::ga2::setGpr128(8, vu::qmfc2(vf4));
        return vu::lane<vu::x>(vf4);
    }
}

// orig zettai 0x00234180, mugen-1 0x0024dbe0, mugen-2 0x00235c30, eigou-1 0x0025a8e0, eigou-2 0x0024ec50; cluster C04807
// descriptive name: out = the normalised interpolation at `t` from the quaternion q0 towards q1 (the short way: q1 is
// negated when the dot product is negative). The weights are sin((1 - t) a) / sin a and sin(t a) / sin a with a = acos(dot);
// 1 - t and t when the dot product is not in [-1, 1) or sin a is 0. Frame 0x70: the working quaternion +0, the squares
// +0x10, s0 +0x20, s1 +0x28, s2 +0x30, s3 +0x38, s4 +0x40, ra +0x48, f20 +0x50, f21 +0x58, f22 +0x60.
void Axl_QuatSlerp_C04807(gptr<float> out, gptr<float> q0, gptr<float> q1, float t)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    const gptr<float> work(sp);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x40, w114::kS4);
    ::ga2::store<float>(sp + 0x58u, ::ga2::g_env.ctx->f[21]);
    ::ga2::store<float>(sp + 0x50u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x48, w114::kRa);
    ::ga2::store<float>(sp + 0x60u, ::ga2::g_env.ctx->f[22]);

    Vu0_MulVector(work, q0, q1);
    float dot = at<float>(sp) + at<float>(sp + 4u);
    dot = dot + at<float>(sp + 8u);
    dot = dot + at<float>(sp + 0xcu);
    if (dot < 0.0f)
    {
        dot = -dot;
        Vu0_ScaleVector(work, q1, floatFromBits(0xbf800000u));
    }
    else
        Vu0_CopyVector(work, q1);

    const float one = floatFromBits(0x3f800000u);
    float weight0 = 0.0f, weight1 = 0.0f;
    bool linear = true;
    if (floatFromBits(0xbf800000u) <= dot && dot < one)
    {
        const float angle = Libc_acosf_C05483(dot);
        const float sinAngle = sine(reduceToHalfPi(angle));
        uint64_t wide = Libgcc_extendsfdf2(sinAngle);
        if (Libgcc_cmpdf2(wide, 0u) < 0)
            wide = Libgcc_subdf3(0u, wide);
        if (Libgcc_cmpdf2(wide, 0u) > 0)
        {
            linear = false;
            const float first = (one - t) * angle;
            const float sinFirst = sine(reduceToHalfPi(first));
            const float second = t * angle;
            weight0 = ::ga2::fdivS(sinFirst, sinAngle);
            weight1 = ::ga2::fdivS(sine(reduceToHalfPi(second)), sinAngle);
        }
    }
    if (linear)
    {
        weight1 = t;
        weight0 = one - t;
    }
    Vu0_ScaleVector(out, q0, weight0);
    Vu0_ScaleVector(work, work, weight1);
    Vu0_AddVector(out, out, work);

    {
        vu::Vec vf4 = vu::lqc2(out.addr);
        const vu::Vec vf5 = vu::lqc2(out.addr);
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vf5);
        vu::sqc2(sp + 0x10u, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
    }
    float sum = at<float>(sp + 0x10u) + at<float>(sp + 0x14u);
    sum = sum + at<float>(sp + 0x18u);
    sum = sum + at<float>(sp + 0x1cu);
    const float length = sqrtf(fabsf(sum)); // sqrt.s ("c1 0x4"), FPU_SQRT_S
    {
        vu::Vec vf4 = vu::lqc2(out.addr);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(8, length);
        vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0)), vu::lane<vu::x>(vf5)));
        vf4 = vu::mulq<vu::XYZW>(vf4, vf4, vu::q());
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(out.addr, vf4);
    }
}
GA2_END_DISC_NS
