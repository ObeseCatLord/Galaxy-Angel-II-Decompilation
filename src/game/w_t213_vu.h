// t213: the VU0 macro sequences shared by the effect draw routines.
#pragma once

#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <bit>
#include <cstdint>

namespace t213vu
{
    namespace vu = ::ga2::vu0;

    // vsub/vadd.w/vmr32 and the four sqc2: the identity matrix at `matrix`.
    inline void identity(uint32_t matrix)
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(matrix + 0x30u, vf4);
        vu::sqc2(matrix + 0x20u, vf5);
        vu::sqc2(matrix + 0x10u, vf6);
        vu::sqc2(matrix, vf7);
    }

    // The matrix at `matrix` (vf4..vf7) applied to `count` vectors at `rows`, one after another, to `out`.
    inline void transform(uint32_t matrix, uint32_t rows, uint32_t out, uint32_t count)
    {
        const vu::Vec vf4 = vu::lqc2(matrix);
        const vu::Vec vf5 = vu::lqc2(matrix + 0x10u);
        const vu::Vec vf6 = vu::lqc2(matrix + 0x20u);
        const vu::Vec vf7 = vu::lqc2(matrix + 0x30u);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        for (uint32_t row = 0; row < count; ++row)
        {
            const vu::Vec vf8 = vu::lqc2(rows + 0x10u * row);
            vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
            const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<3>(vf8));
            vu::set(8, vf8);
            vu::set(9, vf9);
            vu::setAcc(acc);
            vu::sqc2(out + 0x10u * row, vf9);
        }
    }

    // lqc2 vf4; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q, vf4x; cfc2.ni t9, Q: the length of the quadword.
    inline float length(uint32_t address)
    {
        vu::Vec vf4 = vu::lqc2(address);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
        t35vu::setGprLow(25, vu::bits(vu::q()));
        return vu::q();
    }

    // vopmula/vopmsub of the quadwords at `first` and `second` into `destination`.
    inline void cross(uint32_t first, uint32_t second, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(first);
        const vu::Vec vf5 = vu::lqc2(second);
        const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
        vf4 = vu::opmsub(vf4, acc, vf5, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setAcc(acc);
        vu::sqc2(destination, vf4);
    }

    // mfc1 t9 / qmtc2 t9, vf5 / vmulx.xyz / sqc2: the xyz of the quadword at `source` times `factor`, to `destination`.
    inline void scale(uint32_t source, float factor, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = vu::qmtc2AfterMfc1(factor, 25u);
        t35vu::setGprLow(25, vu::bits(factor));
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

    // The fade of an effect: over the last 0.1 of the object's time and over the first 0.1.
    inline float fade(float full, float limit, float time)
    {
        const float span = std::bit_cast<float>(0x3dccccccu);
        const float tail = limit - span;
        if (tail < time)
            return ::ga2::fdivS(time - tail, span) * full;
        if (time < span)
            return ::ga2::fdivS(time, span) * full;
        return full;
    }

    // The xyz of the quadword at `address` scaled to unit length in place (w cleared): the length through vf5 and
    // vaddq, the reciprocal by vdiv.
    inline void normalize(uint32_t address)
    {
        const vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = vu::mul<vu::XYZ>(vu::reg(5), vf4, vf4);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
        const vu::Vec vf0 = vu::reg(0);
        vf5 = vu::addq<vu::X>(vf5, vf0, vu::q());
        vu::setQ(vu::div(vu::lane<vu::w>(vf0), vu::lane<vu::x>(vf5)));
        vu::Vec vf6 = vu::sub<vu::XYZW>(vu::reg(6), vf0, vf0);
        vf6 = vu::mulq<vu::XYZ>(vf6, vf4, vu::q());
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::sqc2(address, vf6);
    }
}
