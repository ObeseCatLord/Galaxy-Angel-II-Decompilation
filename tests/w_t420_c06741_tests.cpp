#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t216.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_DISC_IS(EIGOU_1)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t page=0x900000, parent=0x910000, manager=0x920000, status=0x930000;
constexpr uint32_t display=0x940000, effect=0x950000, desc=0x960000, bank=0x970000, child=0x980000, keys=0x990000;
constexpr uint32_t bgm=0xa00000, scene=0xa20000, sceneData=0xa30000, input=0xa40000, vtable=0xa50000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t bankSlot=0x2d3be4, selector=0x8c, playing=0x98, tail=0x7844, fadeFlags=0x7878, fadeTime=0x7880;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t bankSlot=0x2f01e4, selector=0x8c, playing=0x9c, tail=0xab84, fadeFlags=0xabb8, fadeTime=0xabc0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t bankSlot=0x2d56e4, selector=0x88, playing=0x94, tail=0x8384, fadeFlags=0x83b8, fadeTime=0x83c0;
#else
constexpr uint32_t bankSlot=0x2f12a4, selector=0x8c, playing=0x9c, tail=0xab84, fadeFlags=0xabb8, fadeTime=0xabc0;
#endif
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(page,parent); put32(parent+0x10,0xffffffffu); put32(page+4,manager);
    put32(page+0x14,status); put32(status+8,4); put32(status+0x10,4);
    put32(page+0x18,display); put32(display+8,4); put32(display+0x28,desc);
    put32(desc+0x0c,0x0078003c); put32(desc+0x14,0);
    put32(page+0x1c,effect); put32(effect+8,0); put32(page+playing,0);
    put32(bankSlot,bank); put32(bank+0x24,child); put32(child+0x48,keys);
    put32(kData_Ptr_BgmMgr_t216,bgm);
}
void showIdle(bool guest,bool enabled)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(page+8,enabled?1:0);
    invoke<&COmakeBgmPlayer_vfn_2>(env,guest,kAddr_COmakeBgmPlayer_vfn_2,gptr<void>(page));
    GA2T_CHECK((get32(display+0x10)&0x20000800u)==0x20000800u);
    GA2T_CHECK(get32(display+0x30)==floatBitsOf(60.f*::ga2::floatFromBits(0x3c888888)));
    GA2T_CHECK(get32(effect+0x10)==0 && get32(page+playing)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void inactive(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(page+8,1); put32(status+0x10,0); put32(display+0x30,floatBitsOf(7.f));
    invoke<&COmakeBgmPlayer_vfn_2>(env,guest,kAddr_COmakeBgmPlayer_vfn_2,gptr<void>(page));
    GA2T_CHECK(get32(display+0x30)==floatBitsOf(7.f) && get32(display+0x10)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void playbackVisibility(bool guest,uint32_t busy)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(page+playing,1); put32(bgm+tail,busy); put32(display+0x10,0x20000000u);
    invoke<&COmakeBgmPlayer_vfn_2>(env,guest,kAddr_COmakeBgmPlayer_vfn_2,gptr<void>(page));
    GA2T_CHECK((get32(display+0x10)&0x20000000u)==(busy?0x20000000u:0));
    GA2T_CHECK((get32(effect+0x10)&0x20000000u)==(busy?0:0x20000000u));
    GA2T_CHECK(!guest || env.preserved());
}
void stopWithFade(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(page+8,1); put32(page+selector,2); put32(page+playing,1);
    put32(bankSlot+4,scene); put32(scene+0x1c,sceneData);
    put32(child,input); put32(child+0x4c,1); put32(input,vtable);
    put16(vtable+0x10,0); put32(vtable+0x14,stubAddress(0));
    put32(keys+5*4,0x12345678); stubs().results[0]={1};
    invoke<&COmakeBgmPlayer_vfn_2>(env,guest,kAddr_COmakeBgmPlayer_vfn_2,gptr<void>(page));
    GA2T_CHECK(get32(page+playing)==0 && get32(bgm+fadeFlags)==1);
    GA2T_CHECK(get32(bgm+fadeTime)==floatBitsOf(0.5f));
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a1==0x12345678);
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW420C06741()
{
    const int before=::ga2test::counters().failures;
#if !GA2_DISC_IS(EIGOU_1)
    for(bool guest : {false,true}) { showIdle(guest,false); showIdle(guest,true); inactive(guest); playbackVisibility(guest,0); playbackVisibility(guest,1); stopWithFade(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW420C06741);
}
GA2_END_DISC_NS
