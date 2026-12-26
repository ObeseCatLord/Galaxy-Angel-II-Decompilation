#include "ga2gen.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kGame589=0x002e8fbcu, kMgrOff589=0x460u, kListOff589=0x968u, kOutX589=0x97cu, kOutY589=0x980u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGame589=0x002f7070u, kMgrOff589=0x500u, kListOff589=0xa70u, kOutX589=0xa84u, kOutY589=0xa88u;
#else
constexpr uint32_t kGame589=0x002ea06cu, kMgrOff589=0x460u, kListOff589=0x968u, kOutX589=0x97cu, kOutY589=0x980u;
#endif
}
// orig mugen-1 0x18e788, eigou-1 0x193d98, eigou-2 0x18f2e8; cluster C02195
// Open and append the selected CG resource, then store half of the rectangle dimensions.
void C02195(gptr<void> self, gptr<const char> path, uint32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1);
    w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3); w114::save(frame,0x30u,w114::kRa);
    const uint32_t game=load<uint32_t>(kGame589);
    const uint32_t manager=load<uint32_t>(game+kMgrOff589);
    const uint32_t list=self.addr+kListOff589;
    const gptr<void> opened=C00546(gptr<void>(manager),path,0u,index+9u);
    Game_AppendWordSelectFirst_C01631(gptr<void>(list),opened.addr);
    Game_SetCgListVisible(gptr<void>(list),0);
    (void)Cg_GetRect(gptr<void>(load<uint32_t>(load<uint32_t>(kGame589)+kMgrOff589)),opened,gptr<float>(frame.addr()));
    const float half=0.5f;
    const float x=(load<float>(frame.addr()+8u)-load<float>(frame.addr()))*half;
    const float y=(load<float>(frame.addr()+0xcu)-load<float>(frame.addr()+4u))*half;
    store<float>(self.addr+kOutX589,x);
    store<float>(self.addr+kOutY589,y);
}
GA2_END_DISC_NS
#endif
