// Synthetic target and unit-dispatch cases for t396.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, target=0x910000, game=0x920000, sub=0x930000, vt=0x940000;
constexpr uint32_t windows[]{0x2cd128,0x2e96b0,0x2cec48,0x2f7760,0x2ea760};
constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
void setup396(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void wrappers396(bool guest)
{
    Env env; if (!env.ok) return; setup396(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t position=0x180,index=0x620,flag=0x9c0;
#else
    constexpr uint32_t position=0x190,index=GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    constexpr uint32_t flag=GA2_DISC_IS(EIGOU_1)?0xbb0:0xab0;
#endif
    GA2T_CHECK(invoke<&C02053>(env,guest,kAddr_C02053,gptr<void>(self))==0);
    put32(windows[GA2_DISC],floatBitsOf(1.f)); put32(windows[GA2_DISC]+4,floatBitsOf(-1.f));
    put32(self+index,0xffffffffu); put32(target+index,0xffffffffu);
    put32(self+position,floatBitsOf(2.f)); put32(target+position+0x10,floatBitsOf(1.f));
    put32(target+flag,7); put32(target+flag+4,9);
    invoke<&C02078>(env,guest,kAddr_C02078,2.f,0.f,gptr<void>(target),gptr<void>(self));
    GA2T_CHECK(get32(target+flag)==7 && get32(target+flag+4)==9);
    invoke<&C02078>(env,guest,kAddr_C02078,0.f,0.f,gptr<void>(target),gptr<void>(self));
    GA2T_CHECK(get32(target+flag)==1 && get32(target+flag+4)==0);
    // C02053 passes force=0: a target two units away is rejected by a
    // three-unit lower limit, then accepted after that limit is lowered.
    constexpr uint32_t limits[]{0x2ccfd0,0x2e9558,0x2ceaf0,0x2f7608,0x2ea608};
#if GA2_FAMILY_IS(A)
    constexpr uint32_t anchor=0x2fc, alive=0x364, health=0x1d0, active=0x338, timer=0x1e8, table=0x174;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t anchor=0x360, alive=0x3ec, health=0x208, active=0x398, timer=0x228, table=0x178;
#else
    constexpr uint32_t anchor=0x340, alive=0x3bc, health=0x204, active=0x378, timer=0x21c, table=0x178;
#endif
    put32(games[GA2_DISC],game); put32(game+table+40,target);
#if !GA2_FAMILY_IS(A)
    put32(game+(GA2_DISC_IS(EIGOU_1)?0x76c:0x6a8),1);
#endif
    put32(self+anchor,target); put32(target+alive,1); put32(target+health,100);
    put32(target+0x168,10); put32(self+position,0); put32(target+position,floatBitsOf(2.f));
    put32(limits[GA2_DISC]+8,floatBitsOf(4.f)); put32(limits[GA2_DISC]+12,floatBitsOf(3.f));
    put32(self+active,0); put32(self+timer,17);
    GA2T_CHECK(invoke<&C02053>(env,guest,kAddr_C02053,gptr<void>(self))==0);
    GA2T_CHECK(get32(self+active)==0 && get32(self+timer)==17);
    put32(limits[GA2_DISC]+12,floatBitsOf(1.f));
    // Reject a target beyond the upper bound, then accept the exact boundary.
    put32(limits[GA2_DISC]+8,floatBitsOf(1.5f));
    GA2T_CHECK(invoke<&C02053>(env,guest,kAddr_C02053,gptr<void>(self))==0);
    GA2T_CHECK(get32(self+active)==0 && get32(self+timer)==17);
    put32(limits[GA2_DISC]+8,floatBitsOf(2.f));
    GA2T_CHECK(invoke<&C02053>(env,guest,kAddr_C02053,gptr<void>(self))==1);
    GA2T_CHECK(get32(self+active)==1 && get32(self+timer)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void enemy396(bool guest)
{
    Env env; if (!env.ok) return; setup396(env);
    put32(games[GA2_DISC],game);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t subOffset=0x624;
    put32(game+0x174,sub); put32(sub+0x2fc,0); put32(self+0x664,target);
    put32(target+0x90,17); put32(target+0x8c,29);
#else
    constexpr uint32_t subOffset=GA2_DISC_IS(EIGOU_1)?0x764:0x684;
    vtableSlot(self+8,vt,0x38,-8,stubAddress(0));
#endif
    put32(self+subOffset,sub);
    vtableSlot(sub,vt+0x100,0x60,4,stubAddress(1));
    stubs().results[1]={target+0x100}; put32(target+0x100,55);
    invoke<&CUnitEnemy_vfn_2>(env,guest,kAddr_CUnitEnemy_vfn_2,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(target+0x100)==0);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(self+0x1cc)==17 && get32(self+0x1d0)==29);
    GA2T_CHECK(stubs().seen.size()==1);
#else
    GA2T_CHECK(stubs().seen.size()==2);
    if(stubs().seen.size()==2) {
        GA2T_CHECK(stubs().seen[0].stub==0 && static_cast<uint32_t>(stubs().seen[0].a0)==self-8);
        GA2T_CHECK(stubs().seen[1].stub==1 && static_cast<uint32_t>(stubs().seen[1].a0)==sub+4);
    }
#endif
    GA2T_CHECK(!guest || env.preserved());
}

void model396(bool guest)
{
    constexpr uint32_t model=0x950000, motion=0x960000, list=0x970000;
    constexpr uint32_t motionList=0x980000, entry=0x990000, objects=0x9a0000;
    constexpr uint32_t attachment=0x9b0000, attachmentModel=0x9c0000;
    constexpr uint32_t resultSlots[]{0x2cd36c,0x2e98a4,0x2cee8c,0x2f7954,0x2ea954};
#if GA2_FAMILY_IS(A)
    constexpr uint32_t health=0x1d0, timer=0xbc, count=0x6c, first=0x70, links=0xa0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t health=0x208, timer=0xd8, count=0x70, first=0x74, links=0xb4;
#else
    constexpr uint32_t health=0x204, timer=0xc0, count=0x70, first=0x74, links=0xa4;
#endif
    for(uint32_t state : {0u,1u,2u}) {
        Env env; if(!env.ok) return; setup396(env);
        put32(games[GA2_DISC],game); put32(self+0x58,target); put32(target+health,100);
        put32(self+0x64,0xffffffffu); put32(self+0x14,model); put32(model,self);
        put32(model+8,motion); put32(model+0x8c,1); put32(model+0x94,1);
        put32(motion+0x44,motionList); put32(motionList,entry); put32(motion+0x24,objects);
        put32(self+8,list); put32(self+0xc,list+4); put32(list,model);
        for(uint32_t i=0;i<4;++i) put32(motion+0x90+16*i+4*i,floatBitsOf(1.f));
        put32(motion+0xc0,floatBitsOf(2.f)); put32(motion+0xc4,floatBitsOf(3.f));
        put32(motion+0xc8,floatBitsOf(4.f));
        put32(self+0x5c,1); put32(self+timer,floatBitsOf(0.125f));
        put32(self+count,1); put32(self+first,attachment); put32(self+links,attachmentModel);
        put32(attachmentModel+0x94,state); put32(attachment+0x268,99);
        put32(resultSlots[GA2_DISC],0x12345678);
        invoke<&CEnemyUnitModel_vfn_4>(env,guest,kAddr_CEnemyUnitModel_vfn_4,gptr<void>(self),0.25f);
        GA2T_CHECK(get32(resultSlots[GA2_DISC])==0);
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(1.f));
        GA2T_CHECK(get32(model+0x54)==floatBitsOf(1.f));
        GA2T_CHECK(get32(model+0x68)==floatBitsOf(1.f));
        GA2T_CHECK(get32(model+0x70)==floatBitsOf(-2.f));
        GA2T_CHECK(get32(model+0x74)==floatBitsOf(-3.f));
        GA2T_CHECK(get32(model+0x78)==floatBitsOf(-4.f));
        GA2T_CHECK(get32(model+0x7c)==floatBitsOf(1.f));
        GA2T_CHECK(get32(self+timer)==0 && get32(self+0x5c)==0);
        GA2T_CHECK(get32(model+0x94)==2 && get32(model+0x98)==1);
#if GA2_FAMILY_IS(A)
        GA2T_CHECK(get32(self+first)==(state==2?0u:attachment));
        if(state==2) GA2T_CHECK(get32(attachment+0x234)==1 && get32(attachment+0x238)==1);
#else
        GA2T_CHECK(get32(self+first)==attachment);
        GA2T_CHECK(get32(attachment+0x268)==(state==2?0u:1u));
#endif
        GA2T_CHECK(!guest || env.preserved());
    }
    // One unrotated child: its source transform is multiplied by the
    // primary model's transform before its own inverse is saved.
    Env env; if(!env.ok) return; setup396(env);
    constexpr uint32_t child=0x9d0000, childMotion=0x9e0000, childSource=0x9f0000;
    put32(games[GA2_DISC],game); put32(self+0x58,target); put32(target+health,100);
    put32(self+0x64,0xffffffffu); put32(self+0x14,model); put32(model,self);
    put32(model+8,motion); put32(model+0x8c,1);
    put32(motion+0x44,motionList); put32(motionList,entry); put32(motion+0x24,objects);
    put32(child,self); put32(child+8,childMotion); put32(child+0x80,childSource); put32(child+0x8c,1);
    put32(childMotion+0x44,motionList); put32(childMotion+0x24,objects);
    put32(self+8,list); put32(self+0xc,list+8); put32(list,model); put32(list+4,child);
    for(uint32_t i=0;i<4;++i) {
        put32(motion+0x90+16*i+4*i,floatBitsOf(1.f));
        put32(childSource+0x30+16*i+4*i,floatBitsOf(1.f));
    }
    put32(motion+0xc0,floatBitsOf(2.f)); put32(motion+0xc4,floatBitsOf(3.f));
    put32(motion+0xc8,floatBitsOf(4.f));
    put32(childSource+0x60,floatBitsOf(5.f)); put32(childSource+0x64,floatBitsOf(6.f));
    put32(childSource+0x68,floatBitsOf(7.f));
    invoke<&CEnemyUnitModel_vfn_4>(env,guest,kAddr_CEnemyUnitModel_vfn_4,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(childMotion+0xc0)==floatBitsOf(7.f));
    GA2T_CHECK(get32(childMotion+0xc4)==floatBitsOf(9.f));
    GA2T_CHECK(get32(childMotion+0xc8)==floatBitsOf(11.f));
    GA2T_CHECK(get32(child+0x70)==floatBitsOf(-7.f));
    GA2T_CHECK(get32(child+0x74)==floatBitsOf(-9.f));
    GA2T_CHECK(get32(child+0x78)==floatBitsOf(-11.f));
    GA2T_CHECK(!guest || env.preserved());
}

}
int runW396Units()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { wrappers396(guest); enemy396(guest); model396(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW396Units);
}
GA2_END_DISC_NS
