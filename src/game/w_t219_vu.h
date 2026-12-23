// t219: the VU0 steps shared by the model draws: the identity matrix and a matrix applied row by row, leaving the VU0
// registers as the original does.
#pragma once
#include "ga2gen.h"

#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w219
{
    constexpr unsigned kXyzw = 0xfu;

    // The matrix at `matrix` becomes the identity (vf4..vf7 are left holding its rows).
    inline void identity(uint32_t matrix)
    {
        namespace vu0 = ::ga2::vu0;
        vu0::Vec vf4 = vu0::sub<kXyzw>(vu0::reg(4), vu0::reg(0), vu0::reg(0));
        vf4 = vu0::add<vu0::W>(vf4, vf4, vu0::reg(0));
        const vu0::Vec vf5 = vu0::mr32<kXyzw>(vu0::reg(5), vf4);
        const vu0::Vec vf6 = vu0::mr32<kXyzw>(vu0::reg(6), vf5);
        const vu0::Vec vf7 = vu0::mr32<kXyzw>(vu0::reg(7), vf6);
        vu0::sqc2(matrix + 0x30u, vf4);
        vu0::sqc2(matrix + 0x20u, vf5);
        vu0::sqc2(matrix + 0x10u, vf6);
        vu0::sqc2(matrix, vf7);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
    }

    // Each row of the four at `rows` goes through the matrix at `matrix` (loaded first) and is written to `out`, a row
    // at a time.
    inline void transformRows(uint32_t matrix, uint32_t rows, uint32_t out)
    {
        namespace vu0 = ::ga2::vu0;
        const vu0::Vec vf4 = vu0::lqc2(matrix), vf5 = vu0::lqc2(matrix + 0x10u), vf6 = vu0::lqc2(matrix + 0x20u),
                       vf7 = vu0::lqc2(matrix + 0x30u);
        vu0::Vec acc = vu0::acc();
        vu0::Vec vf8 = vu0::reg(8), vf9 = vu0::reg(9);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            vf8 = vu0::lqc2(rows + 0x10u * row);
            acc = vu0::mula<kXyzw>(acc, vf4, vu0::bc<vu0::x>(vf8));
            acc = vu0::madda<kXyzw>(acc, vf5, vu0::bc<vu0::y>(vf8));
            acc = vu0::madda<kXyzw>(acc, vf6, vu0::bc<vu0::z>(vf8));
            vf9 = vu0::madd<kXyzw>(vf9, acc, vf7, vu0::bc<vu0::w>(vf8));
            vu0::sqc2(out + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
    }

    // lq x4, sq x4: a 64-byte block, all read before the first write.
    inline void copyQuads4(uint32_t to, uint32_t from)
    {
        const __m128i a = ::ga2::vu0::qmfc2(::ga2::vu0::lqc2(from)), b = ::ga2::vu0::qmfc2(::ga2::vu0::lqc2(from + 0x10u));
        const __m128i c = ::ga2::vu0::qmfc2(::ga2::vu0::lqc2(from + 0x20u)), d = ::ga2::vu0::qmfc2(::ga2::vu0::lqc2(from + 0x30u));
        ::ga2::vu0::sqc2(to, ::ga2::vu0::qmtc2(a));
        ::ga2::vu0::sqc2(to + 0x10u, ::ga2::vu0::qmtc2(b));
        ::ga2::vu0::sqc2(to + 0x20u, ::ga2::vu0::qmtc2(c));
        ::ga2::vu0::sqc2(to + 0x30u, ::ga2::vu0::qmtc2(d));
    }
}
GA2_END_DISC_NS
