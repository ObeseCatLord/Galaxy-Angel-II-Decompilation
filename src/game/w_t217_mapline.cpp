// t217: the per-frame step of the map's direction line (C02606).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t217.h"
#include "ga2/fpu.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kScreen217 = 0x4f0u, kCg217 = 0x500u, kUnits217 = 0x5c4u, kShown217 = 0x3ecu, kLife217 = 0x208u,
                       kTargetLow217 = 0x360u, kTargetHigh217 = 0x364u, kGoal217 = 0x370u;
#else
    constexpr uint32_t kScreen217 = 0x450u, kCg217 = 0x460u, kUnits217 = 0x524u, kShown217 = 0x3bcu, kLife217 = 0x204u,
                       kTargetLow217 = 0x340u, kTargetHigh217 = 0x344u, kGoal217 = 0x350u;
#endif

    // shown (+0x3bc) and with a positive count (+0x204)
    bool shownUnit217(uint32_t unit)
    {
        return unit != 0u && load<uint32_t>(unit + kShown217) != 0u && load<int32_t>(unit + kLife217) > 0;
    }
    float atLeast217(float value, float limit) { return value < limit ? limit : value; }
    void hideLine217(uint32_t game, uint32_t handle)
    {
        const uint32_t object = load<uint32_t>(handle);
        (void)Cg_SetVisible(gptr<void>{load<uint32_t>(load<uint32_t>(game) + kCg217)}, gptr<void>{object}, 0);
    }
}

// orig mugen-1 0x001b1560, eigou-1 0x001b7028, eigou-2 0x001b20f8; cluster C02606 (no zettai, mugen-2)
// The line is hidden while the screen index is not 0 and in map state 2. States 0 and 3..10 draw it from the current
// unit to its target (or to the goal at +0x350 when the unit's kind is 1), state 1 from the screen centre to the unit,
// coloured by whether the view point hits the grid. Nothing happens for states above 10.
// Frame 0x50: the point +0, s0..s5 +0x10 .. +0x38, ra +0x40.
void Game_StepMapLine_C02606(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t line = self.addr;
    const uint32_t handle = line + 0x60u;
    const uint32_t game = kData_Word_QuadGame_t217;
    const uint32_t first = load<uint32_t>(game);
    if (load<uint32_t>(first + kScreen217) != 0u)
    {
        hideLine217(game, handle);
        return;
    }
    const uint32_t state = load<uint32_t>(load<uint32_t>(first + kUnits217) + 8u);
    if (!(state < 11u))
        return;

    if (state == 2u)
    {
        hideLine217(game, handle);
        return;
    }

    if (state == 1u)
    {
        const uint32_t owner = load<uint32_t>(game);
        const uint32_t unit = load<uint32_t>(load<uint32_t>(owner + kUnits217) + 0x28u);
        if (!shownUnit217(unit))
        {
            hideLine217(game, handle);
            return;
        }
        const uint32_t screen = load<uint32_t>(owner + kScreen217);
        const uint32_t table = load<uint32_t>(kData_Word_QuadViews_t217);
        const uint32_t view = load<uint32_t>(load<uint32_t>(table + 0xcu) + (screen << 2u));
        const float py = load<float>(view + 8u);
        const float px = load<float>(view);
        const uint32_t hit = Game_HitTestGridCellOfWord510(gptr<void>{owner}, px, py);
        Game_SetMapCgColor_C02604(self, load<uint32_t>(handle + (hit != 0u ? 0x18u : 0x1cu)));
        const float x = atLeast217(load<float>(unit + 0x1b0u), -1727.0f);
        const float y = atLeast217(load<float>(unit + 0x1b4u), -1807.0f);
        Game_UpdateDirectionLineA_C02605(self, 320.0f, 240.0f, x, y, -32.0f);
        return;
    }

    const uint32_t unit = load<uint32_t>(load<uint32_t>(load<uint32_t>(game) + kUnits217) + 0x28u);
    if (!(shownUnit217(unit) && load<uint32_t>(unit + 0x174u) == 0u))
    {
        hideLine217(game, handle);
        return;
    }
    uint32_t target;
    if (static_cast<int32_t>(Game_GetWord2F4(gptr<void>{unit})) < 4)
        target = load<uint32_t>(unit + kTargetLow217);
    else if (static_cast<int32_t>(Game_GetWord2F4(gptr<void>{unit})) < 8)
        target = load<uint32_t>(unit + kTargetHigh217);
    else
        target = load<uint32_t>(unit + kTargetLow217);

    if (shownUnit217(target))
    {
        const uint32_t kind = Game_GetWord2F4(gptr<void>{unit});
        Game_SetMapCgColor_C02604(self, load<uint32_t>(kData_Arr_MapLineColors_t217 + (kind << 2u)));
        float x = load<float>(target + 0x1b0u);
        float y = load<float>(target + 0x1b4u);
        const float fromY = load<float>(unit + 0x1b4u);
        const float fromX = load<float>(unit + 0x1b0u);
        x = atLeast217(x, -1727.0f);
        y = atLeast217(y, -1807.0f);
        Game_UpdateDirectionLineA_C02605(self, x, y, atLeast217(fromX, -1727.0f), atLeast217(fromY, -1807.0f), -24.0f);
        return;
    }

    if (Game_GetWord2F4(gptr<void>{unit}) != 1u)
    {
        hideLine217(game, handle);
        return;
    }
    const uint32_t kind = Game_GetWord2F4(gptr<void>{unit});
    Game_SetMapCgColor_C02604(self, load<uint32_t>(kData_Arr_MapLineColors_t217 + (kind << 2u)));
    const uint32_t goal = unit + kGoal217;
    const float goalX = load<float>(goal) * ::ga2::floatFromBits(0x3a83126eu);
    store<uint32_t>(sp + 4u, 0u);
    const uint32_t owner = load<uint32_t>(game);
    store<float>(sp, goalX);
    const float goalZ = load<float>(goal + 8u);
    store<float>(sp + 0xcu, 1.0f);
    const float scaledZ = goalZ * ::ga2::floatFromBits(0x3a83126eu);
    store<float>(sp + 8u, scaledZ);
    const uint32_t matrix = Game_FieldAddr4C0(gptr<void>{owner}).addr;
    sceVu0ApplyMatrix(gptr<float>{sp}, gptr<float>{matrix}, gptr<float>{sp});
    const float w = load<float>(sp + 0xcu);
    float x = load<float>(sp);
    if (w == 0.0f)
    {
        hideLine217(game, handle);
        return;
    }
    x = ::ga2::fdivS(x, w);
    float y = load<float>(sp + 4u);
    const float fromY = load<float>(unit + 0x1b4u);
    const float fromX = load<float>(unit + 0x1b0u);
    y = ::ga2::fdivS(y, w);
    x = x - 2048.0f;
    x = x + 320.0f;
    y = y - 2048.0f;
    const float screenY = y + 240.0f;
    Game_UpdateDirectionLineA_C02605(self, atLeast217(x, -1727.0f), atLeast217(screenY, -1807.0f),
                                     atLeast217(fromX, -1727.0f), atLeast217(fromY, -1807.0f), 0.0f);
}
GA2_END_DISC_NS
#endif
