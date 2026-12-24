// Three-disc panel update dispatcher.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1b8740, eigou-1 0x1be1a8, eigou-2 0x1b92d8; cluster C02694
// Dispatch the panel operation selected by the game state.
void C02694(::ga2::gptr<void> self,float dt)
{
    constexpr uint32_t slots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    uint32_t mode;
    {
        ::ga2::GuestFrame frame(0x10); w114::save(frame,0,31);
        const uint32_t game=::ga2::load<uint32_t>(slots[GA2_DISC]);
        mode=::ga2::load<uint32_t>(game+(GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u));
        if(mode==5) { (void)Game_HideListsReleaseBanks_C02683(self); return; }
    }
    switch(mode) {
    case 0: Game_ResetPanels_C02678(self); break;
    case 1: Game_ResetPanels_C02679(self); break;
    case 2: Game_UpdateCollisionCursor_C02680(dt,self); break;
    case 3: (void)Game_HideListsReleaseBanks_C02681(self); break;
    case 4: (void)Game_HideListsReleaseBanks_C02682(self); break;
    default: break;
    }
}
#endif
GA2_END_DISC_NS
