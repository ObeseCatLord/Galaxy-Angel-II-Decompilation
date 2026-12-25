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
constexpr uint32_t self=0x900000, params=0x910000, matrix=0x920000, owner=0x930000;
constexpr uint32_t link=0x940000, game=0x950000, table=0x960000, slots=0x970000;
constexpr uint32_t generations=0x980000, node=0x990000, object=0x9a0000, vtable=0x9b0000;
constexpr uint32_t model=0x9c0000, animation=0x9d0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,animation); put32(model+8,0); put32(animation,0);
    put32(self+0x68,params); put32(self+0x84,owner); put32(self+0x88,link); put32(self+0x90,matrix);
    put32(kData_Ptr_Game_t200,game); put32(game+0x448,4); put32(game+0x5f0,1);
    put32(link+0x8c,1); put32(owner+0x168,3);
    for(uint32_t i=0;i<4;++i) put32(matrix+i*0x14,floatBitsOf(1.f));
    put32(matrix+0x30,floatBitsOf(10.f)); put32(matrix+0x34,floatBitsOf(20.f)); put32(matrix+0x38,floatBitsOf(30.f));
    put32(params+0x14,floatBitsOf(8.f)); put32(params+0x18,floatBitsOf(1.f)); put32(params+8,21);
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vtable); put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
}
void countdown415(bool guest,uint32_t state)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x98,state); put32(self+0x8c,floatBitsOf(0.75f)); put32(self+0xa4,0x1234);
    put32(model+0x10,0xabcdef12);
    invoke<&C06967>(env,guest,kAddr_C06967,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x94)==state && get32(self+0xa4)==0);
    GA2T_CHECK(get32(self+0x8c)==floatBitsOf(0.5f));
    GA2T_CHECK(get32(model+0x10)==(state==0?floatBitsOf(1.f):0xabcdef12u));
    if(state==0) {
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(10.f));
        GA2T_CHECK(get32(model+0x44)==floatBitsOf(20.f));
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(30.f));
    }
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void inactiveLink415(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(link+0x8c,0); put32(self+0x8c,floatBitsOf(1.f)); put32(model+0x10,0xabcdef12);
    invoke<&C06967>(env,guest,kAddr_C06967,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x8c)==floatBitsOf(1.f) && get32(model+0x10)==0xabcdef12);
    GA2T_CHECK(stubs().seen.size()==1 && get32(object+0x3c)==2);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+0x20);
    GA2T_CHECK(!guest || env.preserved());
}
void noHit415(bool guest,bool expired)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x98,1); put32(self+0x9c,0); put32(self+0x8c,floatBitsOf(expired?0.f:1.f));
    invoke<&C06967>(env,guest,kAddr_C06967,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(10.f));
    GA2T_CHECK(get32(self+0x7c)==floatBitsOf(20.f));
    GA2T_CHECK(get32(self+0x80)==floatBitsOf(38.f));
    GA2T_CHECK(get32(self+0x8c)==floatBitsOf(expired?-0.25f:0.75f));
    const uint32_t request=kStack-0x150u+0x40u;
    // C06967 carries the amount even when the one-shot transfer flag is clear.
    GA2T_CHECK(get32(request+0x20)==21 && get32(request+0x24)==3 && get32(request+0x30)==2);
    GA2T_CHECK(stubs().seen.size()==(expired?1u:0u));
    if(expired && stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==object+0x20);
        GA2T_CHECK(stubs().seen[0].f21==floatBitsOf(0.25f));
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW415C06967()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { countdown415(guest,0); countdown415(guest,2); inactiveLink415(guest); noHit415(guest,false); noHit415(guest,true); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW415C06967);
}
GA2_END_DISC_NS
