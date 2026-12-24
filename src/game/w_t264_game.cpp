// Wave t264: entries and adapters.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x14d2c0, mugen-1 0x150850, mugen-2 0x14db28, eigou-1 0x1520c0, eigou-2 0x151468; cluster C01290
void Game_SetHexagonPanel_C01290(gptr<void> self, uint32_t value)
{
    { ::ga2::GuestFrame frame(0x10u);
      store<uint32_t>(self.addr, value);
      w114::save(frame, 0u, w114::kRa); }
    Game_BuildHexagonPanel_C01268(self);
}

GA2_END_DISC_NS
