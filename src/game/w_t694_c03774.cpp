// orig eigou-1 0x211028; cluster C03774
// Apply an event-mode selection, request its thumbnail when starting, and update the five selected CG parts.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace {
constexpr uint32_t kListedSlot=0x2f80c0u;
constexpr uint32_t kHandleTableSlot=0x2e0a40u;
constexpr uint32_t kEventModeSlot=0x2feff8u;
constexpr uint32_t kSceneSlot=0x2fe2e8u;
gptr<void> ensureTable694(){uint32_t p=load<uint32_t>(kHandleTableSlot);if(!p){p=C00059(0x144cu).addr;Common_InitRaHandleTables_C00077(gptr<void>(p));store<uint32_t>(kHandleTableSlot,p);}return gptr<void>(p);}
gptr<void> ensureEvent694(){uint32_t p=load<uint32_t>(kEventModeSlot);if(!p){p=C00059(0x138u).addr;AdvMode_CEventMode_CEventMode(gptr<void>(p));store<uint32_t>(kEventModeSlot,p);}return gptr<void>(p);}
gptr<void> eventObject694(){const auto table=ensureTable694();const auto event=ensureEvent694();return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord14(event,3u)));}
}
// The second argument is unused. The third is the start/request flag; count and values are a3 and t0.
uint32_t C03774(gptr<void> self,uint64_t unused,uint64_t start,uint64_t count,gptr<const uint32_t> values)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame,0x10u,w114::kS0);w114::save(frame,0x18u,w114::kS1);w114::save(frame,0x20u,w114::kS2);
    w114::save(frame,0x28u,w114::kS3);w114::save(frame,0x30u,w114::kS4);w114::save(frame,0x38u,w114::kS5);
    w114::save(frame,0x40u,22u);w114::save(frame,0x48u,23u);w114::save(frame,0x50u,30u);w114::save(frame,0x58u,w114::kRa);
    const uint32_t countWord=static_cast<uint32_t>(count);
    if(countWord-2u>=5u)return 4u;
    const uint32_t first=load<uint32_t>(values.addr),second=load<uint32_t>(values.addr+4u);
    uint32_t stack0=0u,stack1=0u,stack2=0u;
    uint32_t third=0u;
    if(static_cast<int64_t>(count)<3)stack2=0u;
    else third=load<uint32_t>(values.addr+8u)!=0u?1u:0u;
    if(static_cast<int64_t>(count)>=4)stack0=load<uint32_t>(values.addr+0xcu);
    if(static_cast<int64_t>(count)>=5)stack1=load<uint32_t>(values.addr+0x10u);
    if(static_cast<int64_t>(count)>=6)stack2=load<uint32_t>(values.addr+0x14u)!=0u?1u:0u;
    const uint32_t listed=load<uint32_t>(kListedSlot);
    if(start==0u){
        store<uint32_t>(self.addr+4u,load<uint32_t>(self.addr+4u)|4u);
        Game_ClearListedKeyOfTwo(gptr<void>(listed));
        const auto table=ensureTable694();const auto mode=ensureEvent694();
        const uint32_t handle=Game_GetTableWord14(mode,3u);
        const uint32_t object=HandleTable_GetValue(table,handle);
        Game_RequestThumbnail_C04138(gptr<void>(object),first,second,1u);
        Game_ClearListedMask2OfTwo(gptr<void>(listed));
    }
    if(Game_AllListedNodesStateOnePair(gptr<void>(listed),1)==0u){
        if(Game_GetBit0Of16_6(self)!=0u)
            (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34u)),gptr<void>(load<uint32_t>(self.addr+0x38u)),1);
        return 1u;
    }
    const auto eventObj=eventObject694();
    (void)C04128(eventObj,first,second,third,stack0,stack1);
    if(stack2!=0u){
        uint32_t scene=load<uint32_t>(kSceneSlot);
        if(!scene){scene=C00059(0x20u).addr;Game_InitGalaxyScene_C00986(gptr<void>(scene));store<uint32_t>(kSceneSlot,scene);}
        const uint32_t sceneData=load<uint32_t>(scene+0x1cu);
        const auto table=ensureTable694();const auto mode=ensureEvent694();
        const uint32_t handle=Game_GetTableWord14(mode,3u);
        const uint32_t object=HandleTable_GetValue(table,handle);
        const uint32_t selected=Game_QueryEntry_C04146(gptr<void>(object),first);
        for(uint32_t i=0;i<5u;i++){
            const uint32_t mask=load<uint32_t>(sceneData+0xcu);
            const uint32_t key=(mask&(0x00400000u<<i))!=0u?i+1u:i+6u;
            const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(self.addr+0x34u)),gptr<void>(selected),static_cast<int32_t>(key));
            (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34u)),part,0);
        }
    }
    store<uint32_t>(self.addr+4u,load<uint32_t>(self.addr+4u)&~4u);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34u)),gptr<void>(load<uint32_t>(self.addr+0x38u)),0);
    return 0u;
}
GA2_END_DISC_NS
#endif
