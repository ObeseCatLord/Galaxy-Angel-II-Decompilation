// Wave t117, game: C02141 (a randomly spread direction around an aim direction; not on zettai and mugen-2). No symbols: the name is
// descriptive. Written like C02239 (w_t35_rotate.cpp): the VU0 macro sequences go through t35vu, and vf4 .. vf9, ACC and Q are left as
// the original leaves them. The listings of mugen-1 and eigou-2 are the same; eigou-1 differs in one offset.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using ::ga2::store;

    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }
    uint32_t freg(unsigned number)
    {
        const float value = ::ga2::g_env.ctx->f[number];
        uint32_t bits;
        __builtin_memcpy(&bits, &value, 4);
        return bits;
    }
    // lqc2 vf4, (address); vmul.xyz / vaddy.x / vaddz.x; vsqrt; vwaitq; vaddq.x; vdiv; vsub; vwaitq; vmulq.xyz; sqc2 vf6, (address)
    void normaliseAt(uint32_t address)
    {
        vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        vf6 = t35vu::normalise(vf4, vf5, vf6);
        vu::sqc2(address, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001890f0, eigou-1 0x0018e248, eigou-2 0x00189c10; cluster C02141
// Descriptive name: writes to `out` (a direction, w = 0) a unit vector made from two directions of the object and one random turn.
// Angle: x is reduced by atan2(y, x) / the float at +0x26c (+0x278 on eigou-1) * the float at +0x1b8 and limited below at 0.0f; the
// angle used is atan2(y, that). Vectors: C02176 and C02178 copy a quadword each to the frame at +0 (v1) and +0x10 (v2); both are
// normalised. v1 is turned about v2 by a random angle 2 * ((float)(int)Axl_NextRandomFromGlobalState() / 2147483520.0f * pi) (quaternion
// of Axl_AxisAngleToQuat, matrix of Axl_QuatToMatrix, row vector times matrix with w = 0); then v2 is turned about the new v1 by the
// atan2 angle in the same way and the result is normalised into out. Arguments: a0 self, a1 out, f12 x, f13 y. Frame 0xb0: s0 +0x70,
// s1 +0x78, s2 +0x80, s3 +0x88, ra +0x90, f20 +0x98, f21 +0xa0; the vectors at +0 and +0x10, the quaternion at +0x20, the matrix at
// +0x30. Nothing is returned.
void Game_RandomSpreadDirection_C02141(gptr<void> self, gptr<void> out, float x, float y)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDivisor = 0x278u;
#else
    constexpr uint32_t kDivisor = 0x26Cu;
#endif
    ::ga2::GuestFrame frame(0xB0u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp + 0xA0u, freg(21u));
    store<uint32_t>(sp + 0x98u, freg(20u));
    store<uint64_t>(sp + 0x70u, reg(16u));
    store<uint64_t>(sp + 0x88u, reg(19u));
    store<uint64_t>(sp + 0x78u, reg(17u));
    store<uint64_t>(sp + 0x80u, reg(18u));
    store<uint64_t>(sp + 0x90u, reg(31u));
    float f20 = x;
    const float f21 = y;
    float f0 = Libc_Atan2fWrapper_C05484(f21, f20);
    float f1 = field<float>(self, kDivisor);
    const float f2 = field<float>(self, 0x1B8u);
    f0 = ::ga2::fdivS(f0, f1);
    f1 = 0.0f;
    f0 = f0 * f2;
    f20 = f20 - f0;
    float f13 = f20;
    if (!(f1 < f13))
        f13 = f1;
    f20 = Libc_Atan2fWrapper_C05484(f21, f13);
    Game_CopyQuadFromChildVfn78_C02176(self, gptr<void>(sp));
    const uint32_t s1 = sp + 0x10u;
    Game_CopySubObjectQuad_C02178(self, gptr<void>(s1));
    normaliseAt(sp);
    normaliseAt(s1);
    const uint32_t s2 = sp + 0x20u, s0 = sp + 0x30u;
    Axl_QuatIdentity(gptr<float>(s2));
    float f12 = static_cast<float>(static_cast<int32_t>(Axl_NextRandomFromGlobalState()));
    const float scale = floatFromBits(0x4EFFFFFFu);
    const float pi = floatFromBits(0x40490FDAu);
    f12 = ::ga2::fdivS(f12, scale);
    f12 = f12 * pi;
    f12 = f12 + f12;
    Axl_AxisAngleToQuat(gptr<float>(s2), gptr<float>(s1), f12);
    Axl_QuatToMatrix(gptr<float>(s0), gptr<float>(s2));
    field<uint32_t>(gptr<void>(sp), 0xCu) = 0u;
    t35vu::multiplyRows(sp, s0, sp, 1);
    Axl_QuatIdentity(gptr<float>(s2));
    Axl_AxisAngleToQuat(gptr<float>(s2), gptr<float>(sp), f20);
    Axl_QuatToMatrix(gptr<float>(s0), gptr<float>(s2));
    field<uint32_t>(gptr<void>(sp), 0x1Cu) = 0u;
    t35vu::multiplyRows(s1, s0, out.addr, 1);
    normaliseAt(out.addr);
}
#endif

GA2_END_DISC_NS
