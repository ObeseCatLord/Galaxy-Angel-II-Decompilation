#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t196.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace tests {
namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t task=0x900000,owner=0x910000,game=0x920000,model=0x930000,state=0x940000;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x1dc490;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x1e3e68;
#else
constexpr uint32_t entry=0x1dd028;
#endif
void setup421(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(task+0x68,owner); put32(kData_Ptr_GameSystem_t196,game);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner+0x760,0xffffffffu);
#else
    put32(owner+0x680,0xffffffffu);
#endif
}
void wait421(bool guest,uint32_t active,float timer,float expected,bool flag) {
    Env e; if(!e.ok)return; setup421(e); put32(owner+0x160,active);
    put32(task+0x70,floatBitsOf(timer)); put32(task+0x7c,flag?1:0);
    invoke<&C03150>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(task+0x70)==floatBitsOf(expected));
    GA2T_CHECK(get32(task+0x7c)==0 && get32(task+0x64)==0);
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
void active421(bool guest) {
    Env e; if(!e.ok)return; setup421(e); put32(owner+0x160,0);
    put32(task+0x70,floatBitsOf(2.5f)); put32(task+0x64,model);
    put32(task+0x6c,1); put32(task+0x74,1); put32(model+4,state); put32(state,1);
    put32(owner+0x190,floatBitsOf(1000.f)); put32(owner+0x198,floatBitsOf(2000.f));
    invoke<&C03150>(e,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(task+0x70)==floatBitsOf(2.5f));
    GA2T_CHECK(get32(model+0x10)==0x3a83126e && get32(model+0x44)==0);
    GA2T_CHECK(get32(task+0x6c)==1 && stubs().seen.empty()); GA2T_CHECK(!guest || e.preserved());
}
}
int runW421C03150() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {wait421(guest,1,1.5f,1.75f,true); wait421(guest,0,2.f,2.f,false); active421(guest);}
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW421C03150);
}
#endif
GA2_END_DISC_NS
