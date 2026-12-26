#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t entryC04027[5]={0x1fc568u,0x215b18u,0x1fe010u,0x222490u,0x216878u};
constexpr uint32_t kSelf=0x00c20000u,kRing=0x00c21000u,kList=0x00c22000u,kBase=0x00c30000u;
constexpr uint32_t kTable=0x00c10000u,kSlots=0x00c11000u,kGenerations=0x00c12000u,kInterface=0x00c50000u,kEvent=0x00c51000u;
constexpr uint32_t kString=0x00c52000u,kReady=0x00c53000u,kActive=0x00c54000u,kDispatch=0x00c55000u,kPair=0x00c56000u,kStringArray=0x00c57000u,kStringObjects=0x00c58000u,kC045Object=0x00c5c000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x1fb8b0u,kHandlesGlobal=0x2b64c0u,kInterfaceGlobal=0x2d481cu,kEventGlobal=0x2d4814u,kStringOffset=0xd3u,kDispatchTable=0x2e5f88u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x214e60u,kHandlesGlobal=0x2d29c0u,kInterfaceGlobal=0x2f0e60u,kEventGlobal=0x2f0e68u,kStringOffset=0xd7u,kDispatchTable=0x303718u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x1fd358u,kHandlesGlobal=0x2b7fc0u,kInterfaceGlobal=0x2d631cu,kEventGlobal=0x2d6314u,kStringOffset=0xd3u,kDispatchTable=0x2e7c28u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x2217d8u,kHandlesGlobal=0x2e0a40u,kInterfaceGlobal=0x2feff0u,kEventGlobal=0x2feff8u,kStringOffset=0xffu,kDispatchTable=0x311f58u;
#else
constexpr uint32_t kEntry=0x215bc0u,kHandlesGlobal=0x2d3a40u,kInterfaceGlobal=0x2f1f20u,kEventGlobal=0x2f1f28u,kStringOffset=0xd7u,kDispatchTable=0x304b98u;
#endif
void seed(){installArena();for(uint32_t p:{kSelf,kRing,kList,kBase,kTable,kSlots,kGenerations,kInterface,kEvent,kString,kReady,kActive,kDispatch,kPair,kStringArray,kStringObjects,kC045Object})std::memset(mem(p),0,0x300u);
    put32(kSelf+4u,kRing);put32(kSelf+0x10u,0x12345678u);
    constexpr uint32_t sceneGlobal[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
    put32(sceneGlobal[GA2_DISC],0x00c60000u);put32(0x00c60000u+0x1cu,0x00c61000u);put32(kRing+0x20u,kRing);put32(kRing+0x28u,kBase);put32(kRing+0x2cu,0x1000u);put32(kRing+0x30u,kBase);put32(kRing+0x34u,kBase+0x800u);put32(kList+0x10u,kList+0x10u);put32(kList+0x14u,kList+0x10u);
    put32(kHandlesGlobal,kTable);put32(kTable+4u,kSlots);put32(kTable+8u,kSlots+24u);put32(kTable+0x14u,kGenerations);for(uint32_t i=0;i<6u;++i){put32(kGenerations+4u*i,1u);put32(kSlots+4u*i,kString+i*0x100u);}
    put32(kInterfaceGlobal,kInterface);put32(kInterface+4u,0x00010000u);put32(kEventGlobal,kEvent);put32(kEvent+8u,kC045Object);put32(kEvent+0x14u,0x00010004u);put32(kEvent+0x1cu,0x00010003u);put32(kEvent+0x20u,0x00010001u);put32(kEvent+0x24u,0x00010002u);put32(kEvent+0x28u,0x00010005u);
    std::memcpy(mem(kString+kStringOffset),"abc",4u);put32(kString+0x6cu,kC045Object);put32(kC045Object+0x6cu,2u);put32(kC045Object+0x70u,0u);put32(kReady+0x4cu,1u);put32(kReady+0x50u,0u);put32(kActive+0xa8u,1u);put32(kPair+0x94u,0x12345678u);
    const uint32_t selectors[]={5u,11u,10u,6u,7u,8u,9u,4u};for(uint32_t i=0;i<8u;++i){put32(kDispatchTable+8u*i,selectors[i]);put32(kDispatchTable+8u*i+4u,3u);}
    for(uint32_t i=0;i<4u;++i){const uint32_t object=kStringObjects+0x200u*i;put32(kStringArray+0x50u+0xa0u*i,object);put32(object+0x1c08u,1u);}
}
void runAction(bool guest,uint64_t action){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();seed();const uint32_t sp=get(e.ctx,29u);
    (void)invoke<&Game_DispatchRamblingRenderAction_C04027>(e,guest,entryC04027[GA2_DISC],gptr<void>(kSelf),action);
    GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());
    if(action==0u)GA2T_CHECK(get32(kSelf+0x10u)!=0x12345678u);
    else if(action==1u||action==2u)GA2T_CHECK(get32(kSelf+0x10u)==0x12345679u);
    else GA2T_CHECK(get32(kSelf+0x10u)==0x12345678u);
    GA2T_CHECK(get64(sp-0x10u)==pattern(16u)&&get64(sp-8u)==kReturn);
    GA2T_CHECK(get32(kRing+0x24u)==0u);
}
}
int runW624C04027(){const int before=counters().failures;for(bool guest:{false,true})for(uint64_t action:{0ull,1ull,2ull,3ull,0x100000000ull,0xffffffffull})runAction(guest,action);return counters().failures-before;}
GA2T_REGISTER(runW624C04027);
}
GA2_END_DISC_NS
#endif
