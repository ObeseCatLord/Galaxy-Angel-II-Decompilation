#pragma once
// Wave t35: the VU0 macro sequences several game routines share (squared length into x, vsqrt / vaddq / vdiv / vmulq
// normalisation), written once as the original issues them.
#include "ga2/ee.h"
#include "ga2/vu0.h"

namespace t35vu
{
    namespace vu = ::ga2::vu0;

    // vmul.xyz vf5, vf4, vf4; vaddy.x vf5, vf5, vf5y; vaddz.x vf5, vf5, vf5z (vf5 is the old destination value)
    inline vu::Vec squaredLength(vu::Vec vf5, vu::Vec vf4)
    {
        vf5 = vu::mul<vu::XYZ>(vf5, vf4, vf4);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        return vf5;
    }

    // vsqrt Q, vf5x; vwaitq; vaddq.x vf5, vf0, Q; vdiv Q, vf0w, vf5x; vsub.xyzw vf6, vf0, vf0; vwaitq; vmulq.xyz vf6, vf4, Q
    // Leaves vf5 (x = the length), vf6 (xyz = vf4 / length, w = 0) and Q (= 1 / length); returns vf6.
    inline vu::Vec normalise(vu::Vec vf4, vu::Vec &vf5, vu::Vec &vf6)
    {
        const float len = vu::sqrt(vu::lane<vu::x>(vf5));
        vu::setQ(len);
        vf5 = vu::addq<vu::X>(vf5, vu::reg(0), vu::q());
        const float inv = vu::div(vu::lane<vu::w>(vu::reg(0)), vu::lane<vu::x>(vf5));
        vf6 = vu::sub<vu::XYZW>(vf6, vu::reg(0), vu::reg(0));
        vu::setQ(inv);
        vf6 = vu::mulq<vu::XYZ>(vf6, vf4, vu::q());
        return vf6;
    }

    // mfc1 $gpr, $fN: the low 64 bits of the register become the sign-extended word, the upper half stays
    inline void setGprLow(unsigned reg, uint32_t bits)
    {
        const __m128i old = ::ga2::gpr128(reg);
        ::ga2::setGpr128(reg, _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(bits))),
                                               _mm_unpackhi_epi64(old, old)));
    }

    // mfc1 $gpr, $fN; qmtc2.ni $gpr, $vfM: the vector (upper lanes from the register) and the register left as the original does
    inline vu::Vec mfc1Qmtc2(unsigned reg, float f)
    {
        const vu::Vec v = vu::qmtc2AfterMfc1(f, reg);
        setGprLow(reg, vu::bits(f));
        return v;
    }

    // vsub.xyzw vf4, vf0, vf0; vadd.w vf4, vf4, vf0; vmr32 vf5 .. vf7; sqc2 vf4 .. vf7 at +0x30 .. +0x0: the identity matrix
    // (the registers vf4 .. vf7 keep its rows)
    inline void makeIdentity(uint32_t address)
    {
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vu::reg(0), vu::reg(0));
        vf4 = vu::add<vu::W>(vf4, vf4, vu::reg(0));
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(address + 0x30u, vf4);
        vu::sqc2(address + 0x20u, vf5);
        vu::sqc2(address + 0x10u, vf6);
        vu::sqc2(address + 0x00u, vf7);
    }

    // The row-vector times matrix products of the original: vf4 .. vf7 = the rows at `matrix`; for every row k = 0 .. rows - 1:
    // vf8 = the row k at `source`; vmulax / vmadday / vmaddaz / vmaddw give vf9 = the product, stored at `destination` + 16 k.
    // Leaves vf4 .. vf9 and ACC in the registers.
    inline void multiplyRows(uint32_t source, uint32_t matrix, uint32_t destination, unsigned rows)
    {
        const vu::Vec vf4 = vu::lqc2(matrix + 0x00u);
        const vu::Vec vf5 = vu::lqc2(matrix + 0x10u);
        const vu::Vec vf6 = vu::lqc2(matrix + 0x20u);
        const vu::Vec vf7 = vu::lqc2(matrix + 0x30u);
        vu::Vec vf8 = vu::reg(8);
        vu::Vec vf9 = vu::reg(9);
        vu::Vec acc = vu::acc();
        for (unsigned row = 0; row < rows; ++row)
        {
            vf8 = vu::lqc2(source + 0x10u * row);
            acc = vu::mula<vu::XYZW>(acc, vf4, vu::bc<0>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
            vf9 = vu::madd<vu::XYZW>(vf9, acc, vf7, vu::bc<3>(vf8));
            vu::sqc2(destination + 0x10u * row, vf9);
        }
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
    }
}
