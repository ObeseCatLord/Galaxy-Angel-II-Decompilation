// t214: the turn of an object towards where a unit will be when its shot arrives. Names are descriptive.
#include "game/w_t214_common.h"

#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

    // lqc2 vf4; squared length into vf5; vsqrt / vdiv / vmulq into vf6; sqc2 vf6
    void normaliseAim214(uint32_t address)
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

    // lqc2 vf4; lqc2 vf5; vadd / vsub .xyzw vf4, vf4, vf5; sqc2 vf4
    void combineAim214(uint32_t first, uint32_t second, uint32_t destination, bool subtract)
    {
        vu::Vec vf4 = vu::lqc2(first);
        const vu::Vec vf5 = vu::lqc2(second);
        vf4 = subtract ? vu::sub<vu::XYZW>(vf4, vf4, vf5) : vu::add<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }
}

// orig zettai 0x0017b788, mugen-1 0x00186498, mugen-2 0x0017d228, eigou-1 0x0018a3c0, eigou-2 0x00186fb8; cluster C02085
// descriptive name: the aiming state of a unit. Adds dt to its timer; without a usable list entry (C02092) goes to state 5.
// Creates the model task from the model object's virtual call when there is none. For an entry of kind 4: finds by
// bisection (ten steps over [0, entry+0x28] s, until within 1 of the shot's range entry+0x1c * t) where the owner will be,
// turns the unit's direction and matrix towards that point by at most dt * pi / 10 (C00067; the step is measured as the
// larger of angle * dt and dt * pi / 10) and, when the step is under one degree, the speed under 0.01 and the timer past
// 0.5, goes to state 4. Frame 0xc0: point +0, predicted +0x10, direction +0x20, the current direction +0x30, the rotation
// +0x40, s0..s3 +0x80..+0x98, ra +0xa0, f20 +0xa8, f21 +0xb0.
void Game_UnitAimAhead_C02085(gptr<void> self, float dt)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTimer = 0x9b4u, kState = 0x9b0u, kEntry = 0x9b8u, kTask = 0x9f0u, kModel = 0x624u,
                       kCleared = 0x9ecu, kTarget = 0x9c4u, kOwner = 0x2fcu, kOwnerSpeed = 0x1a8u, kOwnerHeading = 0x190u,
                       kOwnerPosition = 0x180u, kDirection = 0x190u, kMatrix = 0x710u, kSpeed = 0x1a8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTimer = 0xba4u, kState = 0xba0u, kEntry = 0xba8u, kTask = 0xbe0u, kModel = 0x764u,
                       kCleared = 0xbdcu, kTarget = 0xbb4u, kOwner = 0x360u, kOwnerSpeed = 0x1b8u, kOwnerHeading = 0x1a0u,
                       kOwnerPosition = 0x190u, kDirection = 0x1a0u, kMatrix = 0x870u, kSpeed = 0x1b8u;
#else
    constexpr uint32_t kTimer = 0xaa4u, kState = 0xaa0u, kEntry = 0xaa8u, kTask = 0xae0u, kModel = 0x684u,
                       kCleared = 0xadcu, kTarget = 0xab4u, kOwner = 0x340u, kOwnerSpeed = 0x1b8u, kOwnerHeading = 0x1a0u,
                       kOwnerPosition = 0x190u, kDirection = 0x1a0u, kMatrix = 0x780u, kSpeed = 0x1b8u;
#endif
    ::ga2::GuestFrame frame(0xc0u);
    w214::save(frame, 0x88u, w114::kS1);
    w214::saveF(frame, 0xb0u, 21u);
    w214::save(frame, 0x80u, w114::kS0);
    w214::save(frame, 0x90u, w114::kS2);
    w214::save(frame, 0x98u, w114::kS3);
    w214::save(frame, 0xa0u, w114::kRa);
    w214::saveF(frame, 0xa8u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t s1 = self.addr;

    store<float>(s1 + kTimer, load<float>(s1 + kTimer) + dt);
    if (Game_SelectUsableListEntry_C02092(self) == 0u)
    {
        store<uint32_t>(s1 + kTimer, 0u);
        store<uint32_t>(s1 + kState, 5u);
        return;
    }
    if (load<uint32_t>(s1 + kTask) == 0u)
    {
        const uint32_t model = load<uint32_t>(s1 + kModel);
        const uint32_t table = load<uint32_t>(model) + 0x78u;
        const int32_t adjust = load<int16_t>(table);
        const uint32_t function = load<uint32_t>(table + 4u);
        const uint32_t matrix = ::ga2::call<uint32_t(gptr<void>)>(function, gptr<void>(model + static_cast<uint32_t>(adjust)));
        store<uint32_t>(s1 + kTask, Game_CreateModelTask_C02509(gptr<void>(matrix)).addr);
    }
    const uint32_t entry = load<uint32_t>(s1 + kEntry);
    if (load<uint32_t>(entry + 4u) != 4u)
        return;

    const uint32_t predicted = sp + 0x10u, direction = sp + 0x20u, current = sp + 0x30u, rotation = sp + 0x40u;
    {
        const uint32_t shot = entry + 8u;
        float low = 0.0f;
        float high = load<float>(shot + 0x20u);
        for (int32_t i = 0; i < 10; ++i)
        {
            const float sum = low + high;
            uint32_t owner = load<uint32_t>(s1 + kOwner);
            const float speed = load<float>(owner + kOwnerSpeed);
            const float middle = sum * 0.5f;
            const float travel = speed * middle;
            {
                vu::Vec vf4 = vu::lqc2(owner + kOwnerHeading);
                const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, travel);
                vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<vu::x>(vf5));
                vu::set(4, vf4);
                vu::set(5, vf5);
                vu::sqc2(predicted, vf4);
            }
            owner = load<uint32_t>(s1 + kOwner);
            combineAim214(owner + kOwnerPosition, predicted, predicted, false);
            owner = load<uint32_t>(s1 + kOwner);
            const uint32_t target = load<uint32_t>(s1 + kTarget);
            combineAim214(owner + kOwnerPosition, target + 0xa0u, direction, true);
            combineAim214(predicted, direction, sp, false);
            float length;
            {
                vu::Vec vf4 = vu::lqc2(sp);
                vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
                vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
                vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
                vu::set(4, vf4);
                vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
                t35vu::setGprLow(25, vu::bits(vu::q()));
                length = vu::q();
            }
            const float range = load<float>(shot + 0x14u) * middle;
            const float miss = length - range;
            if (std::fabs(miss) <= 1.0f)
                break;
            if (miss < -1.0f)
                high = middle;
            else
                low = middle;
        }
    }
    combineAim214(predicted, load<uint32_t>(s1 + kTarget) + 0xa0u, direction, true);
    normaliseAim214(direction);
    {
        const __m128i heading = ::ga2::load128(load<uint32_t>(s1 + kTarget) + 0x90u);
        ::ga2::setGpr128(25, heading);
        ::ga2::store128(current, heading);
    }
    normaliseAim214(current);
    float dot;
    {
        vu::Vec vf4 = vu::lqc2(direction);
        const vu::Vec vf5 = vu::lqc2(current);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        dot = vu::lane<vu::x>(vf4);
    }
    if (1.0f <= dot)
        dot = 1.0f;
    else if (dot <= -1.0f)
        dot = -1.0f;
    const float angle = Libc_acosf_C05483(dot);
    float step = angle * dt;
    const float limit = dt * w214::fb(0x40490fdau) * w214::fb(0x3dccccccu);
    if (step < limit)
        step = limit;
    t35vu::makeIdentity(rotation);
    (void)Common_BuildAlignRotation_C00067(gptr<float>(rotation), gptr<float>(current), gptr<float>(direction), limit);
    t35vu::multiplyRows(s1 + kDirection, rotation, s1 + kDirection, 1u);
    t35vu::multiplyRows(s1 + kMatrix, rotation, s1 + kMatrix, 4u);
    if (!(std::fabs(step) < w214::fb(0x3c8efa34u)))
        return;
    if (!(load<float>(s1 + kSpeed) < w214::fb(0x3c23d70au)))
        return;
    if (!(0.5f < load<float>(s1 + kTimer)))
        return;
    store<uint32_t>(s1 + kCleared, 0u);
    store<uint32_t>(s1 + kState, 4u);
    store<uint32_t>(s1 + kTimer, 0u);
}
GA2_END_DISC_NS
