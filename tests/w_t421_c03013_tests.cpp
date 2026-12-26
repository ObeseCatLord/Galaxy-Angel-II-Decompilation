#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t131.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t task=0x900000,owner=0x910000,params=0x920000,game=0x930000,handles=0x940000,child=0x950000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t entry=0x1c2dd0;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x1c73b8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry=0x1c4870;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x1ce9d0;
#else
constexpr uint32_t entry=0x1c7f50;
#endif
void seed421(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(task+0xd8,owner); put32(task+0xe0,params); put32(task+0xe4,child);
    put32(kData_Ptr_GameSystem_t196,game); put32(kData_Word_C00090_HandleTable_t131,handles);
    put32(task+0x30,0); put32(params+0x28,floatBitsOf(10.f));
#if GA2_FAMILY_IS(A)
    put32(game+0x174,owner); put32(game+0x448,4); put32(child+0x234,1);
#elif GA2_DISC_IS(EIGOU_1)
    put32(game+0x178,owner); put32(game+0x4f0,4); put32(child+0x244,1);
#else
    put32(game+0x178,owner); put32(game+0x450,4); put32(child+0x244,1);
#endif
}
void inactive421(bool guest) {
    Env e; if(!e.ok)return; seed421(e); put32(owner+0x160,0);
    put32(task+0xd4,floatBitsOf(3.f)); put32(task+0x100,1);
    invoke<&C03013>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(task+0xd4)==floatBitsOf(3.f) && get32(task+0x100)==1);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
void movement421(bool guest) {
    Env e; if(!e.ok)return; seed421(e); put32(owner+0x160,1);
    put32(task+0xb0,floatBitsOf(1.f)); put32(task+0xb4,floatBitsOf(2.f)); put32(task+0xb8,floatBitsOf(3.f));
    put32(task+0xd0,floatBitsOf(2.f)); put32(task+0x98,floatBitsOf(1.f));
    invoke<&C03013>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(task+0xb8)==floatBitsOf(3.5f) && get32(task+0xc8)==floatBitsOf(3.f));
    GA2T_CHECK(get32(task+0xa8)==floatBitsOf(3.5f) && get32(task+0xd4)==floatBitsOf(0.25f));
    GA2T_CHECK(get32(task+0x100)==0 && stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
void stopped421(bool guest,float age,float limit) {
    Env e; if(!e.ok)return; seed421(e); put32(owner+0x160,1);
    put32(task+0x100,1); put32(task+0xd4,floatBitsOf(age)); put32(params+0x28,floatBitsOf(limit));
    invoke<&C03013>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(task+0xd4)==floatBitsOf(age+0.25f) && get32(task+0x100)==1);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
}
int runW421C03013() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {inactive421(guest); movement421(guest); stopped421(guest,1.f,10.f); stopped421(guest,2.f,2.f);}
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW421C03013);
}
GA2_END_DISC_NS
