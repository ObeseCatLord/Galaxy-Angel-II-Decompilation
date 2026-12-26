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
constexpr uint32_t kGame590=0x002e8fbcu, kMgrOff590=0x460u, kListOff590=0x98cu, kSelectOff590=0x8fcu, kOut590=0x9a4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGame590=0x002f7070u, kMgrOff590=0x500u, kListOff590=0xa94u, kSelectOff590=0xa04u, kOut590=0xaacu;
#else
constexpr uint32_t kGame590=0x002ea06cu, kMgrOff590=0x460u, kListOff590=0x98cu, kSelectOff590=0x8fcu, kOut590=0x9a4u;
#endif
}
// orig mugen-1 0x18e848, eigou-1 0x193e58, eigou-2 0x18f3a8; cluster C02196
// Open and append the selected resource, then store half the selected CG rectangle height.
void C02196(gptr<void> self, gptr<const char> path, uint32_t index)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1); w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kRa);
    const uint32_t game=load<uint32_t>(kGame590);
    const uint32_t manager=load<uint32_t>(game+kMgrOff590);
    const uint32_t list=self.addr+kListOff590;
    const gptr<void> opened=C00546(gptr<void>(manager),path,0u,index+14u);
    Game_AppendWordSelectFirst_C01631(gptr<void>(list),opened.addr);
    Game_SetCgListVisible(gptr<void>(list),0);
    const uint32_t selection=self.addr+kSelectOff590;
    const uint32_t vector=load<uint32_t>(selection+4u);
    const uint32_t slot=vector+load<uint32_t>(selection+0x10u)*4u;
    const uint32_t selected=load<uint32_t>(slot);
    (void)Cg_GetRect(gptr<void>(load<uint32_t>(load<uint32_t>(kGame590)+kMgrOff590)),gptr<void>(selected),gptr<float>(frame.addr()));
    store<float>(self.addr+kOut590,(load<float>(frame.addr()+0xcu)-load<float>(frame.addr()+4u))*0.5f);
}
GA2_END_DISC_NS
#endif
