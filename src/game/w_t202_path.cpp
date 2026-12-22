// Wave t202, game: the per-frame update of a unit that closes on its target and then flies paths around it (VU0 macro
// mode). Zettai / Mugen 2 and Mugen 1 / Eigou are two programs: they differ in state 0 (how the aim direction is picked)
// and in state 2 (the swing step), Eigou 1 and Mugen 1 / Eigou 2 only in field offsets.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t199_object.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTarget = 0x2fcu, kState = 0x5ecu, kPrevious = 0xabcu, kPosition = 0x180u, kDirection = 0x190u,
                       kLastPosition = 0x320u, kFar = 0x34cu, kNear = 0x350u, kTurnBusy = 0x24cu, kAim = 0x5f0u,
                       kRate = 0x230u, kMatrix = 0x710u, kSpeed = 0x1a8u, kSwing = 0x1c0u, kSwingB = 0x21cu,
                       kTimerIn = 0x9bcu, kP0 = 0x9d0u, kP1 = 0x9e0u, kM0 = 0x9f0u, kM1 = 0xa00u, kFrom = 0xa10u,
                       kTo = 0xa50u, kDone = 0xaacu, kTargetsTarget = 0xac0u, kKeptTarget = 0xa9cu, kModel = 0x970u,
                       kSide = 0xab0u, kReached = 0xad0u, kReachTime = 0xa98u, kEnded = 0xaccu, kView = 0x624u,
                       kTimerOut = 0x9c0u, kDuration = 0xa90u, kAngle = 0xaa0u, kAngleStep = 0xa94u, kPick = 0xab8u,
                       kRadius = 0x600u, kTargetSize = 0xa90u;
    constexpr uint32_t kFrameSize = 0x370u, kShift = 0u, kWork = 0x80u;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTarget = 0x360u, kState = 0x720u, kPrevious = 0xd80u, kLastPosition = 0x380u, kFar = 0x3d0u,
                       kNear = 0x3d4u, kTurnBusy = 0x294u, kKeys = 0x400u, kScale = 0x968u, kAim = 0x730u,
                       kRate = 0x278u, kMatrix = 0x870u, kSwingB = 0x264u, kTimerIn = 0xc78u, kP0 = 0xc80u,
                       kP1 = 0xc90u, kM0 = 0xca0u, kM1 = 0xcb0u, kFrom = 0xcc0u, kTo = 0xd00u, kDone = 0xd74u,
                       kTargetsTarget = 0xd84u, kKeptTarget = 0xd4cu, kModel = 0xb50u, kSide = 0xd78u, kReached = 0xda0u,
                       kReachTime = 0xd48u, kEnded = 0xd9cu, kView = 0x764u, kTimerOut = 0xc7cu, kDuration = 0xd40u,
                       kAngle = 0xd50u, kAngleStep = 0xd44u, kPick = 0xd7cu, kRadius = 0x740u, kTargetSize = 0xc70u,
                       kLimit = 0x62cu, kIndex = 0x4f0u;
#else
    constexpr uint32_t kTarget = 0x340u, kState = 0x648u, kPrevious = 0xc80u, kLastPosition = 0x360u, kFar = 0x3a0u,
                       kNear = 0x3a4u, kTurnBusy = 0x288u, kKeys = 0x3d0u, kScale = 0x860u, kAim = 0x650u,
                       kRate = 0x26cu, kMatrix = 0x780u, kSwingB = 0x258u, kTimerIn = 0xb78u, kP0 = 0xb80u,
                       kP1 = 0xb90u, kM0 = 0xba0u, kM1 = 0xbb0u, kFrom = 0xbc0u, kTo = 0xc00u, kDone = 0xc74u,
                       kTargetsTarget = 0xc84u, kKeptTarget = 0xc4cu, kModel = 0xa50u, kSide = 0xc78u, kReached = 0xca0u,
                       kReachTime = 0xc48u, kEnded = 0xc9cu, kView = 0x684u, kTimerOut = 0xb7cu, kDuration = 0xc40u,
                       kAngle = 0xc50u, kAngleStep = 0xc44u, kPick = 0xc7cu, kRadius = 0x660u, kTargetSize = 0xb70u,
                       kLimit = 0x580u, kIndex = 0x450u;
#endif
    constexpr uint32_t kPosition = 0x190u, kDirection = 0x1a0u, kSpeed = 0x1b8u, kSwing = 0x1d0u;
    constexpr uint32_t kFrameSize = 0x300u, kShift = 0x70u, kWork = 0x10u;
#endif

    constexpr uint32_t kOne = 0x3f800000u, kMinusOne = 0xbf800000u, kPi = 0x40490fdau, kMinusPi = 0xc0490fdau,
                       kTwoPi = 0x40c90fdau;

    inline uint64_t sx202p(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // lqc2 vf4; squared length into vf5.x; vsqrt / vaddq / vdiv / vmulq; sqc2 vf6
    void normaliseAt202(uint32_t address)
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

    // vopmula.xyz ACC, vf4, vf5; vopmsub.xyz vf4, vf5, vf4: the cross product, w kept from the first operand
    void crossTo202(uint32_t first, uint32_t second, uint32_t destination)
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

    // the dot product over x, y, z, also left in t9 by qmfc2
    float dot202(uint32_t a, uint32_t b)
    {
        vu::Vec vf4 = vu::lqc2(a);
        const vu::Vec vf5 = vu::lqc2(b);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        return vu::lane<vu::x>(vf4);
    }

    // |a - b| over x, y, z: vsub.xyz vf5 = a - b; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q, vf5x
    float distance202(uint32_t a, uint32_t b)
    {
        const vu::Vec vf4 = vu::lqc2(a);
        vu::Vec vf5 = vu::lqc2(b);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
        return vu::q();
    }

    // lq / sq through t9
    void copyQuad202(uint32_t destination, uint32_t source)
    {
        const __m128i quad = ::ga2::load128(source);
        ::ga2::setGpr128(25, quad);
        ::ga2::store128(destination, quad);
    }

    // four lq into t0 .. t3, then four sq
    void copyMatrix202(uint32_t destination, uint32_t source)
    {
        __m128i rows[4];
        for (unsigned row = 0; row < 4u; ++row)
        {
            rows[row] = ::ga2::load128(source + 0x10u * row);
            ::ga2::setGpr128(8u + row, rows[row]);
        }
        for (unsigned row = 0; row < 4u; ++row)
            ::ga2::store128(destination + 0x10u * row, rows[row]);
    }

    // destination = the quadword at `source` times -1 (mfc1 t9; qmtc2 vf5; vmulx.xyzw)
    void negateQuad202(uint32_t destination, uint32_t source)
    {
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25, floatFromBits(kMinusOne));
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<0>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

    // state 1: not yet on the aim direction: turn the direction and the matrix towards it by at most rate * dt
    void turnToAim202(uint32_t self, uint32_t work, float dt)
    {
        const uint32_t direction = self + kDirection, aim = self + kAim;
        if (!(dot202(direction, aim) < floatFromBits(0x3f7fbe76u))) // 0.999
        {
            at<uint32_t>(self + kState) = 2u;
            return;
        }
        t35vu::makeIdentity(work);
        const float step = at<float>(self + kRate) * dt;
        (void)Common_BuildAlignRotation_C00067(gptr<float>(work), gptr<float>(direction), gptr<float>(aim), step);
        t35vu::multiplyRows(direction, work, direction, 1);
        t35vu::multiplyRows(self + kMatrix, work, self + kMatrix, 4);
    }

    // The Hermite point of the path: x, y, z of the position from the two points and the two tangents (scaled) behind it,
    // written one word at a time (self + position + 4 k reads its four operands 0x10 apart from kP0 on)
    void hermitePosition202(uint32_t self, uint32_t basis, float scale)
    {
        const float h0 = at<float>(basis), h1 = at<float>(basis + 4u), h2 = at<float>(basis + 8u),
                    h3 = at<float>(basis + 0xcu);
        for (uint32_t k = 0; k < 3u; ++k)
        {
            float p0 = at<float>(self + kP0 + 4u * k);
            float p1 = at<float>(self + kP1 + 4u * k);
            float m0 = at<float>(self + kM0 + 4u * k);
            float m1 = at<float>(self + kM1 + 4u * k);
            p0 = p0 * h0;
            p1 = p1 * h1;
            m0 = m0 * scale;
            m1 = m1 * scale;
            float sum = p0 + p1;
            m0 = m0 * h2;
            m1 = m1 * h3;
            sum = sum + m0;
            sum = sum + m1;
            at<float>(self + kPosition + 4u * k) = sum;
        }
    }

    // the attitude along the path: the slerp of the matrices at kFrom and kTo; its third row becomes the direction.
    // `quats` = three quadword slots on the stack, `matrix` = the slot the rotation is built in.
    void orientAlongPath202(uint32_t self, uint32_t quats, uint32_t matrix, float t)
    {
        const uint32_t first = quats, second = quats + 0x10u, out = quats + 0x20u;
        Axl_QuatIdentity(gptr<float>(first));
        Axl_QuatIdentity(gptr<float>(second));
        Axl_QuatIdentity(gptr<float>(out));
        Common_MatrixToQuaternion_C00066(gptr<float>(first), gptr<const float>(self + kFrom));
        Common_MatrixToQuaternion_C00066(gptr<float>(second), gptr<const float>(self + kTo));
        Axl_QuatSlerp_C04807(gptr<float>(out), gptr<float>(first), gptr<float>(second), t);
        t35vu::makeIdentity(matrix);
        Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(out));
        copyMatrix202(self + kMatrix, matrix);
        copyQuad202(self + kDirection, self + kMatrix + 0x20u);
    }

    // the timer at self + `word` runs up to `limit` by dt
    void advanceTimer202(uint32_t self, uint32_t word, float limit, float dt)
    {
        const float timer = at<float>(self + word);
        at<float>(self + word) = timer < limit ? timer + dt : limit;
    }

    // the object of the scene table the game's current index names (the table read before the index, as the original)
    uint32_t sceneObject202()
    {
        const uint32_t game = at<uint32_t>(kData_Ptr_GameGlobal_t202);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t table = at<uint32_t>(at<uint32_t>(kData_Ptr_SceneRoot_t202) + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(game));
#else
        const uint32_t index = at<uint32_t>(game + kIndex);
        const uint32_t table = at<uint32_t>(at<uint32_t>(kData_Ptr_SceneRoot_t202) + 0xcu);
#endif
        return at<uint32_t>(table + (index << 2));
    }

    // the point between this object and `goal` (C01699 writes it to `point`), then turn towards it
    void approach202(uint32_t self, uint32_t point, uint32_t goal, float dt)
    {
        const gptr<void> game(at<uint32_t>(kData_Ptr_GameGlobal_t202));
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(game, gptr<float>(point), gptr<float>(self + kPosition),
                                                            gptr<float>(goal));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_TrackTargetDirection_C06891(gptr<void>(self), gptr<float>(point), dt);
#else
        Game_TrackTargetDirection_C02148(gptr<void>(self), gptr<float>(point), dt);
#endif
    }

    // state 0: with the target in range (`distance` <= self + kNear) pick an aim direction; approach the target
    void pickAim202(uint32_t self, uint32_t sp, float dt, float distance)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // the object's two axes: the first turned by a random angle about the second, then the second by pi/16 about it
        if (distance <= at<float>(self + kNear))
        {
            const uint32_t forward = sp + 0x10u, axis = sp + 0x20u, quat = sp + 0x30u, matrix = sp + 0x40u;
            Game_CopyQuadFromChildVfn78_C02176(gptr<void>(self), gptr<void>(forward));
            Game_CopySubObjectQuad_C02178(gptr<void>(self), gptr<void>(axis));
            normaliseAt202(forward);
            normaliseAt202(axis);
            Axl_QuatIdentity(gptr<float>(quat));
            const float random = static_cast<float>(static_cast<int32_t>(Axl_NextRandomFromGlobalState()));
            const float part = ::ga2::fdivS(random, floatFromBits(0x4effffffu)) * floatFromBits(kPi);
            Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(axis), part + part);
            Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
            at<uint32_t>(forward + 0xcu) = 0u;
            t35vu::multiplyRows(forward, matrix, forward, 1);
            Axl_QuatIdentity(gptr<float>(quat));
            Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(forward), floatFromBits(0x3e490fdau)); // pi / 16
            Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
            at<uint32_t>(axis + 0xcu) = 0u;
            t35vu::multiplyRows(axis, matrix, self + kAim, 1);
            normaliseAt202(self + kAim);
            at<uint32_t>(self + kState) = 1u;
        }
#else
        // a random spread direction; state 2 at once when the target is small against this object
        if (distance <= at<float>(self + kNear))
        {
            const float ownRadius = Game_GetFloatByState16C(gptr<void>(self));
            const float own = ownRadius * at<float>(self + kScale);
            const float otherRadius = Game_GetFloatByState16C(gptr<void>(at<uint32_t>(self + kTarget)));
            const float other = otherRadius * at<float>(at<uint32_t>(self + kTarget) + kScale);
            const float sum = own + other;
            const float ratio = ::ga2::fdivS(other, own);
            Game_RandomSpreadDirection_C02141(gptr<void>(self), gptr<void>(self + kAim), distance, sum);
            at<uint32_t>(self + kState) = 1u;
            if (ratio < at<float>(at<uint32_t>(kData_Ptr_GameGlobal_t202) + kLimit))
                at<uint32_t>(self + kState) = 2u;
        }
#endif
        approach202(self, sp, at<uint32_t>(self + kTarget) + kPosition, dt);
    }

    // state 2: far enough from the target (and not turning) back to state 0; the swing step
    void leave202(uint32_t self, float dt, float distance)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        if (at<float>(self + kFar) <= distance && at<uint32_t>(self + kTurnBusy) == 0u)
            at<uint32_t>(self + kState) = 0u;
        Game_SelectSwingTargets_C06892(gptr<void>(self), dt);
#else
        if (at<float>(self + kFar) <= distance && at<uint32_t>(self + kTurnBusy) == 0u)
            at<uint32_t>(self + kState) = 0u;
        // the target's word +0x168 picks one of this unit's words; the class test is the target's too (a0 still holds it:
        // the `daddu a0, s3` of the bnel's slot runs only when the branch is taken)
        const uint32_t target = at<uint32_t>(self + kTarget);
        const uint32_t kind = at<uint32_t>(target + 0x168u);
        if (at<uint32_t>(self + (kind << 2) + kKeys) == 1u && Game_IsWord16COneOrConst(gptr<void>(target)) == 1u)
            at<uint32_t>(self + kState) = 0u;
        Game_ResetFloatsAndStepSwing_C02179(gptr<void>(self), dt);
#endif
    }

    // state 6: close in on the target (or ride the path into it once near), sp + 0xc0 .. 0x130 on Zettai
    void closeIn202(uint32_t self, uint32_t sp, float dt)
    {
        const uint32_t locals = sp - kShift;
        const uint32_t position = self + kPosition;
        Game_CopyQuadwordToOutput_C02135(gptr<void>(at<uint32_t>(self + kTarget)), gptr<void>(self + kP1));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const float radius = Game_GetFloatByRange168(gptr<void>(at<uint32_t>(self + kTarget)));
#else
        const float radius = Game_GetFloatByState16C(gptr<void>(at<uint32_t>(self + kTarget)));
#endif
        const float reach = distance202(self + kP1, position) + radius;
        const uint32_t target = at<uint32_t>(self + kTarget);
        const float speed = at<float>(target + kSpeed);
        float timer = at<float>(self + kTimerIn);
        const bool near = speed == 0.0f && reach <= floatFromBits(0x45354000u); // 2900
        if (!(near || 0.0f < timer))
        {
            approach202(self, sp, self + kP1, dt);
        }
        else
        {
            if (timer == 0.0f)
            {
                // the path starts: from where the object is and heads, to the target along the target's rotation
                const uint32_t object = sceneObject202();
                at<float>(object + 0x158u) = 0.0f;
                at<float>(self + kSpeed) = 0.0f;
                at<float>(self + kSwingB) = 0.0f;
                copyQuad202(self + kP0, position);
                copyQuad202(self + kM0, self + kDirection);
                copyMatrix202(self + kFrom, self + kMatrix);
                t35vu::makeIdentity(self + kTo);
                Game_BuildObjectRotation_C02128(gptr<void>(at<uint32_t>(self + kTarget)), gptr<void>(self + kTo));
                copyQuad202(self + kM1, self + kTo + 0x20u);
                timer = at<float>(self + kTimerIn);
            }
            const float t = ::ga2::fdivS(timer, floatFromBits(0x40a00000u)); // 5 seconds
            const uint32_t basis = locals + 0xc0u, kept = locals + 0xd0u, keptTangent = locals + 0xe0u;
            Game_HermiteBasis_C02001(t, sx202p(self), gptr<float>(basis));
            Libc_memset(gptr<void>(kept), 0, 0x10u);
            copyQuad202(kept, position);
            hermitePosition202(self, basis, reach * floatFromBits(0x3fc00000u));
            Libc_memset(gptr<void>(keptTangent), 0, 0x10u);
            copyQuad202(keptTangent, self + kM1);
            orientAlongPath202(self, locals + 0xf0u, locals + 0x120u, t);
            if (t == 1.0f)
            {
                // arrived: hand over to the target
                Game_SetWordMember_C01697(gptr<void>(at<uint32_t>(kData_Ptr_GameGlobal_t202)), 2u);
                const uint32_t other = at<uint32_t>(self + kTarget);
                at<uint32_t>(self + kDone) = 1u;
                const uint32_t others = at<uint32_t>(other + kTarget);
                at<uint32_t>(self + kState) = 7u;
                at<uint32_t>(self + kTargetsTarget) = others;
                Game_LinkPositiveResource_C01934(gptr<void>(other), gptr<void>(self));
                const uint32_t again = at<uint32_t>(self + kTarget);
                at<uint32_t>(self + kKeptTarget) = again;
                (void)Common_SelectEntryByIndex(gptr<void>(at<uint32_t>(again + kModel)),
                                                at<int32_t>(again + kModel + 4u));
                at<uint32_t>(self + kTimerIn) = 0u;
                const uint32_t motion = at<uint32_t>(at<uint32_t>(self + kTarget) + kModel + 4u);
                if (motion == 0u || motion == 4u)
                    at<int32_t>(self + kSide) = static_cast<int32_t>(Common_RandomNext31()) % 2;
                else
                    at<uint32_t>(self + kSide) = 0u;
                return;
            }
            if (at<float>(self + kReachTime) <= t)
            {
                at<uint32_t>(self + kReached) = 1u;
                const uint32_t object = sceneObject202();
                Game_StepTimedRamp_C02633(dt, gptr<void>(object), 1u);
            }
            advanceTimer202(self, kTimerIn, floatFromBits(0x40a00000u), dt);
            at<uint32_t>(self + kSwing) = 0u;
            Game_StepSwingRotation(gptr<void>(self), dt);
        }
        if (at<uint32_t>(kData_Word_DebugText_t202) == at<uint32_t>(kData_Word_DebugText_t202 + 4u))
        {
            const uint32_t motion = at<uint32_t>(at<uint32_t>(self + kTarget) + kModel + 4u);
            Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_DebugText_t202),
                                              gptr<const char>(kData_Str_SelectedPath_t202), sx202p(motion), 0u, 0u, 0u,
                                              0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    // state 7: play the target's motion; when it has ended put this object where the motion's frame leaves it
    void ride202(uint32_t self, uint32_t sp, float dt)
    {
        Common_UpdateModelMotion_C00398(gptr<void>(at<uint32_t>(at<uint32_t>(self + kTarget) + kModel)), dt);
        if (Common_IsWord100One_C00407(gptr<void>(at<uint32_t>(at<uint32_t>(self + kTarget) + kModel))) != 1u)
        {
            const uint32_t root = at<uint32_t>(kData_Ptr_SceneRoot_t202);
            at<uint32_t>(self + kState) = 8u;
            const uint32_t table = at<uint32_t>(root + 0xcu);
            at<uint32_t>(self + kEnded) = 0u;
            at<uint32_t>(at<uint32_t>(table + 4u) + 0x158u) = 0u;
            return;
        }
        const uint32_t target = at<uint32_t>(self + kTarget);
        at<uint32_t>(self + kSpeed) = 0u;
        t35vu::makeIdentity(at<uint32_t>(target + kModel) + 0x90u);
        const uint32_t record = Common_CurrentRecordWord4(
            gptr<void>(at<uint32_t>(at<uint32_t>(self + kTarget) + kModel)));
        const uint32_t node = at<uint32_t>(record + 4u);
        if (node == 0u)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kBreak = 0x0017589cu;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kBreak = 0x00180334u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBreak = 0x0017733cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBreak = 0x00184214u;
#else
            constexpr uint32_t kBreak = 0x00180e54u;
#endif
            trap::assertionFailed({kData_Str_AssertFmt_t202, kData_Str_AssertFile_t202, 0x225u,
                                   kData_Str_AssertFunc_t202, kData_Str_AssertExpr_t202},
                                  kBreak);
        }
        const uint32_t position = self + kPosition;
        copyQuad202(self + kLastPosition, position);
        const uint32_t frame = sp + 0x160u - kShift;
        copyMatrix202(frame, node + 0x70u);
        if (at<uint32_t>(self + kSide) != 0u)
            for (uint32_t row = 0; row < 4u; ++row)
                at<float>(frame + 0x10u * row) = -at<float>(frame + 0x10u * row);
        t35vu::multiplyRows(frame, at<uint32_t>(self + kTarget) + kMatrix, frame, 4);
        if (at<uint32_t>(self + kSide) != 0u)
            for (uint32_t k = 0; k < 3u; ++k)
                at<float>(frame + 4u * k) = -at<float>(frame + 4u * k);
        sceVu0TransMatrix(gptr<float>(frame), gptr<float>(frame),
                          gptr<float>(at<uint32_t>(self + kTarget) + kPosition));
        copyQuad202(position, frame + 0x30u);
        copyQuad202(self + kDirection, frame + 0x20u);
        copyMatrix202(self + kMatrix, frame);
        // the virtual at vtable +0x78 of the view object: the matrix it shows
        const uint32_t view = at<uint32_t>(self + kView);
        const uint32_t entry = at<uint32_t>(view) + 0x78u;
        const int32_t offset = at<int16_t>(entry);
        const uint32_t function = at<uint32_t>(entry + 4u);
        const uint32_t shown = ::ga2::call<uint32_t(uint32_t, uint32_t)>(function, view + static_cast<uint32_t>(offset), view);
        copyMatrix202(shown, frame);
        Game_StepSwingRotation(gptr<void>(self), dt);
    }

    // state 8, the start of a path past the target: a random one of three, from here to a point behind the target
    void startPass202(uint32_t self, uint32_t sp)
    {
        const uint32_t locals = sp - kShift;
        const uint32_t position = self + kPosition;
        const uint32_t away = locals + 0x1a0u, up = locals + 0x1b0u, velocity = locals + 0x1c0u,
                       scratch = locals + 0x1d0u, offset = locals + 0x1e0u, turn = locals + 0x1f0u,
                       quat = locals + 0x230u, axis = locals + 0x240u, side = locals + 0x250u,
                       spill = locals + 0x2f0u;
        Libc_memset(gptr<void>(velocity), 0, 0x10u);
        const uint32_t first = at<uint32_t>(self + kTarget);
        Game_CopyQuadFromObjectVfn_C02177(gptr<void>(first), gptr<void>(velocity));
        {
            const uint32_t target = at<uint32_t>(self + kTarget);
            vu::Vec vf4 = vu::lqc2(position);
            const vu::Vec vf5 = vu::lqc2(target + kPosition);
            vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::sqc2(away, vf4);
        }
        normaliseAt202(away);
        crossTo202(away, at<uint32_t>(self + kTarget) + kDirection, up);
        float angle = Libc_acosf_C05483(dot202(away, at<uint32_t>(self + kTarget) + kDirection));
        const float sideSign = floatFromBits(at<float>(up + 4u) < 0.0f ? kOne : kMinusOne);
        const float frontSign = floatFromBits(at<float>(velocity + 4u) < 0.0f ? kMinusOne : kOne);
        angle = angle * sideSign;
        at<float>(self + kAngle) = angle * frontSign;
        const int32_t pick = static_cast<int32_t>(Common_RandomNext31()) % 3;
        const uint32_t flip = at<uint32_t>(self + kSide);
        float step = at<float>(self + kAngleStep);
        at<int32_t>(self + kPick) = pick;
        if (flip == 0u)
            step = -step;

        // the angle advanced by the step (degrees), wrapped to (-pi, pi]
        const float twoPi = floatFromBits(kTwoPi), pi = floatFromBits(kPi);
        step = step * pi;
        float sum = at<float>(self + kAngle);
        step = ::ga2::fdivS(step, floatFromBits(0x43340000u)); // 180
        sum = sum + step;
        float wrapped = Libc_modff(::ga2::fdivS(sum, twoPi), gptr<float>(scratch)) * twoPi;
        if (pi < wrapped)
            wrapped = wrapped - twoPi;
        else if (wrapped <= floatFromBits(kMinusPi))
            wrapped = wrapped + twoPi;
        at<float>(self + kAngle) = wrapped;

        const uint32_t radii = self + kRadius;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        (void)Game_CopyRange10Floats_C06920(gptr<void>(at<uint32_t>(self + kTarget)), gptr<void>(radii),
                                            gptr<void>(radii + 4u));
#else
        Game_CopySelectedFloatPair_C02219(gptr<void>(at<uint32_t>(self + kTarget)), gptr<void>(radii),
                                          gptr<void>(radii + 4u));
#endif
        {
            const uint32_t target = at<uint32_t>(self + kTarget);
            at<uint32_t>(spill) = self + kP0;
            at<float>(scratch) = at<float>(target + kTargetSize);
        }
        copyQuad202(self + kP0, position);
        {
            vu::Vec vf4 = vu::lqc2(position);
            const vu::Vec vf5 = vu::lqc2(self + kLastPosition);
            vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::sqc2(self + kM0, vf4);
        }
        normaliseAt202(self + kM0);
        Libc_memset(gptr<void>(offset), 0, 0x10u);
        float x = at<float>(radii + 4u) * at<float>(scratch);
        x = x * Libc_sinf(at<float>(self + kAngle));
        float z = at<float>(radii) * at<float>(scratch);
        at<float>(offset) = x;
        z = z * Libc_cosf(at<float>(self + kAngle));
        at<float>(offset + 8u) = z;
        t35vu::multiplyRows(offset, at<uint32_t>(self + kTarget) + kMatrix, offset, 1);
        t35vu::makeIdentity(turn);

        if (at<uint32_t>(self + kPick) != 0u)
        {
            // paths 1 and 2 are tilted 15 degrees one way or the other about the target's first axis
            Libc_memset(gptr<void>(axis), 0, 0x10u);
            Game_CopyQuadFromChildVfn78_C02176(gptr<void>(at<uint32_t>(self + kTarget)), gptr<void>(axis));
            const float tilt = floatFromBits(at<uint32_t>(self + kPick) == 1u ? 0xbe860a91u : 0x3e860a91u);
            Axl_QuatIdentity(gptr<float>(quat));
            Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(axis), tilt);
            Axl_QuatToMatrix(gptr<float>(turn), gptr<float>(quat));
        }
        t35vu::multiplyRows(offset, turn, offset, 1);

        {
            const uint32_t target = at<uint32_t>(self + kTarget);
            vu::Vec vf4 = vu::lqc2(offset);
            const vu::Vec vf5 = vu::lqc2(target + kPosition);
            vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::sqc2(self + kP1, vf4);
        }
        {
            const uint32_t target = at<uint32_t>(self + kTarget);
            vu::Vec vf4 = vu::lqc2(target + kPosition);
            const vu::Vec vf5 = vu::lqc2(self + kP1);
            vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::sqc2(self + kM1, vf4);
        }
        normaliseAt202(self + kM1);
        copyMatrix202(self + kFrom, self + kMatrix);
        t35vu::multiplyRows(velocity, turn, velocity, 1);
        Libc_memset(gptr<void>(side), 0, 0x10u);
        negateQuad202(velocity, velocity);
        crossTo202(self + kM1, velocity, side);
        normaliseAt202(side);
        t35vu::makeIdentity(self + kTo);
        copyQuad202(self + kTo, side);
        negateQuad202(self + kTo + 0x10u, velocity);
        copyQuad202(self + kTo + 0x20u, self + kM1);
        copyQuad202(self + kM1, side);
        if (at<uint32_t>(self + kSide) != 0u)
            negateQuad202(self + kM1, self + kM1);
        const float left = distance202(at<uint32_t>(spill), self + kP1);
        at<float>(kData_Float_ReachDistance_t202) = left;
    }

    // state 8: fly the path past the target
    void pass202(uint32_t self, uint32_t sp, float dt)
    {
        const uint32_t locals = sp - kShift;
        const uint32_t position = self + kPosition;
        float timer = at<float>(self + kTimerOut);
        if (timer == 0.0f)
        {
            startPass202(self, sp);
            timer = at<float>(self + kTimerOut);
        }
        const float t = ::ga2::fdivS(timer, at<float>(self + kDuration));
        const uint32_t basis = locals + 0x260u, kept = locals + 0x270u;
        Game_HermiteBasis_C02001(t, sx202p(self), gptr<float>(basis));
        Libc_memset(gptr<void>(kept), 0, 0x10u);
        copyQuad202(kept, position);
        hermitePosition202(self, basis, floatFromBits(0x43bb8000u)); // 375
        orientAlongPath202(self, locals + 0x280u, locals + 0x2b0u, t);
        if (t == 1.0f)
        {
            at<uint32_t>(self + kTimerOut) = 0u;
            at<uint32_t>(self + kState) = 9u;
        }
        else
        {
            advanceTimer202(self, kTimerOut, at<float>(self + kDuration), dt);
        }
    }
}

// orig zettai 0x00174fb0, mugen-1 0x0017fb60, mugen-2 0x00176a50, eigou-1 0x00183a40, eigou-2 0x00180680; cluster C01977
// descriptive name: one frame of a unit's run at its target (self +0x2fc; +0x340, eigou-1 +0x360) by the state word
// (+0x5ec; +0x648 / +0x720), `distance` being the gap to the target: 0 approach and pick an aim direction, 1 turn onto it,
// 2 leave, 3 and 4 go to 0 and 2, 6 close in and ride the path into the target, 7 the target's motion, 8 fly a path past
// the target, then 9. The previous state is kept (+0xabc; +0xc80 / +0xd80). Frame 0x370 (0x300): s0 .. s7, fp from
// +0x300 (+0x290), ra +0x348 (+0x2d8), f20 .. f22 from +0x350 (+0x2e0).
void Game_UnitPathUpdate_C01977(gptr<void> self, float dt, float distance)
{
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(kFrameSize);
    w199::saveRegisters(frame, 9u, 0x348u - kShift, 0x300u - kShift);
    w199::saveFloats(frame, 3u, 0x350u - kShift);
    const uint32_t sp = frame.addr();
    const uint32_t state = at<uint32_t>(s + kState);
    at<uint32_t>(s + kPrevious) = state;
    switch (state)
    {
    case 0u:
        pickAim202(s, sp, dt, distance);
        break;
    case 1u:
        turnToAim202(s, sp + kWork, dt);
        break;
    case 2u:
        leave202(s, dt, distance);
        break;
    case 3u:
        at<uint32_t>(s + kState) = 0u;
        break;
    case 4u:
        at<uint32_t>(s + kState) = 2u;
        break;
    case 6u:
        closeIn202(s, sp, dt);
        break;
    case 7u:
        ride202(s, sp, dt);
        break;
    case 8u:
        pass202(s, sp, dt);
        break;
    default:
        break;
    }
}
GA2_END_DISC_NS
