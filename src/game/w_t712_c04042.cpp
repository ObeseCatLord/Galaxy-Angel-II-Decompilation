#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace {
struct Cfg712 { uint32_t mainSlot,eventSlot,historySlot,interfaceSlot,tableSlot,delayedSlot,sceneSlot,dispatchSlot; uint32_t mainBytes,eventBytes,interfaceBytes; };
#if GA2_DISC_IS(ZETTAI)
constexpr Cfg712 k712{0x2d4810u,0x2d4814u,0x2d4818u,0x2d481cu,0x2b64c0u,0x2b6490u,0x2d3be8u,0x2b6640u,0x84u,0xf8u,0x48u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Cfg712 k712{0x2f0e64u,0x2f0e68u,0x2f0e6cu,0x2f0e60u,0x2d29c0u,0x2d2990u,0x2f01e8u,0x2d2b40u,0x88u,0x100u,0x48u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Cfg712 k712{0x2d6310u,0x2d6314u,0x2d6318u,0x2d631cu,0x2b7fc0u,0x2b7f90u,0x2d56e8u,0x2b8140u,0x84u,0xf8u,0x48u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Cfg712 k712{0x2feff4u,0x2feff8u,0x2feffcu,0x2feff0u,0x2e0a40u,0x2e0a10u,0x2fe2e8u,0x2e0bc0u,0x88u,0x138u,0x4cu};
#else
constexpr Cfg712 k712{0x2f1f24u,0x2f1f28u,0x2f1f2cu,0x2f1f20u,0x2d3a40u,0x2d3a10u,0x2f12a8u,0x2d3bc0u,0x88u,0x100u,0x48u};
#endif
uint32_t ensure712(uint32_t slot,uint32_t bytes,void(*init)(gptr<void>)) { uint32_t p=load<uint32_t>(slot); if(!p){p=C00059(bytes).addr;init(gptr<void>(p));store<uint32_t>(slot,p);}return p; }
void initMain712(gptr<void> p){Game_InitObject2D6308(p);}
void initEvent712(gptr<void> p){AdvMode_CEventMode_CEventMode(p);}
void initHistory712(gptr<void> p){AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(p);}
void initInterface712(gptr<void> p){AdvMode_CIntefaceMgr_CIntefaceMgr(p);}
void initHandles712(gptr<void> p){Common_InitRaHandleTables_C00077(p);}
void initScene712(gptr<void> p){Game_InitGalaxyScene_C00986(p);}
uint32_t main712(){return ensure712(k712.mainSlot,k712.mainBytes,initMain712);}
uint32_t event712(){return ensure712(k712.eventSlot,k712.eventBytes,initEvent712);}
void dispatch712(uint32_t action,uint32_t flags){const uint32_t root=load<uint32_t>(k712.dispatchSlot);const uint32_t object=load<uint32_t>(root);const uint32_t vt=load<uint32_t>(object+0x34u)+0x10u;const int16_t off=load<int16_t>(vt);const uint32_t fn=load<uint32_t>(vt+4u);using Fn=void(gptr<void>,uint32_t,uint32_t,uint32_t);::ga2::call<Fn>(fn,gptr<void>(object+static_cast<int32_t>(off)),action,flags,object);}
void resetPacket712(){(void)Axl_WaitPacketSlot_C04591(0u);(void)sceGsSyncPath(0u);(void)Common_ExpireDelayedRecords_C00019(gptr<void>(k712.delayedSlot),0);}
uint64_t signedWord712(uint32_t value){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));}
}
// orig zettai 0x1fce50, mugen-1 0x216400, mugen-2 0x1fe8f8, eigou-1 0x222e00, eigou-2 0x217160; cluster C04042
// Consume one queued adventure action and update its event, scene, particle, and callback state.
void C04042(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u);w114::save(frame,0x08u,17u);w114::save(frame,0x10u,18u);w114::save(frame,0x18u,19u);w114::save(frame,0x20u,20u);w114::save(frame,0x28u,31u);
    const uint32_t queued=load<uint32_t>(self.addr+0x54u);if(queued==0u)return;
    store<uint32_t>(self.addr+0x54u,0u);const uint32_t value=load<uint32_t>(self.addr+0x58u);const gptr<void> name(self.addr+0x5cu);
    if(queued>(GA2_DISC>=3u?9u:8u))return;
    switch(queued){
    case 1u:{
        const uint32_t w=main712();if(Game_IsWord74NonNegative_C03955(gptr<void>(w))!=0u)(void)Game_SetBit0AndRefresh_C03954(gptr<void>(main712()));
        const uint32_t ev=event712();C03718(gptr<void>(ev),gptr<const char>(name.addr),0u,0u);store<uint32_t>(self.addr+0x4cu,1u);return;
    }
    case 2u:{const uint32_t w=main712();Game_SetFlag2AndRefresh_C03962(gptr<void>(w),1u);C03718(gptr<void>(event712()),gptr<const char>(name.addr),0u,1u);store<uint32_t>(self.addr+0x4cu,3u);return;}
    case 3u:{
        const uint32_t prior=load<uint32_t>(self.addr+0x4cu);
        if(prior==3u){C03710(gptr<void>(event712()));Game_SetFlag2AndRefresh_C03962(gptr<void>(main712()),0u);store<uint32_t>(self.addr+0x4cu,2u);return;}
        if(prior==1u){C03709(gptr<void>(event712()));resetPacket712();}
        uint32_t w=main712();
        if(Game_IsWord74NonNegative_C03955(gptr<void>(w))==0u){if(static_cast<int32_t>(value)<0)return;const uint32_t selected=main712();if(C03930(gptr<void>(selected),signedWord712(value),0u,0u)==0u)return;}
        else {if(C03932(gptr<void>(main712()),1u)==0u){w=main712();const uint32_t selected=load<uint32_t>(w+0x74u);Game_ReleaseSceneInterfaceHandles_C03931(gptr<void>(w));resetPacket712();(void)Game_SelectPostEffect_C04044(self,1u,static_cast<int32_t>(selected)>>16,selected&0xffffu);C04042(self);return;}}
        store<uint32_t>(self.addr+0x4cu,2u);const uint32_t history=ensure712(k712.historySlot,0x14u,initHistory712);Game_DispatchRamblingRenderAction_C04027(gptr<void>(history),2u);return;
    }
    case 4u:{
        const uint32_t table=ensure712(k712.tableSlot,0x144cu,initHandles712);const uint32_t mgr=ensure712(k712.interfaceSlot,k712.interfaceBytes,initInterface712);const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(mgr),GA2_DISC_IS(EIGOU_1)?12u:11u);const uint32_t object=HandleTable_GetValue(gptr<void>(table),handle);(void)Game_LoadAdvParticleEvent_C03674(gptr<void>(object),static_cast<int32_t>(value)>>16,value&0xffffu);store<uint32_t>(self.addr+0x4cu,4u);return;
    }
    case 5u:case 6u:{
        constexpr uint32_t values[]={0x8b48u,0x9d94u,0x8b50u,0xaea8u,0x9d98u};
        constexpr uint32_t modes[]={0x8b4cu,0x9d9cu,0x8b54u,0xaeb0u,0x9da0u};
        constexpr uint32_t selections[]={0u,0x9d8fu,0u,0xaea2u,0x9d93u};
        const uint32_t scene=ensure712(k712.sceneSlot,0x20u,initScene712);
        const uint32_t context=load<uint32_t>(scene+0x1cu);
        store<uint32_t>(context+modes[GA2_DISC],0u);
        store<uint32_t>(context+values[GA2_DISC],value);
        if(selections[GA2_DISC])
            store<uint32_t>(context+values[GA2_DISC]+4u,load<uint8_t>(context+selections[GA2_DISC]));
        dispatch712(queued==5u?4u:11u,0u);
        store<uint32_t>(self.addr+0x4cu,0u);return;
    }
    case 7u:dispatch712(1u,0u);break;
    case 8u:dispatch712(9u,GA2_DISC==4u?4u:3u);break;
#if GA2_DISC_IS(EIGOU_1)
    case 9u:dispatch712(9u,5u);break;
#elif GA2_DISC_IS(EIGOU_2)
    case 9u:{
        const auto scene=ensure712(k712.sceneSlot,0x20u,initScene712);
        const auto state=load<uint32_t>(scene+0x1cu);
        dispatch712(load<uint32_t>(state+8u)?10u:1u,3u);
        break;
    }
#endif
    default:return;
    }
    store<uint32_t>(self.addr+0x4cu,0u);
}
GA2_END_DISC_NS
