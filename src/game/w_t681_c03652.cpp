#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::store;
namespace {
constexpr uint32_t kVtable[5]={0x2d6048u,0x2f2860u,0x2d7b90u,0x300aa0u,0x2f3920u};
constexpr uint32_t kBaseResource[5]={0x2d6088u,0x2f28a0u,0x2d7bd0u,0x300ae0u,0x2f3960u};
constexpr uint32_t kLogData[5]={0x2d6070u,0x2f2888u,0x2d7bb8u,0x300ac8u,0x2f3948u};
constexpr uint32_t kEntry[5]={0x1e3d20u,0x1fc2e8u,0x1e57c8u,0x206b20u,0x1fcec8u};
}
// orig zettai 0x1e3d20, mugen-1 0x1fc2e8, mugen-2 0x1e57c8, eigou-1 0x206b20, eigou-2 0x1fcec8; cluster C03652
// Construct the event log window task and initialize its particle resources.
void Game_ConstructEventLogTask_C03652(gptr<void> self,uint32_t event)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);w114::save(frame,0x10u,w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self,0x11u,0u);
    store<uint32_t>(self.addr+0x50u,event);
    store<uint32_t>(self.addr+0x08u,kVtable[GA2_DISC]);
    store<uint32_t>(self.addr+0x24u,kBaseResource[GA2_DISC]);
    store<uint32_t>(self.addr+0x2cu,kLogData[GA2_DISC]);
    store<uint32_t>(self.addr+0x48u,0u);store<uint32_t>(self.addr+0x4cu,0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    for(uint32_t off=0x54u;off<=0xecu;off+=4u)store<uint32_t>(self.addr+off,0u);
#endif
    Game_LoadAdvParticleEventResources_C03639(self);
}
GA2_END_DISC_NS
