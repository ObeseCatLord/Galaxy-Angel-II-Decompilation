// t212: the per-frame update of the marker that points at a unit (C07015). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t212.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxm212(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    gptr<void> game212() { return gptr<void>(load<uint32_t>(kData_Ptr_Game_t212)); }

    gptr<void> cgManager212() { return gptr<void>(Game_GetWord458(game212())); }

    bool shown212(uint32_t unit)
    {
        return unit != 0u && load<uint32_t>(unit + 0x364u) != 0u && load<int32_t>(unit + 0x1d0u) > 0;
    }

    // Writes the two colours into the marker's points and draws them. `slot` = self+0x60 (the sprite), `out` = sp+0.
    void drawMarker212(uint32_t slot, uint32_t out, uint32_t colour)
    {
        const gptr<void> manager = cgManager212();
        const uint32_t data = Cg_GetData(manager, gptr<void>(load<uint32_t>(slot)), gptr<uint32_t>(out)).addr;
        const uint32_t solid = colour | 0x80000000u;
        store<uint32_t>(data + 0x14u, colour);
        store<uint32_t>(data + 0x50u, solid);
        store<uint32_t>(data + 0x08u, colour);
        store<uint32_t>(data + 0x20u, solid);
        store<uint32_t>(data + 0x2cu, solid);
        store<uint32_t>(data + 0x38u, solid);
        store<uint32_t>(data + 0x44u, solid);
        const gptr<void> again = cgManager212();
        Common_FlipAndDrawPoints_C00584(sxm212(again.addr), sxm212(load<uint32_t>(slot)),
                                        static_cast<int64_t>(load<int32_t>(out)));
    }

    uint32_t tableColour212(uint32_t unit)
    {
        const uint32_t kind = Game_GetWord2F4(gptr<void>(unit));
        return load<uint32_t>(kData_Tab_MarkerColour_t212 + (kind << 2)) & 0x00ffffffu;
    }

    void hideMarker212(uint32_t slot)
    {
        const gptr<void> manager = cgManager212();
        (void)Cg_SetVisible(manager, gptr<void>(load<uint32_t>(slot)), 0);
    }
}

// orig zettai 0x001a3a98, mugen-2 0x001a5538; cluster C07015
// Updates the marker (+0x60) from the game's selection (+0x514): state 0 and 3..10 point from the selected unit at its
// target (two units) or at its projected destination; state 1 points from the screen centre at the unit, coloured by
// whether the unit's grid cell is hit. Otherwise hidden, or (states 2, < 0, > 10) left alone. Frame 0x60: the point
// count at +0, the projected vector at +0x10.
void Game_UpdateTargetMarker_C07015(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x50u, 22u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t slot = self.addr + 0x60u;
    const float leftLimit = std::bit_cast<float>(0xc4d7e000u); // -1727
    const float topLimit = std::bit_cast<float>(0xc4e1e000u);  // -1807

    if (Game_GetWord448(game212()) != 0u)
    {
        hideMarker212(slot);
        return;
    }
    const uint32_t selection = load<uint32_t>(game212().addr + 0x514u);
    const int32_t state = load<int32_t>(selection + 8u);
    if (state == 1)
    {
        const uint32_t unit = load<uint32_t>(selection + 0x28u);
        if (!shown212(unit))
        {
            hideMarker212(slot);
            return;
        }
        const uint32_t holder = load<uint32_t>(kData_Ptr_ModelSet_t212);
        const uint32_t list = load<uint32_t>(holder + 0xcu);
        const uint32_t index = Game_GetWord448(game212());
        const uint32_t entry = load<uint32_t>(list + (index << 2));
        const float py = load<float>(entry + 8u);
        const float px = load<float>(entry);
        const bool hit = Game_HitTestGridCellOfWord510(game212(), px, py) != 0u;
        const uint32_t colour = load<uint32_t>(slot + (hit ? 0x18u : 0x1cu)) & 0x00ffffffu;
        drawMarker212(slot, sp, colour);
        float x = load<float>(unit + 0x1a0u);
        if (x < leftLimit)
            x = leftLimit;
        float y = load<float>(unit + 0x1a4u);
        if (y < topLimit)
            y = topLimit;
        Game_PlaceMarker_C07014(self, 320.0f, 240.0f, x, y, -32.0f);
        return;
    }
    if (state < 0 || state >= 11 || state == 2)
        return;

    const uint32_t chosen = load<uint32_t>(game212().addr + 0x514u);
    const uint32_t unit = load<uint32_t>(chosen + 0x28u);
    if (!shown212(unit) || Game_RangeBaseOfWord168(gptr<void>(unit)) == 10)
    {
        hideMarker212(slot);
        return;
    }
    if (load<uint32_t>(game212().addr + 0x54cu) != 0u)
    {
        if (Game_RangeBaseOfWord168(gptr<void>(unit)) == 0x33 || Game_RangeBaseOfWord168(gptr<void>(unit)) == 0x32)
        {
            hideMarker212(slot);
            return;
        }
    }
    uint32_t other;
    if (static_cast<int32_t>(Game_GetWord2F4(gptr<void>(unit))) < 4)
        other = load<uint32_t>(unit + 0x2fcu);
    else if (static_cast<int32_t>(Game_GetWord2F4(gptr<void>(unit))) < 8)
        other = load<uint32_t>(unit + 0x300u);
    else
        other = load<uint32_t>(unit + 0x2fcu);

    if (shown212(other))
    {
        drawMarker212(slot, sp, tableColour212(unit));
        float x = load<float>(other + 0x1a0u);
        float y = load<float>(other + 0x1a4u);
        float centreY = load<float>(unit + 0x1a4u);
        float centreX = load<float>(unit + 0x1a0u);
        if (x < leftLimit)
            x = leftLimit;
        if (y < topLimit)
            y = topLimit;
        if (centreX < leftLimit)
            centreX = leftLimit;
        if (centreY < topLimit)
            centreY = topLimit;
        Game_PlaceMarker_C07014(self, x, y, centreX, centreY, -24.0f);
        return;
    }
    if (Game_GetWord2F4(gptr<void>(unit)) != 1u)
    {
        hideMarker212(slot);
        return;
    }
    drawMarker212(slot, sp, tableColour212(unit));
    const uint32_t destination = unit + 0x310u;
    const float scale = std::bit_cast<float>(0x3a83126eu); // 0.001 as the program has it
    const float worldX = load<float>(destination) * scale;
    store<uint32_t>(sp + 0x14u, 0u);
    const gptr<void> game = game212();
    store<float>(sp + 0x10u, worldX);
    const float worldZ = load<float>(destination + 8u);
    store<float>(sp + 0x1cu, 1.0f);
    const float scaledZ = worldZ * scale;
    store<float>(sp + 0x18u, scaledZ);
    const uint32_t matrix = Game_FieldAddr4C0(game).addr;
    sceVu0ApplyMatrix(gptr<float>(sp + 0x10u), gptr<float>(matrix), gptr<float>(sp + 0x10u));
    const float depth = load<float>(sp + 0x1cu);
    const float screenX = load<float>(sp + 0x10u);
    if (depth == 0.0f)
    {
        hideMarker212(slot);
        return;
    }
    float x = ::ga2::fdivS(screenX, depth);
    float y = load<float>(sp + 0x14u);
    float centreY = load<float>(unit + 0x1a4u);
    float centreX = load<float>(unit + 0x1a0u);
    y = ::ga2::fdivS(y, depth);
    x = x - 2048.0f;
    x = x + 320.0f;
    y = y - 2048.0f;
    y = y + 240.0f;
    if (x < leftLimit)
        x = leftLimit;
    if (y < topLimit)
        y = topLimit;
    if (centreX < leftLimit)
        centreX = leftLimit;
    if (centreY < topLimit)
        centreY = topLimit;
    Game_PlaceMarker_C07014(self, x, y, centreX, centreY, 0.0f);
}
#endif
GA2_END_DISC_NS
