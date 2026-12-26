#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

namespace
{
constexpr uint32_t kVarMenuVtables544[] = {0x002d63e8u, 0x002f2c00u, 0x002d7f30u, 0x00300e40u, 0x002f3cc0u};
constexpr uint32_t kVarMenuVfn2Tables544[] = {0x002d6440u, 0x002f2c58u, 0x002d7f88u, 0x00300e98u, 0x002f3d18u};
constexpr uint32_t kVarMenuVfn3Tables544[] = {0x002d6428u, 0x002f2c40u, 0x002d7f70u, 0x00300e80u, 0x002f3d00u};
}

// orig zettai 0x1ff590, mugen-1 0x218c30, mugen-2 0x201038, eigou-1 0x225830, eigou-2 0x219ca0; cluster C04084
// Construct the variable menu task and load its scene named records.
void Game_ConstructVarMenu_C04084(gptr<void> self, gptr<void> owner)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self, 0u, 0u);
    store<uint32_t>(self.addr + 0x08u, kVarMenuVtables544[GA2_DISC]);
    store<uint32_t>(self.addr + 0x24u, kVarMenuVfn2Tables544[GA2_DISC]);
    store<uint32_t>(self.addr + 0x2cu, kVarMenuVfn3Tables544[GA2_DISC]);
    store<uint32_t>(self.addr + 0x60u, 0u);
    store<uint32_t>(self.addr + 0x64u, owner.addr);
    store<uint32_t>(self.addr + 0x58u, 0u);
    store<uint32_t>(self.addr + 0x5cu, 0u);
    store<uint32_t>(self.addr + 0x48u, 0u);
    Game_LoadSceneNamedRecords_C04086(self);
}
GA2_END_DISC_NS
