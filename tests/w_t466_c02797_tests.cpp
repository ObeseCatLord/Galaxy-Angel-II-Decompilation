#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t command=0x900000, reader=0x901000, bytes=0x902000;
constexpr uint32_t bank=0x910000, children=0x920000, child=0x930000, vtable=0x940000, table=0x950000;
constexpr uint32_t streamBase=0x960000, game=0x970000, owner=0x980000, text=0x990000;
constexpr uint32_t frameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t gameSlots[]{0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t textOwnerOff=0xeccu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t textOwnerOff=0xce0u;
#else
constexpr uint32_t textOwnerOff=0x828u;
#endif
void setup(Env &env)
{
    clearArena(); env.prepare(); stubs().reset();
    std::memset(mem(command),0,0xa000u);
    put32(frameworkSlots[GA2_DISC],bank); put32(bank+0x24,children);
    put32(children,child); put32(children+0x48,table); put32(children+0x4c,1);
    put32(child,vtable); put16(vtable+0x10,0); put32(vtable+0x14,stubAddress(0));
    put32(gameSlots[GA2_DISC],game); put32(game+textOwnerOff,owner); put32(owner+0x164,text);
    put32(command,reader); put32(reader+4,streamBase); put32(reader+8,bytes);
    put32(bytes+4,13); put32(reader+0x10,0xdeadbeefu);
}
void frameAndContext(Env &env)
{
    GA2T_CHECK(get64(kStack-0x30u)==pattern(16));
    GA2T_CHECK(get64(kStack-0x28u)==pattern(17));
    GA2T_CHECK(get64(kStack-0x20u)==pattern(18));
    GA2T_CHECK(get64(kStack-0x18u)==pattern(19));
    GA2T_CHECK(get64(kStack-0x10u)==kReturn);
    GA2T_CHECK(env.preserved());
}
uint64_t call(Env &env,bool guest)
{
    return invoke<&C02797>(env,guest,kAddr_C02797,gptr<void>(command));
}
void routeStream(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(table+4u*0x26u,0);
    stubs().results[0]={1};
#else
    put32(table+4u*0x26u,0x11223344u);
    stubs().results[0]={1};
#endif
    GA2T_CHECK(call(env,guest)==0u);
    GA2T_CHECK(get32(reader+8)==streamBase+13u && get32(reader+0x10)==0u);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(stubs().seen.size()==1u) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(stubs().seen[0].a1==0x800u);
#else
        GA2T_CHECK(stubs().seen[0].a1==0x11223344u);
#endif
    }
    frameAndContext(env);
}
void dispatchResult(bool guest,bool accepted,bool resetText)
{
    Env env; if(!env.ok) return; setup(env);
    put32(reader+8,bytes); *mem(bytes+2)=3;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t indexTable=0x71cu;
#else
    constexpr uint32_t indexTable=0x71cu;
#endif
    put32(game+indexTable+4u*3u,1u);
#endif
    put32(table+4u*3u,0x55667788u);
    put32(table+4u*0x26u,0x11223344u);
    stubs().results[0]=accepted ? std::vector<uint64_t>{0,1} : std::vector<uint64_t>{0,0};
    if(resetText) {
        put32(text+0x1c08,1); put32(text+0x1c10,0x3f400000u);
        put32(text+4,0x00123456u);
    } else {
        // A present final entry with high byte 0x80 makes C01895 reject the reset.
        put32(text+0x1c08,1); put32(text+0x1c10,0x3e800000u);
        put32(text+4,0x80123456u);
    }
    const uint64_t result=call(env,guest);
    const uint32_t expected=accepted?(resetText?1u:0u):1u;
    GA2T_CHECK(result==expected);
    GA2T_CHECK(stubs().seen.size()==2u);
    if(accepted && resetText) {
        GA2T_CHECK(get32(reader+0x10)==0u);
        GA2T_CHECK(get32(text+0x1c0c)==1u && get32(text+0x1000)==0x3f400000u);
        GA2T_CHECK(get32(text+4)==0x80123456u);
    } else {
        GA2T_CHECK(get32(reader+0x10)==(accepted?0xdeadbeefu:0u));
        GA2T_CHECK(get32(text+0x1c0c)==0u && get32(text+4)==0x80123456u);
        GA2T_CHECK(get32(text+0x1000)==0u);
    }
    frameAndContext(env);
}
void noChildren(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    put32(bank+0x24,0);
    GA2T_CHECK(call(env,guest)==0u);
    GA2T_CHECK(stubs().seen.empty() && get32(reader+0x10)==0xdeadbeefu);
    frameAndContext(env);
}
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void filteredKey(bool guest)
{
    Env env; if(!env.ok) return; setup(env);
    put32(reader+8,bytes); *mem(bytes+2)=3;
    put32(table+4u*0x26u,0x11223344u);
    stubs().results[0]={0};
    GA2T_CHECK(call(env,guest)==1u);
    GA2T_CHECK(stubs().seen.size()==1u && get32(reader+0x10)==0u);
    frameAndContext(env);
}
#endif
}
int runW466C02797()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        routeStream(guest);
        dispatchResult(guest,true,true);
        dispatchResult(guest,true,false);
        dispatchResult(guest,false,false);
        noChildren(guest);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        filteredKey(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW466C02797);
}
GA2_END_DISC_NS
