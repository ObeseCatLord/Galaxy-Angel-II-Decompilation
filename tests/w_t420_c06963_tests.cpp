#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, owner=0x910000, target=0x920000, config=0x930000, game=0x940000;
constexpr uint32_t root=0x950000, list=0x960000, view=0x970000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_GameSystem_t196,game); put32(game+0x448,4);
    put32(object+0x64,config); put32(object+0xb0,owner); put32(object+0xb4,target);
    put32(object+0xa8,floatBitsOf(1.f)); put32(object+0xac,floatBitsOf(5.f));
    put32(object+0x80,floatBitsOf(1.f)); put32(object+0x90,floatBitsOf(2.f));
    put32(object+0x9c,floatBitsOf(4.f)); put32(config+0x18,floatBitsOf(2.f));
    put32(target+0x180,floatBitsOf(10.f)); put32(target+0x18c,floatBitsOf(1.f));
    put32(object+0x7c,floatBitsOf(1.f));
}
void moving(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    invoke<&C06963>(env,guest,kAddr_C06963,gptr<void>(object),uint64_t(0),0.25f);
    GA2T_CHECK(get32(object+0x70)==floatBitsOf(0.5f));
    GA2T_CHECK(get32(object+0x84)==0 && get32(object+0x90)==floatBitsOf(3.f));
    GA2T_CHECK(get32(object+0xa8)==floatBitsOf(0.75f));
    GA2T_CHECK(!guest || env.preserved());
}
void viewTarget(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(kData_Ptr_DrawRoot_t196,root); put32(root+0x0c,list); put32(list+16,view);
    for(uint32_t i=0;i<4;++i) put32(view+0x60+i*0x14,floatBitsOf(1.f));
    put32(view+0x90,floatBitsOf(10.f)); put32(object+0x90,0); put32(object+0x9c,0);
    put32(config+0x18,floatBitsOf(10.f)); put32(config+0x20,floatBitsOf(1.f));
    put32(object+0xa8,floatBitsOf(4.5f));
    invoke<&C06963>(env,guest,kAddr_C06963,gptr<void>(object),uint64_t(1),0.25f);
    GA2T_CHECK(get32(object+0x90)==floatBitsOf(10.f*::ga2::floatFromBits(0x3dcccccc)));
    GA2T_CHECK(get32(object+0xa8)==floatBitsOf(4.25f));
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW420C06963()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { moving(guest); viewTarget(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW420C06963);
}
GA2_END_DISC_NS
