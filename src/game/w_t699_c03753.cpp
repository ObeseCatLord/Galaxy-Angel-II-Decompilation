#include "ga2gen.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
#include <cstdint>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kHandleSlot=0x2e0a40u;
constexpr uint32_t kInterfaceSlot=0x2feff0u;
constexpr uint32_t kEventSlot=0x2feff8u;
constexpr uint32_t kListedSlot=0x2f80c0u;
constexpr uint32_t kGalaxySceneSlot=0x2e0e60u;
constexpr uint32_t kFrameworkSlot=0x2fe2e4u;
constexpr uint32_t kSceneObjectSlot=0x2fe2e8u;
constexpr uint32_t kAdvHistorySlot=0x2feffcu;

uint32_t handleTable()
{
    uint32_t table=load<uint32_t>(kHandleSlot);
    if(table==0u) {
        table=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kHandleSlot,table);
    }
    return table;
}
uint32_t interfaceManager()
{
    uint32_t manager=load<uint32_t>(kInterfaceSlot);
    if(manager==0u) {
        manager=C00059(0x4cu).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(kInterfaceSlot,manager);
    }
    return manager;
}
uint32_t eventManager()
{
    uint32_t manager=load<uint32_t>(kEventSlot);
    if(manager==0u) {
        manager=C00059(0x138u).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(manager));
        store<uint32_t>(kEventSlot,manager);
    }
    return manager;
}
uint32_t interfaceTarget(uint32_t table)
{
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(interfaceManager()),0u));
}
uint32_t eventTarget(uint32_t table)
{
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord14(gptr<void>(eventManager()),1u));
}
uint32_t ensureFramework()
{
    uint32_t framework=load<uint32_t>(kFrameworkSlot);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot,framework);
    }
    return framework;
}
uint32_t ensureGalaxyScene()
{
    uint32_t scene=load<uint32_t>(kSceneObjectSlot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(kSceneObjectSlot,scene);
    }
    return scene;
}
}

// orig eigou-1 0x20dc50; cluster C03753
// Consume the active event request, advance its rambling state, and dispatch its scene transition.
uint32_t C03753(gptr<void> self, gptr<void> interfaceHandle, uint64_t mode,
                int32_t count, gptr<const uint32_t> indices)
{
    ::ga2::GuestFrame frame(0x80u);
    for(unsigned i=0;i<8u;++i) w114::save(frame,0x30u+8u*i,16u+i);
    w114::save(frame,0x70u,30u); w114::save(frame,0x78u,31u);
    store<uint32_t>(frame.addr()+0x20u,interfaceHandle.addr);
    store<int32_t>(frame.addr()+0x24u,count);

    if(load<int32_t>(self.addr+0xecu)>=0) {
        const uint32_t text=Common_GetIndexedPtrOfWord1C(interfaceHandle,
                                                          load<int32_t>(indices.addr));
        C03778(self,mode,gptr<const char>(text));
        return static_cast<uint32_t>(w114::reg(2u));
    }

    const uint32_t handles=handleTable();
    const uint32_t panel=interfaceTarget(handles);
    const uint32_t event=eventTarget(handles);
    const uint32_t listed=load<uint32_t>(kListedSlot);
    if(mode==0u) {
        store<uint32_t>(self.addr+4u,load<uint32_t>(self.addr+4u)|4u);
        Game_ClearListedKeyOfTwo(gptr<void>(listed));
        Game_LoadSlotPairs50(gptr<void>(eventTarget(handleTable())));
        const int32_t value=load<int32_t>(self.addr+0xb4u);
        if(value>=0)
            Game_SetAdvResourceSlot_C03419(gptr<void>(event),load<int32_t>(self.addr+0xb0u),value,1u);
        C03614(static_cast<uint64_t>(panel),
               static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+0xb0u))),
               static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+0xb8u))),
               static_cast<uint64_t>(static_cast<int64_t>(value)),1u);
        Game_ClearListedMask2OfTwo(gptr<void>(listed));
    }

    if((load<uint32_t>(self.addr+4u)&4u)!=0u) {
        if(Game_AllListedNodesStateOnePair(gptr<void>(listed),1)!=0u) {
            const uint32_t voice=load<uint32_t>(self.addr+0xc0u);
            store<uint32_t>(self.addr+0xc0u,0xffffffffu);
            if(Common_GetWordA8(gptr<void>(load<uint32_t>(kGalaxySceneSlot)))==0u) {
                for(uint32_t off=0xccu;off<=0xcfu;++off) store<uint8_t>(self.addr+off,0u);
            }
            const uint32_t scene=ensureGalaxyScene();
            const uint32_t secondIndex=(count>=2)?load<uint32_t>(indices.addr+4u):0xffffffffu;
            const uint32_t text=Common_GetIndexedPtrOfWord1C(interfaceHandle,
                                                               load<int32_t>(indices.addr));
            const uint32_t bits=load<uint32_t>(scene+0x1cu)+8u;
            const uint32_t flag=Game_TestBitInWordArray(gptr<void>(bits),secondIndex)!=0u;
            store<uint32_t>(frame.addr(),0u);
            store<uint32_t>(frame.addr()+8u,secondIndex);
            store<uint32_t>(frame.addr()+16u,flag);
            const float duration=load<float>(self.addr+0x120u);
            store<float>(self.addr+0x120u,0.0f);
            const float transition=load<float>(self.addr+0x128u);
            if(transition>0.0f) store<float>(self.addr+0xc8u,transition);
            const uint32_t skipRelease=load<uint32_t>(self.addr+0x12cu);
            store<uint32_t>(frame.addr()+24u,skipRelease);
            C03597(gptr<void>(panel),load<int32_t>(self.addr+0xb0u),
                   static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+0xb8u))),
                   load<int32_t>(self.addr+0xb4u),load<uint32_t>(self.addr+0xbcu),
                   gptr<const uint8_t>(text),static_cast<int64_t>(static_cast<int32_t>(voice)),
                   load<uint32_t>(self.addr+0xc4u),0u,secondIndex,flag,
                   static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(skipRelease))),duration);
            store<uint32_t>(self.addr+0x12cu,0u);

            const uint32_t framework=ensureFramework();
            const auto element=Common_ElementAddr50(gptr<void>(framework),0);
            const uint32_t apply=static_cast<uint32_t>(Common_AnyChildVfn08ByIndex_C00360(element,16));
            const int32_t value=load<int32_t>(self.addr+0xb4u);
            const uint64_t key=static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+0xb0u)));
            if(value>=0) C03464(gptr<void>(event),key,value,
                static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(apply))));
            Game_RekeyCgSlotsOfWord8_C03465(gptr<void>(event),key);
            if((load<uint32_t>(self.addr+4u)&1u)==0u) {
                uint32_t history=load<uint32_t>(kAdvHistorySlot);
                if(history==0u) {
                    history=C00059(0x14u).addr;
                    AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
                    store<uint32_t>(kAdvHistorySlot,history);
                }
                Game_DispatchRamblingRenderAction_C04027(gptr<void>(history),0u);
            }
            Game_RefreshEventModeAndInterface_C03749(self,0u);
            store<uint32_t>(self.addr+4u,load<uint32_t>(self.addr+4u)&~4u);
            (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34u)),
                                gptr<void>(load<uint32_t>(self.addr+0x38u)),0);
            return 1u;
        }
        if(Game_GetBit0Of16_6(self)!=0u)
            (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34u)),
                                gptr<void>(load<uint32_t>(self.addr+0x38u)),1);
        return 1u;
    }

    if(Game_HasPositiveNestedWord_C03633(gptr<void>(panel))!=0u) {
        if(load<uint32_t>(self.addr+0x124u)==0u && load<float>(self.addr+0x128u)>0.0f) {
            store<uint32_t>(self.addr+0x124u,1u);
            if(Game_GetWord48Bit1_C03606(gptr<void>(panel))!=0u)
                store<float>(self.addr+0x128u,load<float>(self.addr+0x128u)+0.25f);
        }
        if(load<uint32_t>(self.addr+0x130u)==2u) store<uint32_t>(self.addr+0x130u,3u);
    }

    const auto element=Common_ElementAddr50(gptr<void>(ensureFramework()),0);
    const int32_t key8=Common_DispatchKeyToObjects_C00361(element,8);
    const int32_t key17=(key8!=0)?key8:Common_DispatchKeyToObjects_C00361(element,0x11);
    if(key17!=0 || Game_GetBit8OfWord48(gptr<void>(panel))==0u) {
        store<uint32_t>(self.addr+0x124u,0u);
        store<float>(self.addr+0x128u,-1.0f);
    }
    if(Game_IsBit4ClearOrWord4CZero(gptr<void>(panel))==0u) {
        if(load<uint32_t>(self.addr+0x124u)==0u || load<float>(self.addr+0x128u)>0.0f) return 1u;
    }

    if(load<uint32_t>(self.addr+0x124u)==0u) Game_ReleaseSlot84(gptr<void>(panel));
    else store<uint32_t>(self.addr+0x12cu,1u);
    store<uint8_t>(self.addr+0xd4u,0u);
    store<float>(self.addr+0xd0u,-1.0f);
    store<uint32_t>(self.addr+0x124u,0u);
    store<float>(self.addr+0x128u,-1.0f);
    store<uint32_t>(self.addr+0xc8u,0u);
    for(uint32_t off=0xd8u;off<=0xe8u;off+=4u) store<uint32_t>(self.addr+off,0u);
    Game_ClearSlotObjectWord70(gptr<void>(event));
    if(Game_AllListedNodesStateOnePair(gptr<void>(listed),2)!=0u) {
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34u)),
                            gptr<void>(load<uint32_t>(self.addr+0x38u)),0);
        return 0u;
    }
    if(Game_GetBit0Of16_6(self)!=0u)
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34u)),
                            gptr<void>(load<uint32_t>(self.addr+0x38u)),1);
    return 1u;
}
GA2_END_DISC_NS
#endif
