#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, owner=0x910000, target=0x920000, info=0x930000, game=0x940000, model=0x950000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_GameSystem_t196,game); put32(game+0x448,4); put32(game+0x54c,1);
    put32(object+0xd8,owner); put32(owner+0x160,1); put32(object+0xdc,target);
    put32(object+0xe0,info); put32(object+0xe4,model); put32(info+0x30,floatBitsOf(6.f));
    put32(object+0xd0,floatBitsOf(8.f)); put32(object+0x90,floatBitsOf(1.f));
    put32(target+0x180,floatBitsOf(10.f)); put32(target+0x18c,floatBitsOf(1.f));
    put32(info+0x68,90); put32(info+0x6c,floatBitsOf(10.f)); put32(info+0x78,floatBitsOf(1.f));
}
void paused(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,0); put32(object+0xb0,floatBitsOf(3.f));
    invoke<&C07031>(env,guest,kAddr_C07031,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(object+0xb0)==floatBitsOf(3.f) && get32(object+0xd4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void moving(bool guest,bool steer)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(object+0xd4,floatBitsOf(steer?1.f:4.5f));
    invoke<&C07031>(env,guest,kAddr_C07031,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(object+0xb0)==floatBitsOf(2.f));
    GA2T_CHECK(get32(object+0xc0)==0 && get32(object+0xa0)==floatBitsOf(2.f));
    GA2T_CHECK(get32(object+0xd4)==floatBitsOf(steer?1.25f:4.75f));
    GA2T_CHECK(get32(model+0x1d0)==floatBitsOf(2.f));
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW420C07031()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { paused(guest); moving(guest,false); moving(guest,true); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW420C07031);
}
GA2_END_DISC_NS
