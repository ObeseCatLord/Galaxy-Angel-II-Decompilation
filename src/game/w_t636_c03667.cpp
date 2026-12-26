#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
constexpr uint32_t kVtable[5]={0x2d60a0u,0x2f28b8u,0x2d7be8u,0x300af8u,0x2f3978u};
constexpr uint32_t kSecond[5]={0x2d60e0u,0x2f28f8u,0x2d7c28u,0x300b38u,0x2f39b8u};
constexpr uint32_t kThird[5]={0x2d60c8u,0x2f28e0u,0x2d7c10u,0x300b20u,0x2f39a0u};
}
// orig zettai 0x1e4600, mugen-1 0x1fcc20, mugen-2 0x1e60a8, eigou-1 0x207458, eigou-2 0x1fd800; cluster C03667
// Construct the rambling information task and initialize its indexed model parts.
void Game_ConstructRamblingInfo_C03667(gptr<void> self,uint32_t owner)
{
    { ::ga2::GuestFrame frame(0x20u); w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
      (void)Common_ConstructTaskBase_C00086(self,0x12u,0u);
      store<uint32_t>(self.addr+0x48u,owner); store<uint32_t>(self.addr+8u,kVtable[GA2_DISC]);
      store<uint32_t>(self.addr+0x24u,kSecond[GA2_DISC]); store<uint32_t>(self.addr+0x2cu,kThird[GA2_DISC]);
      store<float>(self.addr+0x6cu,::ga2::floatFromBits(0u)); store<uint32_t>(self.addr+0x70u,1u);
      store<float>(self.addr+0x68u,::ga2::floatFromBits(0u));
    }
    Game_LoadEventModelParts_C03664(self);
}
GA2_END_DISC_NS
