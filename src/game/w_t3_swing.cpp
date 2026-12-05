// A damped swing of an object's rotation angle (wave t3): the angle (position) is pushed towards half of its target by a fixed
// acceleration, limited, and turned into a rotation matrix through a quaternion. Offsets of the families (A = zettai + mugen-2,
// B = mugen-1 + eigou-2, C = eigou-1) are from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::gptr;
using vu0::Vec;
using vu0::XYZW;

namespace
{
    using ::ga2::field;

    inline float fbits(uint32_t b) { return ::ga2::floatFromBits(b); }
}

// orig zettai 0x0017fa58, mugen-1 0x0018a448, mugen-2 0x001814f8, eigou-1 0x0018fa40, eigou-2 0x0018af68; cluster 2150
// One step of dt seconds. With position p (+0x1bc; +0x1cc on the other discs), target t (+0x1c0, +0x1d0) and velocity v (+0x1c4,
// +0x1d4): nothing happens when |p - t| <= 1e-4 (0x38d1b717). Otherwise the acceleration is +dt when p < t * 0.5, else -dt;
// v += acceleration; step = v * dt; p += step; when |p| > 1.0996 (0x3f8cbe4b) v = v - step * 10; then p is clamped to +-pi/2
// (0x3fc90fda) when |p| exceeds it. When the step crossed zero (p * old p < 0) the velocity is halved and, if its magnitude is
// below 0.1 (0x3dcccccc), p and v are set to 0. Then the rotation matrix at +0x750 (+0x7c0; +0x8b0 on eigou-1) is rebuilt: a
// quaternion identity, the identity rows stored to the matrix by VU0 (as the original does), an axis-angle quaternion of the
// axis at +0x190 (+0x1a0) by p, and its matrix (library functions).
void Game_StepSwingRotation(gptr<void> self, float dt)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kPos = 0x1BC, kTarget = 0x1C0, kVel = 0x1C4, kMat = 0x750, kAxis = 0x190;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t kPos = 0x1CC, kTarget = 0x1D0, kVel = 0x1D4, kMat = 0x8B0, kAxis = 0x1A0;
#else
    constexpr uint32_t kPos = 0x1CC, kTarget = 0x1D0, kVel = 0x1D4, kMat = 0x7C0, kAxis = 0x1A0;
#endif
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the quaternion is at its sp + 0
    const float f2 = field<float>(self, kPos);
    const float f3 = field<float>(self, kTarget);
    const float f4 = f2;
    if (!(fbits(0x38D1B717u) < std::fabs(f2 - f3)))
        return;
    const float zero = 0.0f;
    float f1;
    if (f3 < zero)
    {
        const float f0 = f3 * fbits(0x3F000000u);
        if (!(f2 < f0))
            f1 = fbits(0xBF800000u) * dt;
        else
            f1 = fbits(0x3F800000u) * dt;
    }
    else
    {
        const float f0 = f3 * fbits(0x3F000000u);
        if (f2 < f0)
            f1 = fbits(0x3F800000u) * dt;
        else
            f1 = fbits(0xBF800000u) * dt;
    }
    const float f0v = field<float>(self, kVel);
    const float oldPos = f4;
    const float newVel = f0v + f1;
    const float step = newVel * dt;
    field<float>(self, kVel) = newVel;
    const float newPos = oldPos + step;
    field<float>(self, kPos) = newPos;
    if (fbits(0x3F8CBE4Bu) < std::fabs(newPos))
        field<float>(self, kVel) = newVel - step * fbits(0x41200000u);
    float pos = field<float>(self, kPos);
    if (fbits(0x3FC90FDAu) < std::fabs(pos))
    {
        float sign = fbits(0xBF800000u);
        if (!(pos < zero))
            sign = fbits(0x3F800000u);
        if (!(zero < sign))
            pos = fbits(0xBFC90FDAu);
        else
            pos = fbits(0x3FC90FDAu);
        field<float>(self, kPos) = pos;
    }
    if (pos * oldPos < zero)
    {
        const float v = field<float>(self, kVel) * fbits(0x3F000000u);
        field<float>(self, kVel) = v;
        if (std::fabs(v) < fbits(0x3DCCCCCCu))
        {
            field<float>(self, kPos) = zero;
            field<float>(self, kVel) = zero;
        }
    }
    const gptr<float> quat = frame.ptr<float>(0);
    const gptr<float> mat(self.addr + kMat);
    Axl_QuatIdentity(quat);
    // vf4 = vf0 - vf0 (all lanes), w += vf0.w, then the three vmr32 rotations; the rows go to the matrix in reverse order
    const Vec vf0 = vu0::reg(0);
    Vec vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    const Vec vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
    const Vec vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
    const Vec vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
    vu0::sqc2(mat.addr + 0x30u, vf4);
    vu0::sqc2(mat.addr + 0x20u, vf5);
    vu0::sqc2(mat.addr + 0x10u, vf6);
    vu0::sqc2(mat.addr, vf7);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    Axl_AxisAngleToQuat(quat, gptr<float>(self.addr + kAxis), field<float>(self, kPos));
    Axl_QuatToMatrix(mat, quat);
}

// orig zettai 0x0016f908, mugen-1 0x0017a330, mugen-2 0x001713a8, eigou-1 0x0017e080, eigou-2 0x0017ae50; cluster 1919
// Damps four rotation speeds (floats at +0x2c4, +0x2c8, +0x2cc, +0x2d0; +0x310.. on mugen-1 and eigou-2, +0x324.. on eigou-1)
// by the factor (1 - k) while the flag word (+0x2c0, +0x30c, +0x320) is set: each value v becomes v - v * k, the first three
// are set to 0 when their magnitude is below 0.01 (0x3c23d70a), and when |b| + |b| + |c| + |d| (the second value twice; the
// first is not summed) is below 0.1 (0x3dcccccc) the flag is cleared and nothing more is done. Otherwise the matrix at
// +0x790 (+0x800, +0x8f0) is rotated about Z by c * k, X by a * k and Y by b * k (sceVu0RotMatrixZ / X / Y in place). Before
// that the original clears a 16-byte stack local and fills it with the vector at +0x2e0 (+0x320, +0x340) times d * k (vmulx.xyz
// through t9 and vf5); the local is never read, the memset call and the VU0 registers are kept.
void Game_DampRotationSpeeds(gptr<void> self, float k)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kFlag = 0x2C0, kA = 0x2C4, kB = 0x2C8, kC = 0x2CC, kD = 0x2D0, kVec = 0x2E0, kMat = 0x790;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t kFlag = 0x320, kA = 0x324, kB = 0x328, kC = 0x32C, kD = 0x330, kVec = 0x340, kMat = 0x8F0;
#else
    constexpr uint32_t kFlag = 0x30C, kA = 0x310, kB = 0x314, kC = 0x318, kD = 0x31C, kVec = 0x320, kMat = 0x800;
#endif
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the local is at its sp + 0
    if (field<uint32_t>(self, kFlag) == 0u)
        return;
    float f0 = field<float>(self, kA);
    float f2 = field<float>(self, kB);
    float f3 = field<float>(self, kC);
    float f1 = field<float>(self, kD);
    const float f7 = f0 * k;
    const float f4 = f2 * k;
    const float f5 = f3 * k;
    const float f6 = f1 * k;
    f0 = f0 - f7;
    f2 = f2 - f4;
    f3 = f3 - f5;
    f1 = f1 - f6;
    field<float>(self, kA) = f0;
    field<float>(self, kB) = f2;
    field<float>(self, kC) = f3;
    field<float>(self, kD) = f1;
    const float small = fbits(0x3C23D70Au);
    if (std::fabs(f0) < small)
        field<uint32_t>(self, kA) = 0u;
    f2 = field<float>(self, kB);
    if (std::fabs(f2) < small)
    {
        field<uint32_t>(self, kB) = 0u;
        f2 = field<float>(self, kB);
    }
    f3 = field<float>(self, kC);
    if (std::fabs(f3) < small)
    {
        field<uint32_t>(self, kC) = 0u;
        f3 = field<float>(self, kC);
    }
    float sum = std::fabs(f2);
    sum = sum + std::fabs(f2);
    sum = sum + std::fabs(f3);
    const float w = std::fabs(field<float>(self, kD));
    sum = sum + w;
    if (sum < fbits(0x3DCCCCCCu))
    {
        field<uint32_t>(self, kFlag) = 0u;
        return;
    }
    const gptr<float> local = frame.ptr<float>(0);
    Libc_memset(gptr<void>(local.addr), 0, 0x10u);
    const float scaled = field<float>(self, kD) * k;
    Vec vf4 = vu0::lqc2(self.addr + kVec);
    const Vec vf5 = vu0::qmtc2AfterMfc1(scaled, 25); // mfc1 $t9, $f0; qmtc2.ni $t9, $vf5
    vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vu0::bc<vu0::x>(vf5));
    vu0::sqc2(local.addr, vf4);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    const gptr<float> mat(self.addr + kMat);
    sceVu0RotMatrixZ(mat, mat, field<float>(self, kC) * k);
    sceVu0RotMatrixX(mat, mat, field<float>(self, kA) * k);
    sceVu0RotMatrixY(mat, mat, field<float>(self, kB) * k);
}
GA2_END_DISC_NS
