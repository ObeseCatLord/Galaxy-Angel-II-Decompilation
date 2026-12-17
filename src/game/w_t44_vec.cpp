// Wave t44, game: a look-at matrix builder (VU0 macro mode).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t44.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::gptr;

    float laneOf(vu::Vec v, int i)
    {
        float r[4];
        _mm_storeu_ps(r, v);
        return r[i];
    }

    // vmul.xyz vd, vs, vt; vaddy.x; vaddz.x: the dot product of the xyz lanes in x (w, y, z of vd keep the products)
    vu::Vec dotXyz(vu::Vec vs, vu::Vec vt)
    {
        vu::Vec p = vu::mul<vu::XYZ>(vs, vs, vt);
        p = vu::add<vu::X>(p, p, vu::bc<vu::y>(p));
        return vu::add<vu::X>(p, p, vu::bc<vu::z>(p));
    }
}

// orig zettai 0x1acce0, mugen-1 0x1bc418, mugen-2 0x1ae780, eigou-1 0x1c1e80, eigou-2 0x1bcfb0; cluster C02752
// The look-at matrix of Common_LookAtMatrix_C00076 with the arguments shifted by one register (a0 unused, a1 = out, a2 = eye,
// a3 = target, t0 = up): forward = normalise(target - eye) goes to the third lane of each row, right = normalise(forward x up)
// negated to the first, up' = right x forward to the second, and the fourth row holds right . eye, -(up' . eye), -(forward . eye)
// and 1.0 (the other w lanes are 0). The eye vector is read again after every group of stores, as the listing does.
void Game_LookAtMatrixShifted_C02752(uint64_t unk_a0, gptr<void> out, gptr<const void> eye, gptr<const void> target, gptr<const void> up)
{
    (void)unk_a0;
    // forward = normalise(target - eye)
    vu::Vec vf4 = vu::lqc2(target.addr);
    vu::Vec vf5 = vu::lqc2(eye.addr);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::Vec vf6 = vu::reg(6);
    vf5 = t35vu::squaredLength(vf5, vf4);
    const vu::Vec forward = t35vu::normalise(vf4, vf5, vf6);

    // right = normalise(forward x up)
    vf4 = forward;
    vf5 = vu::lqc2(up.addr);
    vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
    vf4 = vu::opmsub(vf4, acc, vf5, vf4);
    vf5 = t35vu::squaredLength(vf5, vf4);
    const vu::Vec right = t35vu::normalise(vf4, vf5, vf6);

    // up' = right x forward
    vf4 = right;
    vf5 = forward;
    acc = vu::opmula(acc, vf4, vf5);
    vf4 = vu::opmsub(vf4, acc, vf5, vf4);
    const vu::Vec newUp = vf4;

    field<float>(out, 0x00) = -laneOf(right, 0);
    field<float>(out, 0x10) = -laneOf(right, 1);
    field<float>(out, 0x20) = -laneOf(right, 2);

    vf4 = right;
    vf5 = vu::lqc2(eye.addr);
    vf4 = dotXyz(vf4, vf5);
    float f0 = vu::lane<vu::x>(vf4);
    field<float>(out, 0x30) = f0;
    field<float>(out, 0x04) = laneOf(newUp, 0);
    field<float>(out, 0x14) = laneOf(newUp, 1);
    field<float>(out, 0x24) = laneOf(newUp, 2);

    vf4 = newUp;
    vf5 = vu::lqc2(eye.addr);
    vf4 = dotXyz(vf4, vf5);
    f0 = -vu::lane<vu::x>(vf4);
    field<float>(out, 0x08) = laneOf(forward, 0);
    field<float>(out, 0x34) = f0;
    field<float>(out, 0x18) = laneOf(forward, 1);
    field<float>(out, 0x28) = laneOf(forward, 2);

    vf4 = forward;
    vf5 = vu::lqc2(eye.addr);
    vf4 = dotXyz(vf4, vf5);
    f0 = -vu::lane<vu::x>(vf4);
    field<uint32_t>(out, 0x0c) = 0u;
    field<float>(out, 0x3c) = 1.0f; // lui at,0x3f80
    field<uint32_t>(out, 0x1c) = 0u;
    field<float>(out, 0x38) = f0;
    field<uint32_t>(out, 0x2c) = 0u;

    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::setAcc(acc);
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x1ba988, eigou-1 0x1c03f0, eigou-2 0x1bb520; cluster C02723
// Turns the angles of the object (+0x198 += dt * +0x1a0, +0x19c += dt * +0x1a4 wrapped into [-pi, pi], +0x15c += dt * +0x1a8), rotates
// the vector (0, 0, -+0x15c) by Rx(+0x198) * Ry(+0x19c) (identity matrix at a frame local, sceVu0RotMatrix with the rotation
// (+0x198, +0x19c, 0)) and stores it plus the position at +0x190 of the global object (copied to +0x1c0) at +0 (a quadword);
// the quadword at +0x1b0 is vf0 with its word +0x1b4 set to 1.0.
void Game_UpdateOrbitPosition_C02723(float dt, gptr<void> self)
{
    const float pi = ::ga2::floatFromBits(0x40490FDAu);
    const float twoPi = ::ga2::floatFromBits(0x40C90FDAu);
    float f1 = field<float>(self, 0x1A4);
    float f4 = field<float>(self, 0x19C);
    f1 = f1 * dt;
    float f0 = field<float>(self, 0x1A0);
    float f2 = field<float>(self, 0x198);
    f0 = f0 * dt;
    f4 = f4 + f1;
    f2 = f2 + f0;
    const bool above = pi < f4;
    field<float>(self, 0x19C) = f4;
    field<float>(self, 0x198) = f2;
    if (above)
    {
        f0 = f4 - twoPi;
        field<float>(self, 0x19C) = f0;
    }
    float f3 = field<float>(self, 0x19C);
    if (f3 < -pi)
    {
        f0 = f3 + twoPi;
        field<float>(self, 0x19C) = f0;
        f3 = f0;
    }
    f1 = field<float>(self, 0x1A8);
    f0 = field<float>(self, 0x15C);
    ::ga2::GuestFrame frame(0x60);
    const uint32_t sp = frame.addr();
    const uint32_t matrix = sp + 0x20u;
    f1 = f1 * dt;
    f2 = field<float>(self, 0x198);
    const float f20 = 0.0f; // mtc1 zero
    field<float>(gptr<void>(sp), 0x14) = f3;
    f0 = f0 + f1;
    field<float>(self, 0x15C) = f0;
    field<float>(gptr<void>(sp), 0x10) = f2;
    const uint32_t global = field<uint32_t>(gptr<void>(kData_Ptr_Orbit_C02723), 0);
    field<float>(gptr<void>(sp), 0x1C) = f20;
    field<float>(gptr<void>(sp), 0x18) = f20;
    t35vu::makeIdentity(matrix);
    sceVu0RotMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(sp + 0x10u));
    f0 = field<float>(self, 0x15C);
    field<float>(gptr<void>(sp), 0) = f20;
    f0 = -f0;
    field<float>(gptr<void>(sp), 0xC) = f20;
    field<float>(gptr<void>(sp), 4) = f20;
    field<float>(gptr<void>(sp), 8) = f0;
    t35vu::multiplyRows(sp, matrix, sp, 1);
    const uint32_t source = global + 0x190u;
    const uint32_t copy = self.addr + 0x1C0u;
    ::ga2::store128(copy, ::ga2::load128(source));
    vu::Vec vf4 = vu::lqc2(sp);
    const vu::Vec vf5 = vu::lqc2(copy);
    vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(self.addr, vf4);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::sqc2(self.addr + 0x1B0u, vu::reg(0));
    field<float>(self, 0x1B4) = 1.0f; // lui at,0x3f80
}
#endif
GA2_END_DISC_NS
