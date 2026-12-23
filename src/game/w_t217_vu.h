// t217: the VU0 4x4 multiply that several of the slice's draws share.
#pragma once
#include "ga2gen.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t217
{
    // lqc2 vf4..vf7 from `matrix` once, then each of the four quadwords at `rows` is multiplied by it in place
    // (vmulax / vmadday / vmaddaz / vmaddw)
    inline void mulRows(uint32_t matrix, uint32_t rows)
    {
        namespace vu = ::ga2::vu0;
        using vu::Vec;
        using vu::XYZW;
        const Vec vf4 = vu::lqc2(matrix + 0x00u);
        const Vec vf5 = vu::lqc2(matrix + 0x10u);
        const Vec vf6 = vu::lqc2(matrix + 0x20u);
        const Vec vf7 = vu::lqc2(matrix + 0x30u);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const Vec vf8 = vu::lqc2(rows + 0x10u * i);
            Vec acc = vu::acc();
            acc = vu::mula<XYZW>(acc, vf4, vu::bc<vu::x>(vf8));
            acc = vu::madda<XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
            acc = vu::madda<XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
            const Vec vf9 = vu::madd<XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
            vu::sqc2(rows + 0x10u * i, vf9);
            vu::set(8, vf8);
            vu::set(9, vf9);
            vu::setAcc(acc);
        }
    }
    // the unit matrix at `at` (16-byte aligned by sqc2), as vsub / vadd.w / vmr32 build it
    inline void storeIdentity(uint32_t at)
    {
        for (uint32_t row = 0; row < 4u; ++row)
            for (uint32_t column = 0; column < 4u; ++column)
                ::ga2::store<float>((at & ~15u) + row * 0x10u + column * 4u, row == column ? 1.0f : 0.0f);
    }
}
GA2_END_DISC_NS
