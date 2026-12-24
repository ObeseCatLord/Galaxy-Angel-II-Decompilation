// Synthetic directional tests for the t356 scene routines.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x940000, target=0x950000, anchor=0x960000;
#if GA2_FAMILY_IS(A)
constexpr uint32_t pos=0x180, index=0x620, active=0x338, timer=0x1e8, flag=0x9c0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t pos=0x190, index=0x760, active=0x398, timer=0x228, flag=0xbb0;
#else
constexpr uint32_t pos=0x190, index=0x680, active=0x378, timer=0x21c, flag=0xab0;
#endif
constexpr uint32_t windows[]{0x2cd128,0x2e96b0,0x2cec48,0x2f7760,0x2ea760};
constexpr uint32_t turns[]{0x2cd8e8,0x2e9ee8,0x2cf408,0x2f7fd8,0x2eaf98};
void setup356(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(object+index,0xffffffffu);
    put32(target+index,0xffffffffu);
    put32(anchor+index,0xffffffffu);
}
void directions356(bool guest)
{
    Env env; if(!env.ok) return;
    setup356(env);
    put32(windows[GA2_DISC],floatBitsOf(1.f));
    put32(windows[GA2_DISC]+4,floatBitsOf(-1.f));
    put32(turns[GA2_DISC],floatBitsOf(1.f));
    put32(turns[GA2_DISC]+4,floatBitsOf(-1.f));
    put32(object+pos,floatBitsOf(2.f));
    put32(target+pos+0x10,floatBitsOf(1.f));
    auto project=[&](float time) {
        invoke<&C02071>(env,guest,kAddr_C02071,time,0.f,gptr<void>(target),gptr<void>(object));
    };
    put32(target+flag,7); put32(target+flag+4,9);
    project(2.f);
    GA2T_CHECK(get32(target+flag)==7 && get32(target+flag+4)==9);
    project(0.f);
    GA2T_CHECK(get32(target+flag)==1 && get32(target+flag+4)==0);
    put32(target+flag,7); put32(target+pos+0x10,floatBitsOf(-1.f));
    project(0.f);
    GA2T_CHECK(get32(target+flag)==7);

    put32(target+0x48,anchor);
    put32(anchor+pos+0x10,floatBitsOf(1.f));
    put32(anchor+active,0); put32(anchor+timer,17);
    auto turn=[&](float time) {
        invoke<&C03045>(env,guest,kAddr_C03045,time,gptr<void>(target),gptr<void>(object));
    };
    turn(-2.f);
    GA2T_CHECK(get32(target+0xa0)==0 && get32(anchor+timer)==17);
    turn(0.f);
    GA2T_CHECK(get32(target+0x4c)==object && get32(target+0xa0)==1);
    GA2T_CHECK(get32(anchor+active)==1 && get32(anchor+timer)==0);
    put32(target+0xa0,0); put32(anchor+pos+0x10,floatBitsOf(-1.f));
    turn(0.f);
    GA2T_CHECK(get32(target+0xa0)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void request356(bool guest)
{
    Env env; if(!env.ok) return;
    setup356(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t anchorOffset=0x2fc, enabled=0x364, health=0x1d0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t anchorOffset=0x360, enabled=0x3ec, health=0x208;
#else
    constexpr uint32_t anchorOffset=0x340, enabled=0x3bc, health=0x204;
#endif
    auto request=[&] {
        return invoke<&C02047>(env,guest,kAddr_C02047,gptr<void>(object),int64_t(1));
    };
    GA2T_CHECK(request()==0);
    put32(object+anchorOffset,target);
    GA2T_CHECK(request()==0);
    put32(target+enabled,1); put32(target+health,0xffffffffu);
    GA2T_CHECK(request()==0);
    constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t limits[]{0x2ccfd0,0x2e9558,0x2ceaf0,0x2f7608,0x2ea608};
    constexpr uint32_t game=0x980000, entry=0x990000, list=0x9a0000;
    put32(games[GA2_DISC],game);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t table=0x178;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t table=0x174;
#else
    constexpr uint32_t table=0x178;
#endif
#if GA2_FAMILY_IS(A)
    constexpr uint32_t listOffset=0x9b0, timerOffset=0x1e8, activeOffset=0x338;
#else
    constexpr uint32_t listOffset=GA2_DISC_IS(EIGOU_1)?0xba0:0xaa0;
    constexpr uint32_t timerOffset=GA2_DISC_IS(EIGOU_1)?0x228:0x21c;
    constexpr uint32_t activeOffset=GA2_DISC_IS(EIGOU_1)?0x398:0x378;
    constexpr uint32_t slotFlag=GA2_DISC_IS(EIGOU_1)?0x76c:0x6a8;
    put32(game+slotFlag,1);
#endif
    put32(game+table+40,target);
    put32(target+enabled,1); put32(target+health,100); put32(target+0x168,10);
    put32(object+listOffset+4,list); put32(object+listOffset+8,list+4);
    put32(list,entry); put32(entry+0x48,1); put32(entry+0x50,1);
    put32(limits[GA2_DISC],1);
    GA2T_CHECK(request()==1);
    GA2T_CHECK(get32(object+activeOffset)==1 && get32(object+timerOffset)==0);
    GA2T_CHECK(get32(entry+0x64)==target && get32(entry+0x48)==4);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void progress356(bool guest)
{
    Env env; if(!env.ok) return;
    setup356(env);
    put32(object+index,0xffffffffu);
    put32(object+0x1cc,100); put32(object+0x1d8,100);
    put32(object+0x1dc,80); put32(object+0x26c,42);
    auto step=[&] { invoke<&C06843>(env,guest,kAddr_C06843,gptr<void>(object)); };
    put32(object+0x1d0,20); step();
    GA2T_CHECK(get32(object+0x268)==1);
    put32(object+0x1d0,5); step();
    GA2T_CHECK(get32(object+0x268)==2);
    step(); GA2T_CHECK(get32(object+0x268)==3);
    put32(object+0x1d0,60); step();
    GA2T_CHECK(get32(object+0x268)==0);
    put32(object+0x168,1); put32(object+0x2f4,6); put32(object+0x994,1);
    put32(object+0x268,1); put32(object+0x1d0,20); step();
    GA2T_CHECK(get32(object+0x268)==2);
    put32(object+0x268,42);
    put32(object+0x26c,1); put32(object+0x1dc,20); step();
    // Mode six suppresses the claim but still advances the second state.
    GA2T_CHECK(get32(object+0x26c)==2);
    put32(object+0x994,0); step();
    GA2T_CHECK(get32(object+0x26c)==2);
    put32(object+0x1dc,0); step();
    GA2T_CHECK(get32(object+0x26c)==4);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW356Target()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        directions356(guest); request356(guest);
#if GA2_FAMILY_IS(A)
        progress356(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW356Target);
}
GA2_END_DISC_NS
