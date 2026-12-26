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
constexpr uint32_t kSelf548=0x00900000u, kBase548=0x00920000u, kBaseVtable548=0x00921000u;
constexpr uint32_t kVtable548=0x00922000u;
constexpr uint32_t kEntryBase548[]={0x2cd1d8u,0x2e9760u,0x2cecf8u,0x2f7810u,0x2ea810u};
constexpr uint32_t kIndexOff548=GA2_DISC_IS(EIGOU_1)?0xba0u:(GA2_FAMILY_IS(A)?0x9b0u:0xaa0u);
#if GA2_FAMILY_IS(A)
constexpr uint32_t kBaseSubOff548=0x624u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kBaseSubOff548=0x764u;
#else
constexpr uint32_t kBaseSubOff548=0x684u;
#endif
uint64_t get64_548(uint32_t at){uint64_t v;std::memcpy(&v,mem(at),sizeof(v));return v;}
void setup548(Env &env,uint32_t active) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); stubs().reset();
    std::memset(mem(kSelf548),0,0x2000u); std::memset(mem(kBase548),0,0x200u);
    std::memset(mem(kBaseVtable548),0,0x100u); std::memset(mem(kVtable548),0,0x100u);
    put32(kSelf548+0x160u,active); put32(kSelf548+kIndexOff548,2u);
    put32(kSelf548+kBaseSubOff548,kBase548); put32(kBase548,kBaseVtable548);
    put16(kBaseVtable548+0x60u,static_cast<uint16_t>(-4)); put32(kBaseVtable548+0x64u,stubAddress(1u));
    stubs().results[1]={0u};
}
void fixedEntry548(int16_t outer) {
    const uint32_t e=kEntryBase548[GA2_DISC]+16u;
    put16(e,static_cast<uint16_t>(outer)); put16(e+2u,0xffffu); put32(e+4u,stubAddress(0u));
}
void virtualEntry548(int16_t outer,int16_t inner) {
    const uint32_t e=kEntryBase548[GA2_DISC]+16u;
    put16(e,static_cast<uint16_t>(outer)); put16(e+2u,3u); put16(e+4u,0x700u);
    const uint32_t sub=kSelf548+0x700u; put32(sub,kVtable548);
    put64(kVtable548+3u*8u-8u,(static_cast<uint64_t>(stubAddress(0u))<<32u)|static_cast<uint16_t>(inner));
}
void exercise548(bool guest,uint32_t active,bool virtualCase) {
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    setup548(env,active);
    if(active) { if(virtualCase) virtualEntry548(5,-9); else fixedEntry548(-12); }
    const uint32_t savedF20=floatBitsOf(env.ctx.f[20]);
    (void)invoke<&CUnitOCLucky_vfn_2>(env,guest,kAddr_CUnitOCLucky_vfn_2,gptr<void>(kSelf548),0.625f);
    const bool dispatch=active!=0u;
    GA2T_CHECK(stubs().seen.size()==(dispatch?2u:1u));
    if(dispatch && stubs().seen.size()>=1u) {
        const auto &call=stubs().seen[0];
        GA2T_CHECK(call.stub==0u && call.a0==(virtualCase?kSelf548-4u:kSelf548-12u));
        GA2T_CHECK(call.f12==floatBitsOf(0.625f));
        // The guest jalr uses the current stack. The native bridge reserves its own callout gap.
        constexpr uint32_t resume[]={0x17c948u,0x187678u,0x17e3e8u,0x18b5c0u,0x188198u};
        const bool jalr=call.ra==resume[GA2_DISC];
        GA2T_CHECK(jalr || call.ra==0x10u);
        GA2T_CHECK(call.sp==kStack-0x20u-(jalr?0u:kCalloutGap));
        GA2T_CHECK(jalr ? get64_548(kStack-0x18u)==kReturn : call.frame[1]==kReturn);
    }
    const size_t baseIndex=dispatch?1u:0u;
    if(stubs().seen.size()>baseIndex) {
        const auto &call=stubs().seen[baseIndex];
        GA2T_CHECK(call.stub==1u && call.a0==kBase548-4u);
        GA2T_CHECK(call.f12==floatBitsOf(0.625f));
    }
    GA2T_CHECK(get64_548(kStack-0x18u)==kReturn);
    GA2T_CHECK(get32(kStack-0x10u)==savedF20 && floatBitsOf(env.ctx.f[20])==savedF20);
    GA2T_CHECK(get(env.ctx,29u)==kStack && get(env.ctx,31u)==kReturn && env.preserved());
}
}
int runW548C02104() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { exercise548(guest,0u,false); exercise548(guest,1u,false); exercise548(guest,1u,true); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW548C02104);
}
GA2_END_DISC_NS
#endif
