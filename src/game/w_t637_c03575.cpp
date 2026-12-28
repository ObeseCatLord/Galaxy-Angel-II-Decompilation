#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
constexpr uint32_t kVtable[5]={0x2d5f98u,0x2f27b0u,0x2d7ae0u,0x3009f0u,0x2f3870u};
constexpr uint32_t kSecond[5]={0x2d5fd8u,0x2f27f0u,0x2d7b20u,0x300a30u,0x2f38b0u};
constexpr uint32_t kThird[5]={0x2d5fc0u,0x2f27d8u,0x2d7b08u,0x300a18u,0x2f3898u};
}
// orig zettai 0x1ddbd8, mugen-1 0x1f60b0, mugen-2 0x1df680, eigou-1 0x200500, eigou-2 0x1f6c90; cluster C03575
// Construct the face window, resolve its event resource, and clear the disc's global argument.
void Game_ConstructFaceWindow_C03575(gptr<void> self,uint32_t owner)
{
    { ::ga2::GuestFrame frame(0x20u); w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
      (void)Common_ConstructTaskBase_C00086(self,0x13u,0u);
      store<uint32_t>(self.addr+8u,kVtable[GA2_DISC]); store<uint32_t>(self.addr+0x24u,kSecond[GA2_DISC]);
      store<uint32_t>(self.addr+0x2cu,kThird[GA2_DISC]); store<uint32_t>(self.addr+0x48u,owner);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
      store<uint32_t>(self.addr+0x54u,0xffffffffu); store<uint32_t>(self.addr+0x58u,0u);
#else
      store<uint32_t>(self.addr+0x58u,0xffffffffu); store<uint32_t>(self.addr+0x54u,0u);
#endif
      store<uint32_t>(self.addr+0x5cu,0u);
#if GA2_FAMILY_IS(A)
      store<uint32_t>(self.addr+0x60u,0u);
#endif
      Game_ResolveEventResource_C03573(self);
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)Game_StoreGlobalWord_C07213(0u);
#else
    Game_StoreGlobalArgument_C03583(0u);
#endif
}
GA2_END_DISC_NS
