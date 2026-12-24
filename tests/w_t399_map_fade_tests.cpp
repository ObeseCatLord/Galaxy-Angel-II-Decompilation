// Synthetic A-family C02559 fade states, using the original's memory layout.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t map=0x900000, game=0x910000, framework=0x920000;
constexpr uint32_t controls=0x930000, keys=0x940000, record=0x950000;
constexpr uint32_t flag=0x960000, manager=0x970000, holder=0x980000;
constexpr uint32_t camera=0x990000, renderRef=0x9a0000, render=0x9b0000;
constexpr uint32_t other=0x9c0000, decoy=0x9d0000;
constexpr uint32_t gameSlot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
constexpr uint32_t frameworkSlot=GA2_DISC_IS(ZETTAI)?0x2d3be4:0x2d56e4;
constexpr uint32_t managerSlot=GA2_DISC_IS(ZETTAI)?0x2b6640:0x2b8140;

void seedFade(Env &env, uint32_t state, uint32_t recordKind, bool complete)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(gameSlot,game); put32(frameworkSlot,framework);
    put32(framework+0x24,controls); put32(controls+0x48,keys);
    // Key 7 resolves to index zero, whose input word is zero.
    put32(keys,0);
    put32(game+0x530,flag); put32(flag+0xa8,0x102);
    put32(game+0x544,2); put32(game+0x174,decoy); put32(game+0x17c,record);
    put32(record+0x2f4,recordKind); put32(record+0xad0,0x12345678);
    put32(decoy+0x16c,0x3456); put32(record+0x16c,0x789a);
    put32(managerSlot,manager); put32(manager+0xc,holder); put32(holder,camera);
    put32(map+0x10,renderRef); put32(renderRef+0x60,render);
    put32(map+8,0xdeadbeef); put32(map+0xc,state);
    put32(map+0x20,0x11111111); put32(map+0x24,0x22222222);
    put32(map+0x28,other); put32(map+0x34,1); put32(map+0x38,0x33333333);
    put32(other+0x364,1); put32(other+0x1d0,4);
    put32(camera,0x12345678); put32(camera+4,complete?0xc1200000u:0xc0000000u);
    put32(camera+8,0x87654321); put32(camera+0xc,0x13579bdf);
    put32(camera+0x150,0x55667788); put32(camera+0x154,0x33333333);
    put32(camera+0x170,0x44444444); put32(camera+0x178,0x55555555);
    put32(camera+0x17c,0x66666666); put32(render+0xd4,0x40a00000);
}

void fadeState(bool guest, uint32_t state, uint32_t recordKind, bool complete)
{
    Env env; if (!env.ok) return;
    seedFade(env,state,recordKind,complete);
    invoke<&C02559>(env,guest,kAddr_C02559,gptr<void>(map),0.25f);

    // EE single-precision steps: y = y * 0x3f4ccccc + 0xbfffffff;
    // intermediate opacity is -y / 10. The completion test is strict > 0x3f666666.
    const uint32_t height=complete?0xc11fffffu:0xc0666666u;
    const uint32_t opacity=complete?0x3f800000u:0x3eb851ebu;
    const uint32_t selected=state==5 ? other : record;
    GA2T_CHECK(get32(camera+4)==height);
    GA2T_CHECK(get32(render+0xd4)==opacity && get32(map+0x38)==opacity);
    GA2T_CHECK(get32(map+0x20)==selected && get32(map+0x24)==1);
    GA2T_CHECK(get32(camera+0x170)==selected && get32(camera+0x154)==0);
    GA2T_CHECK(get32(camera+0x178)==0 && get32(camera+0x17c)==0);
    GA2T_CHECK(get32(camera+0x180)==0x12345678 && get32(camera+0x184)==height);
    GA2T_CHECK(get32(camera+0x188)==0x87654321 && get32(camera+0x18c)==0x13579bdf);
    GA2T_CHECK(get32(camera+0x150)==(complete?0u:2u));
    const uint32_t next=complete?(state==5?1u:0u):state;
    GA2T_CHECK(get32(map+8)==next && get32(map+0xc)==next);
    GA2T_CHECK(get32(map+0x28)==other && get32(flag+0xa8)==0x100);
    GA2T_CHECK(get32(record+0xad0)==(recordKind==3?0u:0x12345678u));
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif

int runW399MapFade()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for (bool guest:{false,true}) {
        for (uint32_t state:{7u,9u})
            for (uint32_t kind:{2u,3u,5u})
                for (bool complete:{false,true}) fadeState(guest,state,kind,complete);
        // State 5 must retain its selected target and transition back to state 1.
        fadeState(guest,5,2,true);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW399MapFade);
}
GA2_END_DISC_NS
