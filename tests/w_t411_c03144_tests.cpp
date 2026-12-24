#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, model=0x910000, anim=0x920000, info=0x930000;
constexpr uint32_t matrix=0x940000, owner=0x950000, target=0x960000, game=0x970000;
constexpr uint32_t table=0x980000, slots=0x990000, generations=0x991000;
constexpr uint32_t node=0x9a0000, object=0x9b0000, vtable=0x9c0000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t busy=0x398, gameMode=0x4f0, previous=0x380, rate=0x298;
#else
constexpr uint32_t busy=0x378, gameMode=0x450, previous=0x360, rate=0x278;
#endif
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,anim); put32(anim,0);
    put32(self+0x6c,info); put32(info+8,matrix);
    put32(self+0x78,owner); put32(owner+0x160,1); put32(owner+busy,0x11223344);
    put32(self+0x7c,target); put32(kData_Ptr_Game_t200,game); put32(game+gameMode,1);
    put32(kData_ClearC_t199,0); put32(kData_ClearD_t199,0);
    put32(kData_RandomIndex,0); put32(kData_RandomState+4,0); put32(kData_RandomState+8,0);
    for(uint32_t i=0;i<4;++i) {
        put32(matrix+i*0x14,floatBitsOf(1.f));
        put32(self+0xb0+i*0x14,floatBitsOf(1.f));
    }
    put32(self+0x124,floatBitsOf(2.f));
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vtable); put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
}
void early(bool guest,int which)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(model+0x10,0xabcdef12); put32(self+0x104,7);
    if(which==0) put32(owner+0x160,0);
    if(which==1) put32(self+0x70,floatBitsOf(0.125f));
    if(which==2) { put32(self+0x70,floatBitsOf(-1.f)); put32(self+0x130,0x00410001); put32(kData_ExtraWord_t199,0x87654321); }
    invoke<&C03144>(env,guest,kAddr_C03144,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(model+0x10)==0xabcdef12 && get32(self+0x104)==7);
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(which==1?-0.125f:which==2?-1.f:0.f));
    GA2T_CHECK(get32(object+0x3c)==0 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void invalidTarget(bool guest,bool tracked)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x100,0xffffffffu); put32(self+0x128,tracked?1:0);
    invoke<&C03144>(env,guest,kAddr_C03144,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(owner+busy)==(tracked?0u:0x11223344u));
    GA2T_CHECK(get32(object+0x3c)==2 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+0x20);
    GA2T_CHECK(!guest || env.preserved());
}
void launched(bool guest,bool transition)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x104,0); put32(self+0xa0,floatBitsOf(8.f));
    put32(self+0x74,floatBitsOf(transition?4000.f:0.f));
    const float initial[]={1.f,2.f,3.f,1.f}, heading[]={1.f,-0.5f,0.25f,0.f}, expected[]={3.f,1.f,3.5f,1.f};
    for(uint32_t i=0;i<4;++i) {
        put32(self+0x80+4*i,floatBitsOf(initial[i])); put32(self+0x90+4*i,floatBitsOf(heading[i]));
        put32(target+0x190+4*i,floatBitsOf(initial[i]));
    }
    invoke<&C03144>(env,guest,kAddr_C03144,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x104)==(transition?2u:1u));
    GA2T_CHECK(get32(self+0x120)==floatBitsOf(1.5f));
    GA2T_CHECK(get32(self+0x74)==floatBitsOf(transition?4002.f:2.f));
    for(uint32_t i=0;i<4;++i) {
        GA2T_CHECK(get32(self+0x80+4*i)==floatBitsOf(expected[i]));
        GA2T_CHECK(get32(self+0xf0+4*i)==floatBitsOf(initial[i]));
        GA2T_CHECK(get32(model+0x40+4*i)==floatBitsOf(expected[i]));
    }
    GA2T_CHECK(get32(model+0x38)==floatBitsOf(1.5f));
    GA2T_CHECK(get32(kData_RandomIndex)==2);
    GA2T_CHECK(get32(self+0xe0)==0 && get32(self+0xe4)==0 && get32(self+0xe8)==0);
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
// Expiry after flight exposes the un-negated jitter in the queue callback's f20.
void flightExpiryRegisters(bool guest,bool tracked,bool odd)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x104,1); put32(self+0x128,tracked?1:0);
    put32(kData_ClearD_t199,floatBitsOf(1.5f));
    // The first draw makes f20 -250. The second draw controls only the
    // sign used for the threshold; it does not change the live register.
    put32(kData_RandomState+4,0); put32(kData_RandomState+8,odd?2:0);
    invoke<&C03144>(env,guest,kAddr_C03144,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(kData_RandomIndex)==2 && get32(self+0x104)==1);
    GA2T_CHECK(get32(owner+busy)==(tracked?0u:0x11223344u));
    GA2T_CHECK(stubs().seen.size()==1 && get32(object+0x3c)==2);
    if(stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==object+0x20);
        GA2T_CHECK(stubs().seen[0].f20==floatBitsOf(-250.f));
        GA2T_CHECK(stubs().seen[0].f21==0x3f000015u);
        GA2T_CHECK(stubs().seen[0].f22==floatBitsOf(0.25f));
    }
    GA2T_CHECK(floatBitsOf(env.ctx.f[20])==0x3f000014u);
    GA2T_CHECK(floatBitsOf(env.ctx.f[21])==0x3f000015u);
    GA2T_CHECK(floatBitsOf(env.ctx.f[22])==0x3f000016u);
    GA2T_CHECK(!guest || env.preserved());
}
void flyWithoutHit(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x104,2); put32(self+0x120,floatBitsOf(2.f));
    put32(self+0xa0,floatBitsOf(8.f)); put32(self+0x90,floatBitsOf(1.f));
    put32(self+0xd0,floatBitsOf(1.f)); put32(kData_ClearC_t199,1);
    put32(game+gameMode,4); put32(game+0x178,owner); put32(owner+rate,floatBitsOf(1.f));
    invoke<&C03144>(env,guest,kAddr_C03144,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x104)==2);
    GA2T_CHECK(get32(self+0x80)==floatBitsOf(2.f));
    GA2T_CHECK(get32(model+0x40)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0xa0)==floatBitsOf(8.f));
    GA2T_CHECK(!guest || env.preserved());
}
void attached(bool guest,bool tracked)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x104,3); put32(self+0x128,tracked?1:0);
    put32(target+0x1b8,floatBitsOf(1.f));
    const float current[]={10.f,20.f,30.f,1.f}, old[]={7.f,18.f,25.f,0.f}, initial[]={1.f,2.f,3.f,1.f}, result[]={4.f,4.f,8.f,2.f};
    for(uint32_t i=0;i<4;++i) {
        put32(target+0x190+4*i,floatBitsOf(current[i])); put32(target+previous+4*i,floatBitsOf(old[i]));
        put32(self+0x80+4*i,floatBitsOf(initial[i]));
    }
    invoke<&C03144>(env,guest,kAddr_C03144,gptr<void>(self),0.25f);
    for(uint32_t i=0;i<4;++i) GA2T_CHECK(get32(self+0x80+4*i)==floatBitsOf(result[i]));
    GA2T_CHECK(get32(kData_ClearC_t199)==(tracked?1u:0u));
    GA2T_CHECK(get32(kData_ClearD_t199)==floatBitsOf(tracked?0.25f:0.f));
    GA2T_CHECK(get32(self+0x104)==3);
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW411C03144()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) {
        for(int i=0;i<3;++i) early(guest,i);
        invalidTarget(guest,false); invalidTarget(guest,true);
        launched(guest,false); launched(guest,true);
        for(bool tracked : {false,true}) for(bool odd : {false,true}) flightExpiryRegisters(guest,tracked,odd);
        flyWithoutHit(guest);
        attached(guest,false); attached(guest,true);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW411C03144);
}
GA2_END_DISC_NS
