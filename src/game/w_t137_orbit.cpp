// Wave t137, game: C01978, the per-frame update of an object that circles a target object (VU0 macro mode).
// The three code families differ in structure: A (zettai, mugen-2) turns the angle after using it and places the object at the
// target position plus the rotated offset before deriving the basis; B (mugen-1, eigou-2) and C (eigou-1) advance and wrap the
// angle first, derive the basis from the new position and end with a countdown that steps a frame word.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    constexpr uint32_t kTwoPi = 0x40C90FDAu, kPi = 0x40490FDAu, kMinusPi = 0xC0490FDAu;

    // addiu a0, ..; daddu a1, zero, zero; addiu a2, zero, 0x10; jal memset
    void zero16(uint32_t address) { Libc_memset(gptr<void>(address), 0, 0x10u); }

    // lq t9, 0(source); sq t9, 0(destination)
    void copy16(uint32_t source, uint32_t destination)
    {
        const __m128i quad = ::ga2::load128(source);
        ::ga2::setGpr128(25, quad);
        ::ga2::store128(destination, quad);
    }

    // lqc2 vf4, 0(address); the squared length into vf5x; vsqrt .. vmulq.xyz vf6, vf4, Q; sqc2 vf6, 0(address): the xyz of the
    // quadword divided by its length, w = 0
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

    // lui at, 0xBF80; mtc1 at, f; mfc1 t9, f; lqc2 vf4, 0(source); qmtc2.ni t9, vf5; vmulx.xyzw vf4, vf4, vf5x; sqc2 vf4, 0(destination)
    void scaleByMinusOne(uint32_t source, uint32_t destination)
    {
        const float minusOne = floatFromBits(0xBF800000u);
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25, minusOne);
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<vu::x>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

    // lqc2 vf4, 0(first); lqc2 vf5, 0(second); vopmula.xyz ACC, vf4, vf5; vopmsub.xyz vf4, vf5, vf4; sqc2 vf4, 0(destination)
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

    // The rotation about the axis the target's child reports (sp + 0x50) by +-0.2627 (mode 1: negative), as a matrix at sp, when the
    // mode word is not 0; the quaternion is at sp + 0x40.
    void buildModeRotation(uint32_t self, uint32_t modeOffset, uint32_t targetOffset, uint32_t sp)
    {
        const gptr<void> object(self);
        if (field<int32_t>(object, modeOffset) == 0)
            return;
        const uint32_t axis = sp + 0x50u, quat = sp + 0x40u;
        zero16(axis);
        float angle = floatFromBits(0xBE860A91u);
        Game_CopyQuadFromChildVfn78_C02176(gptr<void>(field<uint32_t>(object, targetOffset)), gptr<void>(axis));
        if (field<int32_t>(object, modeOffset) != 1)
            angle = floatFromBits(0x3E860A91u);
        Axl_QuatIdentity(gptr<float>(quat));
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(axis), angle);
        Axl_QuatToMatrix(gptr<float>(sp), gptr<float>(quat));
    }

    // fraction(angle / 2pi) * 2pi wrapped into (-pi, pi]; the integer part goes to `scratch`
    float wrapAngle(float angle, uint32_t scratch)
    {
        const float twoPi = floatFromBits(kTwoPi);
        const float pi = floatFromBits(kPi);
        float f = Libc_modff(::ga2::fdivS(angle, twoPi), gptr<float>(scratch)) * twoPi;
        if (pi < f)
            f = f - twoPi;
        else if (f <= floatFromBits(kMinusPi))
            f = f + twoPi;
        return f;
    }

    // The offset vector (x = the word at sinOffset * value * sin(angle), z = the word at cosOffset * value * cos(angle)) at `destination` (the other lanes 0), turned by the
    // target matrix and by the matrix at sp. `scratch` holds the target's value (the listing keeps it in memory, the integer part
    // of the angle lands there first).
    void orbitOffset(uint32_t self, uint32_t target, uint32_t sp, uint32_t angleOffset, uint32_t sinOffset, uint32_t cosOffset,
                     uint32_t valueOffset, uint32_t matrixOffset, uint32_t scratch, uint32_t destination)
    {
        zero16(destination);
        float f21 = at<float>(self + sinOffset);
        const float value = at<float>(target + valueOffset);
        float f12 = at<float>(self + angleOffset);
        at<float>(scratch) = value;
        f21 = f21 * at<float>(scratch);
        float f0 = Libc_sinf(f12);
        const float f1 = at<float>(scratch);
        float f20 = at<float>(self + cosOffset);
        f12 = at<float>(self + angleOffset);
        f21 = f21 * f0;
        f20 = f20 * f1;
        at<float>(destination) = f21;
        f0 = Libc_cosf(f12);
        f20 = f20 * f0;
        at<float>(destination + 8u) = f20;
        t35vu::multiplyRows(destination, target + matrixOffset, destination, 1);
        t35vu::multiplyRows(destination, sp, destination, 1);
    }

    // From C02177's quadword (at `s1`) on: it is turned by the matrix at sp, negated, crossed with the direction at `s3` into `s0`
    // and normalised; when the y of the negated vector (s1 + 4) is not 0 the object's own basis at `matrixOffset` becomes
    // (s0, the vector again positive, s3, 0 0 0 1) and the direction quadword at `directionOffset` becomes s3.
    void writeBasis(uint32_t self, uint32_t target, uint32_t sp, uint32_t s3, uint32_t s1, uint32_t s0, uint32_t matrixOffset,
                    uint32_t directionOffset)
    {
        zero16(s1);
        Game_CopyQuadFromObjectVfn_C02177(gptr<void>(target), gptr<void>(s1));
        t35vu::multiplyRows(s1, sp, s1, 1);
        zero16(s0);
        scaleByMinusOne(s1, s1);
        crossTo(s3, s1, s0);
        normaliseAt(s0);
        if (at<float>(s1 + 4u) == 0.0f)
            return;
        t35vu::makeIdentity(self + matrixOffset);
        copy16(s0, self + matrixOffset);
        scaleByMinusOne(s1, self + matrixOffset + 0x10u);
        copy16(s3, self + matrixOffset + 0x20u);
        copy16(s3, self + directionOffset);
    }
}

// orig zettai 0x001761f0, mugen-1 0x00180c80, mugen-2 0x00177c90, eigou-1 0x00184b60, eigou-2 0x001817a0; cluster C01978
// descriptive name: per-frame update of an object that circles the target object at the word +0x2fc (mugen-1, eigou-2: +0x340;
// eigou-1: +0x360); no symbol or string names it. The word +0x5ec is mirrored to +0xabc first (B: +0x648 to +0xc80, C: +0x720 to
// +0xd80). A rotation matrix (identity, or about the axis of Game_CopyQuadFromChildVfn78_C02176 by -+0.2627 when the mode word
// +0xab8 is not 0) is kept on the stack. The angle (+0xaa0) is wrapped into (-pi, pi]; the offset (x = radius * value * sin,
// z = radius * value * cos) is turned by the target's matrix (+0x710, B: +0x780, C: +0x870) and by the rotation and added to the
// target position (+0x180; B and C: +0x190) giving the object's position (same offset). The basis (matrix +0x710; B +0x780; C +0x870)
// and the direction quadword (+0x190; B and C +0x1a0) are rebuilt from Game_CopyQuadFromObjectVfn_C02177 and the direction to the
// target. Family A finally advances the angle by dt * +0xaa4 * pi / 180 * sign * (+0xab4 as int * +0xaa8); families B and C advance
// it at the start by dt * speed * sign and end with a countdown: while the period (+0xc68) is positive the timer (+0xc64) grows by
// dt and, past the period, loses whole periods while the word +0x210 (C: +0x21c) loses +0x374 (C: +0x394) per period, never below 0.
void Game_UpdateOrbitAroundTarget_C01978(gptr<void> self, float dt)
{
    const uint32_t s2 = self.addr;
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t sp = frame.addr();
    constexpr uint32_t kMirror = 0x5ecu, kMirrorTo = 0xabcu, kMode = 0xab8u, kTarget = 0x2fcu, kPosition = 0x180u, kMatrix = 0x710u,
                       kDirection = 0x190u, kAngle = 0xaa0u, kCosRadius = 0x600u, kSinRadius = 0x604u, kValue = 0xa90u, kSpeed = 0xaa4u,
                       kScale = 0xaa8u, kSign = 0xab0u, kCount = 0xab4u;
    field<uint32_t>(self, kMirrorTo) = field<uint32_t>(self, kMirror);
    t35vu::makeIdentity(sp);
    buildModeRotation(s2, kMode, kTarget, sp);

    // the unit vector from the object to the target position (sp + 0x60)
    const uint32_t s3 = sp + 0x60u;
    zero16(s3);
    {
        const uint32_t target = field<uint32_t>(self, kTarget);
        vu::Vec vf4 = vu::lqc2(target + kPosition);
        const vu::Vec vf5 = vu::lqc2(s2 + kPosition);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(s3, vf4);
        normaliseAt(s3);
    }
    writeBasis(s2, field<uint32_t>(self, kTarget), sp, s3, sp + 0x70u, sp + 0x80u, kMatrix, kDirection);

    // wrap the angle, then place the object
    {
        const float angle = wrapAngle(at<float>(s2 + kAngle), sp + 0x90u);
        at<float>(s2 + kAngle) = angle;
    }
    const uint32_t s0 = sp + 0xa0u;
    const uint32_t target = field<uint32_t>(self, kTarget);
    orbitOffset(s2, target, sp, kAngle, kSinRadius, kCosRadius, kValue, kMatrix, sp + 0x90u, s0);
    {
        const uint32_t again = field<uint32_t>(self, kTarget);
        vu::Vec vf4 = vu::lqc2(s0);
        const vu::Vec vf5 = vu::lqc2(again + kPosition);
        vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(s2 + kPosition, vf4);
    }
    // advance the angle: dt * speed * pi / 180 * sign * (count * scale)
    float f12 = floatFromBits(0x3F800000u);
    if (field<int32_t>(self, kSign) == 0)
        f12 = floatFromBits(0xBF800000u);
    float f0 = at<float>(s2 + kSpeed);
    float f3 = static_cast<float>(field<int32_t>(self, kCount));
    f0 = dt * f0;
    const float f2 = at<float>(s2 + kScale);
    const float f1 = at<float>(s2 + kAngle);
    f0 = f0 * floatFromBits(kPi);
    f3 = f3 * f2;
    f0 = ::ga2::fdivS(f0, floatFromBits(0x43340000u));
    f0 = f0 * f12;
    f0 = f0 * f3;
    at<float>(s2 + kAngle) = f1 + f0;
#else
#if GA2_FAMILY_IS(B)
    constexpr uint32_t kMirror = 0x648u, kMirrorTo = 0xc80u, kMode = 0xc7cu, kSign = 0xc78u, kTarget = 0x340u, kSpeed = 0xc54u,
                       kAngle = 0xc50u, kCosRadius = 0x660u, kSinRadius = 0x664u, kValue = 0xb70u, kMatrix = 0x780u, kPeriod = 0xc68u,
                       kTimer = 0xc64u, kStep = 0x374u, kFrame = 0x210u;
#else
    constexpr uint32_t kMirror = 0x720u, kMirrorTo = 0xd80u, kMode = 0xd7cu, kSign = 0xd78u, kTarget = 0x360u, kSpeed = 0xd54u,
                       kAngle = 0xd50u, kCosRadius = 0x740u, kSinRadius = 0x744u, kValue = 0xc70u, kMatrix = 0x870u, kPeriod = 0xd68u,
                       kTimer = 0xd64u, kStep = 0x394u, kFrame = 0x21cu;
#endif
    constexpr uint32_t kPosition = 0x190u, kDirection = 0x1a0u;
    ::ga2::GuestFrame frame(0xf0u);
    const uint32_t sp = frame.addr();
    field<uint32_t>(self, kMirrorTo) = field<uint32_t>(self, kMirror);
    t35vu::makeIdentity(sp);
    buildModeRotation(s2, kMode, kTarget, sp);

    // advance the angle by dt * speed * sign and wrap it
    const float step = dt * at<float>(s2 + kSpeed); // f22, kept until the countdown
    float direction = floatFromBits(0x3F800000u);
    if (field<int32_t>(self, kSign) == 0)
        direction = floatFromBits(0xBF800000u);
    float f1 = at<float>(s2 + kAngle);
    f1 = f1 + step * direction;
    at<float>(s2 + kAngle) = f1;
    at<float>(s2 + kAngle) = wrapAngle(f1, sp + 0x60u);

    // place the object
    const uint32_t s0 = sp + 0x70u;
    {
        const uint32_t target = field<uint32_t>(self, kTarget);
        orbitOffset(s2, target, sp, kAngle, kSinRadius, kCosRadius, kValue, kMatrix, sp + 0x60u, s0);
        const uint32_t again = field<uint32_t>(self, kTarget);
        vu::Vec vf4 = vu::lqc2(s0);
        vu::Vec vf5 = vu::lqc2(again + kPosition);
        vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(s2 + kPosition, vf4);
    }
    // the unit vector from the new position to the target position
    const uint32_t s3 = sp + 0x80u;
    zero16(s3);
    {
        const uint32_t target = field<uint32_t>(self, kTarget);
        vu::Vec vf4 = vu::lqc2(target + kPosition);
        const vu::Vec vf5 = vu::lqc2(s2 + kPosition);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(s3, vf4);
        normaliseAt(s3);
    }
    writeBasis(s2, field<uint32_t>(self, kTarget), sp, s3, sp + 0x90u, sp + 0xa0u, kMatrix, kDirection);

    // the countdown
    const float period = at<float>(s2 + kPeriod);
    if (!(0.0f < period))
        return;
    float timer = at<float>(s2 + kTimer) + step;
    at<float>(s2 + kTimer) = timer;
    if (!(period < timer))
        return;
    const int32_t decrement = field<int32_t>(self, kStep);
    int32_t frameWord = field<int32_t>(self, kFrame);
    do
    {
        timer = timer - period;
        frameWord = static_cast<int32_t>(static_cast<uint32_t>(frameWord) - static_cast<uint32_t>(decrement));
        if (frameWord < 0)
            frameWord = 0;
    } while (period < timer);
    at<float>(s2 + kTimer) = timer;
    field<int32_t>(self, kFrame) = frameWord;
#endif
}
GA2_END_DISC_NS
