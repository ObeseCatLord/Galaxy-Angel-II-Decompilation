#include "ga2gen.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t104.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, owner=0x910000, target=0x920000, info=0x930000;
constexpr uint32_t matrix=0x940000, model=0x950000, animation=0x960000, game=0x970000;
constexpr uint32_t root=0x980000, list=0x990000, view=0x9a0000;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x1d6038, mode=0x450, active=0x3bc;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x1dd828, mode=0x4f0, active=0x3ec;
#else
constexpr uint32_t entry=0x1d6bd0, mode=0x450, active=0x3bc;
#endif
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(object+0x64,model); put32(object+0x68,owner); put32(object+0x6c,target);
    put32(object+0x70,info); put32(info+8,matrix); put32(object+0xac,1);
    put32(owner+active,1); put32(matrix+0x30,floatBitsOf(4.f));
    put32(target+0x190,floatBitsOf(12.f));
}
void preview(bool guest,bool directional)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(object+0xa4,floatBitsOf(1.5f));
    if(directional) {
        put32(object+0xb4,1); put32(object+0xa0,floatBitsOf(3.f));
        put32(info+0x24,floatBitsOf(2.f)); put32(owner+0x1a0,floatBitsOf(2.f));
    }
    invoke<&C03117>(env,guest,entry,gptr<void>(object),directional?0.5f:0.75f);
    GA2T_CHECK(get32(object+0x80)==floatBitsOf(directional?12.f:10.f));
    GA2T_CHECK(get32(object+0xac)==1 && get32(object+0xa4)==floatBitsOf(1.5f));
    GA2T_CHECK(!guest || env.preserved());
}
void dormantImpact(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(object+0xac,3); put32(object+0xa4,floatBitsOf(4.f));
    put32(object+0x80,floatBitsOf(7.f)); put32(object+0x84,floatBitsOf(8.f));
    put32(object+0x88,floatBitsOf(9.f)); put32(model+4,animation); put32(animation,1);
    put32(kData_Ptr_Game_t200,game); put32(game+mode,1);
    put32(kData_ObjPtr_2b6640,root); put32(root+0x0c,list); put32(list+4,view);
    for(uint32_t i=0;i<4;++i) put32(view+0x60+i*0x14,floatBitsOf(1.f));
    invoke<&C03117>(env,guest,entry,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(model+0x40)==floatBitsOf(7.f));
    GA2T_CHECK(get32(model+0x44)==floatBitsOf(8.f) && get32(model+0x48)==floatBitsOf(9.f));
    GA2T_CHECK(get32(object+0xb8)==1 && get32(object+0xa4)==floatBitsOf(4.f));
    GA2T_CHECK(!guest || env.preserved());
}
void moving(bool guest,bool directional)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,1); put32(owner+0x168,1);
    put32(kData_Ptr_Game_t200,game); put32(game+mode,4); put32(game+0x17c,owner);
    put32(object+0x80,floatBitsOf(5.f)); put32(object+0xa4,floatBitsOf(0.5f));
    if(directional) {
        put32(object+0xb4,1); put32(info+0x24,floatBitsOf(2.f));
        put32(owner+0x1a0,floatBitsOf(2.f));
    }
    invoke<&C03117>(env,guest,entry,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(object+0x90)==floatBitsOf(5.f));
    GA2T_CHECK(get32(object+0xa4)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(object+0x80)==floatBitsOf(directional?7.f:6.f));
    GA2T_CHECK(get32(object+0xf0)==get32(object+0x80));
    GA2T_CHECK(get32(object+0xa8)==0x3f860a91);
    GA2T_CHECK(get32(object+0xac)==1);
    GA2T_CHECK(!guest || env.preserved());
}
void waitingHandle(bool guest)
{
    constexpr uint32_t table=0x9b0000,slots=0x9c0000,generations=0x9d0000,node=0x9e0000;
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,1); put32(object+0xac,0); put32(object+0x100,0x00400000);
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+4);
    put32(table+0x14,generations); put32(generations,0x40); put32(slots,node);
    put32(object+0x80,floatBitsOf(17.f));
    invoke<&C03117>(env,guest,entry,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(object+0xac)==0 && get32(object+0x80)==floatBitsOf(17.f));
    GA2T_CHECK(get32(object+0x100)==0x00400000 && get32(slots)==node);
    GA2T_CHECK(!guest || env.preserved());
}
void impact(bool guest)
{
    constexpr uint32_t bank=0x9b0000;
    constexpr uint32_t voiceSlots[]{0,0x2e952c,0,0x2f75dc,0x2ea5dc};
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(object+0xac,2); put32(object+0x80,floatBitsOf(7.f));
    put32(object+0x88,floatBitsOf(9.f)); put32(model+4,animation);
    put32(kData_Ptr_Game_t200,game); put32(game+mode,0);
    put32(kData_ObjPtr_2b6640,root); put32(root+0xc,list); put32(list,view);
    put32(voiceSlots[GA2_DISC],bank);
    for(uint32_t i=0;i<4;++i) put32(view+0x60+i*0x14,floatBitsOf(1.f));
    invoke<&C03117>(env,guest,entry,gptr<void>(object),0.5f);
    const float factor=floatOf(0x3a83126e);
    GA2T_CHECK(get32(model+0x40)==floatBitsOf(7.f*factor));
    GA2T_CHECK(get32(model+0x44)==0 && get32(model+0x48)==floatBitsOf(9.f*factor));
    GA2T_CHECK(get32(animation)==1 && get32(object+0xac)==3);
    GA2T_CHECK(get32(object+0xa4)==floatBitsOf(5.f));
    GA2T_CHECK(!guest || env.preserved());
}
void liveLinger(bool guest,float remaining)
{
    constexpr uint32_t descriptor=0x9b0000;
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(object+0xac,3); put32(object+0xa4,floatBitsOf(remaining));
    put32(owner+0x160,1); put32(model,descriptor); put32(model+4,animation);
    put32(animation,1); put32(kData_Ptr_Game_t200,game); put32(game+mode,1);
    put32(game+(GA2_DISC_IS(EIGOU_1)?0x308:0x2b8),0xffffffff);
    put32(kData_ObjPtr_2b6640,root); put32(root+0xc,list); put32(list+4,view);
    for(uint32_t i=0;i<4;++i) put32(view+0x60+i*0x14,floatBitsOf(1.f));
    invoke<&C03117>(env,guest,entry,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+0xa4)==floatBitsOf(remaining>0.5f?remaining-0.5f:0.f));
    GA2T_CHECK(get32(object+0xac)==3 && get32(animation)==1);
    GA2T_CHECK(!guest || env.preserved());
}

}
#endif
int runW413C03117()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) {
        preview(guest,false); preview(guest,true); dormantImpact(guest);
        moving(guest,false); moving(guest,true); waitingHandle(guest); impact(guest);
        liveLinger(guest,4.f); liveLinger(guest,0.25f);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW413C03117);
}
GA2_END_DISC_NS
