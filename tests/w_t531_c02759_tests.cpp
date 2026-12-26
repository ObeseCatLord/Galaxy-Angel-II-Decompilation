#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kOwner531=0x00910000u, kList531=0x00920000u, kArray531=0x00930000u;
constexpr uint32_t kEntry531=0x00940000u, kModel531=0x00950000u, kVtable531=0x00960000u;
constexpr uint32_t kResult531=0x00970000u, kValue531=0x00980000u, kMatrix531=0x00990000u;
constexpr uint32_t kManagerGlobals531[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t kListGlobals531[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t kPendingGlobals531[]={0x2ccb18u,0x2e9068u,0x2ce638u,0x2f7118u,0x2ea118u};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kIndex531=0x5fcu, kTable531=0x178u, kObjectOff531=0x764u;
constexpr uint32_t kA531=0xdb0u, kB531=0xdb4u, kC531=0xdacu, kM531=0xb54u, kFlagField531=0x5e0u, kOwnerIndex531=0x4f0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kIndex531=0x554u, kTable531=0x178u, kObjectOff531=0x684u;
constexpr uint32_t kA531=0xcb0u, kB531=0xcb4u, kC531=0xcacu, kM531=0xa54u, kFlagField531=0x540u, kOwnerIndex531=0x450u;
#else
constexpr uint32_t kIndex531=0x544u, kTable531=0x174u, kObjectOff531=0x624u;
constexpr uint32_t kA531=0xae0u, kB531=0xae4u, kC531=0xadcu, kM531=0x974u, kFlagField531=0x530u, kOwnerIndex531=0x448u;
#endif
uint64_t get64_531(uint32_t at) { uint64_t v; std::memcpy(&v,mem(at),sizeof(v)); return v; }
void seed531(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kOwner531),0,0x1000u); std::memset(mem(kList531),0,0x100u);
    std::memset(mem(kArray531),0,0x100u); std::memset(mem(kEntry531),0,0x1000u);
    std::memset(mem(kModel531),0,0x200u); std::memset(mem(kVtable531),0,0x200u);
    std::memset(mem(kResult531),0,0x100u); std::memset(mem(kValue531),0,0x100u);
    std::memset(mem(kMatrix531),0,0x100u);
    put32(kManagerGlobals531[GA2_DISC],kOwner531);
    put32(kOwner531+kFlagField531,0x009a0000u);
    put32(0x009a0000u + ((GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2))?0xa8u:0x198u),3u);
#if GA2_FAMILY_IS(A)
    put32(kOwner531+0x448u,3u);
#endif
    put32(kOwner531+kOwnerIndex531,3u);
    put32(kOwner531+kIndex531,3u);
    put32(kListGlobals531[GA2_DISC],kList531); put32(kList531+0xcu,kArray531);
    put32(kArray531+12u,kEntry531); put32(kOwner531+kTable531+12u,kEntry531);
    put32(kEntry531+kObjectOff531,kModel531);
    put32(kEntry531+kA531,0x3f800000u); put32(kEntry531+kB531,0xc0000000u);
    put32(kEntry531+kC531,0x3fa00000u); put32(kEntry531+kM531,kMatrix531);
    vtableSlot(kModel531,kVtable531,0xa8u,-16,stubAddress(0u));
    put32(kResult531+0x20u,kValue531); put32(kValue531+0x24u,0x40200000u);
    for(uint32_t i=0;i<3u;++i) put32(kMatrix531+0x30u+4u*i,0x3f000000u+i);
    put32(kPendingGlobals531[GA2_DISC],0u); put32(kPendingGlobals531[GA2_DISC]+4u,0u);
    stubs().reset(); stubs().results[0]={kResult531};
}
void test531(bool guest) {
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    seed531(env); invoke<&C02759>(env,guest,kAddr_C02759);
    const uint32_t flag=0x009a0000u + ((GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2))?0xa8u:0x198u);
    GA2T_CHECK(get32(flag)==1u); // only bit 1 was cleared
    GA2T_CHECK(stubs().seen.size()==1u);
    if(!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].stub==0u);
        GA2T_CHECK(stubs().seen[0].a0==static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kModel531-16u))));
        GA2T_CHECK(stubs().seen[0].a1==kModel531);
        constexpr uint32_t outerFrame = GA2_FAMILY_IS(A) ? 0x20u : 0x10u;
        GA2T_CHECK(stubs().seen[0].sp == kStack - outerFrame - 0x20u - kCalloutGap);
        GA2T_CHECK(stubs().seen[0].ra == 0x10u);
        constexpr uint32_t afterSnapshot[]{0x1ad014u,0x1bc748u,0x1aeab4u,0x1c21b0u,0x1bd2e0u};
        GA2T_CHECK(stubs().seen[0].frame[2] == afterSnapshot[GA2_DISC]);
    }
    GA2T_CHECK(get32(kEntry531+0x150u)==0x3f800000u && get32(kEntry531+0x154u)==0xc0000000u);
    GA2T_CHECK(get32(kEntry531+0x15cu)==0x40700000u && get32(kEntry531+0x170u)==1u);
    for(uint32_t i=0;i<3u;++i) GA2T_CHECK(get32(kEntry531+0x160u+4u*i)==0x3f000000u+i);
    GA2T_CHECK(get32(kEntry531+0x178u)==0u && get32(kEntry531+0x1a0u)==0u && get32(kEntry531+0x1a4u)==0u);
    GA2T_CHECK(get32(kEntry531+0x1a8u)==0u && get32(kEntry531+0x1b8u)==0u);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get64_531(kStack-0x20u)==pattern(16u) && get64_531(kStack-0x18u)==pattern(17u));
    GA2T_CHECK(get64_531(kStack-0x10u)==kReturn);
#else
    GA2T_CHECK(get64_531(kStack-0x10u)==pattern(16u) && get64_531(kStack-8u)==kReturn);
#endif
    GA2T_CHECK(get(env.ctx,5u)==kModel531);
    GA2T_CHECK(get(env.ctx,29u)==kStack && get(env.ctx,31u)==kReturn && env.preserved());
}
}
int runW531C02759() {
    const int before=::ga2test::counters().failures;
    test531(false); test531(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW531C02759);
}
GA2_END_DISC_NS
#endif
