#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::load;using ::ga2::store;
namespace {
constexpr uint32_t kHandleSlot=0x2e0a40u,kEventSlot=0x2feff8u,kInterfaceSlot=0x2feff0u,kListSlot=0x2f80c0u;
void copyBytes648(uint32_t dst,uint32_t src,uint32_t n){for(uint32_t i=0;i<n;++i)store<uint8_t>(dst+i,load<uint8_t>(src+i));}
uint32_t eventTarget648(uint32_t idx){
 uint32_t handles=load<uint32_t>(kHandleSlot);if(!handles){handles=C00059(0x144cu).addr;Common_InitRaHandleTables_C00077(gptr<void>(handles));store<uint32_t>(kHandleSlot,handles);}
 uint32_t event=load<uint32_t>(kEventSlot);if(!event){event=C00059(0x138u).addr;AdvMode_CEventMode_CEventMode(gptr<void>(event));store<uint32_t>(kEventSlot,event);}
 return HandleTable_GetValue(gptr<void>(handles),Game_GetTableWord14(gptr<void>(event),idx));
}
}
// orig eigou-1 0x20d3a8; cluster C03749
// Reset the event slot and interface state, call the mode handler with protected fields, then clear listed masks and cancel stale entries.
void Game_RefreshEventModeAndInterface_C03749(gptr<void> self,uint64_t mode)
{
 ::ga2::GuestFrame frame(0xc0u);
 w114::save(frame,0x70u,16u);w114::save(frame,0x78u,17u);w114::save(frame,0x80u,18u);w114::save(frame,0x88u,19u);
 w114::save(frame,0x90u,20u);w114::save(frame,0x98u,21u);w114::save(frame,0xa0u,22u);w114::save(frame,0xa8u,23u);
 w114::save(frame,0xb0u,30u);w114::save(frame,0xb8u,31u);
 constexpr uint32_t qfields[8]={0xa8u,0xb0u,0xb8u,0xc0u,0xc8u,0xd0u,0xd8u,0xe0u};
 constexpr uint32_t qlocals[8]={0u,8u,16u,24u,32u,40u,48u,56u};
 for(uint32_t i=0;i<8u;++i)copyBytes648(frame.addr()+qlocals[i],self.addr+qfields[i],8u);
 copyBytes648(frame.addr()+0x40u,self.addr+0xe8u,0x24u);
 Game_ClearListedKeyOfTwo(gptr<void>(load<uint32_t>(kListSlot)));
 uint32_t handles=load<uint32_t>(kHandleSlot);if(!handles){handles=C00059(0x144cu).addr;Common_InitRaHandleTables_C00077(gptr<void>(handles));store<uint32_t>(kHandleSlot,handles);}
 Game_LoadSlotPairs50(gptr<void>(eventTarget648(1u)));
 store<uint32_t>(self.addr+0x40u,0u);store<uint32_t>(self.addr+0x44u,1u);
 uint32_t interface=load<uint32_t>(kInterfaceSlot);if(!interface){interface=C00059(0x4cu).addr;AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(interface));store<uint32_t>(kInterfaceSlot,interface);}
 const uint32_t interHandle=Game_GetTableWord4OrDefault(gptr<void>(interface),0u);
 Game_SetWordAC(gptr<void>(HandleTable_GetValue(gptr<void>(handles),interHandle)),0xffffffffu);
 (void)C04495(gptr<void>(load<uint32_t>(self.addr+8u)),gptr<void>(load<uint32_t>(self.addr+0x10u)),0x334u,static_cast<uint32_t>(mode));
 for(uint32_t i=0;i<8u;++i)copyBytes648(self.addr+qfields[i],frame.addr()+qlocals[i],8u);
 copyBytes648(self.addr+0xe8u,frame.addr()+0x40u,0x24u);
 Game_ClearListedMask2OfTwo(gptr<void>(load<uint32_t>(kListSlot)));
 Game_CancelStaleCacheEntries_C04143(gptr<void>(eventTarget648(3u)));
}
GA2_END_DISC_NS
#endif
