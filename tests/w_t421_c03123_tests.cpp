#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t131.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace tests {
namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t task=0x900000,rec=0x910000,owner=0x920000,info=0x930000,game=0x940000,handles=0x950000;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x1d7200;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x1deab8;
#else
constexpr uint32_t entry=0x1d7d98;
#endif
void seed421(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(task+0xbc,rec); put32(rec+0x28,owner); put32(rec+0x30,info);
    put32(kData_Ptr_GameSystem_t196,game); put32(kData_Word_C00090_HandleTable_t131,handles);
    put32(task+0x30,0); put32(info+0x34,floatBitsOf(10.f)); put32(info+0xc4,floatBitsOf(20.f));
}
void inactive421(bool guest) {
    Env e; if(!e.ok)return; seed421(e); put32(owner+0x160,0);
    put32(rec+0x24,floatBitsOf(3.f)); put32(rec+0x50,1);
    invoke<&C03123>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(rec+0x24)==floatBitsOf(3.f) && get32(rec+0x50)==1);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
void movement421(bool guest) {
    constexpr uint32_t model=0x960000, child=0x970000;
    Env e; if(!e.ok)return; seed421(e); put32(owner+0x160,1);
    put32(task+0x64,model); put32(task+0xb0,child); put32(child+0x244,1);
    put32(game+0x178,owner);
#if GA2_DISC_IS(EIGOU_1)
    put32(game+0x4f0,4);
#else
    put32(game+0x450,4);
#endif
    put32(rec,floatBitsOf(1.f)); put32(rec+4,floatBitsOf(2.f)); put32(rec+8,floatBitsOf(3.f));
    put32(rec+0x20,floatBitsOf(2.f)); put32(task+0x98,floatBitsOf(1.f));
    invoke<&C03123>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(rec)==floatBitsOf(1.f) && get32(rec+4)==floatBitsOf(2.f));
    GA2T_CHECK(get32(rec+8)==floatBitsOf(3.5f));
    GA2T_CHECK(get32(rec+0x18)==floatBitsOf(3.f));
    GA2T_CHECK(get32(model+0x48)==floatBitsOf(3.5f) && get32(task+0xa8)==floatBitsOf(3.5f));
    GA2T_CHECK(get32(task+0xb4)==floatBitsOf(0.25f) && get32(rec+0x24)==floatBitsOf(0.25f));
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
void stopped421(bool guest,uint32_t mode,float age,float limit) {
    Env e; if(!e.ok)return; seed421(e); put32(owner+0x160,1);
    put32(rec+0x50,1); put32(rec+0x58,mode); put32(rec+0x24,floatBitsOf(age));
    put32(info+(mode?0xc4:0x34),floatBitsOf(limit));
    invoke<&C03123>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(rec+0x24)==floatBitsOf(age+0.25f));
    GA2T_CHECK(get32(rec+0x50)==1 && stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
}
int runW421C03123() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { inactive421(guest); movement421(guest); stopped421(guest,0,1.f,10.f); stopped421(guest,1,2.f,2.f); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW421C03123);
}
#endif
GA2_END_DISC_NS
