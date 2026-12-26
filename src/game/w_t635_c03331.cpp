#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
constexpr uint32_t kVtable[5]={0x2d5c50u,0x2f2468u,0x2d7798u,0x3006a8u,0x2f3528u};
constexpr uint32_t kSecond[5]={0x2d5c90u,0x2f24a8u,0x2d77d8u,0x3006e8u,0x2f3568u};
constexpr uint32_t kThird[5]={0x2d5c78u,0x2f2490u,0x2d77c0u,0x3006d0u,0x2f3550u};
}
// orig zettai 0x1d23f8, mugen-1 0x1ea628, mugen-2 0x1d3e98, eigou-1 0x1f4618, eigou-2 0x1eb208; cluster C03331
// Construct the guide window task and initialize its three indexed background resources.
void Game_ConstructGuideWindow_C03331(gptr<void> self,uint32_t owner)
{
    { ::ga2::GuestFrame frame(0x20u); w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
      (void)Common_ConstructTaskBase_C00086(self,0x13u,0u);
      store<uint32_t>(self.addr+0x48u,owner); store<uint32_t>(self.addr+8u,kVtable[GA2_DISC]);
      store<uint32_t>(self.addr+0x24u,kSecond[GA2_DISC]); store<uint32_t>(self.addr+0x2cu,kThird[GA2_DISC]);
      store<uint32_t>(self.addr+0x58u,0u); store<uint32_t>(self.addr+0x5cu,0u);
    }
    Game_LoadBackgroundResources_C03326(self);
}
GA2_END_DISC_NS
