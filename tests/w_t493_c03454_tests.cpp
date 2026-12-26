#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t8.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t entry493=0x1d8218u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry493=0x1f07a0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry493=0x1d9cc0u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry493=0x1fa998u;
#else
constexpr uint32_t entry493=0x1f1380u;
#endif
constexpr uint32_t self493=0x900000u, db493=0x9a0000u, header493=0x9a1000u,
    tree493=0x9a2000u, record493=0x9a3000u, entries493=0x9a4000u,
    cache493=0x9a5000u, fileHeap493=0x9a6000u, file493=0x9a7000u;
constexpr uint32_t dbGlobal493[]{0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t cacheGlobal493[]{0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
constexpr uint32_t format493[]{0x2e4d48u,0x302418u,0x2e69e8u,0x310b90u,0x303848u};
void boot493(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t157test::seedStdio();
}
void seed493(bool withEntry) {
    std::memset(mem(db493),0,0x6000u);
    std::memset(mem(cache493),0,0x1000u);
    put32(dbGlobal493[GA2_DISC],db493);
    put32(cacheGlobal493[GA2_DISC],cache493);
    put32(db493+8u,header493);
    put32(header493+4u,tree493);
    put32(tree493+8u,0); put32(tree493+0xcu,0);
    put32(tree493+0x10u,0); put32(tree493+0x14u,record493);
    put32(record493+0x144u,withEntry?entries493:entries493+0x2cu);
    put32(record493+0x148u,entries493+0x2cu);
    if(withEntry) { put32(entries493,0x1234u); std::memcpy(mem(entries493+4u),"route",6u); }
    std::memcpy(mem(format493[GA2_DISC]),"%s%s",5u);
    std::memcpy(mem(kData_DataObj_2e43f0),"adv/face/",10u);
    put32(cache493,fileHeap493);
    put32(fileHeap493+0x78u,file493+0x88u); put32(fileHeap493+0x7cu,file493+0x88u);
    put32(file493+0x88u,fileHeap493+0x78u); put32(file493+0x8cu,fileHeap493+0x78u);
    put32(file493+0x90u,0); put32(file493+0x94u,0);
    std::memcpy(mem(file493),"adv/face/route",15u);
}
void frameChecks493(Env &env,uint64_t entrySp,uint64_t s0,uint64_t s1,uint64_t s2,uint64_t s3,uint64_t s4) {
    const uint32_t base=static_cast<uint32_t>(entrySp)-0xb0u;
    GA2T_CHECK(get(env.ctx,29u)==entrySp);
    GA2T_CHECK(get64(base+0x80u)==s0 && get64(base+0x88u)==s1 && get64(base+0x90u)==s2);
    GA2T_CHECK(get64(base+0x98u)==s3 && get64(base+0xa0u)==s4 && get64(base+0xa8u)==kReturn);
}
void hit493(bool guest) {
    Env env; if(!env.ok) return;
    boot493(env); seed493(true);
    const uint64_t entrySp=get(env.ctx,29u), s0=get(env.ctx,16u), s1=get(env.ctx,17u),
        s2=get(env.ctx,18u), s3=get(env.ctx,19u), s4=get(env.ctx,20u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    invoke<&C03454>(env,guest,entry493,gptr<void>(self493),-1,0x1234u,7u);
#else
    invoke<&C03454>(env,guest,entry493,gptr<void>(self493),0,0x1234u,7u);
#endif
    GA2T_CHECK(get32(file493+0x94u)==7u);
    frameChecks493(env,entrySp,s0,s1,s2,s3,s4);
    GA2T_CHECK(env.preserved());
}
void miss493(bool guest) {
    Env env; if(!env.ok) return;
    boot493(env); seed493(false);
    const uint64_t entrySp=get(env.ctx,29u), s0=get(env.ctx,16u), s1=get(env.ctx,17u),
        s2=get(env.ctx,18u), s3=get(env.ctx,19u), s4=get(env.ctx,20u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    invoke<&C03454>(env,guest,entry493,gptr<void>(self493),1,0x1234u,7u);
#else
    // A map miss returns the header value (zero); this reaches C03218 with an empty range on each path.
    invoke<&C03454>(env,guest,entry493,gptr<void>(self493),1,0x1234u,7u);
#endif
    GA2T_CHECK(get32(file493+0x94u)==0u);
    frameChecks493(env,entrySp,s0,s1,s2,s3,s4);
    GA2T_CHECK(env.preserved());
}
}
int runW493C03454() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { hit493(guest); miss493(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW493C03454);
}
GA2_END_DISC_NS
