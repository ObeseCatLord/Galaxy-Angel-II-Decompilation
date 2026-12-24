#include "ga2gen.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, model=0x910000, info=0x920000, config=0x930000;
constexpr uint32_t owner=0x940000, transform=0x950000, target=0x960000, game=0x970000, child=0x980000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,info); put32(info,1); put32(model+8,0);
    put32(self+0x114,config); put32(self+0x118,owner); put32(config+8,transform);
    put32(self+0x11c,target); put32(kData_Ptr_Game_t200,game);
    for(uint32_t i=0;i<4;++i) put32(owner+0x710+i*0x14,floatBitsOf(1.f));
    put32(owner+0x168,3); put32(config+0x30,floatBitsOf(100.f));
    const float coefs[]={2.7557319e-6f,-1.9841270e-4f,8.3333333e-3f,-1.6666667e-1f};
    for(uint32_t i=0;i<4;++i) put32(kData_AxlSinCoefs+4*i,floatBitsOf(coefs[i]));
}
void launch(bool guest,bool finish)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x68,floatBitsOf(finish?0.875f:0.25f));
    const float position[]={2.f,-3.f,4.f,1.f};
    for(uint32_t i=0;i<4;++i) put32(transform+0x30+4*i,floatBitsOf(position[i]));
    invoke<&C07103>(env,guest,kAddr_C07103,gptr<void>(self),0.25f);
    const float scale=finish?1.f:0.5f;
    GA2T_CHECK(get32(self+0x68)==floatBitsOf(scale));
    GA2T_CHECK(get32(self+0x110)==(finish?1u:0u));
    for(uint32_t i=0;i<4;++i) {
        GA2T_CHECK(get32(self+0x70+4*i)==floatBitsOf(position[i]));
        GA2T_CHECK(get32(model+0x40+4*i)==floatBitsOf(position[i]));
        GA2T_CHECK(get32(model+0x10+i*0x14)==floatBitsOf(i==3?1.f:scale));
        if(finish) GA2T_CHECK(get32(self+0xb0+i*0x14)==floatBitsOf(1.f));
    }
    GA2T_CHECK(get32(self+0xa4)==floatBitsOf(0.25f));
    GA2T_CHECK(!guest || env.preserved());
}
void impact(bool guest,bool finish)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x110,2); put32(self+0x128,1);
    put32(self+0x124,floatBitsOf(finish?1.875f:0.5f));
    const float offset[]={2.f,-3.f,4.f}, position[]={10.f,20.f,-5.f}, expected[]={12.f,17.f,-1.f};
    for(uint32_t i=0;i<3;++i) { put32(self+0x70+4*i,floatBitsOf(offset[i])); put32(target+0x180+4*i,floatBitsOf(position[i])); }
    invoke<&C07103>(env,guest,kAddr_C07103,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x124)==floatBitsOf(finish?2.125f:0.75f));
    GA2T_CHECK(get32(self+0x110)==(finish?3u:2u));
    for(uint32_t i=0;i<3;++i) GA2T_CHECK(get32(model+0x40+4*i)==floatBitsOf(expected[i]));
    GA2T_CHECK(get32(model+0x4c)==floatBitsOf(1.f));
    GA2T_CHECK(get32(self+0xa4)==floatBitsOf(0.25f));
    GA2T_CHECK(!guest || env.preserved());
}
void flight(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x110,1); put32(self+0x134,child); put32(child+0x234,1);
    put32(game+0x54c,1); put32(game+0x448,4); // probe mode 4 returns no hit
    put32(self+0xa4,floatBitsOf(80.f)); // outside steering interval
    put32(self+0xa0,floatBitsOf(8.f));
    const float position[]={2.f,3.f,4.f,1.f}, heading[]={1.f,-0.5f,0.25f,0.f}, next[]={4.f,2.f,4.5f,1.f};
    for(uint32_t i=0;i<4;++i) {
        put32(self+0x70+4*i,floatBitsOf(position[i]));
        put32(self+0x90+4*i,floatBitsOf(heading[i]));
        put32(self+0xb0+i*0x14,floatBitsOf(1.f));
    }
    invoke<&C07103>(env,guest,kAddr_C07103,gptr<void>(self),0.25f);
    for(uint32_t i=0;i<4;++i) {
        GA2T_CHECK(get32(self+0x80+4*i)==floatBitsOf(position[i]));
        GA2T_CHECK(get32(self+0x70+4*i)==floatBitsOf(next[i]));
        if(i<3) GA2T_CHECK(get32(model+0x40+4*i)==floatBitsOf(next[i]));
    }
    GA2T_CHECK(get32(self+0x130)==4 && get32(self+0x110)==1);
    GA2T_CHECK(get32(self+0xa4)==floatBitsOf(80.25f));
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW411C07103()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { launch(guest,false); launch(guest,true); impact(guest,false); impact(guest,true); flight(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW411C07103);
}
GA2_END_DISC_NS
