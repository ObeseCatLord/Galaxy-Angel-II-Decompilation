#include "ga2gen.h"
#include "ga2/data_addr_wave_t30.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry[5]={0x1fe6f8u,0x217d40u,0x2001a0u,0x2248f0u,0x218d18u};
constexpr uint32_t kTableSlot[5]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t kInterfaceSlot[5]={0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kIndexOffset[5]={0x5c54u,0x7324u,0x5c5cu,0x769cu,0x7328u};
constexpr uint32_t kSelf=0x00990000u,kTable=0x00991000u,kSlots=0x00992000u,kGenerations=0x00992100u,kMgr=0x00993000u,kNode9=0x00994000u,kNode10=0x00995000u,kScene=0x00996000u,kSceneData=0x00997000u;
void base(Env &e,bool scenePath=false,uint32_t sceneIndex=0u){
 clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();
 put32(kData_PostEffectGlobalReturn_t30,0u);std::memset(mem(kSelf),0,0x120u);std::memset(mem(kTable),0,0x40u);std::memset(mem(kSlots),0,0x40u);std::memset(mem(kGenerations),0,0x40u);std::memset(mem(kMgr),0,0x90u);std::memset(mem(kNode9),0,0x100u);std::memset(mem(kNode10),0,0x100u);
 put32(kTable+4u,kSlots);put32(kTable+8u,kSlots+0x40u);put32(kTable+0x14u,kGenerations);
 put32(kGenerations+4u,1u);put32(kGenerations+8u,1u);put32(kSlots+4u,kNode9);put32(kSlots+8u,kNode10);
 put32(kMgr+4u,0x00010001u);put32(kMgr+4u+9u*4u,0x00010001u);put32(kMgr+4u+10u*4u,0x00010002u);
 put32(kNode9+0x6cu,1u);put32(kNode10+0x6cu,1u);put32(kNode9+0x70u,0x0fu);put32(kNode10+0x70u,0x0fu);
 put32(kTableSlot[GA2_DISC],kTable);put32(kInterfaceSlot[GA2_DISC],kMgr);
 if(scenePath){std::memset(mem(kScene),0,kIndexOffset[GA2_DISC]+0x140u);put32(kScene+0x1cu,kSceneData);put32(kSceneData+kIndexOffset[GA2_DISC]+0x33u*4u,sceneIndex);put32(kSceneSlot[GA2_DISC],kScene);}else put32(kSceneSlot[GA2_DISC],0u);
}
void runCase(bool guest,uint32_t state,uint64_t argument,uint32_t expectedMode,uint32_t selected,uint32_t sceneValue=0u){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;base(e,GA2_DISC_IS(EIGOU_1)&&state==1u&&argument!=0u,sceneValue);put32(kSelf+0xa0u,state);put32(kSelf+0x48u,0xacu);
 const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));invoke<&C04053>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),argument);
 GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(kSelf+0xa0u)==0u);GA2T_CHECK(get32(kSelf+0x48u)==0xacu);
 if(selected!=0u)GA2T_CHECK(get32(selected+0x74u)==expectedMode);
}
void state2Inactive(bool guest){runCase(guest,2u,0u,0u,kNode9);}
void argMode(bool guest){runCase(guest,1u,0x1234u,2u,
#if GA2_DISC_IS(EIGOU_1)
 kNode9,0u
#else
 kNode9
#endif
 );
#if GA2_DISC_IS(EIGOU_1)
 // The nonzero scene lookup chooses table index 10; the zero lookup uses index 9.
 runCase(guest,1u,0x1234u,2u,kNode10,1u);
#endif
}
void state3(bool guest){runCase(guest,3u,0u,1u,kNode9);}
void noFlag(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;base(e);put32(kSelf+0xa0u,1u);put32(kSelf+0x48u,0xacu);const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));invoke<&C04053>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),uint64_t(0));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(kSelf+0xa0u)==0u&&get32(kSelf+0x48u)==0xacu);}
void invalid(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;base(e);put32(kSelf+0xa0u,7u);put32(kSelf+0x48u,0x87654321u);const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));invoke<&C04053>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),uint64_t(0));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(kSelf+0xa0u)==0u&&get32(kSelf+0x48u)==0x87654321u);}
}}
namespace tests {
int runW733C04053(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){state2Inactive(guest);argMode(guest);state3(guest);noFlag(guest);invalid(guest);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW733C04053);
}
GA2_END_DISC_NS
