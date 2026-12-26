#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry715[]={0x1f9c90u,0x213240u,0x1fb738u,0x21fbb8u,0x213fa0u};
constexpr uint32_t kRenderGlobal715[]={0x2d4810u,0x2f0e64u,0x2d6310u,0x2feff4u,0x2f1f24u};
constexpr uint32_t kEventGlobal715[]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t kHandlesGlobal715[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t kOutput715=0x00c20000u,kEvent715=0x00c40000u,kHandles715=0x00c60000u;
constexpr uint32_t kSlots715=0x00c61000u,kGens715=0x00c62000u,kObject715=0x00c63000u;

uint64_t get64(uint32_t addr){uint64_t v;std::memcpy(&v,mem(addr),sizeof(v));return v;}
uint32_t get32(uint32_t addr){uint32_t v;std::memcpy(&v,mem(addr),sizeof(v));return v;}
void seed(bool nativeData)
{
    clearArena();
#ifdef runNative
    if(nativeData) ::origcheck::readOnlyData();
#else
    (void)nativeData;
#endif
    std::memset(mem(kOutput715),0,0x100u);
    std::memset(mem(kEvent715),0,0x200u);
    std::memset(mem(kHandles715),0,0x100u);
    std::memset(mem(kSlots715),0,0x20u);
    std::memset(mem(kGens715),0,0x20u);
    std::memset(mem(kObject715),0,0x600u);
    put32(kEventGlobal715[GA2_DISC],kEvent715);
    put32(kHandlesGlobal715[GA2_DISC],kHandles715);
    put32(kHandles715+4u,kSlots715);
    put32(kHandles715+8u,kSlots715+8u);
    put32(kHandles715+0x14u,kGens715);
    put32(kGens715+4u,1u);
    put32(kSlots715+4u,0x00c63000u);
    for(uint32_t i:{0u,2u,5u}) put32(kEvent715+0x14u+4u*i,0x00010001u);
    for(uint32_t i=0u;i<4u;++i) put32(kObject715+0x50u+0xa0u*i,0x00c64000u+0x200u*i);
}
void frameChecks(uint32_t beforeSp)
{
    GA2T_CHECK(t115test::get(*::ga2::g_env.ctx,29u)==beforeSp);
    const uint32_t f=beforeSp-0x30u;
    GA2T_CHECK(get64(f+0x00u)==pattern(16u));
    GA2T_CHECK(get64(f+0x08u)==pattern(17u));
    GA2T_CHECK(get64(f+0x10u)==pattern(18u));
    GA2T_CHECK(get64(f+0x18u)==pattern(19u));
    GA2T_CHECK(get64(f+0x20u)==kReturn);
}
void noOp(bool guest,uint32_t selector,uint64_t skip)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(true); env.prepare();
    std::memset(mem(kOutput715),0xa5,0x40u);
    const uint32_t sp=get(env.ctx,29u);
    (void)invoke<&C03982>(env,guest,kEntry715[GA2_DISC],selector,gptr<void>(kOutput715),skip,0x12345678ll);
    frameChecks(sp); GA2T_CHECK(env.preserved());
    GA2T_CHECK(mem(kOutput715)[0]==0xa5u);
}
void emptyRecordPath(bool guest,uint32_t selector)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(true); env.prepare();
    // These cases exercise C03495's empty command-list return. Keep the selected
    // event handles unresolved so C03489 sees an empty node instead of an
    // unrelated synthetic object with no virtual query table.
    put32(kSlots715+4u,0u);
    put32(kOutput715,0u);
    const uint32_t sp=get(env.ctx,29u);
    (void)invoke<&C03982>(env,guest,kEntry715[GA2_DISC],selector,gptr<void>(kOutput715),0u,0);
    if(selector==10u) {
        // The tail call to C03378 saves all eight s registers, fp and ra.
        GA2T_CHECK(get(env.ctx,29u)==sp);
        for(unsigned i=0;i<8u;++i) GA2T_CHECK(get64(sp-0x50u+i*8u)==pattern(16u+i));
        GA2T_CHECK(get64(sp-0x10u)==pattern(30u) && get64(sp-8u)==kReturn);
    } else frameChecks(sp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(kOutput715)==0u);
    GA2T_CHECK(get32(kSlots715+4u)==0u);
    GA2T_CHECK(get32(kEventGlobal715[GA2_DISC])==kEvent715);
    GA2T_CHECK(get32(kHandlesGlobal715[GA2_DISC])==kHandles715);
}
void shortC3Path(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(true); env.prepare();
    put32(kOutput715,0x3f800000u);put32(kOutput715+4u,0x40000000u);put32(kOutput715+8u,0x40400000u);
    const uint32_t sp=get(env.ctx,29u);
    (void)invoke<&C03982>(env,guest,kEntry715[GA2_DISC],11u,gptr<void>(kOutput715),0u,0);
    frameChecks(sp); GA2T_CHECK(env.preserved());
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t x=0x5cu,y=0x60u,z=0x4cu,minus=0x48u,clearX=0x64u;
#else
    constexpr uint32_t x=0x58u,y=0x5cu,z=0x48u,minus=0x44u,clearX=0x60u;
#endif
    GA2T_CHECK(get32(kEvent715+x)==0x40000000u);
    GA2T_CHECK(get32(kEvent715+y)==0x40400000u);
    GA2T_CHECK(get32(kEvent715+z)==0x3f800000u);
    GA2T_CHECK(get32(kEvent715+minus)==0xbf800000u);
    GA2T_CHECK(get32(kEvent715+clearX)==0u);
}
}
int runW715C03982()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        noOp(guest,0u,0u); noOp(guest,14u,0u); noOp(guest,0xffffffffu,0u);
        for(uint32_t selector:{3u,4u,5u,6u,7u,8u,13u}) noOp(guest,selector,1u);
        emptyRecordPath(guest,9u); emptyRecordPath(guest,10u); emptyRecordPath(guest,12u);
        shortC3Path(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW715C03982);
}
GA2_END_DISC_NS
#endif
