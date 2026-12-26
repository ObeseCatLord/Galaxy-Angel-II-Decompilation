#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, model0=0x910000, model1=0x920000, anim0=0x930000, anim1=0x940000;
constexpr uint32_t owner=0x950000, config=0x960000, matrix=0x970000, game=0x980000;
constexpr uint32_t table=0x990000, slots=0x9a0000, gens=0x9b0000, node=0x9c0000, object=0x9d0000, vt=0x9e0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model0); put32(model0+4,anim0); put32(anim0,1);
    put32(self+0x68,model1); put32(model1+4,anim1); put32(anim1,1);
    put32(self+0x8c,owner); put32(owner+0x160,1); put32(owner+0x338,1); put32(owner+0x168,3);
    put32(self+0x94,config); put32(config+8,matrix); put32(config+0x14,floatBitsOf(8.f)); put32(config+0x1c,42);
    for(uint32_t i=0;i<4;++i) put32(matrix+i*0x14,floatBitsOf(1.f));
    put32(matrix+0x30,floatBitsOf(2.f)); put32(matrix+0x34,floatBitsOf(3.f)); put32(matrix+0x38,floatBitsOf(4.f));
    put32(self+0x98,1); put32(kData_Ptr_Game_t200,game); put32(game+0x448,4); put32(game+0x54c,1); put32(game+0x5f0,1);
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,gens);
    put32(slots,node); put32(slots+4,object); put32(gens,0x40); put32(gens+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vt); put16(vt+0x18,0x20); put32(vt+0x1c,stubAddress(0));
}
void inactive422(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,0); put32(self+0x84,floatBitsOf(3.f));
    invoke<&C07043>(env,guest,kAddr_C07043,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(3.f) && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void noProbe422(bool guest,bool busy)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x338,busy?1:0); put32(self+0x84,floatBitsOf(10.f)); put32(self+0xa0,2);
    invoke<&C07043>(env,guest,kAddr_C07043,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(9.75f) && get32(self+0x9c)==0);
    GA2T_CHECK(stubs().seen.size()==(busy?0u:1u));
    if(!busy && stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==object+0x20);
        GA2T_CHECK(stubs().seen[0].f20==floatBitsOf(0.25f));
    }
    GA2T_CHECK(!guest || env.preserved());
}
void noHit422(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x84,floatBitsOf(1.f)); put32(self+0x88,1);
    invoke<&C07043>(env,guest,kAddr_C07043,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(0.75f) && get32(self+0x9c)==1 && get32(self+0xa0)==1);
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(2.f) && get32(self+0x7c)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x80)==floatBitsOf(12.f));
    GA2T_CHECK(get32(model1+0x40)==floatBitsOf(2.f) && get32(model1+0x48)==floatBitsOf(12.f));
    const uint32_t request=kStack-0x120u+0x30u;
    GA2T_CHECK(get32(request+0x20)==42 && get32(request+0x24)==3);
    GA2T_CHECK(get32(request+0x30)==2 && get32(request+0x34)==1);
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void expired422(bool guest,bool secondRunning)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x84,0); put32(anim1,secondRunning?1:0);
    invoke<&C07043>(env,guest,kAddr_C07043,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(-0.25f) && get32(self+0xa0)==1);
    GA2T_CHECK(get32(anim1+4)==floatBitsOf(0.25f));
    GA2T_CHECK(get32(owner+0x338)==(secondRunning?1u:0u));
    GA2T_CHECK(stubs().seen.size()==(secondRunning?0u:1u));
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW422C07043()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { inactive422(guest); noProbe422(guest,false); noProbe422(guest,true); noHit422(guest); expired422(guest,false); expired422(guest,true); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW422C07043);
}
GA2_END_DISC_NS
