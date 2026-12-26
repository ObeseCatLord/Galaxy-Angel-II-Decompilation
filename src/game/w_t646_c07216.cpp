#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace {
struct Config646 { uint32_t handleSlot,eventSlot,listSlot,eventSize,entry; };
#if GA2_DISC_IS(ZETTAI)
constexpr Config646 k646{0x2b64c0u,0x2d4814u,0x2cd9a8u,0xf8u,0x1e9750u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Config646 k646{0x2d29c0u,0x2f0e68u,0x2e9fd0u,0x100u,0x201f30u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Config646 k646{0x2b7fc0u,0x2d6314u,0x2cf4c8u,0xf8u,0x1eb1f8u};
#else
constexpr Config646 k646{0x2d3a40u,0x2f1f28u,0x2eb080u,0x100u,0x202b98u};
#endif
uint32_t eventTarget646(uint32_t idx)
{
    uint32_t handles=load<uint32_t>(k646.handleSlot);
    if(handles==0u){handles=C00059(0x144cu).addr;Common_InitRaHandleTables_C00077(gptr<void>(handles));store<uint32_t>(k646.handleSlot,handles);}
    uint32_t event=load<uint32_t>(k646.eventSlot);
    if(event==0u){event=C00059(k646.eventSize).addr;AdvMode_CEventMode_CEventMode(gptr<void>(event));store<uint32_t>(k646.eventSlot,event);}
    const uint32_t handle=Game_GetTableWord14(gptr<void>(event),idx);
    return HandleTable_GetValue(gptr<void>(handles),handle);
}
void preserveField646(uint32_t self,uint32_t local,uint32_t field)
{ store<uint64_t>(local,load<uint64_t>(self+field)); }
void restoreField646(uint32_t self,uint32_t local,uint32_t field)
{ store<uint64_t>(self+field,load<uint64_t>(local)); }
}
// orig zettai 0x1e9750, mugen-1 0x201f30, mugen-2 0x1eb1f8, eigou-2 0x202b98; cluster C07216
// Clear the two listed slots, invoke the configured callback, restore its protected object words, then cancel stale cache entries.
void Game_RefreshEventModeSlots_C07216(gptr<void> self,uint64_t mode)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame,0x50u,16u);w114::save(frame,0x58u,17u);w114::save(frame,0x60u,18u);w114::save(frame,0x68u,19u);
    w114::save(frame,0x70u,20u);w114::save(frame,0x78u,21u);w114::save(frame,0x80u,22u);w114::save(frame,0x88u,23u);
    w114::save(frame,0x90u,30u);w114::save(frame,0x98u,31u);
    constexpr uint32_t offsets[8]={0xa8u,0xb0u,0xb8u,0xc0u,0xc8u,0xd0u,0xd8u,0xe0u};
    constexpr uint32_t locals[8]={0u,0x10u,0x18u,0x20u,0x30u,0x38u,0x40u,0x48u};
    for(uint32_t i=0;i<8u;++i)preserveField646(self.addr,frame.addr()+locals[i],offsets[i]);
    const uint32_t list=load<uint32_t>(k646.listSlot);
    Game_ClearListedKeyOfTwo(gptr<void>(list));
    const uint32_t first=eventTarget646(1u);Game_LoadSlotPairs50(gptr<void>(first));
    store<uint32_t>(self.addr+0x40u,0u);
    (void)C04495(gptr<void>(load<uint32_t>(self.addr+8u)),gptr<void>(load<uint32_t>(self.addr+0x10u)),0x334u,mode);
    for(uint32_t i=0;i<8u;++i)restoreField646(self.addr,frame.addr()+locals[i],offsets[i]);
    Game_ClearListedMask2OfTwo(gptr<void>(load<uint32_t>(k646.listSlot)));
    const uint32_t second=eventTarget646(3u);Game_CancelStaleCacheEntries_C04143(gptr<void>(second));
}
GA2_END_DISC_NS
#endif
