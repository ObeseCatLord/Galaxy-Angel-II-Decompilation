// Wave t165, game: the two per-frame updates that turn an object's direction towards a target point (VU0 macro mode) and then
// run the swing step C02150. C06891 is the Zettai / Mugen 2 program, C02148 the Mugen 1 / Eigou one.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    constexpr uint32_t kTiny = 0x38D1B717u, kOne = 0x3F800000u, kMinusOne = 0xBF800000u;

    void normaliseAt(uint32_t address)
    {
        const vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        t35vu::normalise(vf4, vf5, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::sqc2(address, vf6);
    }

    void crossTo(uint32_t first, uint32_t second, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(first);
        const vu::Vec vf5 = vu::lqc2(second);
        const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
        vf4 = vu::opmsub(vf4, acc, vf5, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setAcc(acc);
        vu::sqc2(destination, vf4);
    }

    // lqc2 vf4; vmul.xyz vf4, vf4, vf4; vaddy.x; vaddz.x; vsqrt Q, vf4x; cfc2.ni t9, Q
    float lengthAt(uint32_t address)
    {
        vu::Vec vf4 = vu::lqc2(address);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
        t35vu::setGprLow(25, vu::bits(vu::q()));
        return vu::q();
    }

    // The unit vector from the object to the target (at sp + 0), a unit copy of the object's direction (at `copy`) and the
    // dot product of the two clamped to [-1, 1].
    float directions(uint32_t self, uint32_t target, uint32_t sp, uint32_t copy, uint32_t positionOffset, uint32_t directionOffset)
    {
        vu::Vec vf4 = vu::lqc2(target);
        vu::Vec vf5 = vu::lqc2(self + positionOffset);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(sp, vf4);
        normaliseAt(sp);
        const __m128i quad = ::ga2::load128(self + directionOffset);
        ::ga2::setGpr128(25, quad);
        ::ga2::store128(copy, quad);
        normaliseAt(copy);
        vf4 = vu::lqc2(sp);
        vf5 = vu::lqc2(copy);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        float dot = vu::lane<vu::x>(vf4);
        if (floatFromBits(kOne) <= dot)
            dot = floatFromBits(kOne);
        else if (dot <= floatFromBits(kMinusOne))
            dot = floatFromBits(kMinusOne);
        return dot;
    }

    // The turn of this step: `full` is the whole angle, `rate` is radians per second. The word `stateOffset` follows the float
    // at `stateOffset - 4`: its value while the scaled angle is below two thirds of the step, 0 below the step, else negated.
    float limitStep(uint32_t self, uint32_t stateOffset, float full, float dt, float step)
    {
        const float scaled = full * dt;
        const float twoThirds = ::ga2::fdivS(step + step, floatFromBits(0x40400000u));
        if (scaled < twoThirds)
        {
            at<float>(self + stateOffset) = at<float>(self + stateOffset - 4u);
            return scaled;
        }
        if (scaled < step)
        {
            at<uint32_t>(self + stateOffset) = 0u;
            return scaled;
        }
        at<float>(self + stateOffset) = -at<float>(self + stateOffset - 4u);
        return step;
    }

    // the cross product of the direction copy and the target direction at sp + 0x10, replaced by (-y, -z, x) of the copy as the
    // second operand when it is tiny
    void crossAxis(uint32_t sp, uint32_t copy)
    {
        crossTo(copy, sp, sp + 0x10u);
        if (!(lengthAt(sp + 0x10u) < floatFromBits(kTiny)))
            return;
        const uint32_t helper = sp + 0x80u;
        Libc_memset(gptr<void>(helper), 0, 0x10u);
        const float y = -at<float>(copy + 4u);
        const float x = at<float>(copy);
        const float z = -at<float>(copy + 8u);
        at<float>(helper + 8u) = x;
        at<float>(helper) = y;
        at<float>(helper + 4u) = z;
        crossTo(copy, helper, sp + 0x10u);
    }

    // direction = direction copy * matrix (one row), then the four rows of the object's matrix * matrix
    void applyRotation(uint32_t self, uint32_t sp, uint32_t copy, uint32_t directionOffset, uint32_t matrixOffset)
    {
        t35vu::multiplyRows(copy, sp + 0x40u, self + directionOffset, 1);
        t35vu::multiplyRows(self + matrixOffset, sp + 0x40u, self + matrixOffset, 4);
    }

    // the word the swing step aims at: atan(m[8] / m[10]) * 100, with the sign of the object's matrix element 5
    void setSwingTarget(uint32_t self, uint32_t sp, float z, uint32_t targetOffset, uint32_t matrixOffset)
    {
        const float tiny = floatFromBits(kTiny);
        if (tiny < std::fabs(z))
        {
            const float ratio = ::ga2::fdivS(at<float>(sp + 0x60u), z);
            const float angle = Libc_atanf(ratio);
            if (tiny < std::fabs(angle))
            {
                const float y = at<float>(self + matrixOffset + 0x14u);
                const float sign = floatFromBits(y < 0.0f ? kMinusOne : kOne);
                at<float>(self + targetOffset) = angle * floatFromBits(0x42C80000u) * sign;
                return;
            }
        }
        at<uint32_t>(self + targetOffset) = 0u;
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0017f150, mugen-2 0x00180bf0; cluster C06891
// descriptive name: turns the direction (+0x190) and matrix (+0x710) of an object towards the point `target`, at most by
// (rate * scale + base) * dt radians. When C06846 gives 1 the words +0x214 / +0x21c (and +0x208) are first chosen by the mode
// word +0x970; other objects take them from +0x204, +0x210 and +0x218. For the classes 1 and 0x33 the angle the swing step
// aims at (+0x1c0) is derived from the rotation; then C02150 runs.
void Game_TrackTargetDirection_C06891(gptr<void> self, gptr<float> target, float dt)
{
    const uint32_t s1 = self.addr, s0 = target.addr;
    ::ga2::GuestFrame frame(0xe0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x90, w114::kS0);
    w114::save(frame, 0x98, w114::kS1);
    w114::save(frame, 0xa0, w114::kS2);
    w114::save(frame, 0xa8, w114::kS3);
    ::ga2::store<float>(sp + 0xd8u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0xb0, w114::kS4);
    w114::save(frame, 0xb8, w114::kS5);
    w114::save(frame, 0xc0, 22u);
    w114::save(frame, 0xc8, w114::kRa);
    ::ga2::store<float>(sp + 0xd0u, ::ga2::g_env.ctx->f[20]);
    Libc_memset(gptr<void>(sp), 0, 0x10u);
    const uint32_t cross = sp + 0x10u, copy = sp + 0x20u, quat = sp + 0x30u, matrix = sp + 0x40u;
    Libc_memset(gptr<void>(cross), 0, 0x10u);
    Libc_memset(gptr<void>(copy), 0, 0x10u);

    if (Game_RangeBaseOfWord168(self) != 1)
    {
        const float a = at<float>(s1 + 0x204u);
        const float b = at<float>(s1 + 0x210u);
        const float c = at<float>(s1 + 0x218u);
        at<float>(s1 + 0x208u) = a;
        at<float>(s1 + 0x214u) = b;
        at<float>(s1 + 0x21cu) = c;
    }
    else
    {
        const int32_t mode = field<int32_t>(self, 0x970u);
        auto copyPair = [s1](uint32_t first, uint32_t second)
        {
            const float a = at<float>(s1 + first);
            const float b = at<float>(s1 + second);
            at<float>(s1 + 0x214u) = a;
            at<float>(s1 + 0x21cu) = b;
        };
        if (mode == 1 || mode == 3)
            copyPair(0x228u, 0x22cu);
        else if (mode == 0)
            copyPair(0x210u, 0x218u);
        else if (mode == 2)
        {
            const uint32_t kind = field<uint32_t>(self, 0x168u);
            if (kind == 2u && field<uint32_t>(self, 0x338u) != 0u)
            {
                const float ten = floatFromBits(0x41200000u);
                const float a = ::ga2::fdivS(at<float>(s1 + 0x228u), ten);
                const float b = ::ga2::fdivS(at<float>(s1 + 0x22cu), ten);
                at<float>(s1 + 0x214u) = a;
                at<float>(s1 + 0x21cu) = b;
            }
            else if (kind == 4u && field<uint32_t>(self, 0x338u) != 0u)
            {
                const float scaled = at<float>(s1 + 0x208u) * floatFromBits(0x41200000u);
                copyPair(0x228u, 0x22cu);
                at<float>(s1 + 0x208u) = scaled;
            }
            else
                copyPair(0x228u, 0x22cu);
        }
    }

    Axl_QuatIdentity(gptr<float>(quat));
    t35vu::makeIdentity(matrix);
    float step = at<float>(s1 + 0x238u) * at<float>(s1 + 0x1a8u);
    step = (step + at<float>(s1 + 0x23cu)) * dt;
    const float dot = directions(s1, s0, sp, copy, 0x180u, 0x190u);
    const float angle = Libc_acosf_C05483(dot);
    float turn = limitStep(s1, 0x20cu, angle, dt, step);

    if (angle <= turn)
    {
        // the whole angle: the quaternion (cross / s, s / 2) with s = sqrt((angle + 1) * 2)
        crossTo(copy, sp, cross);
        const float one = floatFromBits(kOne);
        float twice = angle + one;
        twice = twice + twice;
        const float s = sqrtf(fabsf(twice)); // sqrt.s ("c1 0x104": fd = f4, ft = f0), FPU_SQRT_S
        if (std::fabs(s) < floatFromBits(kTiny))
        {
            // UNVERIFIED: unreachable, the angle is in [0, pi] so s is at least sqrt(2)
            const float minusOne = floatFromBits(kMinusOne);
            at<float>(matrix + 0x3cu) = one;
            at<float>(matrix + 0x28u) = minusOne;
            at<float>(matrix + 0x00u) = minusOne;
            for (uint32_t offset = 0x04u; offset <= 0x10u; offset += 4u)
                at<uint32_t>(matrix + offset) = 0u;
            at<float>(matrix + 0x14u) = minusOne;
            for (uint32_t offset = 0x18u; offset <= 0x24u; offset += 4u)
                at<uint32_t>(matrix + offset) = 0u;
            for (uint32_t offset = 0x2cu; offset <= 0x38u; offset += 4u)
                at<uint32_t>(matrix + offset) = 0u;
        }
        else
        {
            float x = at<float>(sp + 0x10u);
            float y = at<float>(sp + 0x14u);
            float z = at<float>(sp + 0x18u);
            x = ::ga2::fdivS(x, s);
            const float w = s * floatFromBits(0x3F000000u);
            y = ::ga2::fdivS(y, s);
            at<float>(quat + 0x0cu) = w;
            at<float>(quat + 0x00u) = x;
            z = ::ga2::fdivS(z, s);
            at<float>(quat + 0x04u) = y;
            at<float>(quat + 0x08u) = z;
        }
    }
    else
    {
        crossAxis(sp, copy);
        normaliseAt(cross);
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(cross), turn);
    }
    Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
    applyRotation(s1, sp, copy, 0x190u, 0x710u);

    int32_t cls = Game_RangeBaseOfWord168(self);
    if (cls != 1)
        cls = Game_RangeBaseOfWord168(self);
    if (cls == 1 || cls == 0x33)
        setSwingTarget(s1, sp, at<float>(sp + 0x68u), 0x1c0u, 0x710u);
    Game_StepSwingRotation(self, dt);
}
#else
// orig mugen-1 0x00189f10, eigou-1 0x0018f458, eigou-2 0x0018aa30; cluster C02148
// descriptive name: turns the direction (+0x1a0) and matrix (+0x780; eigou-1: +0x870) of an object towards the point
// `target`, at most by (rate * scale + base) * dt radians (eigou-1: not at all while the word +0x3ac is 0, and with a second
// axis rule while +0x3b4 is set). For the classes of C01931 the angle the swing step aims at (+0x1d0) is derived from the
// rotation; then C02150 runs.
void Game_TrackTargetDirection_C02148(gptr<void> self, gptr<float> target, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRate = 0x280u, kState = 0x254u, kSnap = 0x3a0u, kMatrix = 0x870u;
#else
    constexpr uint32_t kRate = 0x274u, kState = 0x248u, kSnap = 0x380u, kMatrix = 0x780u;
#endif
    const uint32_t me = self.addr, to = target.addr;
    ::ga2::GuestFrame frame(0xf0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x90, w114::kS0);
    w114::save(frame, 0x98, w114::kS1);
    w114::save(frame, 0xa0, w114::kS2);
    w114::save(frame, 0xb0, w114::kS4);
    w114::save(frame, 0xc0, 22u);
    ::ga2::store<float>(sp + 0xe0u, ::ga2::g_env.ctx->f[22]);
    w114::save(frame, 0xa8, w114::kS3);
    w114::save(frame, 0xb8, w114::kS5);
    w114::save(frame, 0xc8, w114::kRa);
    ::ga2::store<float>(sp + 0xd8u, ::ga2::g_env.ctx->f[21]);
    ::ga2::store<float>(sp + 0xd0u, ::ga2::g_env.ctx->f[20]);
    const uint32_t cross = sp + 0x10u, copy = sp + 0x20u, quat = sp + 0x30u, matrix = sp + 0x40u;

    Game_UpdateFloats244From16C(self);
    Axl_QuatIdentity(gptr<float>(quat));
    t35vu::makeIdentity(matrix);
    float step = at<float>(me + kRate) * at<float>(me + 0x1b8u);
    step = (step + at<float>(me + kRate + 4u)) * dt;
#if GA2_DISC_IS(EIGOU_1)
    if (field<uint32_t>(self, 0x3acu) == 0u)
        step = 0.0f;
#endif
    const float dot = directions(me, to, sp, copy, 0x190u, 0x1a0u);
    const float angle = Libc_acosf_C05483(dot);
    float turn = limitStep(me, kState, angle, dt, step);
    if (angle <= turn || field<int32_t>(self, kSnap) == 1)
        turn = angle;
#if GA2_DISC_IS(EIGOU_1)
    crossAxis(sp, copy);
    if (field<uint32_t>(self, 0x3b4u) != 0u)
    {
        // turn about the y axis only, the way the last turns went
        const float y = at<float>(sp + 0x14u);
        if (!(y == 0.0f) && !(turn == 0.0f))
        {
            const float sign = floatFromBits(0.0f <= y ? kOne : kMinusOne);
            at<float>(sp + 0x10u) = 0.0f;
            const float way = at<float>(me + 0x3b8u) * sign;
            at<uint32_t>(sp + 0x18u) = 0u;
            at<float>(sp + 0x14u) = sign;
            const float zero = at<float>(sp + 0x18u);
            if (way < zero && turn < floatFromBits(0x3C23D70Au))
                turn = zero;
            else
                at<float>(me + 0x3b8u) = turn * at<float>(sp + 0x14u);
        }
    }
#else
    crossAxis(sp, copy);
#endif
    normaliseAt(cross);
    Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(cross), turn);
    Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
    applyRotation(me, sp, copy, 0x1a0u, kMatrix);

    const uint32_t cls = Game_IsWord16COneOrConst(self);
    const float z = at<float>(sp + 0x68u);
    if (cls != 0u)
        setSwingTarget(me, sp, z, 0x1d0u, kMatrix);
    Game_StepSwingRotation(self, dt);
}
#endif
GA2_END_DISC_NS
