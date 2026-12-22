// Wave t177, game: the per-frame steering of an object that looks for a way around a map boundary (VU0 macro mode).
// C06896 (zettai, mugen-2) and C02152 (mugen-1, eigou-1, eigou-2) are two layouts and two forms of it.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t177.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBlocked = 0x24cu, kReach = 0x210u, kSide = 0x214u, kVelocity = 0x190u, kPosition = 0x180u,
                       kGoal = 0x250u, kTrail = 0x320u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlocked = 0x294u, kReach = 0x258u, kSide = 0x25cu, kVelocity = 0x1a0u, kPosition = 0x190u,
                       kGoal = 0x2a0u, kTrail = 0x380u;
#else
    constexpr uint32_t kBlocked = 0x288u, kReach = 0x24cu, kSide = 0x250u, kVelocity = 0x1a0u, kPosition = 0x190u,
                       kGoal = 0x290u, kTrail = 0x360u;
#endif
    constexpr uint32_t kMapScale = 0x3a83126eu; // world to map units

    float loadF177(uint32_t address) { return ::ga2::load<float>(address); }
    void storeF177(uint32_t address, float value) { ::ga2::store<float>(address, value); }
    gptr<void> map177() { return gptr<void>(::ga2::load<uint32_t>(kData_GameObjPtr_t177)); }
    float mapScale177() { return ::ga2::floatFromBits(kMapScale); }

    // The unit vector of the xyz at `address` (vmul / vsqrt / vaddq / vdiv / vmulq), w = 0; then scaled by `length`
    // (mfc1 t9; qmtc2 t9, vf5; vmulx.xyz), stored back.
    void setLength177(uint32_t address, float length)
    {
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
        vu::Vec vf4 = vu::lqc2(address);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25, length);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<vu::x>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(address, vf4);
    }

    void addTo177(uint32_t first, uint32_t second, uint32_t destination)
    {
        vu::Vec vf4 = vu::lqc2(first);
        const vu::Vec vf5 = vu::lqc2(second);
        vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }

    // the look-ahead point (half a step of the velocity) against the map, from the position; `out` gets the crossing
    int32_t lookAhead177(uint32_t self, uint32_t out)
    {
        const float reach = loadF177(self + kReach);
        float x = loadF177(self + kVelocity);
        float z = loadF177(self + kVelocity + 8u);
        x = x * reach;
        const float half = ::ga2::floatFromBits(0x3f000000u);
        z = z * reach;
        const float scale = mapScale177();
        const float px = loadF177(self + kPosition);
        const float pz = loadF177(self + kPosition + 8u);
        x = x * half;
        const gptr<void> map = map177();
        z = z * half;
        const float bz = pz * scale;
        const float bx = px * scale;
        x = x + px;
        z = z + pz;
        x = x * scale;
        z = z * scale;
        return Game_FindCrossingMapSegmentOfWord510(x, z, bx, bz, map, gptr<float>(out));
    }

    // true: the point near the goal is free and was taken (the blocked mark is cleared); false: steer to a resolved point
    void follow177(uint32_t self, uint32_t sp, float dt)
    {
        const uint32_t position = self + kPosition, goal = self + kGoal;
        const float radius = loadF177(self + kReach) * ::ga2::floatFromBits(0x3f000000u);
        const uint32_t near = Common_PointNearSegment_C00065(radius, gptr<const void>(goal), gptr<const void>(self + kTrail),
                                                             gptr<const void>(position));
        const float scale = mapScale177();
        if (near != 0u)
        {
            float x = loadF177(position);
            float z = loadF177(self + kPosition + 8u);
            x = x * scale;
            const gptr<void> map = map177();
            z = z * scale;
            if (Game_HitTestGridCellOfWord510(map, x, z) != 0u)
            {
                ::ga2::store<uint32_t>(self + kBlocked, 0u);
                return;
            }
        }
        const uint32_t target = sp + 0x20u;
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(map177(), gptr<float>(target), gptr<float>(position),
                                                             gptr<float>(goal));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_TrackTargetDirection_C06891(gptr<void>(self), gptr<float>(target), dt);
#else
        Game_TrackTargetDirection_C02148(gptr<void>(self), gptr<float>(target), dt);
#endif
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001804d8, mugen-2 0x00181f78; cluster C06896
// descriptive name: while +0x24c is clear, looks half a step ahead on the map; a crossing sets it and puts the goal +0x250
// at side length (+0x214 times 4) from the position towards the crossing. While set: if the goal is near the segment to the
// trail point +0x320 and the position is a free cell, the mark is cleared; otherwise the direction tracks the resolved
// point. Stack: crossing at +0, direction +0x10, target +0x20.
void Game_SteerAroundBoundary_C06896(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x50, w114::kRa);
    const uint32_t sp = frame.addr(), object = self.addr;
    if (::ga2::load<uint32_t>(object + kBlocked) != 0u)
    {
        follow177(object, sp, dt);
        return;
    }
    if (lookAhead177(object, sp) == 0)
        return;
    const uint32_t direction = sp + 0x10u;
    ::ga2::store<uint32_t>(object + kBlocked, 1u);
    (void)Libc_memset(gptr<void>(direction), 0, 0x10u);
    const float x = loadF177(sp);
    const float z = loadF177(sp + 4u);
    storeF177(direction, x);
    storeF177(direction + 8u, z);
    setLength177(direction, loadF177(object + kSide) * ::ga2::floatFromBits(0x40800000u));
    addTo177(object + kPosition, direction, object + kGoal);
}
#else
// orig mugen-1 0x0018ad20, eigou-1 0x00190380, eigou-2 0x0018b840; cluster C02152
// descriptive name: as C06896 for the other object layouts, but when the look-ahead crosses it tries the directions turned
// by 0, 10, .. 350 degrees from the crossing until a goal (side length from the position) has no crossing; then the mark
// stays set (eigou-1 also requires the position's own cell to be free). No direction found: the mark is cleared.
void Game_SteerAroundBoundary_C02152(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x58, w114::kS5);
    w114::save(frame, 0x60, 22u);
    w114::save(frame, 0x68, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x58, w114::kS5);
    w114::save(frame, 0x60, w114::kRa);
#endif
    const uint32_t sp = frame.addr(), object = self.addr;
    if (::ga2::load<uint32_t>(object + kBlocked) != 0u)
    {
        follow177(object, sp, dt);
        return;
    }
    if (lookAhead177(object, sp) == 0)
        return;
    const float length = loadF177(object + kSide) * ::ga2::floatFromBits(0x40800000u);
    const float scale = mapScale177();
    ::ga2::store<uint32_t>(object + kBlocked, 1u);
    const float degree = ::ga2::floatFromBits(0x3c8efa34u);
    const uint32_t direction = sp + 0x10u, position = object + kPosition, goal = object + kGoal;
    for (int32_t turn = 0; turn < 360; turn += 10)
    {
        (void)Libc_memset(gptr<void>(direction), 0, 0x10u);
        const float angle = Axl_WrapAngle(static_cast<float>(turn) * degree);
        float cosine = Axl_Cos(angle);
        float sine = Axl_Sin(angle);
        float x = loadF177(sp);
        float z = loadF177(sp + 4u);
        x = x * cosine;
        z = z * sine;
        storeF177(direction, x + z);
        cosine = Axl_Cos(angle);
        sine = Axl_Sin(angle);
        float turned = loadF177(sp + 4u);
        float other = loadF177(sp);
        turned = turned * cosine;
        other = other * sine;
        storeF177(direction + 8u, turned - other);
        setLength177(direction, length);
        addTo177(position, direction, goal);
        float ax = loadF177(goal);
        float az = loadF177(goal + 8u);
        float bx = loadF177(position);
        ax = ax * scale;
        float bz = loadF177(position + 8u);
        az = az * scale;
        bx = bx * scale;
        const gptr<void> map = map177();
        bz = bz * scale;
        if (Game_FindCrossingMapSegmentOfWord510(ax, az, bx, bz, map, gptr<float>(0u)) == 0)
        {
#if GA2_DISC_IS(EIGOU_1)
            float px = loadF177(position);
            float pz = loadF177(position + 8u);
            px = px * scale;
            const gptr<void> cell = map177();
            pz = pz * scale;
            if (Game_HitTestGridCellOfWord510(cell, px, pz) == 0u)
                ::ga2::store<uint32_t>(object + kBlocked, 0u);
#endif
            return;
        }
    }
    ::ga2::store<uint32_t>(object + kBlocked, 0u);
}
#endif
GA2_END_DISC_NS
