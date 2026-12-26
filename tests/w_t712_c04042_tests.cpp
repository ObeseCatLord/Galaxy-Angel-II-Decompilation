#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t entry[5]={0x1fce50u,0x216400u,0x1fe8f8u,0x222e00u,0x217160u};
constexpr uint32_t mainSlot[5]={0x2d4810u,0x2f0e64u,0x2d6310u,0x2feff4u,0x2f1f24u};
constexpr uint32_t eventSlot[5]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t historySlot[5]={0x2d4818u,0x2f0e6cu,0x2d6318u,0x2feffcu,0x2f1f2cu};
constexpr uint32_t interfaceSlot[5]={0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
constexpr uint32_t tableSlot[5]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t delayedSlot[5]={0x2b6490u,0x2d2990u,0x2b7f90u,0x2e0a10u,0x2d3a10u};
constexpr uint32_t sceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t dispatchSlot[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t sceneBit[5]={0x134u,0x1804u,0x13cu,0x1b3cu,0x1808u};
constexpr uint32_t self=0x00990000u,mainObj=0x00991000u,eventObj=0x00992000u,scene=0x00b20000u,context=0x00b30000u,root=0x00995000u,dispatchObj=0x00996000u,vtable=0x00997000u,player=0x00997500u,handleTable=0x00998000u,slots=0x00998100u,generations=0x00998200u,interfaceObj=0x00998300u,raObj=0x00998400u,panelA=0x00998500u,panelB=0x00998600u;
void putText(uint32_t p,const char*s){std::strcpy(reinterpret_cast<char*>(mem(p)),s);}
void seed(Env&e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();std::memset(mem(self),0,0x100u);std::memset(mem(mainObj),0,0x200u);std::memset(mem(eventObj),0,0x200u);std::memset(mem(player),0,0x100u);std::memset(mem(scene),0,0x100u);std::memset(mem(context),0,0xb000u);std::memset(mem(dispatchObj),0,0x100u);std::memset(mem(vtable),0,0x100u);
 put32(mainSlot[GA2_DISC],mainObj);put32(eventSlot[GA2_DISC],eventObj);put32(historySlot[GA2_DISC],0u);put32(interfaceSlot[GA2_DISC],0u);put32(tableSlot[GA2_DISC],0u);put32(delayedSlot[GA2_DISC],0u);
 Game_InitObject2D6308(gptr<void>(mainObj));AdvMode_CEventMode_CEventMode(gptr<void>(eventObj));put32(eventObj+8u,player);put32(player+0x30u,1u);put32(mainObj+0x74u,0x80000000u);
 put32(handleTable+4u,slots);put32(handleTable+8u,slots+0x20u);put32(handleTable+0x14u,generations);for(uint32_t i=1u;i<=4u;++i)put32(generations+i*4u,1u);put32(slots+4u,eventObj);put32(slots+8u,raObj);put32(slots+12u,panelA);put32(slots+16u,panelB);put32(interfaceObj+0x1cu,0x00010002u);put32(interfaceObj+0x20u,0x00010003u);put32(interfaceObj+0x24u,0x00010004u);put32(interfaceObj+(GA2_DISC_IS(EIGOU_1)?0x34u:0x30u),0x00010002u);put32(self+0x24u,0x00010002u);put32(tableSlot[GA2_DISC],handleTable);put32(interfaceSlot[GA2_DISC],interfaceObj);put32(eventObj+0x5cu,1u);put32(raObj+0x5cu,1u);put32(raObj+0x54u,0x13572468u);put32(raObj+0x58u,0x24681357u);
 // Seed the constructed scene singleton and its child context after the object constructors.
 put32(sceneSlot[GA2_DISC],scene);put32(scene+0x1cu,context);
 put32(dispatchSlot[GA2_DISC],root);put32(root,dispatchObj);put32(dispatchObj+0x34u,vtable);put16(vtable+0x10u,0x18u);put32(vtable+0x14u,stubAddress(0));stubs().reset();
}
void idle(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);put32(self+0x54u,0u);put32(self+0x4cu,0xaaaaaaaa);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==0xaaaaaaaau);}
void initAction(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);putText(self+0x5cu,"motion");put32(self+0x54u,1u);put32(self+0x58u,0x87654321u);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==1u);}
void eventMode(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);put32(self+0x54u,2u);put32(self+0x4cu,0u);put32(mainObj+4u,0u);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==3u);GA2T_CHECK((get32(mainObj+4u)&2u)!=0u);}
void negativeSelection(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);put32(self+0x54u,3u);put32(self+0x4cu,0u);put32(self+0x58u,0x80000000u);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==0u);}
void invalidAction(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);put32(self+0x54u,GA2_DISC>=3u?10u:9u);put32(self+0x4cu,0x12345678u);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==0x12345678u);}
void resetState(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);put32(self+0x54u,3u);put32(self+0x4cu,3u);put32(mainObj+4u,2u);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==2u);GA2T_CHECK((get32(mainObj+4u)&2u)==0u);}
void particle(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);put32(self+0x54u,4u);put32(self+0x58u,0x89abcdefu);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==4u);GA2T_CHECK((get32(context+sceneBit[GA2_DISC])&2u)!=0u);GA2T_CHECK(get32(raObj+0x5cu)==1u&&get32(raObj+0x54u)==0x13572468u&&get32(raObj+0x58u)==0x24681357u);}
void callback(bool guest,uint32_t queued,uint32_t expectedAction,uint32_t expectedFlags){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);constexpr uint32_t values[]={0x8b48u,0x9d94u,0x8b50u,0xaea8u,0x9d98u};
 constexpr uint32_t modes[]={0x8b4cu,0x9d9cu,0x8b54u,0xaeb0u,0x9da0u};
 constexpr uint32_t selections[]={0u,0x9d8fu,0u,0xaea2u,0x9d93u};
 GA2T_CHECK(get32(sceneSlot[GA2_DISC])==scene&&get32(scene+0x1cu)==context);
 put32(context+modes[GA2_DISC],9u);
 if(selections[GA2_DISC]) *mem(context+selections[GA2_DISC])=13u;
 if(queued==9u)put32(context+8u,expectedAction==10u?1u:0u);
 stubs().results[0]={0xdeadbeefu};put32(self+0x54u,queued);put32(self+0x58u,0x81234567u);const uint32_t sp=get(e.ctx,29u);invoke<&C04042>(e,guest,entry[GA2_DISC],gptr<void>(self));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(self+0x54u)==0u&&get32(self+0x4cu)==0u);GA2T_CHECK(stubs().seen.size()==1u);if(stubs().seen.size()==1u){const auto&s=stubs().seen[0];GA2T_CHECK(s.a0==dispatchObj+0x18u&&s.a1==expectedAction&&s.a2==expectedFlags&&s.a3==dispatchObj);
    // Guest jalr uses the caller's frame directly. The native ABI reserves
    // an additional outgoing argument area below that frame.
    bool original=false;
#ifdef runNative
    original=guest && ::origcheck::find(reinterpret_cast<void *>(&C04042));
#endif
    const uint32_t frame=sp-0x30u;
    GA2T_CHECK(s.sp+(original?0u:kCalloutGap)==frame);
    for(uint32_t r=0;r<5;++r) GA2T_CHECK(get64(frame+8u*r)==pattern(16u+r));
    GA2T_CHECK(get64(frame+0x28u)==kReturn);
 }
 if(queued==5u||queued==6u)GA2T_CHECK(get32(context+modes[GA2_DISC])==0u&&get32(context+values[GA2_DISC])==0x81234567u);
}
}
int runW712C04042(){const int before=counters().failures;for(bool guest:{false,true}){idle(guest);initAction(guest);eventMode(guest);negativeSelection(guest);resetState(guest);invalidAction(guest);particle(guest);callback(guest,5u,4u,0u);callback(guest,6u,11u,0u);callback(guest,7u,1u,0u);callback(guest,8u,9u,GA2_DISC==4u?4u:3u);
 if(GA2_DISC==3u)callback(guest,9u,9u,5u);
 if(GA2_DISC==4u){callback(guest,9u,1u,3u);callback(guest,9u,10u,3u);}}return counters().failures-before;}
GA2T_REGISTER(runW712C04042);
}
GA2_END_DISC_NS
