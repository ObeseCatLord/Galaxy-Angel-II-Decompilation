#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u,framework=0x910000u,elements=0x920000u,dispatchObject=0x930000u;
constexpr uint32_t vtable=0x940000u,entryTable=0x950000u,cgObject=0x960000u,manager=0x970000u;
constexpr uint32_t frameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};

void seed(Env &env,uint32_t request,uint32_t key,uint32_t callbackResult)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    std::memset(mem(self),0,0x80u);
    std::memset(mem(framework),0,0x80u);
    std::memset(mem(elements),0,0x100u);
    std::memset(mem(dispatchObject),0,0x40u);
    std::memset(mem(vtable),0x0,0x40u);
    std::memset(mem(entryTable),0,0x40u);
    std::memset(mem(cgObject),0,0x90u);
    put32(self+0x50u,request);
    put32(frameworkSlots[GA2_DISC],framework);
    put32(framework+0x24u,elements);
    put32(elements+0x48u,entryTable);
    put32(elements+0x4cu,1u);
    put32(entryTable+6u*4u,key);
    if(key!=0u) {
        put32(elements,dispatchObject);
        put32(dispatchObject,vtable);
        put32(vtable+0x10u,0u);
        put32(vtable+0x14u,stubAddress(0));
        stubs().results[0]={callbackResult};
    }
    put32(self+0x48u,manager);
    put32(self+0x4cu,cgObject);
    put32(cgObject+8u,0u);
    put32(cgObject+0x10u,0x20000000u);
    put32(cgObject+0x38u,0x12345678u);
    put32(cgObject+0x70u,0xabcdef01u);
    put32(cgObject+0x74u,0x41200000u);
}

void runCase(bool guest,uint32_t request,uint32_t key,uint32_t callbackResult)
{
    Env env; if(!env.ok) return;
    seed(env,request,key,callbackResult);
    const uint32_t entrySp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t s0=pattern(16u),s1=pattern(17u),s2=pattern(18u),ra=kReturn;
    invoke<&AdvMode_CSimViewer_vfn_2>(env,guest,kAddr_AdvMode_CSimViewer_vfn_2,gptr<void>(self));
    GA2T_CHECK(get32(self+0x50u)==((key && callbackResult) ? 0u : request));
    GA2T_CHECK(get(env.ctx,29u)==entrySp);
    GA2T_CHECK(get64(entrySp-0x20u)==s0 && get64(entrySp-0x18u)==s1);
    GA2T_CHECK(get64(entrySp-0x10u)==s2 && get64(entrySp-8u)==ra);
    if(request && key) {
        GA2T_CHECK(stubs().seen.size()==1u);
        if(!stubs().seen.empty()) {
            GA2T_CHECK(stubs().seen[0].stub==0u);
            GA2T_CHECK(stubs().seen[0].a0==dispatchObject);
            GA2T_CHECK(stubs().seen[0].a1==key);
        }
        if(callbackResult) {
            GA2T_CHECK(get32(cgObject+0x10u)==0x20000002u);
            GA2T_CHECK(get32(cgObject+0x38u)==0xff345678u);
            GA2T_CHECK(get32(cgObject+0x70u)==0u);
            GA2T_CHECK(get32(cgObject+0x74u)==0u);
        } else {
            GA2T_CHECK(get32(cgObject+0x10u)==0x20000000u);
            GA2T_CHECK(get32(cgObject+0x38u)==0x12345678u);
            GA2T_CHECK(get32(cgObject+0x70u)==0xabcdef01u);
            GA2T_CHECK(get32(cgObject+0x74u)==0x41200000u);
        }
    } else {
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(get32(cgObject+0x10u)==0x20000000u);
        GA2T_CHECK(get32(cgObject+0x38u)==0x12345678u);
        GA2T_CHECK(get32(cgObject+0x70u)==0xabcdef01u);
        GA2T_CHECK(get32(cgObject+0x74u)==0x41200000u);
    }
    GA2T_CHECK(env.preserved());
}
void cases(bool guest)
{
    runCase(guest,0u,0x1234u,1u); // entry guard leaves the selected object untouched
    runCase(guest,1u,0u,1u);      // dispatch misses key six, so Cg_Start is skipped
    runCase(guest,1u,0x1234u,1u);// dispatch callback succeeds and mode 2 updates the kind-0 object
    runCase(guest,1u,0x1234u,0u);// a zero callback result does not start the object
}
}
int runW547C04074(){ const int before=::ga2test::counters().failures; for(bool guest:{false,true}) cases(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW547C04074);
}
#endif
GA2_END_DISC_NS
