// Wave t175, game: the per-frame aiming update of a unit (CUnit::vfn_5 by the vtable). C02142 is the Mugen 1 / Eigou
// program, C06886 the Zettai / Mugen 2 one. The state word: 0 wait for the target to come in range and pick an aim
// direction, 1 turn onto it, 2 wait for the target to leave. VU0 macro sequences as the original issues them.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    constexpr uint32_t kAligned = 0x3f7fbe76u; // 0.999
    constexpr uint32_t kPi = 0x40490fdau, kSixteenth = 0x3e490fdau;

    // swc1 of f20 upwards at `offset`, one every 8 bytes
    void saveFloats175(const ::ga2::GuestFrame &frame, uint32_t offset, uint32_t count)
    {
        for (uint32_t i = 0u; i < count; ++i)
            ::ga2::store<float>(frame.addr() + offset + i * 8u, ::ga2::g_env.ctx->f[20u + i]);
    }

    // |a - b| over x, y, z: vsub.xyz vf5 = a - b; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q, vf5x
    float distance175(uint32_t a, uint32_t b)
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

    // vmul.xyz vf4 = a * b; vaddy.x; vaddz.x; qmfc2 t9, vf4
    float dot175(uint32_t a, uint32_t b)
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

    void normalise175(uint32_t address)
    {
        const vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        vf6 = t35vu::normalise(vf4, vf5, vf6);
        vu::sqc2(address, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
    }

    // State 1: not yet on the aim direction: turn the direction and the four rows of the matrix towards it by at most
    // turn * dt (C00067; the identity is built in `work`); on it: state 2.
    void turnToAim175(uint32_t self, uint32_t work, uint32_t direction, uint32_t aim, uint32_t matrix, uint32_t turn,
                      uint32_t state, float dt)
    {
        if (!(dot175(direction, aim) < floatFromBits(kAligned)))
        {
            at<uint32_t>(self + state) = 2u;
            return;
        }
        t35vu::makeIdentity(work);
        const float step = at<float>(self + turn) * dt;
        (void)Common_BuildAlignRotation_C00067(gptr<float>(work), gptr<float>(direction), gptr<float>(aim), step);
        t35vu::multiplyRows(direction, work, direction, 1);
        t35vu::multiplyRows(self + matrix, work, self + matrix, 4);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00189338, eigou-1 0x0018e490, eigou-2 0x00189e58; cluster C02142
// descriptive name. In state 0, with the target (self +0x340) in range, picks a random aim direction (C02141) and goes to
// state 1, or 2 when the targets radius is below the global ratio; then runs C02148 towards the point C01699 gives. Eigou 1
// instead aims at a copy of the targets position (or of self +0x370 while +0x3bc is set; no aim pick while +0x3b4 is set).
void Game_UnitAimUpdate_C02142(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTarget = 0x360u, kState = 0x720u, kScale = 0x968u, kNear = 0x3d4u, kFar = 0x3d0u, kAim = 0x730u,
                       kTurn = 0x278u, kMatrix = 0x870u, kLimit = 0x62cu, kFrame = 0xb0u, kWork = 0x20u,
                       kSaves = 0x60u, kRaSave = 0x80u;
#else
    constexpr uint32_t kTarget = 0x340u, kState = 0x648u, kScale = 0x860u, kNear = 0x3a4u, kFar = 0x3a0u, kAim = 0x650u,
                       kTurn = 0x26cu, kMatrix = 0x780u, kLimit = 0x580u, kFrame = 0x90u, kWork = 0x10u,
                       kSaves = 0x50u, kRaSave = 0x68u;
#endif
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(kFrame);
    const uint32_t sp = frame.addr();
    const uint32_t position = s + 0x190u;
    w114::save(frame, kSaves + 0x00u, w114::kS0);
    w114::save(frame, kSaves + 0x08u, w114::kS1);
    w114::save(frame, kSaves + 0x10u, w114::kS2);
#if GA2_DISC_IS(EIGOU_1)
    w114::save(frame, kSaves + 0x18u, w114::kS3);
#endif
    w114::save(frame, kRaSave, w114::kRa);
    saveFloats175(frame, kRaSave + 0x08u, 4u);
    const float firstRadius = Game_GetFloatByState16C(gptr<void>(at<uint32_t>(s + kTarget)));
    const uint32_t first = at<uint32_t>(s + kTarget);
    const float separation = distance175(position, first + 0x190u);
    const float scaled = firstRadius * at<float>(first + kScale);
    const int32_t state = at<int32_t>(s + kState);
    const float gap = separation - scaled;

    if (state == 0)
    {
        const auto pick = [&]() {
            const float targetRadius = Game_GetFloatByState16C(gptr<void>(first));
            const float ownRadius = Game_GetFloatByState16C(self);
            const float range = at<float>(s + kNear) + targetRadius + ownRadius;
            if (!(gap <= range))
                return;
            const float ownScaled = Game_GetFloatByState16C(self) * at<float>(s + kScale);
            const float otherRadius = Game_GetFloatByState16C(gptr<void>(at<uint32_t>(s + kTarget)));
            const float otherScaled = otherRadius * at<float>(at<uint32_t>(s + kTarget) + kScale);
            const float sum = ownScaled + otherScaled;
            const float ratio = ::ga2::fdivS(otherScaled, ownScaled);
            Game_RandomSpreadDirection_C02141(self, gptr<void>(s + kAim), gap, sum);
            at<uint32_t>(s + kState) = 1u;
            if (ratio < at<float>(at<uint32_t>(kData_Ptr_GameGlobal_t175) + kLimit))
                at<uint32_t>(s + kState) = 2u;
        };
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t point = sp + 0x10u;
        if (at<uint32_t>(s + 0x3bcu) == 0u)
        {
            ::ga2::store128(point, ::ga2::load128(first + 0x190u));
            ::ga2::setGpr128(25, ::ga2::load128(first + 0x190u));
            if (at<uint32_t>(s + 0x3b4u) == 0u)
                pick();
        }
        else
        {
            ::ga2::store128(point, ::ga2::load128(s + 0x370u));
            ::ga2::setGpr128(25, ::ga2::load128(s + 0x370u));
        }
#else
        pick();
        const uint32_t point = at<uint32_t>(s + kTarget) + 0x190u;
#endif
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(at<uint32_t>(kData_Ptr_GameGlobal_t175)),
                                                            gptr<float>(sp), gptr<float>(position), gptr<float>(point));
        Game_TrackTargetDirection_C02148(self, gptr<float>(sp), dt);
    }
    else if (state == 1)
    {
        turnToAim175(s, sp + kWork, s + 0x1a0u, s + kAim, kMatrix, kTurn, kState, dt);
    }
    else if (state == 2)
    {
        const float radius = Game_GetFloatByState16C(gptr<void>(first));
        if (at<float>(s + kFar) + radius <= gap)
            at<uint32_t>(s + kState) = 0u;
        Game_ResetFloatsAndStepSwing_C02179(self, dt);
    }
}
#else
// orig zettai 0x0017e4b0, mugen-2 0x0017ff50; cluster C06886
// descriptive name. In state 0, with the target (self +0x2fc) in range, builds the aim direction at self +0x5f0 from the
// objects two axes (C02176 turned by a random angle about C02178, then C02178 turned by pi/16 about the result) and picks
// state 2 for the classes 0, 10 and 50, else 1; then runs C06891 towards the point C01699 gives.
void Game_UnitAimUpdate_C06886(gptr<void> self, float dt)
{
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(0x110u);
    const uint32_t sp = frame.addr();
    const uint32_t position = s + 0x180u;
    w114::save(frame, 0xd0, w114::kS2);
    w114::save(frame, 0xe8, w114::kS5);
    w114::save(frame, 0xc0, w114::kS0);
    w114::save(frame, 0xc8, w114::kS1);
    w114::save(frame, 0xd8, w114::kS3);
    w114::save(frame, 0xe0, w114::kS4);
    w114::save(frame, 0xf0, w114::kRa);
    saveFloats175(frame, 0xf8u, 3u);
    const float firstRadius = Game_GetFloatByRange168(gptr<void>(at<uint32_t>(s + 0x2fcu)));
    const uint32_t first = at<uint32_t>(s + 0x2fcu);
    const float separation = distance175(position, first + 0x180u);
    const float scaled = firstRadius * at<float>(first + 0x7f0u);
    const int32_t state = at<int32_t>(s + 0x5ecu);
    const float gap = separation - scaled;

    if (state == 0)
    {
        const float targetRadius = Game_GetFloatByRange168(gptr<void>(first));
        const float ownRadius = Game_GetFloatByRange168(self);
        const float range = at<float>(s + 0x350u) + targetRadius + ownRadius;
        if (gap <= range)
        {
            const uint32_t forward = sp + 0x10u, axis = sp + 0x20u, quat = sp + 0x30u, matrix = sp + 0x40u;
            Game_CopyQuadFromChildVfn78_C02176(self, gptr<void>(forward));
            Game_CopySubObjectQuad_C02178(self, gptr<void>(axis));
            normalise175(forward);
            normalise175(axis);
            Axl_QuatIdentity(gptr<float>(quat));
            int32_t random;
            do
                random = static_cast<int32_t>(Common_RandomNext31()) % 256;
            while (static_cast<float>(random) == 0.0f);
            const float part = ::ga2::fdivS(1.0f, static_cast<float>(random)) * floatFromBits(kPi);
            Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(axis), part + part);
            Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
            at<uint32_t>(sp + 0x1cu) = 0u;
            t35vu::multiplyRows(forward, matrix, forward, 1);
            Axl_QuatIdentity(gptr<float>(quat));
            Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(forward), floatFromBits(kSixteenth));
            Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
            at<uint32_t>(sp + 0x2cu) = 0u;
            t35vu::multiplyRows(axis, matrix, s + 0x5f0u, 1);
            uint32_t next = 2u;
            if (Game_RangeBaseOfWord168(self) != 10 && Game_RangeBaseOfWord168(self) != 0 &&
                Game_RangeBaseOfWord168(self) != 50)
                next = 1u;
            at<uint32_t>(s + 0x5ecu) = next;
        }
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(
            gptr<void>(at<uint32_t>(kData_Ptr_GameGlobal_t175)), gptr<float>(sp), gptr<float>(position),
            gptr<float>(at<uint32_t>(s + 0x2fcu) + 0x180u));
        Game_TrackTargetDirection_C06891(self, gptr<float>(sp), dt);
    }
    else if (state == 1)
    {
        turnToAim175(s, sp + 0x80u, s + 0x190u, s + 0x5f0u, 0x710u, 0x230u, 0x5ecu, dt);
    }
    else if (state == 2)
    {
        const float radius = Game_GetFloatByRange168(gptr<void>(first));
        if (at<float>(s + 0x34cu) + radius <= gap)
            at<uint32_t>(s + 0x5ecu) = 0u;
        Game_SelectSwingTargets_C06892(self, dt);
    }
}
#endif
GA2_END_DISC_NS
