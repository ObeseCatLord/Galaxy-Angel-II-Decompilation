// Wave t211, game (zettai / mugen-2 only): placing the map marker of the selected unit.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001a4468, mugen-2 0x001a5f08; cluster C07017 (only those two)
// With the game's state word zero and the selection's kind (+8) below 11: kind 2 looks up the unit (+0x20 of the part at
// +0x60) and, while it is shown with a positive +0x1D0, recolours the marker (+0x18 colour when the unit's map position
// hits the grid cell, else +0x1C) and places it; a missing or hidden unit hides it. Every other kind below 11, and any
// other state, hides it. Kind 11 and above does nothing.
void Game_UpdateUnitMarker_C07017(gptr<void> self)
{
    const uint32_t me = self.addr;
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t part = me + 0x60u;
    const auto game = [] { return gptr<void>(::ga2::load<uint32_t>(kData_Ptr_Game_t211)); };
    const auto manager = [&game] { return gptr<void>(Game_GetWord458(game())); };
    const auto marker = [part] { return gptr<void>(::ga2::load<uint32_t>(part)); };
    const auto hide = [&] {
        const gptr<void> mgr = manager();
        (void)Cg_SetVisible(mgr, marker(), 0);
    };
    if (Game_GetWord448(game()) == 0u)
    {
        const uint32_t selection = ::ga2::load<uint32_t>(game().addr + 0x514u);
        const uint32_t kind = ::ga2::load<uint32_t>(selection + 0x8u);
        if (kind >= 11u)
            return;
        if (kind == 2u)
        {
            const int32_t index = ::ga2::load<int32_t>(part + 0x20u);
            const uint32_t unit = Game_GetTableWord174(game(), index);
            if (unit == 0u || ::ga2::load<uint32_t>(unit + 0x364u) == 0u || ::ga2::load<int32_t>(unit + 0x1d0u) <= 0)
            {
                hide();
                return;
            }
            const uint32_t table = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(kData_Ptr_MapTable_t211) + 0xcu);
            const uint32_t state = Game_GetWord448(game());
            const uint32_t place = ::ga2::load<uint32_t>(table + (state << 2));
            const float py = ::ga2::load<float>(place + 0x8u);
            const float px = ::ga2::load<float>(place);
            const uint32_t hit = Game_HitTestGridCellOfWord510(game(), px, py);
            const uint32_t colour = ::ga2::load<uint32_t>(part + (hit != 0u ? 0x18u : 0x1cu)) & 0x00ffffffu;
            const uint32_t solid = colour | 0x80000000u;
            const uint32_t counted = frame.addr();
            const gptr<void> mgr = manager();
            const uint32_t data = Cg_GetData(mgr, marker(), gptr<uint32_t>(counted)).addr;
            ::ga2::store<uint32_t>(data + 0x14u, colour);
            ::ga2::store<uint32_t>(data + 0x50u, solid);
            ::ga2::store<uint32_t>(data + 0x8u, colour);
            ::ga2::store<uint32_t>(data + 0x20u, solid);
            ::ga2::store<uint32_t>(data + 0x2cu, solid);
            ::ga2::store<uint32_t>(data + 0x38u, solid);
            ::ga2::store<uint32_t>(data + 0x44u, solid);
            const uint32_t again = Game_GetWord458(game());
            const int32_t object = ::ga2::load<int32_t>(part);
            const int32_t count = ::ga2::load<int32_t>(counted);
            Common_FlipAndDrawPoints_C00584(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(again))),
                                            static_cast<uint64_t>(static_cast<int64_t>(object)), count);
            float centreX = ::ga2::load<float>(unit + 0x1a0u);
            const float leftmost = std::bit_cast<float>(0xc4d7e000u);
            const float highest = std::bit_cast<float>(0xc4e1e000u);
            float centreY = ::ga2::load<float>(unit + 0x1a4u);
            if (centreX < leftmost)
                centreX = leftmost;
            if (centreY < highest)
                centreY = highest;
            Game_PlaceMarker_C07016(self, 320.0f, 240.0f, centreX, centreY, -32.0f);
            return;
        }
    }
    hide();
}
#endif

GA2_END_DISC_NS
