#include "ga2gen.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, owner=0x910000, config=0x920000, game=0x930000, matrix=0x940000, status=0x950000;
constexpr uint32_t target=0x9d0000;
constexpr uint32_t handles=0x960000, slots=0x970000, generations=0x971000, node=0x980000, object=0x990000, vtable=0x9a0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x84,owner); put32(self+0x68,config); put32(self+0x88,status); put32(self+0x90,matrix);
    put32(kData_Ptr_ModelOwner_t197,game); put32(owner+0x168,1); put32(game+0x17c,owner);
#if GA2_DISC_IS(EIGOU_1)
    put32(game+0x4f0,4);
#else
    put32(game+0x450,4);
#endif
    put32(config+0x18,floatBitsOf(4.f)); put32(self+0x8c,floatBitsOf(2.f));
    for(unsigned i=0;i<4;++i) put32(matrix+0x14*i,floatBitsOf(1.f));
    put32(matrix+0x30,floatBitsOf(1.f)); put32(matrix+0x34,floatBitsOf(2.f)); put32(matrix+0x38,floatBitsOf(3.f));
    put32(kData_Word_C00090_HandleTable_t131,handles); put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001); put32(object+8,vtable);
    put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
}
void active(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x98,1); put32(self+0xb0,floatBitsOf(1.f)); put32(self+0xa0,0);
    invoke<&C02391>(env,guest,kAddr_C02391,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x94)==1 && get32(self+0xa4)==0);
    GA2T_CHECK(get32(self+0x6c)==floatBitsOf(1.f) && get32(self+0x70)==floatBitsOf(2.f) && get32(self+0x74)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x78)==floatBitsOf(1.f) && get32(self+0x7c)==floatBitsOf(2.f) && get32(self+0x80)==floatBitsOf(7.f));
    GA2T_CHECK(get32(self+0x8c)==floatBitsOf(1.75f) && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void aimed(bool guest,bool above)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x98,1); put32(self+0xb0,0); put32(self+0xa0,0);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner+0x360,target);
#else
    put32(owner+0x340,target);
#endif
    put32(target+0x190,floatBitsOf(1.f));
    put32(target+0x194,floatBitsOf(above?2.f:1.f));
    put32(target+0x198,floatBitsOf(1003.f));
    invoke<&C02391>(env,guest,kAddr_C02391,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0xa4)==1 && get32(self+0x94)==1);
    const float y=floatOf(get32(self+0x7c)), z=floatOf(get32(self+0x80));
    GA2T_CHECK(above?(2.4f<y && y<2.6f):(1.4f<y && y<1.6f));
    GA2T_CHECK(6.9f<z && z<7.f && get32(self+0x8c)==floatBitsOf(1.75f));
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void retireBeforeStart(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xa4,1); put32(self+0x94,7);
    invoke<&C02391>(env,guest,kAddr_C02391,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0xa4)==0 && get32(self+0x94)==0 && get32(self+0x8c)==floatBitsOf(2.f));
    GA2T_CHECK(get32(object+0x3c)==2 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+0x20);
    GA2T_CHECK(!guest || env.preserved());
}
void idleState(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x98,3); put32(self+0xa4,1);
    invoke<&C02391>(env,guest,kAddr_C02391,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x94)==3 && get32(self+0xa4)==0 && get32(self+0x8c)==floatBitsOf(1.5f));
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
}
#endif
int runW417C02391()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { active(guest); aimed(guest,true); aimed(guest,false); retireBeforeStart(guest); idleState(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW417C02391);
}
GA2_END_DISC_NS
