#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, owner=0x910000, model=0x920000, animation=0x930000, game=0x940000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_GameSystem_t196,game); put32(self+0x68,owner); put32(self+0x64,model);
    put32(model+4,animation); put32(animation,1); put32(self+0x74,1);
    put32(owner+0x190,floatBitsOf(1000.f)); put32(owner+0x194,floatBitsOf(20.f)); put32(owner+0x198,floatBitsOf(-2000.f));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t matrix=0x870;
#else
    constexpr uint32_t matrix=0x780;
#endif
    for(unsigned i=0;i<4;++i) put32(owner+matrix+0x14*i,floatBitsOf(1.f));
}
void active(bool guest,uint32_t mode)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,1); put32(self+0x70,floatBitsOf(2.25f));
#if GA2_DISC_IS(EIGOU_1)
    put32(game+0x4f0,mode);
#else
    put32(game+0x450,mode);
#endif
    invoke<&C03057>(env,guest,kAddr_C03057,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(2.5f) && get32(self+0x78)==mode && get32(self+0x6c)==1);
    if(!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        GA2T_CHECK(get32(model+0x10)==0x3a83126e && get32(model+0x24)==0x3a83126e && get32(model+0x38)==0x3a83126e);
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(1000.f*scale) && get32(model+0x44)==0 && get32(model+0x48)==floatBitsOf(-2000.f*scale));
    } else {
        GA2T_CHECK(get32(model+0x10)==floatBitsOf(1.f) && get32(model+0x24)==floatBitsOf(1.f) && get32(model+0x38)==floatBitsOf(1.f));
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(1000.f) && get32(model+0x44)==floatBitsOf(20.f) && get32(model+0x48)==floatBitsOf(-2000.f));
    }
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void waiting(bool guest,bool enabled)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,enabled?1:0); put32(self+0x70,floatBitsOf(1.f));
    invoke<&C03057>(env,guest,kAddr_C03057,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(enabled?1.25f:1.f) && get32(self+0x6c)==0);
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
}
#endif
int runW424C03057()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { waiting(guest,false); waiting(guest,true); active(guest,0); active(guest,1); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW424C03057);
}
GA2_END_DISC_NS
