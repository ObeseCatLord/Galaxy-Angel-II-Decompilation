// C06857: native translation of the two provided crest-update listings.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::field;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;
namespace
{
constexpr uint32_t kGameSlot68[]{0x002cca6cu, 0x002ce58cu};
constexpr uint32_t kModeFlag68[]{0x002ccfccu, 0x002ceaecu};
constexpr unsigned kDisc68 = GA2_DISC_IS(ZETTAI) ? 0u : 1u;

// jalr through an object vtable: signed halfword adjustment, then function word.
uint64_t callVtableAdjusted68(uint32_t object, uint32_t slot, uint64_t arg, float dt)
{
    const uint32_t table = field<uint32_t>(gptr<void>(object), 0u);
    const int16_t adjust = field<int16_t>(gptr<void>(table + slot), 0u);
    const uint32_t target = field<uint32_t>(gptr<void>(table + slot), 4u);
    const uint32_t adjusted = object + static_cast<uint32_t>(static_cast<int32_t>(adjust));
    return ::ga2::call<uint64_t(gptr<void>, uint64_t, float)>(target, gptr<void>(adjusted), arg, dt);
}
uint64_t callObjectAdjusted68(uint32_t self, uint32_t slotObject, uint32_t offset, uint64_t arg, float dt)
{
    const int16_t adjust = field<int16_t>(gptr<void>(slotObject), offset);
    const uint32_t target = field<uint32_t>(gptr<void>(slotObject), offset + 4u);
    const uint32_t adjusted = self + static_cast<uint32_t>(static_cast<int32_t>(adjust));
    return ::ga2::call<uint64_t(gptr<void>, uint64_t, float)>(target, gptr<void>(adjusted), arg, dt);
}
uint64_t callVtableState68(uint32_t object, uint32_t slot, uint32_t state, float dt)
{
    const uint32_t table = field<uint32_t>(gptr<void>(object), 0u);
    const int16_t adjust = field<int16_t>(gptr<void>(table + slot), 0u);
    const uint32_t target = field<uint32_t>(gptr<void>(table + slot), 4u);
    const uint32_t adjusted = object + static_cast<uint32_t>(static_cast<int32_t>(adjust));
    return ::ga2::call<uint64_t(gptr<void>, uint32_t, gptr<void>, float)>(
        target, gptr<void>(adjusted), state, gptr<void>(object), dt);
}
}

// orig zettai 0x172ec8, mugen-2 0x174968; cluster C06857
// Unit crest update, retaining each disc's globals and direct callee targets from its listing.
void CUnitCrest_vfn_9(gptr<void> self, uint32_t unk_a1, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    ::ga2::store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
    struct RestoreFloats
    {
        uint32_t sp;
        ~RestoreFloats()
        {
            ::ga2::g_env.ctx->f[20] = ::ga2::load<float>(sp + 0x20u);
            ::ga2::g_env.ctx->f[21] = ::ga2::load<float>(sp + 0x28u);
        }
    } restoreFloats{frame.addr()};
    ::ga2::g_env.ctx->f[21] = dt;

    const gptr<void> game(::ga2::load<uint32_t>(kGameSlot68[kDisc68]));
    const int32_t mode = field<int32_t>(self, 0x168u);
    if (mode == field<int32_t>(game, 0x544u) && field<uint32_t>(game, 0x5f8u) != 0u &&
        field<uint32_t>(self, 0x338u) == 0u &&
        (mode != 3 || ::ga2::load<uint32_t>(kModeFlag68[kDisc68]) != 0u))
    {
        const uint32_t first = Game_GetWord448(game);
        if (first == 1u || Game_GetWord448(game) == 2u)
        {
            const uint32_t target = field<uint32_t>(self, 0x08u);
            field<uint32_t>(self, 0x2f4u) = 2u;
            field<uint32_t>(self, 0x5ecu) = 0u;
            (void)callObjectAdjusted68(self.addr, target, 0x40u, static_cast<uint64_t>(unk_a1), dt);
            return;
        }
        if (static_cast<int32_t>(field<uint32_t>(self, 0x5ecu)) > 5)
            field<uint32_t>(self, 0x5ecu) = 2u;
    }

    const uint32_t unit = field<uint32_t>(self, 0x2fcu);
    if (unit == 0u || field<uint32_t>(gptr<void>(unit), 0x364u) == 0u ||
        field<int32_t>(gptr<void>(unit), 0x1d0u) < 1)
    {
        if (field<uint32_t>(self, 0x338u) == 0u)
        {
            field<uint32_t>(self, 0x2f4u) = 0u;
            field<uint32_t>(self, 0x2f8u) = 0u;
            field<uint32_t>(self, 0x5ecu) = 0u;
            field<uint32_t>(self, 0x2fcu) = self.addr;
            field<uint32_t>(self, 0x1fcu) = 0u;
            if (field<uint32_t>(self, 0x1f4u) != 0u)
                Game_RandomizeFloatPair(self);
        }
        return;
    }

    auto *ctx = ::ga2::g_env.ctx;
    const float radius = Game_GetFloatByRange168(gptr<void>(unit));
    const uint32_t unitPosition = unit + 0x180u;
    const vu::Vec selfVector = vu::lqc2(self.addr + 0x180u);
    const vu::Vec unitVector = vu::lqc2(unitPosition);
    vu::set(4u, selfVector);
    vu::set(5u, vu::sub<vu::XYZ>(unitVector, selfVector, unitVector));
    vu::set(5u, vu::mul<vu::XYZ>(vu::reg(5u), vu::reg(5u), vu::reg(5u)));
    vu::set(5u, vu::add<vu::X>(vu::reg(5u), vu::reg(5u), vu::bc<vu::y>(vu::reg(5u))));
    vu::set(5u, vu::add<vu::X>(vu::reg(5u), vu::reg(5u), vu::bc<vu::z>(vu::reg(5u))));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5u))));
    const float distance = vu::q() - radius * field<float>(gptr<void>(unit), 0x7f0u);
    ctx->f[20] = distance;

    if (mode != 4)
    {
        uint32_t animation = field<uint32_t>(self, 0x970u);
        if (animation == 0u && distance <= field<float>(self, 0x34cu))
        {
            field<uint32_t>(self, 0x970u) = 1u;
            const uint32_t object = field<uint32_t>(self, 0x624u);
            (void)callVtableState68(object, 0x28u, 1u, dt);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1bu),
                static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self.addr + 0x180u))), self);
            animation = field<uint32_t>(self, 0x970u);
        }
        if (animation == 1u)
        {
            const uint32_t object = field<uint32_t>(self, 0x624u);
            const uint64_t result = callVtableAdjusted68(object, 0x38u, object, dt);
            if (result != 1u)
            {
                field<uint32_t>(self, 0x970u) = 2u;
                (void)callVtableState68(field<uint32_t>(self, 0x624u), 0x28u, 2u, dt);
                Game_QueueTreesOfKind9D_C01878(static_cast<uint64_t>(self.addr));
            }
        }
    }

    const uint32_t modeFlag = ::ga2::load<uint32_t>(kModeFlag68[kDisc68]);
    const uint32_t animation = field<uint32_t>(self, 0x970u);
    const int32_t preEffectMode = field<int32_t>(self, 0x168u);

    // Listings branch around the effect loop for mode 3 only when the global flag is zero.
    if ((preEffectMode != 3 || modeFlag != 0u) && animation == 2u &&
        field<uint32_t>(self, 0x338u) == 0u &&
        field<uint32_t>(self, 0x1e8u) == field<uint32_t>(self, 0x1e4u))
    {
        uint32_t cursor = field<uint32_t>(self, 0x340u);
        while (field<uint32_t>(gptr<void>(::ga2::load<uint32_t>(cursor)), 0u) != 3u)
            cursor += 4u;
        if (cursor != field<uint32_t>(self, 0x344u))
        {
            for (;;)
            {
                const uint32_t info = ::ga2::load<uint32_t>(cursor);
                Game_AdvanceCollisionEffect_C06844(dt, distance, gptr<void>(info), self);
                cursor += 4u;
                if (cursor == field<uint32_t>(self, 0x344u))
                    break;
            }
        }
    }

    // The callback can mutate these fields; the listing reloads each after the loop.
    const int32_t currentMode = field<int32_t>(self, 0x168u);
    const uint32_t modeA = field<uint32_t>(self, 0x1e8u);
    const uint32_t modeB = field<uint32_t>(self, 0x1e4u);

    if (modeA != modeB && field<uint32_t>(self, 0x338u) == 0u)
    {
        if (currentMode == 3 && ::ga2::load<uint32_t>(kModeFlag68[kDisc68]) == 0u)
        {
            field<uint32_t>(self, 0x2f4u) = 0u;
            field<uint32_t>(self, 0x2f8u) = 0u;
            if (field<uint32_t>(self, 0x1f4u) != 0u)
                Game_RandomizeFloatPair(self);
            return;
        }
        const uint32_t currentUnit = field<uint32_t>(self, 0x2fcu);
        if (currentUnit != 0u && field<uint32_t>(gptr<void>(currentUnit), 0x364u) != 0u &&
            static_cast<int32_t>(field<uint32_t>(gptr<void>(currentUnit), 0x1d0u)) > 0)
        {
            field<uint32_t>(self, 0x2f8u) = 0u;
            field<uint32_t>(self, 0x2f4u) = 2u;
            return;
        }
    }

    const uint32_t dispatch = static_cast<uint32_t>(currentMode) - 1u;
    // The supplied tables (zettai +0x2e0810, mugen-2 +0x2e24b0) resolve
    // relative targets 0:+0x3d8, 1:+0x3d8, 2:+0x378, 3:+0x3a8, 4:+0x3d8.
    if (dispatch >= 5u)
        return;
    if (dispatch == 2u)
    {
        if (::ga2::load<uint32_t>(kModeFlag68[kDisc68]) != 0u)
        {
            Game_UnitAimUpdate_C06855(self, dt, distance);
            return;
        }
        if (modeA != modeB)
            return;
        if (field<uint32_t>(self, 0x2f8u) == 2u)
            field<uint32_t>(self, 0x2f4u) = 2u;
        return;
    }
    if (dispatch == 3u)
    {
        int32_t next = 4;
        const uint32_t end = field<uint32_t>(self, 0x344u);
        if (static_cast<int32_t>(field<uint32_t>(self, 0x5ecu)) < 3)
        {
            const uint32_t last = ::ga2::load<uint32_t>(end - 4u);
            if (!(distance <= field<float>(gptr<void>(last), 0x18u)))
                next = 3;
        }
        field<uint32_t>(self, 0x5ecu) = static_cast<uint32_t>(next);
        Game_UnitAimUpdate_C06855(self, dt, distance);
        return;
    }
    Game_UnitAimUpdate_C06855(self, dt, distance);
}
#endif
GA2_END_DISC_NS
