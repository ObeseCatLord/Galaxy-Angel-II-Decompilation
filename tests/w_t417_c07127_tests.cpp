#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, owner=0x910000, target=0x920000, params=0x930000;
constexpr uint32_t model=0x940000, anim=0x950000, game=0x960000, root=0x970000, table=0x980000, scene=0x990000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x68,owner); put32(self+0x6c,target); put32(self+0x70,params);
    put32(self+0x64,model); put32(model+4,anim); put32(anim,1); put32(target+0x364,1);
    put32(kData_Ptr_GameSystem_t196,game); put32(kData_Ptr_DrawRoot_t196,root);
    put32(root+0xc,table); put32(table+4,scene);
    for(unsigned i=0;i<4;++i) put32(scene+0x60+0x14*i,floatBitsOf(1.f));
}
void paused(bool guest,bool directional)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xdc,directional?1:0); put32(params+0x20,floatBitsOf(4.f));
    put32(self+0xa0,floatBitsOf(2.f)); put32(self+0xa4,floatBitsOf(1.f));
    const float start[]={0.f,0.f,0.f,1.f}, end[]={10.f,20.f,30.f,1.f};
    for(unsigned i=0;i<4;++i) { put32(self+0xb0+4*i,floatBitsOf(start[i])); put32(target+0x180+4*i,floatBitsOf(end[i])); }
    put32(owner+0x180,floatBitsOf(1.f)); put32(owner+0x184,floatBitsOf(2.f)); put32(owner+0x188,floatBitsOf(3.f)); put32(owner+0x18c,floatBitsOf(1.f));
    put32(owner+0x190,floatBitsOf(2.f)); put32(owner+0x194,floatBitsOf(1.f));
    invoke<&C07127>(env,guest,kAddr_C07127,gptr<void>(self),1.5f);
    if(directional) {
        GA2T_CHECK(get32(self+0x80)==floatBitsOf(17.f)); GA2T_CHECK(get32(self+0x84)==floatBitsOf(10.f)); GA2T_CHECK(get32(self+0x88)==floatBitsOf(3.f));
    } else {
        GA2T_CHECK(get32(self+0x80)==floatBitsOf(5.f)); GA2T_CHECK(get32(self+0x84)==floatBitsOf(10.f)); GA2T_CHECK(get32(self+0x88)==floatBitsOf(15.f));
    }
    GA2T_CHECK(get32(self+0x8c)==floatBitsOf(1.f) && get32(self+0xa4)==floatBitsOf(1.f));
    GA2T_CHECK(!guest || env.preserved());
}
void activeMove(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,1); put32(game+0x54c,1); put32(game+0x448,4);
    put32(self+0xa4,floatBitsOf(1.f)); put32(self+0x80,floatBitsOf(1.f));
    put32(self+0xb0+0xc,floatBitsOf(1.f)); put32(target+0x180,floatBitsOf(10.f));
    invoke<&C07127>(env,guest,kAddr_C07127,gptr<void>(self),1.5f);
    GA2T_CHECK(get32(self+0x90)==floatBitsOf(1.f) && get32(self+0x80)==floatBitsOf(5.f));
    GA2T_CHECK(get32(self+0xa4)==floatBitsOf(2.5f) && get32(self+0xd0)==0x3f860a91u);
    GA2T_CHECK(get32(self+0xd4)==0 && (!guest || env.preserved()));
}
void attached(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xd4,2); put32(game+0x448,1);
    put32(target+0x180,floatBitsOf(4.f)); put32(target+0x184,floatBitsOf(5.f)); put32(target+0x188,floatBitsOf(6.f));
    invoke<&C07127>(env,guest,kAddr_C07127,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0xe0)==1 && get32(self+0xd4)==2);
    GA2T_CHECK(get32(model+0x40)==floatBitsOf(4.f) && get32(model+0x44)==floatBitsOf(5.f) && get32(model+0x48)==floatBitsOf(6.f));
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW417C07127()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { paused(guest,false); paused(guest,true); activeMove(guest); attached(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW417C07127);
}
GA2_END_DISC_NS
