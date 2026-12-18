// Wave t89, common: the three-way variant of the six-plane test (C00072, Common_TestSixPlanes, is the two-way one).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::gptr;
using vu0::Vec;
using vu0::X;
using vu0::XYZW;
using vu0::bc;
using vu0::lqc2;

// orig zettai 0x00104778, mugen-1 0x001047d8, mugen-2 0x00104800, eigou-1 0x001047d8, eigou-2 0x001047d8; cluster C00073
// descriptive name: classifies the vector at vec against six four-float planes (stride 0x10 from planes) with the dot product
// in VU0 order (x, then + y, + z, + w): 0 as soon as a dot product is above `limit` (c.lt.s limit, dot), 1 as soon as one is not
// below -limit (c.le.s -limit, dot), else 2 once all six planes passed neither test. vf4 / vf5 hold the last plane's values.
int32_t Common_ClassifyAgainstSixPlanes_C00073(gptr<float> planes, gptr<float> vec, float limit)
{
    uint32_t a0 = planes.addr;
    Vec vf4, vf5;
    int32_t v0 = 0;
    int32_t a2 = 0;
    for (;;)
    {
        vf4 = lqc2(vec.addr);
        vf5 = lqc2(a0);
        vf4 = vu0::mul<XYZW>(vf4, vf4, vf5);
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::y>(vf4));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::z>(vf4));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::w>(vf4));
        const float f1 = vu0::lane<vu0::x>(vf4);
        v0 = 0;
        a2 = a2 + 1;
        a0 += 0x10u;
        if (limit < f1)
            break;
        const float f0 = -limit; // neg.s
        v0 = 1;
        if (f0 <= f1)
            break;
        v0 = 2;
        if (!(a2 < 6))
            break;
    }
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    return v0;
}
GA2_END_DISC_NS
