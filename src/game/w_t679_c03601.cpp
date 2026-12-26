#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::store;
namespace {
constexpr uint32_t kVtable[5]={0x2d5ff0u,0x2f2808u,0x2d7b38u,0x300a48u,0x2f38c8u};
constexpr uint32_t kBaseResource[5]={0x2d6030u,0x2f2848u,0x2d7b78u,0x300a88u,0x2f3908u};
constexpr uint32_t kMessageTable[5]={0x2d6018u,0x2f2830u,0x2d7b60u,0x300a70u,0x2f38f0u};
constexpr uint32_t kFlagOffset[5]={0x98u,0x9cu,0x98u,0xc4u,0x9cu};
constexpr uint32_t kClearOffset[5]={0x9cu,0xa0u,0x9cu,0xc8u,0xa0u};
constexpr uint32_t kEntry[5]={0x1e0ae8u,0x1f9150u,0x1e2590u,0x2038b8u,0x1f9d30u};
}
// orig zettai 0x1e0ae8, mugen-1 0x1f9150, mugen-2 0x1e2590, eigou-1 0x2038b8, eigou-2 0x1f9d30; cluster C03601
// Construct the event particle task and initialize its resources.
void Game_ConstructEventParticleTask_C03601(gptr<void> self,uint32_t event)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);w114::save(frame,0x10u,w114::kRa);
        (void)Common_ConstructTaskBase_C00086(self,0x11u,0u);
        store<uint32_t>(self.addr+0x54u,event);
        store<uint32_t>(self.addr+0x08u,kVtable[GA2_DISC]);
        store<uint32_t>(self.addr+0x24u,kBaseResource[GA2_DISC]);
        store<uint32_t>(self.addr+0x2cu,kMessageTable[GA2_DISC]);
        store<uint32_t>(self.addr+kFlagOffset[GA2_DISC],0xffffffffu);
        store<uint32_t>(self.addr+0x68u,0u);
        store<uint32_t>(self.addr+kClearOffset[GA2_DISC],0u);
    }
    // The original restores its frame and tail-jumps into C03590.
    Game_InitEventResources_C03590(self);
}
GA2_END_DISC_NS
