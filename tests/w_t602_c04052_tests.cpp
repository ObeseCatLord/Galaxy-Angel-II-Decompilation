#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x1fe658u,kSceneCache=0x2d3be8u,kOwnerSlot=0x2b6640u,kRecordOff=0x134u,kSelectors=0x2cdb58u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x217ca0u,kSceneCache=0x2f01e8u,kOwnerSlot=0x2d2b40u,kRecordOff=0x1804u,kSelectors=0x2ea188u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x200100u,kSceneCache=0x2d56e8u,kOwnerSlot=0x2b8140u,kRecordOff=0x13cu,kSelectors=0x2cf678u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x224850u,kSceneCache=0x2fe2e8u,kOwnerSlot=0x2e0bc0u,kRecordOff=0x1b3cu,kSelectors=0x2f8288u;
#else
constexpr uint32_t kEntry=0x218c78u,kSceneCache=0x2f12a8u,kOwnerSlot=0x2d3bc0u,kRecordOff=0x1808u,kSelectors=0x2eb238u;
#endif
constexpr uint32_t kSelf=0x00c20000u,kSceneObject=0x00c21000u,kScene=0x00c22000u,kOwnerTable=0x00c23000u,kOwner=0x00c24000u,kMethodBlock=0x00c25000u,kCall=0x00c26000u;
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();installArena();stubs().reset();
    std::memset(mem(kSelf),0,0xb0u);std::memset(mem(kSceneObject),0,0x40u);std::memset(mem(kScene),0,0x8000u);std::memset(mem(kOwnerTable),0,0x20u);std::memset(mem(kOwner),0,0x50u);std::memset(mem(kMethodBlock),0,0x40u);
    put32(kSceneCache,kSceneObject);put32(kSceneObject+0x1cu,kScene);put32(kData_Ptr_StateOwner_t104,0x00c27000u);put32(0x00c2704cu,5u);
    std::memset(mem(kSelectors),0,9u*4u);
    put32(kOwnerSlot,kOwnerTable);put32(kOwnerTable,kOwner);put32(kOwner+0x34u,kMethodBlock);put16(kMethodBlock+0x20u,0xfff0u);put32(kMethodBlock+0x24u,stubAddress(2u));
    stubs().results[2]={0x12345678u};
    const uint32_t out=kScene+kRecordOff+0x4f40u;std::memset(mem(out),0xa5,0xa20u);
    const uint32_t sp=get(e.ctx,29u);(void)invoke<&C04052>(e,guest,kEntry,gptr<void>(kSelf));
    GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(kSelf+0xa0u)==3u);
    GA2T_CHECK(get32(out)==0x0eu&&get32(out+4u)==0x10u&&get32(out+0x10u)==0x0eu&&get32(out+0x14u)==0x10u);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(stubs().seen.size()==1u){GA2T_CHECK(stubs().seen[0].a0==sx(kOwner-0x10u));GA2T_CHECK(stubs().seen[0].a1==9u&&stubs().seen[0].a2==0u);}
    GA2T_CHECK(get64(sp-0x20u)==pattern(16u)&&get64(sp-0x18u)==pattern(17u)&&get64(sp-0x10u)==pattern(18u)&&get64(sp-8u)==kReturn);
}
}
int runW602C04052(){const int before=counters().failures;run(false);run(true);return counters().failures-before;}
GA2T_REGISTER(runW602C04052);
}
GA2_END_DISC_NS
#endif
