// Wave t64: the plane crossing and screen projection test that C01652 (w_t64_probe.cpp) and C06806 (w_t64_probe2.cpp) share. Included
// inside GA2_BEGIN_DISC_NS by those files only.
#pragma once

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

namespace w64
{
    namespace vu0 = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using vu0::Vec;
    using vu0::XYZW;

    // vmul.xyzw, then vaddy.x, vaddz.x, vaddw.x: the sum in lane x, as the listings build it in vf4 (vf5 is the second operand).
    inline float dot4(Vec a, Vec b)
    {
        Vec vf4 = vu0::mul<XYZW>(vu0::reg(4), a, b);
        vf4 = vu0::add<vu0::X>(vf4, vf4, vu0::bc<1>(vf4));
        vf4 = vu0::add<vu0::X>(vf4, vf4, vu0::bc<2>(vf4));
        vf4 = vu0::add<vu0::X>(vf4, vf4, vu0::bc<3>(vf4));
        vu0::set(4, vf4);
        vu0::set(5, b);
        return vu0::lane<0>(vf4);
    }

    // The probe (the segment p0 = probe + 0, p1 = probe + 0x10) against the plane vector at self + axisOff: with d = p1 - p0 (all four
    // lanes, kept at sp + 0x10) and t = -(p0 . n) / (d . n) the crossing point d * t + p0 (xyz, 1.0 as w at sp + 0x2c) is projected by
    // the 4 x 4 matrix Game_FieldAddr4C0(holder) names (vmulax / vmadday / vmaddaz / vmaddw, result at sp + 0x30), and must lie on the
    // 640 x 480 screen (x / w - 2048 + 320 in 0..639, y / w - 2048 + 240 in 0..479). False when d . n or w is zero, t is outside 0..1
    // or the point is off screen. On a hit the probe gets the slot word +0x168 at hitOff, 1.0 at oneOff and the point at pointOff.
    inline bool probeCrossingHit(gptr<void> self, gptr<void> probe, gptr<void> sp, gptr<void> holder, gptr<void> slot, uint32_t axisOff,
                                 uint32_t hitOff, uint32_t oneOff, uint32_t pointOff)
    {
        const float zero = floatFromBits(0u);
        const float one = floatFromBits(0x3F800000u);
        const uint32_t axis = self.addr + axisOff;
        const Vec p1 = vu0::lqc2(probe.addr + 0x10u);
        const Vec p0 = vu0::lqc2(probe.addr);
        const Vec d = vu0::sub<XYZW>(vu0::reg(4), p1, p0);
        vu0::set(4, d);
        vu0::set(5, p0);
        vu0::sqc2(sp.addr + 0x10u, d);
        const float f0 = dot4(vu0::lqc2(probe.addr), vu0::lqc2(axis));
        const float f1 = dot4(vu0::lqc2(sp.addr + 0x10u), vu0::lqc2(axis));
        if (f1 == zero)
            return false;
        const float t = ::ga2::fdivS(-f0, f1);
        if (!(zero <= t))
            return false;
        if (!(t <= one))
            return false;
        const float px = field<float>(sp, 0x10) * t + field<float>(probe, 0);
        const float py = field<float>(sp, 0x14) * t + field<float>(probe, 4);
        const float pz = field<float>(sp, 0x18) * t + field<float>(probe, 8);
        field<float>(sp, 0x2C) = one;
        field<float>(sp, 0x20) = px;
        field<float>(sp, 0x24) = py;
        field<float>(sp, 0x28) = pz;
        const gptr<void> matrix = Game_FieldAddr4C0(holder);
        const Vec vf4 = vu0::lqc2(matrix.addr);
        const Vec vf5 = vu0::lqc2(matrix.addr + 0x10u);
        const Vec vf6 = vu0::lqc2(matrix.addr + 0x20u);
        const Vec vf7 = vu0::lqc2(matrix.addr + 0x30u);
        const Vec vf8 = vu0::lqc2(sp.addr + 0x20u);
        Vec acc = vu0::mula<XYZW>(vu0::acc(), vf4, vu0::bc<0>(vf8));
        acc = vu0::madda<XYZW>(acc, vf5, vu0::bc<1>(vf8));
        acc = vu0::madda<XYZW>(acc, vf6, vu0::bc<2>(vf8));
        const Vec vf9 = vu0::madd<XYZW>(vu0::reg(9), acc, vf7, vu0::bc<3>(vf8));
        vu0::setAcc(acc);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::sqc2(sp.addr + 0x30u, vf9);
        const float w = field<float>(sp, 0x3C);
        if (w == zero)
            return false;
        const float sx = ::ga2::fdivS(field<float>(sp, 0x30), w);
        const float sy = ::ga2::fdivS(field<float>(sp, 0x34), w);
        const float f2048 = floatFromBits(0x45000000u);
        const float x = (sx - f2048) + floatFromBits(0x43A00000u); // 320.0
        const float y = (sy - f2048) + floatFromBits(0x43700000u); // 240.0
        if (!(zero <= x))
            return false;
        if (!(x <= floatFromBits(0x441FC000u))) // 639.0
            return false;
        if (!(zero <= y))
            return false;
        if (!(y <= floatFromBits(0x43EF8000u))) // 479.0
            return false;
        field<uint32_t>(probe, hitOff) = field<uint32_t>(slot, 0x168);
        field<float>(probe, oneOff) = one;
        field<float>(probe, pointOff) = px;
        field<float>(probe, pointOff + 4u) = py;
        field<float>(probe, pointOff + 8u) = pz;
        return true;
    }
}
