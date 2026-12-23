// t222: CUnitCrest::vfn_9 (C01958) and CUnit::vfn_9 (C02144), the Eternity Lovers engine only.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
namespace
{
    uint32_t unitAt222c(uint32_t index)
    {
        const gptr<void> game(load<uint32_t>(kData_Ptr_Game_t222));
#if GA2_FAMILY_IS(B)
        return Game_GetTableWord178(game, static_cast<int32_t>(index));
#else
        return Game_GetTableWord174(game, static_cast<int32_t>(index));
#endif
    }
}

// orig mugen-1 0x0017dee0, eigou-1 0x00181d30, eigou-2 0x0017ea00; cluster C01958
// Descriptive name: while the owner at +0x344 lives, looks through the flagged units 0 .. game+0x2b8 for one the owner
// has marked (owner+0x3d0 + 4 * index) that is not the current target and whose surface is nearer than +0x3a0; it
// becomes the target (+0x340, state 5). Then the aim update. Without a live owner the unit resets to itself. Frame 0x50:
// s0..s6 +0..+0x30, ra +0x38, f20 +0x40, f21 +0x48.
void CUnitCrest_vfn_9_C01958(gptr<void> self, float dt)
{
#if GA2_FAMILY_IS(B)
    constexpr uint32_t kOwner = 0x344u, kAlive = 0x3bcu, kHealth = 0x204u, kUnitCount = 0x2b8u, kRadiusScale = 0x860u,
                       kMarks = 0x3d0u, kTarget = 0x340u, kReach = 0x3a0u, kChanged = 0x348u, kState = 0x334u,
                       kHasRandom = 0x22cu, kTimer = 0x33cu, kBurst = 0x648u, kPhase = 0x234u;
#else
    constexpr uint32_t kOwner = 0x364u, kAlive = 0x3ecu, kHealth = 0x208u, kUnitCount = 0x308u, kRadiusScale = 0x968u,
                       kMarks = 0x400u, kTarget = 0x360u, kReach = 0x3d0u, kChanged = 0x36cu, kState = 0x354u,
                       kHasRandom = 0x238u, kTimer = 0x35cu, kBurst = 0x720u, kPhase = 0x240u;
#endif
    constexpr uint32_t kPosition = 0x190u;
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x50u);
        R5900Context *const ctx = ::ga2::g_env.ctx;
        const uint32_t sp = frame.addr();
        w114::save(frame, 0x00u, w114::kS0);
        store<float>(sp + 0x48u, ctx->f[21]);
        for (uint32_t i = 1; i < 7u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x38u, w114::kRa);
        store<float>(sp + 0x40u, ctx->f[20]);

        const uint32_t owner = load<uint32_t>(object + kOwner);
        bool alive = owner != 0u;
#if !GA2_FAMILY_IS(B)
        alive = alive && load<uint32_t>(owner + 0x184u) != 0u;
#endif
        alive = alive && load<uint32_t>(owner + kAlive) != 0u && load<int32_t>(owner + kHealth) > 0;
        if (!alive)
        {
            const uint32_t random = load<uint32_t>(object + kHasRandom);
            store<uint32_t>(object + kState, 0u);
            store<uint32_t>(object + kTimer, 0u);
            store<uint32_t>(object + kBurst, 0u);
            store<uint32_t>(object + kPhase, 0u);
            store<uint32_t>(object + kOwner, object);
            store<uint32_t>(object + kTarget, object);
            if (random != 0u)
                Game_RandomizeFloatPair(self);
            return;
        }

        const int32_t last = load<int32_t>(load<uint32_t>(kData_Ptr_Game_t222) + kUnitCount);
        if (last >= 0)
        {
            int32_t index = 0;
            do
            {
                const uint32_t i = static_cast<uint32_t>(index);
                if (Game_IsSlotFlagA(self, index) != 0 && unitAt222c(i) != 0u &&
                    load<uint32_t>(unitAt222c(i) + kAlive) != 0u)
                {
                    const uint32_t unit = unitAt222c(i);
                    const float radius = Game_GetFloatByState16C(gptr<void>(unit));
                    const vu::Vec vf4 = vu::lqc2(object + kPosition);
                    vu::Vec vf5 = vu::lqc2(unit + kPosition);
                    vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
                    vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
                    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
                    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
                    const float distance = vu::sqrt(vu::lane<0>(vf5));
                    vu::set(4, vf4);
                    vu::set(5, vf5);
                    vu::setQ(distance);
                    const float surface = radius * load<float>(unit + kRadiusScale);
                    if (load<uint32_t>(load<uint32_t>(object + kOwner) + i * 4u + kMarks) != 0u)
                    {
                        const float gap = distance - surface;
                        if (unitAt222c(i) != load<uint32_t>(object + kTarget) && gap < load<float>(object + kReach))
                        {
                            store<uint32_t>(object + kChanged, 1u);
                            store<uint32_t>(object + kTarget, unit);
                            store<uint32_t>(object + kState, 5u);
                            break;
                        }
                    }
                }
                ++index;
            } while (!(last < index));
        }
    }
    Game_UnitAimUpdate_C02142(self, dt);
}

// orig mugen-1 0x00189978, eigou-1 0x0018eba8, eigou-2 0x0018a498; cluster C02144
// Descriptive name: as C01958, but the candidates are the signed byte list (ending below 0) of the unit's row
// (+0x174) in the game's table. Before the search, a unit whose state +0x16c is at one end orders its target to
// state 6 and links itself to it, then calls its own method at +0x28 of the table at +8 and returns. Frame 0x40:
// s0..s4 +0..+0x20, ra +0x28, f20 +0x30.
void CUnit_vfn_9_C02144(gptr<void> self, float dt)
{
#if GA2_FAMILY_IS(B)
    constexpr uint32_t kOwner = 0x344u, kAlive = 0x3bcu, kHealth = 0x204u, kRowSize = 0x50u, kList = 0x714u,
                       kRadiusScale = 0x860u, kMarks = 0x3d0u, kTarget = 0x340u, kReach = 0x3a0u, kChanged = 0x348u,
                       kState = 0x334u, kHasRandom = 0x22cu, kTimer = 0x33cu, kBusy = 0x210u, kMotion = 0x648u;
#else
    constexpr uint32_t kOwner = 0x364u, kAlive = 0x3ecu, kHealth = 0x208u, kRowSize = 0x64u, kList = 0x7d8u,
                       kRadiusScale = 0x968u, kMarks = 0x400u, kTarget = 0x360u, kReach = 0x3d0u, kChanged = 0x36cu,
                       kState = 0x354u, kHasRandom = 0x238u, kTimer = 0x35cu, kBusy = 0x21cu, kMotion = 0x720u;
#endif
    constexpr uint32_t kPosition = 0x190u;
    const uint32_t object = self.addr;
    ::ga2::GuestFrame frame(0x40u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x08u, w114::kS1);
    store<float>(sp + 0x30u, ctx->f[20]);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);

    const uint32_t owner = load<uint32_t>(object + kOwner);
    bool alive = owner != 0u;
#if !GA2_FAMILY_IS(B)
    alive = alive && load<uint32_t>(owner + 0x184u) != 0u;
#endif
    alive = alive && load<uint32_t>(owner + kAlive) != 0u && load<int32_t>(owner + kHealth) > 0;
    if (!alive)
    {
        const uint32_t random = load<uint32_t>(object + kHasRandom);
        store<uint32_t>(object + kState, 0u);
        store<uint32_t>(object + kTimer, 0u);
        store<uint32_t>(object + kOwner, object);
        store<uint32_t>(object + kTarget, object);
        if (random != 0u)
            Game_RandomizeFloatPair(self);
        return;
    }

    if (Game_IsWord16CZeroOrLimit(self) != 0u)
    {
        const uint32_t target = load<uint32_t>(object + kTarget);
        if (load<uint32_t>(target + kBusy) == 0u && Game_IsWord16COneOrConst(gptr<void>(target)) != 0u &&
            load<uint32_t>(load<uint32_t>(object + kTarget) + kMotion) != 9u)
        {
            const uint32_t ordered = load<uint32_t>(object + kTarget);
            store<uint32_t>(ordered + kState, 6u);
            Game_LinkPositiveResource_C01934(gptr<void>(ordered), self);
            Game_LinkPositiveResourceNext_C01935(gptr<void>(load<uint32_t>(object + kTarget)), self);
            store<uint32_t>(load<uint32_t>(object + kTarget) + kTimer, 0u);
            const uint32_t slot = load<uint32_t>(object + 8u) + 0x28u;
            const int32_t adjust = ::ga2::load<int16_t>(slot);
            ::ga2::call<void(uint64_t, float)>(
                load<uint32_t>(slot + 4u),
                static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object + static_cast<uint32_t>(adjust)))),
                dt);
            return;
        }
    }

    const uint32_t row = load<uint32_t>(object + 0x174u);
    uint32_t entry = load<uint32_t>(kData_Ptr_Game_t222) + row * kRowSize + kList;
    if (load<int8_t>(entry) >= 0)
    {
        do
        {
            const uint32_t index = static_cast<uint32_t>(static_cast<int32_t>(load<int8_t>(entry)));
            const uint32_t unit = unitAt222c(index);
            if (unit != 0u && load<uint32_t>(unit + kAlive) != 0u && load<int32_t>(unit + kHealth) > 0)
            {
                const float radius = Game_GetFloatByState16C(gptr<void>(unit));
                const vu::Vec vf4 = vu::lqc2(object + kPosition);
                vu::Vec vf5 = vu::lqc2(unit + kPosition);
                vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
                vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
                vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
                vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
                const float distance = vu::sqrt(vu::lane<0>(vf5));
                vu::set(4, vf4);
                vu::set(5, vf5);
                vu::setQ(distance);
                const uint32_t mark = static_cast<uint32_t>(static_cast<int32_t>(load<int8_t>(entry)));
                const float surface = radius * load<float>(unit + kRadiusScale);
                if (load<uint32_t>(load<uint32_t>(object + kOwner) + mark * 4u + kMarks) != 0u)
                {
                    const float gap = distance - surface;
                    if (unit != load<uint32_t>(object + kTarget) && gap < load<float>(object + kReach))
                    {
                        store<uint32_t>(object + kTarget, unit);
                        store<uint32_t>(object + kChanged, 1u);
                        break;
                    }
                }
            }
            ++entry;
        } while (load<int8_t>(entry) >= 0);
    }
    Game_UnitAimUpdate_C02142(self, dt);
}
#endif
GA2_END_DISC_NS
