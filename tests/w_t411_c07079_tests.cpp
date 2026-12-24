#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t199.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry=GA2_DISC_IS(ZETTAI)?0x1b39f8u:0x1b5498u;
constexpr uint32_t self=0x900000, model=0x910000, anim=0x920000, info=0x930000;
constexpr uint32_t matrix=0x940000, owner=0x950000, target=0x960000, game=0x970000;
constexpr uint32_t table=0x980000, slots=0x990000, generations=0x991000;
constexpr uint32_t node=0x9a0000, object=0x9b0000, vtable=0x9c0000;
void setup7079(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,anim);
    put32(self+0x6c,info); put32(info+8,matrix);
    put32(self+0x78,owner); put32(owner+0x160,1); put32(owner+0x338,0x11223344);
    put32(self+0x7c,target); put32(kData_GamePtr_t199,game); put32(game+0x448,1); put32(game+0x54c,1);
    put32(kData_ClearA_t199,0); put32(kData_ClearB_t199,0);
    put32(kData_RandomIndex,0); put32(kData_RandomState+4,0); put32(kData_RandomState+8,0);
    for(uint32_t i=0;i<4;++i) {
        put32(matrix+i*0x14,floatBitsOf(1.f));
        put32(self+0xb0+i*0x14,floatBitsOf(1.f));
    }
    put32(self+0x124,floatBitsOf(2.f)); put32(owner+0x9a8,floatBitsOf(1.f));
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vtable); put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
}
void early7079(bool guest,bool active)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup7079(env);
    put32(model+0x10,0xabcdef12); put32(self+0x104,7);
    put32(owner+0x160,active?1:0); put32(self+0x70,floatBitsOf(0.125f));
    invoke<&C07079>(env,guest,entry,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(model+0x10)==0xabcdef12 && get32(self+0x104)==7);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(active?-0.125f:0.125f));
    GA2T_CHECK(!guest || env.preserved());
}
void invalid7079(bool guest,bool tracked)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup7079(env);
    put32(self+0x100,0xffffffffu); put32(self+0x128,tracked?1:0);
    invoke<&C07079>(env,guest,entry,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(owner+0x338)==(tracked?0u:0x11223344u));
    GA2T_CHECK(get32(object+0x3c)==2 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+0x20);
    GA2T_CHECK(!guest || env.preserved());
}
void launch7079(bool guest,bool completed)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup7079(env);
    put32(self+0x104,0); put32(self+0x120,floatBitsOf(completed?0.9f:0.25f));
    put32(self+0xa0,floatBitsOf(8.f));
    const float position[]={1.f,2.f,3.f,1.f};
    for(uint32_t i=0;i<4;++i) {
        put32(matrix+0x30+4*i,floatBitsOf(position[i]));
        put32(target+0x180+4*i,floatBitsOf(position[i]));
        put32(self+0x80+4*i,floatBitsOf(position[i]));
    }
    invoke<&C07079>(env,guest,entry,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x104)==(completed?1u:0u));
    GA2T_CHECK(get32(self+0x120)==floatBitsOf(completed?1.f:0.5f));
    for(uint32_t i=0;i<3;++i) GA2T_CHECK(get32(model+0x40+4*i)==floatBitsOf(position[i]));
    if(!completed) GA2T_CHECK(get32(self+0x80)==floatBitsOf(1.f));
    else GA2T_CHECK(get32(kData_RandomIndex)==2);
    GA2T_CHECK(!guest || env.preserved());
}
void flight7079(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup7079(env);
    put32(self+0x104,2); put32(self+0x120,floatBitsOf(2.f));
    put32(self+0xa0,floatBitsOf(8.f)); put32(self+0x90,floatBitsOf(1.f));
    put32(self+0xd0,floatBitsOf(1.f)); put32(kData_ClearA_t199,1); put32(game+0x448,4);
    invoke<&C07079>(env,guest,entry,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x104)==2 && get32(self+0x80)==floatBitsOf(2.f));
    GA2T_CHECK(get32(model+0x40)==floatBitsOf(2.f) && get32(self+0xa0)==floatBitsOf(8.f));
    GA2T_CHECK(!guest || env.preserved());
}
void cleanup7079(bool guest,bool tracked)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup7079(env);
    constexpr uint32_t effect=0x9d0000, effectAnim=0x9e0000;
    put32(self+0x104,3); put32(self+0x128,tracked?1:0);
    put32(self+0x10c,1); put32(self+0x68,effect); put32(effect+4,effectAnim);
    put32(kData_ClearB_t199,floatBitsOf(1.5f));
    invoke<&C07079>(env,guest,entry,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(object+0x3c)==2 && stubs().seen.size()==1);
    GA2T_CHECK(get32(owner+0x338)==(tracked?0u:0x11223344u));
    GA2T_CHECK(!guest || env.preserved());
}
void attached7079(bool guest,bool tracked)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup7079(env);
    put32(self+0x104,3); put32(self+0x128,tracked?1:0); put32(target+0x1a8,floatBitsOf(1.f));
    const float current[]={10.f,20.f,30.f,1.f}, previous[]={7.f,18.f,25.f,0.f};
    const float initial[]={1.f,2.f,3.f,1.f}, expected[]={4.f,4.f,8.f,2.f};
    for(uint32_t i=0;i<4;++i) {
        put32(target+0x180+4*i,floatBitsOf(current[i])); put32(target+0x320+4*i,floatBitsOf(previous[i]));
        put32(self+0x80+4*i,floatBitsOf(initial[i]));
    }
    invoke<&C07079>(env,guest,entry,gptr<void>(self),0.25f);
    for(uint32_t i=0;i<4;++i) GA2T_CHECK(get32(self+0x80+4*i)==floatBitsOf(expected[i]));
    GA2T_CHECK(get32(kData_ClearA_t199)==(tracked?1u:0u));
    GA2T_CHECK(get32(kData_ClearB_t199)==floatBitsOf(tracked?0.25f:0.f));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW411C07079()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) {
        for(bool choice : {false,true}) { early7079(guest,choice); invalid7079(guest,choice); launch7079(guest,choice); attached7079(guest,choice); cleanup7079(guest,choice); }
        flight7079(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW411C07079);
}
#endif
GA2_END_DISC_NS
