// Wave t35, game: random rotation of a model matrix (cluster C02239).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00193cd0, eigou-1 0x00199370, eigou-2 0x00194830; cluster C02239
// descriptive name: out = a random rotation of the matrix in. A copy of in with the translation row cleared is rotated twice
// by quaternion matrices (Axl_AxisAngleToQuat / Axl_QuatToMatrix): first by an angle of pi * (random / 2147483520.0) about the third
// row, then about the first row of the result by the angle prev + (range * (random / 2147483520.0) - prev); the rows 0 .. 2 of
// the result are normalised (vsqrt, w becomes 0) and the translation row of in is copied to row 3 of out. The randoms are
// Rng_NextGlobal words taken as signed integers. Returns that second angle. vf4 .. vf9, Q, ACC, $t0 .. $t3 and $t9 are left as
// the original leaves them.
float Game_RandomRotateMatrix_C02239(float range, float prev, gptr<void> out, gptr<void> in)
{
    namespace t = t35vu;
    ::ga2::GuestFrame frame(0xd0);
    const uint32_t sp = frame.addr();
    const uint32_t quat = sp, w = sp + 0x10u, rot = sp + 0x50u;
    // the copy of in (lq / sq) with the translation row replaced by vf0
    for (unsigned row = 0; row < 4; ++row)
    {
        const __m128i v = ::ga2::load128(in.addr + 0x10u * row);
        ::ga2::setGpr128(8 + row, v);
        ::ga2::store128(w + 0x10u * row, v);
    }
    vu::sqc2(sp + 0x40u, vu::reg(0));
    t::makeIdentity(rot);
    const float twoPow31 = floatFromBits(0x4EFFFFFFu);
    const float pi = floatFromBits(0x40490FDAu);
    float f0 = static_cast<float>(static_cast<int32_t>(Rng_NextGlobal()));
    f0 = ::ga2::fdivS(f0, twoPow31);
    Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(sp + 0x30u), f0 * pi);
    Axl_QuatToMatrix(gptr<float>(rot), gptr<float>(quat));
    t::multiplyRows(w, rot, w, 4);
    f0 = static_cast<float>(static_cast<int32_t>(Rng_NextGlobal()));
    f0 = ::ga2::fdivS(f0, twoPow31);
    float f20 = f0 * range;
    f20 = f20 - prev;
    const float f21 = prev + f20;
    Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(w), f21);
    Axl_QuatToMatrix(gptr<float>(rot), gptr<float>(quat));
    t::multiplyRows(w, rot, out.addr, 4);
    // the first three rows of out are made unit length
    vu::Vec vf5 = vu::reg(5);
    vu::Vec vf6 = vu::reg(6);
    vu::Vec vf4 = vu::reg(4);
    for (unsigned row = 0; row < 3; ++row)
    {
        vf4 = vu::lqc2(out.addr + 0x10u * row);
        vf5 = t::squaredLength(vf5, vf4);
        vf6 = t::normalise(vf4, vf5, vf6);
        vu::sqc2(out.addr + 0x10u * row, vf6);
    }
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    const __m128i translation = ::ga2::load128(in.addr + 0x30u);
    ::ga2::setGpr128(25, translation);
    ::ga2::store128(out.addr + 0x30u, translation);
    return f21;
}
#endif
GA2_END_DISC_NS
