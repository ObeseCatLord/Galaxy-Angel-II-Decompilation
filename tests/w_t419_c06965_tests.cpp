#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t196.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000,settings=0x910000,target=0x920000,owner=0x930000;
constexpr uint32_t game=0x940000,table=0x950000,slots=0x960000,generations=0x970000;
void prepare419(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Ptr_GameSystem_t196,game); put32(game+0x448,4);
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots);
    put32(table+8,slots+4); put32(table+0x14,generations);
    put32(self+0x64,settings); put32(self+0xb0,owner); put32(self+0xb4,target);
    put32(owner+0x168,1); put32(target+0x180,floatBitsOf(10.f));
    put32(settings+0x20,floatBitsOf(3.f)); put32(settings+0x24,floatBitsOf(7.f));
    put32(self+0x80,floatBitsOf(1.f)); put32(self+0xa8,floatBitsOf(2.f));
    put32(self+0xac,floatBitsOf(3.f));
}
void moving419(bool guest)
{
    Env env; if (!env.ok) return; prepare419(env);
    put32(self+0x90,floatBitsOf(2.f)); put32(self+0x94,floatBitsOf(-2.f));
    invoke<&C06965>(env,guest,kAddr_C06965,gptr<void>(self),uint64_t(0),0.25f);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(0.5f));
    GA2T_CHECK(get32(self+0x74)==floatBitsOf(-0.5f));
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(0.f));
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(0.f) && get32(self+0x88)==floatBitsOf(0.f));
    GA2T_CHECK(get32(self+0x9c)==floatBitsOf(7.f));
    GA2T_CHECK(get32(self+0xa0)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0xa4)==floatBitsOf(-3.f));
    GA2T_CHECK(get32(self+0x90)==floatBitsOf(3.75f));
    GA2T_CHECK(get32(self+0x94)==floatBitsOf(-1.25f));
    GA2T_CHECK(get32(self+0x98)==floatBitsOf(-0.75f));
    GA2T_CHECK(get32(self+0x80)==0x3f4cccccu);
    GA2T_CHECK(get32(self+0xa8)==floatBitsOf(1.75f));
    GA2T_CHECK(get32(self+0xb8)==0x3f860a91u);
    GA2T_CHECK(env.preserved());
}
void fade419(bool guest)
{
    Env env; if (!env.ok) return; prepare419(env);
    put32(self+0xbc,1); put32(self+0xa8,floatBitsOf(4.f));
    put32(self+0xac,floatBitsOf(5.f)); put32(self+0xb8,floatBitsOf(8.f));
    invoke<&C06965>(env,guest,kAddr_C06965,gptr<void>(self),uint64_t(0),0.25f);
    GA2T_CHECK(get32(self+0xa8)==floatBitsOf(3.75f));
    GA2T_CHECK(get32(self+0x80)==floatBitsOf(5.f));
    GA2T_CHECK(get32(self+0xb8)==0);
    GA2T_CHECK(env.preserved());
}
void camera419(bool guest,uint64_t camera)
{
    Env env; if (!env.ok) return; prepare419(env);
    put32(self+0xbc,2); put32(self+0x70,floatBitsOf(20.f));
    put32(self+0x80,floatBitsOf(0.5f)); put32(game+0x460,floatBitsOf(1.f));
    invoke<&C06965>(env,guest,kAddr_C06965,gptr<void>(self),camera,0.25f);
    const float observed=_mm_cvtss_f32(env.ctx.vu0_vf[4]);
    GA2T_CHECK(floatBitsOf(observed)==floatBitsOf(camera?20.f:0.f));
    GA2T_CHECK(get32(self+0xa8)==floatBitsOf(2.f));
    GA2T_CHECK(env.preserved());
}
}
int runW419C06965()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true}) {
        moving419(guest); fade419(guest);
        camera419(guest,0); camera419(guest,0x100000000ull);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW419C06965);
}
GA2_END_DISC_NS
#endif
