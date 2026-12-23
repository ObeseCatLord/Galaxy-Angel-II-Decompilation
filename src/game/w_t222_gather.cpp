// t222: collects the targets inside a range that grows with the distance to the current one (C02084).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
    uint64_t sx222g(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // the squared length of from - to over x, y, z, left in vf5.x
    void delta222(uint32_t from, uint32_t to)
    {
        const vu::Vec vf4 = vu::lqc2(from);
        vu::Vec vf5 = vu::lqc2(to);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
    }

    // the game's unit `index`: the mugen-1 and eigou-2 engines read it through the second accessor
    uint32_t unitAt222(uint32_t index)
    {
        const gptr<void> game(load<uint32_t>(kData_Ptr_Game_t222));
#if GA2_FAMILY_IS(B)
        return Game_GetTableWord178(game, static_cast<int32_t>(index));
#else
        return Game_GetTableWord174(game, static_cast<int32_t>(index));
#endif
    }

    // whether the unit with number `id` counts for `self`: the engines after family A ask the flag table
    bool accepted222(gptr<void> self, int32_t id)
    {
#if GA2_FAMILY_IS(A)
        return Game_CheckRange168Transition(self, id) != 0;
#else
        return Game_IsSlotFlagA(self, id) != 0;
#endif
    }

    // the object's model for the unit at +0x624: its vtable's method at +0x78 gives the matrix
    uint64_t matrixOf222(uint32_t owner)
    {
        const uint32_t slot = load<uint32_t>(owner) + 0x78u;
        const int32_t adjust = load<int16_t>(slot);
        return ::ga2::call<uint64_t(uint64_t)>(load<uint32_t>(slot + 4u),
                                               sx222g(owner + static_cast<uint32_t>(adjust)));
    }
}

// orig zettai 0x0017b558, mugen-1 0x00186268, mugen-2 0x0017cff8, eigou-1 0x0018a190, eigou-2 0x00186d88; cluster C02084
// Descriptive name: the range is the distance to the current target over the spread of two constants, scaled and clamped.
// The list gets the target first and then every other live unit (up to 80, 100 on eigou-1) that C06895 (family A) or C02181 (the others) accepts and that
// lies within the range; then the two models are made from the carrier's matrix and the state becomes 3. Frame 0x60:
// s0..s7, fp +0..+0x40, ra +0x48, f20 +0x50.
void Game_GatherTargets_C02084(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kPosition = 0x180u, kTarget = 0x2fcu, kState = 0x9b0u, kFirst = 0x9c8u, kCurrent = 0x9dcu,
                       kCount = 0x9e0u, kLimit = 0x9e4u, kModel = 0x9f0u, kCarrier = 0x624u, kAlive = 0x364u,
                       kHealth = 0x1d0u, kUnits = 0x50u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kPosition = 0x190u, kTarget = 0x340u, kState = 0xaa0u, kFirst = 0xab8u, kCurrent = 0xaccu,
                       kCount = 0xad0u, kLimit = 0xad4u, kModel = 0xae0u, kCarrier = 0x684u, kAlive = 0x3bcu,
                       kHealth = 0x204u, kUnits = 0x50u;
#else
    constexpr uint32_t kPosition = 0x190u, kTarget = 0x360u, kState = 0xba0u, kFirst = 0xbb8u, kCurrent = 0xbccu,
                       kCount = 0xbd0u, kLimit = 0xbd4u, kModel = 0xbe0u, kCarrier = 0x764u, kAlive = 0x3ecu,
                       kHealth = 0x208u, kUnits = 0x64u;
#endif
    ::ga2::GuestFrame frame(0x60u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t sp = frame.addr(), object = self.addr;
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    store<float>(sp + 0x50u, ctx->f[20]);

    const uint32_t target = load<uint32_t>(object + kTarget);
    delta222(target + kPosition, object + kPosition);
    const float distance = vu::sqrt(vu::lane<0>(vu::reg(5)));
    vu::setQ(distance);
    const float spread = std::fabs(load<float>(kData_F32_AimRangeFar_t222) - load<float>(kData_F32_AimRangeNear_t222));
    const float ratio = ::ga2::fdivS(distance, spread);
    const float scale = load<float>(kData_F32_AimRangeScale_t222);
    const float floor = load<float>(kData_F32_AimRangeFloor_t222);
    float range = scale * ratio;
    if (range < floor)
        range = floor;
    else if (range < scale)
        range = scale;

    store<uint32_t>(object + kFirst, target);
    uint32_t count = 1u;
    if (static_cast<int32_t>(count) < load<int32_t>(kData_Word_AimTargetLimit_t222))
    {
        uint32_t index = 0u, slot = object + kFirst + 4u;
        for (;;)
        {
            const uint32_t unit = unitAt222(index);
            if (target != unit && unit != 0u && load<uint32_t>(unit + kAlive) != 0u &&
                load<int32_t>(unit + kHealth) > 0 &&
                accepted222(self, static_cast<int32_t>(load<uint32_t>(unit + 0x168u))))
            {
                delta222(target + kPosition, unit + kPosition);
                if (vu::lane<0>(vu::reg(5)) <= range * range)
                {
                    store<uint32_t>(slot, unit);
                    slot += 4u;
                    ++count;
                }
            }
            if (++index >= kUnits)
                break;
            if (!(static_cast<int32_t>(count) < load<int32_t>(kData_Word_AimTargetLimit_t222)))
                break;
        }
    }

    const uint32_t carrier = load<uint32_t>(object + kCarrier);
    store<uint32_t>(object + kCount, count);
    store<uint32_t>(object + kCurrent, 0u);
    store<uint32_t>(object + kLimit, load<uint32_t>(kData_Word_AimTargetLimit_t222));
    const uint64_t matrix = matrixOf222(carrier);
    store<uint32_t>(object + kModel,
                    Game_CreateModelTask_C02509(gptr<void>(static_cast<uint32_t>(matrix))).addr);
    const uint64_t second = matrixOf222(load<uint32_t>(object + kCarrier));
    const uint32_t model = Game_CreateModelTask_C02515(gptr<const void>(static_cast<uint32_t>(second))).addr;
    store<uint32_t>(object + kState, 3u);
    store<uint32_t>(object + kModel + 4u, model);
}
GA2_END_DISC_NS
