#include "ga2gen.h"
#include "common/w_t114_frame.h"


GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;
using ::ga2::gptr;
namespace {
constexpr uint32_t handles688[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t interfaces688[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t events688[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t lists688[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
constexpr uint32_t frameworks688[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t histories688[]{0x2d4818,0x2f0e6c,0x2d6318,0x2feffc,0x2f1f2c};
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr bool extended688=true;
#else
constexpr bool extended688=false;
#endif
template<class Init>
gptr<void> ensure688(uint32_t slot,uint32_t bytes,Init init)
{
    uint32_t p=load<uint32_t>(slot);
    if(!p){
        p=C00059(bytes).addr;
        init(gptr<void>(p));
        store<uint32_t>(slot,p);
    }
    return gptr<void>(p);
}
gptr<void> table688()
{
    return ensure688(handles688[GA2_DISC],0x144c,[](auto p){Common_InitRaHandleTables_C00077(p);});
}
gptr<void> event688()
{
    const auto table=table688();
    const auto mgr=ensure688(events688[GA2_DISC],GA2_DISC_IS(EIGOU_1)?0x138:(extended688?0x100:0xf8),[](auto p){AdvMode_CEventMode_CEventMode(p);});
    return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord14(mgr,1)));
}
}
// orig zettai 0x1ea330, mugen-1 0x202b70, mugen-2 0x1ebdd8, eigou-1 0x20e310, eigou-2 0x2037d8; cluster C03754
uint32_t C03754(gptr<void> self,gptr<void> source,uint64_t mode,int32_t shuffle,
                int32_t count,gptr<const int32_t> indices,gptr<int32_t> output)
{
    ::ga2::GuestFrame frame(0x80);
    for(unsigned i=0;i<8;i++)w114::save(frame,0x30+8*i,16+i);
    w114::save(frame,0x70,30);
    w114::save(frame,0x78,31);
    const auto sp=frame.addr();
    store<uint32_t>(sp+0x20,source.addr);
    store<int32_t>(sp+0x24,shuffle);
    store<uint32_t>(sp+0x28,indices.addr);
    store<uint32_t>(sp+0x2c,output.addr);
    const auto table=table688();
    const auto mgr=ensure688(interfaces688[GA2_DISC],GA2_DISC_IS(EIGOU_1)?0x4c:0x48,
                             [](auto p){AdvMode_CIntefaceMgr_CIntefaceMgr(p);});
    const gptr<void> panel(HandleTable_GetValue(table,Game_GetTableWord4OrDefault(mgr,0)));
    const auto event=event688();
    const auto word=[&](uint32_t off){return load<int32_t>(self.addr+off);};
    const auto listed=[](){return gptr<void>(load<uint32_t>(lists688[GA2_DISC]));};
    const auto history=[](){
        return ensure688(histories688[GA2_DISC],0x14,[](auto p){AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(p);});
    };
    const auto show=[&](int flag){Cg_SetVisible(gptr<void>(word(0x34)),gptr<void>(word(0x38)),flag);};
    if(!mode){
        if(count<1||count>6)return 4;
        store<uint32_t>(self.addr+4,word(4)|4u);
        Game_ClearListedKeyOfTwo(listed());
        Game_LoadSlotPairs50(event688());
        if(word(0xb4)>=0)Game_SetAdvResourceSlot_C03419(event,word(0xb0),word(0xb4),1);
        Game_DispatchInterfaceEvent_C03616(panel,word(0xb0),word(0xb4),1);
        Game_ClearListedMask2OfTwo(listed());
    }
    if(word(4)&4){
        if(!Game_AllListedNodesStateOnePair(listed(),1)){
            if(Game_GetBit0Of16_6(self))show(1);
            return 1;
        }
        const auto fw=ensure688(frameworks688[GA2_DISC],0xc8,[](auto p){CFramework_Init_C00296(p);});
        const auto apply=Common_AnyChildVfn08ByIndex_C00360(Common_ElementAddr50(fw,0),16);
        if(word(0xb4)>=0)C03464(event,word(0xb0),word(0xb4),apply);
        Game_RekeyCgSlotsOfWord8_C03465(event,word(0xb0));
        for(int32_t i=0;i<count;++i){
            const auto index=load<int32_t>(load<uint32_t>(sp+0x28)+4u*i);
            const auto text=Common_GetIndexedPtrOfWord1C(gptr<void>(load<uint32_t>(sp+0x20)),index);
            store<uint32_t>(sp+4u*i,text);
        }
        C03598(panel,word(0xb0),word(0xb4),gptr<void>(sp),count,load<int32_t>(sp+0x24),0);
        if(!(word(4)&1))Game_DispatchRamblingRenderAction_C04027(history(),1);
        store<uint32_t>(self.addr+4,word(4)&~6u);
        show(0);
        return 1;
    }
    if(!(word(4)&2)){
        if(!Game_Bit7At48_C03618(panel))return 1;
        const int32_t selection=Game_C03619(panel);
        if(!(word(4)&1))Game_C04032(history(),selection);
#if GA2_DISC_IS(EIGOU_1)
        Game_RefreshEventModeAndInterface_C03749(self,selection);
#else
        Game_RefreshEventModeSlots_C07216(self,selection);
#endif
        store<uint32_t>(self.addr+4,word(4)|2u);
    }
    if(!Game_IsBit4ClearOrWord4CZero(panel))return 1;
    if(!Game_AllListedNodesStateOnePair(listed(),2)){
        if(Game_GetBit0Of16_6(self))show(1);
        return 1;
    }
    const int32_t selection=Game_C03619(panel);
    store<int32_t>(load<uint32_t>(sp+0x2c),selection);
    store<uint32_t>(self.addr+4,word(4)&~2u);
    show(0);
    return 0;
}
GA2_END_DISC_NS
