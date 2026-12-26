#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;
using ::ga2::gptr;
namespace {
constexpr uint32_t handles687[]{0x2b64c0,0x2d29c0,0x2b7fc0,0,0x2d3a40};
constexpr uint32_t interfaces687[]{0x2d481c,0x2f0e60,0x2d631c,0,0x2f1f20};
constexpr uint32_t events687[]{0x2d4814,0x2f0e68,0x2d6314,0,0x2f1f28};
constexpr uint32_t lists687[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0,0x2eb080};
constexpr uint32_t frameworks687[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
constexpr uint32_t histories687[]{0x2d4818,0x2f0e6c,0x2d6318,0,0x2f1f2c};
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr bool extended687=true;
#else
constexpr bool extended687=false;
#endif
template<class Init>
gptr<void> ensure687(uint32_t slot,uint32_t bytes,Init init)
{
    uint32_t p=load<uint32_t>(slot);
    if(!p){
        p=C00059(bytes).addr;
        init(gptr<void>(p));
        store<uint32_t>(slot,p);
    }
    return gptr<void>(p);
}
gptr<void> table687()
{
    return ensure687(handles687[GA2_DISC],0x144c,[](auto p){Common_InitRaHandleTables_C00077(p);});
}
gptr<void> event687()
{
    const auto table=table687();
    const auto mgr=ensure687(events687[GA2_DISC],extended687?0x100:0xf8,[](auto p){AdvMode_CEventMode_CEventMode(p);});
    return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord14(mgr,1)));
}
}
// orig zettai 0x1e9ef0, mugen-1 0x2026d0, mugen-2 0x1eb998, eigou-2 0x203338; cluster C07217
uint32_t C07217(gptr<void> self,gptr<void> source,uint64_t mode,int32_t count,gptr<const int32_t> indices)
{
    uint32_t text=0;
    const auto word=[&](uint32_t off){return load<int32_t>(self.addr+off);};
    {
        ::ga2::GuestFrame frame(extended687?0x80:0x70);
        constexpr uint32_t base=extended687?0x30:0x20;
        for(unsigned i=0;i<8;++i)w114::save(frame,base+8*i,16+i);
        w114::save(frame,base+0x40,30);
        w114::save(frame,base+0x48,31);
        store<uint32_t>(frame.addr()+base-0x10,source.addr);
        if(extended687)store<int32_t>(frame.addr()+0x24,count);
        if(word(0xc8)>=0){
            text=Common_GetIndexedPtrOfWord1C(source,load<int32_t>(indices.addr));
        }else{
            const auto table=table687();
            const auto mgr=ensure687(interfaces687[GA2_DISC],0x48,[](auto p){AdvMode_CIntefaceMgr_CIntefaceMgr(p);});
            const gptr<void> panel(HandleTable_GetValue(table,Game_GetTableWord4OrDefault(mgr,0)));
            const auto event=event687();
            const auto listed=[](){return gptr<void>(load<uint32_t>(lists687[GA2_DISC]));};
            const auto show=[&](int flag){
                Cg_SetVisible(gptr<void>(word(0x34)),gptr<void>(word(0x38)),flag);
            };
            if(!mode){
                store<uint32_t>(self.addr+4,word(4)|4u);
                Game_ClearListedKeyOfTwo(listed());
                Game_LoadSlotPairs50(event687());
                if(word(0xb4)>=0)Game_SetAdvResourceSlot_C03419(event,word(0xb0),word(0xb4),1);
                C03614(panel.addr,word(0xb0),word(0xb8),word(0xb4),1);
                Game_ClearListedMask2OfTwo(listed());
            }
            if(!(word(4)&4)){
                if(!Game_IsBit4ClearOrWord4CZero(panel))return 1;
                Game_ReleaseSlot84(panel);
                if(Game_AllListedNodesStateOnePair(listed(),2)){
                    show(0);
                    return 0;
                }
            }else if(Game_AllListedNodesStateOnePair(listed(),1)){
                const auto rekey=[&](){
                    const auto fw=ensure687(frameworks687[GA2_DISC],0xc8,[](auto p){CFramework_Init_C00296(p);});
                    const auto apply=Common_AnyChildVfn08ByIndex_C00360(Common_ElementAddr50(fw,0),16);
                    if(word(0xb4)>=0)C03464(event,word(0xb0),word(0xb4),apply);
                    Game_RekeyCgSlotsOfWord8_C03465(event,word(0xb0));
                };
                if(!extended687)rekey();
                const int32_t voice=word(0xc0);
                store<int32_t>(self.addr+0xc0,-1);
                uint32_t extra=0,bit=0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t sceneSlot=GA2_DISC_IS(MUGEN_1)?0x2f01e8:0x2f12a8;
                const auto scene=ensure687(sceneSlot,0x20,[](auto p){Game_InitGalaxyScene_C00986(p);});
                const uint32_t bits=load<uint32_t>(scene.addr+0x1c)+(GA2_DISC_IS(MUGEN_1)?8:12);
#endif
                text=Common_GetIndexedPtrOfWord1C(source,load<int32_t>(indices.addr));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                extra=count>=2?load<uint32_t>(indices.addr+4):0xffffffffu;
                bit=Game_TestBitInWordArray(gptr<void>(bits),extra)!=0;
                store<uint32_t>(frame.addr()+8,extra);
                store<uint32_t>(frame.addr()+16,bit);
#endif
                store<uint32_t>(frame.addr(),0);
                C03597(panel,word(0xb0),word(0xb8),word(0xb4),word(0xbc),gptr<const uint8_t>(text),
                       voice,word(0xc4),0,extra,bit,0,0.f);
                if(extended687)rekey();
                if(!(word(4)&1)){
                    const auto history=ensure687(histories687[GA2_DISC],0x14,[](auto p){AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(p);});
                    Game_DispatchRamblingRenderAction_C04027(history,0);
                }
                Game_RefreshEventModeSlots_C07216(self,0);
                store<uint32_t>(self.addr+4,word(4)&~4u);
                show(0);
                return 1;
            }
            if(Game_GetBit0Of16_6(self))show(1);
            return 1;
        }
    }
    C07220(self,mode,gptr<const char>(text));
    return static_cast<uint32_t>(w114::reg(2));
}
GA2_END_DISC_NS
#endif
