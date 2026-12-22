// t168, common: spherical interpolation of two quaternions (C00748). The dossier listing goes on with further routines of
// the same gap range (quaternion rotations, a matrix routine); each has its own entry in the program table and is not part
// of this function.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t168.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0012a668, mugen-1 0x0012aee0, mugen-2 0x0012ad28, eigou-1 0x0012b040, eigou-2 0x0012aee0; cluster C00748
// descriptive name: q = q * sin((1 - t) a) / sin(a) + p * sin(t a) / sin(a), with a = acos of the dot product clamped to
// [-1, 1]; nothing is written when |a| compares below the program's double constant. vf4 and vf5 as the original leaves them.
void Common_SlerpQuat_C00748(gptr<float> q, gptr<float> p, float t)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    const float one = ::ga2::floatFromBits(0x3F800000u), minus = ::ga2::floatFromBits(0xBF800000u);
    const float p0 = q[0] * p[0];
    const float p1 = q[1] * p[1];
    const float p3 = q[3] * p[3];
    const float p2 = q[2] * p[2];
    float dot = p0 + p1;
    dot = dot + p2;
    dot = dot + p3;
    if (one < dot)
        dot = one;
    else if (dot < minus)
        dot = minus;
    const float angle = Libc_acosf_C05483(dot);
    const uint64_t wide = Libgcc_extendsfdf2(std::fabs(angle));
    const uint64_t threshold = ::ga2::load<uint64_t>(kData_Double_SlerpThreshold_t168);
    if (Libgcc_cmpdf2(wide, threshold) < 0)
        return;
    const float sine = Libc_sinf(angle);
    float other = one - t;
    const float inverse = ::ga2::fdivS(one, sine);
    other = other * angle;
    float weight = Libc_sinf(other);
    weight = weight * inverse;
    const float along = t * angle;
    q[0] = q[0] * weight;
    q[3] = q[3] * weight;
    q[1] = q[1] * weight;
    q[2] = q[2] * weight;
    float second = Libc_sinf(along);
    second = second * inverse;
    vu0::set(4, vu0::lqc2(p.addr));
    vu0::set(5, vu0::qmtc2AfterMfc1(second, 25)); // mfc1 $t9; qmtc2.ni $t9, $vf5
    vu0::set(4, vu0::mul<vu0::XYZW>(vu0::reg(4), vu0::reg(4), vu0::bc<vu0::x>(vu0::reg(5))));
    vu0::sqc2(sp + 0x10u, vu0::reg(4));
    const uint64_t low = ::ga2::load<uint64_t>(sp + 0x10u);
    const uint64_t high = ::ga2::load<uint64_t>(sp + 0x18u);
    ::ga2::store<uint64_t>(sp, low);
    ::ga2::store<uint64_t>(sp + 8u, high);
    vu0::set(4, vu0::lqc2(q.addr));
    vu0::set(5, vu0::lqc2(sp));
    vu0::set(4, vu0::add<vu0::XYZW>(vu0::reg(4), vu0::reg(4), vu0::reg(5)));
    vu0::sqc2(q.addr, vu0::reg(4));
}
GA2_END_DISC_NS
