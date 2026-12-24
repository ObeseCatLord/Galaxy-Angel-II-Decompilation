// Synthetic scene status, post effect and steering cases.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x940000, game=0x950000, scene=0x960000, settings=0x970000;
constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
void setup351(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1c,settings);
    put32(gameSlots[GA2_DISC],game);
}
void status351(bool guest)
{
    Env env; if(!env.ok) return;
    setup351(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t index=0x16c, elapsed=0x1cc, duration=0x1d0, enabled=0x1d4;
    constexpr uint32_t progress=0x1d8, remaining=0x1dc, active=0x1e0, ca=0x1e4, cb=0x1e8, current=0x1ec;
    constexpr uint32_t flags=0x608, timer=0x60c, over=0x610;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t index=0x170, elapsed=0x200, duration=0x208, enabled=0x214;
    constexpr uint32_t progress=0x218, remaining=0x21c, active=0x220, ca=0x224, cb=0x228, current=0x22c;
    constexpr uint32_t flags=0x748, timer=0x74c, over=0x750;
#else
    constexpr uint32_t index=0x170, elapsed=0x200, duration=0x204, enabled=0x208;
    constexpr uint32_t progress=0x20c, remaining=0x210, active=0x214, ca=0x218, cb=0x21c, current=0x220;
    constexpr uint32_t flags=0x668, timer=0x66c, over=0x670;
#endif
    auto run=[&](float dt) { invoke<&Game_UpdateSceneStatus_C01922>(env,guest,kAddr_Game_UpdateSceneStatus_C01922,gptr<void>(self),dt); };
    // Out of range map index yields an attribute without touching the scene table.
    put32(self+index,0); run(0.f);
    GA2T_CHECK(get32(self+flags)==0);
    put32(self+enabled,1); put32(self+duration,30); put32(self+elapsed,99);
    put32(self+active,1); put32(self+remaining,10); put32(self+progress,34);
    run(0.f);
    GA2T_CHECK(get32(self+flags)==0x200);
    put32(self+elapsed,100); run(0.f);
    GA2T_CHECK(get32(self+flags)==0x100);
    put32(self+remaining,0); put32(self+current,1); put32(self+ca,4); put32(self+cb,4);
    run(0.f);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(self+flags)==0xd02); // index 0
#else
    GA2T_CHECK(get32(self+flags)==0xd02);
#endif
    put32(self+timer,floatBitsOf(1.f)); put32(self+over,1); run(2.f);
    GA2T_CHECK(get32(self+timer)==0 && get32(self+flags)==0xd04);
    put32(self+enabled,0); put32(self+active,0); put32(self+over,0);
    put32(self+flags,0xabcdef07); put32(self+timer,floatBitsOf(3.f)); run(0.5f);
    // The comparison bit is independent of active and enabled.
    GA2T_CHECK(get32(self+flags)==0x807 && get32(self+timer)==floatBitsOf(2.5f));
    put32(self+current,0); put32(self+timer,floatBitsOf(3.f));
    put32(self+flags,0xabcdef07); run(0.5f);
    GA2T_CHECK(get32(self+flags)==7 && get32(self+timer)==floatBitsOf(2.5f));
    // A positive remaining count suppresses 0x400 but still compares.
    put32(self+active,1); put32(self+remaining,1); put32(self+current,1);
    put32(self+timer,0); run(0.f);
    GA2T_CHECK(get32(self+flags)==0xa00);
    // With the timer disabled only progress at or above floor(100 / 30)
    // adds 0x200. The comparison bit remains present on either side.
    put32(self+progress,2); run(0.f);
    GA2T_CHECK(get32(self+flags)==0x800);
    put32(self+progress,3); run(0.f);
    GA2T_CHECK(get32(self+flags)==0xa00);
    put32(self+active,0); put32(self+current,0);
    put32(self+timer,0); put32(self+flags,0);
    constexpr uint32_t tables[]{0x2dff48,0x2fd1a8,0x2e1be8,0x30b788,0x2fe5d8};
    constexpr uint32_t offsets[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    put32(self+index,1); put32(tables[GA2_DISC]+4,1);
    for(uint32_t attribute : {0u,1u,3u,4u,5u,9u}) {
        put32(settings+offsets[GA2_DISC]+4,attribute);
        run(0.f);
        const uint32_t expected=attribute==0?2u:((attribute==4 || attribute==5)?1u:0u);
        GA2T_CHECK(get32(self+flags)==expected);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void post351(bool guest)
{
    Env env; if(!env.ok) return;
    setup351(env);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t index=0x760, timer=0x2b8, source=0x658, gate=0xd80;
#else
    constexpr uint32_t index=0x680, timer=0x2a8, source=0x5ac, gate=0xb94;
#endif
    constexpr uint32_t model=0x980000;
    put32(gameSlots[GA2_DISC],model); put32(model+source,floatBitsOf(7.f));
    auto run=[&] { invoke<&Game_ClaimScenePostEffect_C01946>(env,guest,kAddr_Game_ClaimScenePostEffect_C01946,gptr<void>(self),uint64_t(0x123456789abcdef0ull)); };
    put32(self+index,0xffffffff); put32(self+timer,floatBitsOf(2.f)); run();
    GA2T_CHECK(get32(self+timer)==floatBitsOf(2.f));
    put32(self+index,0); run();
    GA2T_CHECK(get32(self+timer)==floatBitsOf(2.f));
    put32(self+timer,0); put32(self+gate,0); run();
    GA2T_CHECK(get32(self+timer)==floatBitsOf(7.f));
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_FAMILY_IS(A)
void select351(bool guest)
{
    Env env; if(!env.ok) return;
    setup351(env);
    auto run=[&](float dt) { invoke<&Game_SelectNearbyUnit_C06887>(env,guest,kAddr_Game_SelectNearbyUnit_C06887,gptr<void>(self),dt); };
    // Reset has zero swing error. The inactive path accumulates until the claim threshold.
    put32(self+0x168,10); put32(self+0x264,floatBitsOf(2.f)); run(1.f);
    GA2T_CHECK(get32(self+0x264)==floatBitsOf(2.f));
    put32(self+0x168,2); run(1.f);
    GA2T_CHECK(get32(self+0x264)==floatBitsOf(3.f));
    put32(self+0x264,floatBitsOf(29.f)); put32(self+0x620,0xffffffff); run(1.f);
    GA2T_CHECK(get32(self+0x264)==0);
    // Active timer has not yet reached the scan.
    put32(self+0x1f4,1); put32(self+0x370,floatBitsOf(5.f));
    put32(self+0x36c,floatBitsOf(1.f)); run(2.f);
    GA2T_CHECK(get32(self+0x36c)==floatBitsOf(3.f));
    // An empty table exercises the scan and resets the timer before adding dt.
    put32(self+0x36c,floatBitsOf(6.f)); run(0.5f);
    GA2T_CHECK(get32(self+0x36c)==floatBitsOf(0.5f));
    // A live compatible record in the table is selected and stored.
    constexpr uint32_t unit=0x980000;
    put32(self+0x168,0); put32(self+0x260,floatBitsOf(10.f));
    put32(self+0x36c,floatBitsOf(6.f)); put32(self+0x620,0xffffffff);
    put32(game+0x174+4,unit); put32(unit+0x168,10);
    put32(unit+0x364,1); put32(unit+0x368,1); put32(unit+0x1d0,1);
    put32(unit+0x180,floatBitsOf(3.f));
    run(0.5f);
    GA2T_CHECK(get32(self+0x2fc)==unit && get32(self+0x2f4)==2);
    // The unmarked nearest candidate takes priority over the marked fallback.
    constexpr uint32_t second=0x990000;
    put32(game+0x174+8,second); put32(second+0x168,10);
    put32(second+0x364,1); put32(second+0x1d0,1);
    put32(second+0x180,floatBitsOf(4.f));
    put32(self+0x36c,floatBitsOf(6.f)); run(0.5f);
    GA2T_CHECK(get32(self+0x2fc)==second && get32(self+0x2f4)==2);

    GA2T_CHECK(!guest || env.preserved());
}
void boundary351(bool guest)
{
    Env env; if(!env.ok) return;
    setup351(env);
    auto point=[](uint32_t p,float x,float y,float z) {
        put32(p,floatBitsOf(x)); put32(p+4,floatBitsOf(y)); put32(p+8,floatBitsOf(z)); put32(p+12,floatBitsOf(1.f));
    };
    // A nondegenerate segment with the query inside the 500-unit radius.
    point(self+0x320,0,0,0); point(self+0x180,100,0,0); point(self+0x310,50,10,0);
    put32(self+0x620,0xffffffff); put32(self+0x2f4,7); put32(self+0x2f8,9);
    invoke<&Game_UpdateBoundarySteering_C06888>(env,guest,kAddr_Game_UpdateBoundarySteering_C06888,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x2f4)==0 && get32(self+0x2f8)==0);
    // Outside the segment radius, resolve against an empty crossing map.
    constexpr uint32_t map=0x9a0000;
    put32(game+0x510,map);
    point(self+0x310,50,1000,0);
    point(self+0x190,1,0,0);
    put32(self+0x190+12,0);
    put32(self+0x204,floatBitsOf(2.f));
    put32(self+0x210,floatBitsOf(3.f));
    put32(self+0x218,floatBitsOf(4.f));
    for(uint32_t mode : {0u,1u}) {
        put32(self+0x248,mode);
        invoke<&Game_UpdateBoundarySteering_C06888>(env,guest,kAddr_Game_UpdateBoundarySteering_C06888,gptr<void>(self),0.5f);
        GA2T_CHECK(get32(self+0x208)==floatBitsOf(2.f));
        GA2T_CHECK(get32(self+0x214)==floatBitsOf(3.f));
        GA2T_CHECK(get32(self+0x21c)==floatBitsOf(4.f));
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW351Scene()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        status351(guest);
#if GA2_FAMILY_IS(A)
        select351(guest); boundary351(guest);
#else
        post351(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW351Scene);
}
GA2_END_DISC_NS
