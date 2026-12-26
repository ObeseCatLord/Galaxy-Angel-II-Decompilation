#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;

struct D { uint32_t sceneSlot,stateOff,selectedOff,stateCompareOff,ownerSlot,updateListSlot,tableOff,frameBytes,entry; };
constexpr D kD[5]={
 {0x2bcf40u,0xcf0u,0x148u,0xcf4u,0x2b6640u,0x2bcf3cu,0x124u,0x40u,0x1532e0u},
 {0x2d9444u,0xe2cu,0x1e4u,0xe30u,0x2d2b40u,0x2d9440u,0x128u,0x40u,0x157148u},
 {0x2bea40u,0xcf0u,0x148u,0xcf4u,0x2b8140u,0x2bea3cu,0x124u,0x40u,0x153bd0u},
 {0x2e74e0u,0x1098u,0x1b0u,0x109cu,0x2e0bc0u,0x2e74dcu,0x158u,0x40u,0x159138u},
 {0x2da4ecu,0xe30u,0x1e8u,0xe34u,0x2d3bc0u,0x2da4e8u,0x128u,0x30u,0x157fe0u}
};
constexpr uint32_t kScene=0x00910000u,kSelector=0x00920000u,kRecord=0x00921000u;
constexpr uint32_t kOwner=0x00930000u,kObject=0x00931000u,kVtable=0x00932000u,kList=0x00933000u;
constexpr uint32_t kFnOne=stubAddress(0),kFnTwo=stubAddress(1);
uint64_t gOneResult=0,gTwoResult=0; uint32_t gOneCalls=0,gTwoCalls=0,gA1=0,gA2=0,gReceiver=0;
uint64_t methodOne(gptr<void> self,uint32_t a1){++gOneCalls;gA1=a1;gReceiver=self.addr;return gOneResult;}
uint64_t methodTwo(gptr<void> self,uint32_t a1,uint32_t a2){++gTwoCalls;gA1=a1;gA2=a2;gReceiver=self.addr;return gTwoResult;}
void installMethod(uint32_t off,uint32_t fn){put16(kVtable+off,0u);put32(kVtable+off+4u,fn);}
void seed(Env &e,uint32_t state,bool visible,int32_t compare,uint64_t result38){
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    const auto &d=kD[GA2_DISC];
    std::memset(mem(kScene),0,0x1200u);std::memset(mem(kSelector),0,0x300u);
    std::memset(mem(kRecord),0,0x40u);std::memset(mem(kOwner),0,0x20u);
    std::memset(mem(kObject),0,0x80u);std::memset(mem(kVtable),0,0x80u);
    put32(d.sceneSlot,kScene);put32(kScene+d.stateOff,state);put32(kScene+d.stateCompareOff,static_cast<uint32_t>(compare));
    put32(kScene+d.selectedOff,kSelector);put32(kSelector+0x48u,0u);put32(kSelector+d.tableOff,kRecord);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t idxOff=0x254u;
#else
    constexpr uint32_t idxOff=GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_2)?0x1f4u:0x1f0u;
#endif
    put32(kSelector+idxOff,0u);
    if(visible){put32(kSelector+0x48u,0x00922000u);put32(kSelector+d.tableOff,kRecord);put32(kRecord+0x10u,0x20000000u);}
    else {put32(kSelector+d.tableOff,0u);}
    put32(d.ownerSlot,kOwner);put32(kOwner,kObject);put32(kObject+0x34u,kVtable);
    installMethod(0x10u,kFnTwo);installMethod(0x28u,kFnOne);installMethod(0x38u,kFnOne);installMethod(0x40u,kFnOne);
    put32(d.updateListSlot,kList);put32(kList,kList);put32(kList+4u,kList);
    gOneResult=result38;gTwoResult=0;gOneCalls=0;gTwoCalls=0;gA1=0;gA2=0;gReceiver=0;
}
void checkFrame(Env &e,uint32_t frameBytes){
    const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u)),base=sp-frameBytes;
    GA2T_CHECK(sp==kStack);
    GA2T_CHECK(get64(base+0x10u)==get(e.ctx,16u));
    GA2T_CHECK(get64(base+0x18u)==get(e.ctx,17u));
    if(frameBytes==0x40u){
        GA2T_CHECK(get64(base+0x20u)==get(e.ctx,18u));
        GA2T_CHECK(get64(base+0x28u)==kReturn);
        GA2T_CHECK(get32(base+0x30u)==floatBitsOf(e.ctx.f[20]));
    }else{
        GA2T_CHECK(get64(base+0x20u)==kReturn);
        GA2T_CHECK(get32(base+0x28u)==floatBitsOf(e.ctx.f[20]));
    }
}
void runCase(bool guest,uint32_t state,bool visible,int32_t compare,uint64_t result38,uint32_t wantOne,uint32_t wantTwo,uint32_t wantA1,uint32_t wantA2){
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e,state,visible,compare,result38);
    auto &rt=e.scope.runtime;
    GA2T_CHECK(rt.registerFunction(kFnOne,&::ga2::abi::callin<&methodOne,0u>));
    GA2T_CHECK(rt.registerFunction(kFnTwo,&::ga2::abi::callin<&methodTwo,0u>));
    const uint32_t oldSp=static_cast<uint32_t>(get(e.ctx,29u));const uint64_t oldRa=get(e.ctx,31u);
    invoke<&CScene_SaveLoad_vfn_2_C01355>(e,guest,kD[GA2_DISC].entry,gptr<void>(0u),0.375f);
    GA2T_CHECK(get(e.ctx,29u)==oldSp&&get(e.ctx,31u)==oldRa&&e.preserved());
    checkFrame(e,kD[GA2_DISC].frameBytes);
    GA2T_CHECK(gOneCalls==wantOne&&gTwoCalls==wantTwo);
    if(wantOne+wantTwo){GA2T_CHECK(gA1==wantA1&&gA2==wantA2&&gReceiver==kObject);}
}
} // namespace
int runW741C01355(){const int before=::ga2test::counters().failures;
 for(bool guest:{false,true}){
   runCase(guest,3u,true,3,0u,0,0,0,0); // visible record short-circuits state 3
   runCase(guest,3u,false,3,1u,2,0,0,0); // nonzero +0x38 result dispatches +0x28 with zero
   runCase(guest,3u,false,0,0u,1,0,1,0); // unrecognized comparison stops after +0x38
   runCase(guest,3u,false,
#if GA2_DISC_IS(EIGOU_1)
      5,
#elif GA2_DISC_IS(EIGOU_2)
      4,
#else
      3,
#endif
      0u,1,1,
#if GA2_DISC_IS(EIGOU_1)
      10u,3u
#else
      1u,0u
#endif
   );
   runCase(guest,2u,true,0,0u,0,0,0,0); // state 2's selected-record guard
   runCase(guest,4u,false,0,0u,0,0,0,0); // other states only update the Cg list
 }
 return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW741C01355);
} // namespace tests
GA2_END_DISC_NS
