// t230: the angle between an axis and the direction from one point to another (two copies in the program). Names are
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    namespace vu = ::ga2::vu0;

    // cfc2.ni t9, Q
    void lengthToT9_230(vu::Vec v)
    {
        vu::Vec sum = vu::mul<vu::XYZ>(v, v, v);
        sum = vu::add<vu::X>(sum, sum, vu::bc<1>(sum));
        sum = vu::add<vu::X>(sum, sum, vu::bc<2>(sum));
        vu::set(4, sum);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(sum)));
        const uint64_t high = static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(::ga2::gpr128(25), ::ga2::gpr128(25))));
        ::ga2::setGpr128(25, _mm_set_epi64x(static_cast<int64_t>(high),
                                            static_cast<int64_t>(static_cast<int32_t>(vu::bits(vu::q())))));
    }

    // Frame 0x20: the difference quadword +0, ra +0x10. 0 when either length is not above zero.
    float angleBetween230(uint32_t axis, uint32_t from, uint32_t to)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t sp = frame.addr();
        vu::Vec vf4 = vu::lqc2(to);
        const vu::Vec vf5 = vu::lqc2(from);
        vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
        vu::set(5, vf5);
        vu::sqc2(sp, vf4);
        lengthToT9_230(vu::lqc2(axis));
        const float axisLength = vu::q();
        lengthToT9_230(vu::lqc2(sp));
        const float toLength = vu::q();
        if (!(0.0f < axisLength) || !(0.0f < toLength))
            return 0.0f;
        const vu::Vec difference = vu::lqc2(sp);
        vf4 = vu::mul<vu::XYZ>(vu::lqc2(axis), vu::lqc2(axis), difference);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, difference);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        const float one = ::ga2::floatFromBits(0x3f800000u), minusOne = ::ga2::floatFromBits(0xbf800000u);
        const float ratio = ::ga2::fdivS(vu::lane<vu::x>(vf4), axisLength * toLength);
        float cosine = one;
        if (ratio < one)
        {
            if (ratio < minusOne)
                cosine = minusOne;
            else
                cosine = ratio;
        }
        return Libc_acosf_C05483(cosine);
    }
}

// orig mugen-1 0x001d0668, eigou-1 0x001d7db0, eigou-2 0x001d1200; cluster C03075
// Descriptive name. The angle between `axis` and `to - from` (xyz), 0 when one of them has no length.
// The two words after the return (`jr ra; addiu v0, zero, 1`) are a routine of their own inside the range.
float Game_AngleToPoint_C03075(gptr<float> axis, gptr<float> from, gptr<float> to)
{
    return angleBetween230(axis.addr, from.addr, to.addr);
}

// orig mugen-1 0x001d96a8, eigou-1 0x001e0fd8, eigou-2 0x001da240; cluster C03136
// Descriptive name. The same code as C03075 at another address.
float Game_AngleToPoint_C03136(gptr<float> axis, gptr<float> from, gptr<float> to)
{
    return angleBetween230(axis.addr, from.addr, to.addr);
}
GA2_END_DISC_NS
#endif
