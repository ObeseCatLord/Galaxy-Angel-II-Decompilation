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
constexpr uint32_t kGame591=0x002e8fbcu, kMgrOff591=0x460u, kListOff591=0x9d4u, kOutX591=0x9e8u, kOutY591=0x9ecu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGame591=0x002f7070u, kMgrOff591=0x500u, kListOff591=0xadcu, kOutX591=0xaf0u, kOutY591=0xaf4u;
#else
constexpr uint32_t kGame591=0x002ea06cu, kMgrOff591=0x460u, kListOff591=0x9d4u, kOutX591=0x9e8u, kOutY591=0x9ecu;
#endif
}
// orig mugen-1 0x18e8f8, eigou-1 0x193f08, eigou-2 0x18f458; cluster C02197
// Open and append the selected resource, then store the scaled signed x and y rectangle deltas.
void C02197(gptr<void> self, gptr<const char> path, uint32_t index)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1); w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kRa);
    const uint32_t game=load<uint32_t>(kGame591);
    const uint32_t manager=load<uint32_t>(game+kMgrOff591);
    const uint32_t list=self.addr+kListOff591;
    const gptr<void> opened=C00546(gptr<void>(manager),path,0u,index+14u);
    Game_AppendWordSelectFirst_C01631(gptr<void>(list),opened.addr);
    Game_SetCgListVisible(gptr<void>(list),0);
    const uint32_t selection=list;
    const uint32_t vector=load<uint32_t>(selection+4u);
    const uint32_t slot=vector+load<uint32_t>(selection+0x10u)*4u;
    const uint32_t selected=load<uint32_t>(slot);
    (void)Cg_GetRect(gptr<void>(load<uint32_t>(load<uint32_t>(kGame591)+kMgrOff591)),gptr<void>(selected),gptr<float>(frame.addr()));
    const float quarter=0.25f;
    const float width=(load<float>(frame.addr()+8u)-load<float>(frame.addr()))*quarter;
    const float height=(load<float>(frame.addr()+0xcu)-load<float>(frame.addr()+4u))*5.0f*quarter;
    store<float>(self.addr+kOutX591,-width);
    store<float>(self.addr+kOutY591,height);
}
GA2_END_DISC_NS
#endif
