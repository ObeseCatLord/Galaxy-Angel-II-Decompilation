#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t game=0x900000, list=0x910000, first=0x920000, second=0x930000;
void display409(bool guest,int64_t mode,bool enabled)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_FAMILY_IS(A)
    constexpr uint32_t display=0x660, gate=0x6f4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t display=0xc6c, gate=0xd84;
#else
    constexpr uint32_t display=0xb00, gate=0xb98;
#endif
    put32(gameSlots[GA2_DISC],game); put32(game+gate,enabled); put32(game+display,list);
    put32(list+0x10,first); put32(first,second); put32(first+0x90,7); put32(second+0x90,8);
    put32(first+0x6c,12); put32(first+0x7c,13); put32(second+0x6c,14); put32(second+0x7c,15);
    invoke<&C01679>(env,guest,kAddr_C01679,uint64_t(0),mode,uint64_t(7),int32_t(0),uint64_t(0),uint32_t(0),uint64_t(0),uint64_t(0));
    GA2T_CHECK(get(env.ctx,2u)==(enabled?8u:0u));
    GA2T_CHECK(get32(first+0x6c)==(enabled?6u:12u));
    GA2T_CHECK(get32(first+0x7c)==(enabled?1u:13u));
    GA2T_CHECK(get32(second+0x6c)==14 && get32(second+0x7c)==15);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW409Display()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { display409(guest,2,true); display409(guest,3,true); display409(guest,2,false); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW409Display);
}
GA2_END_DISC_NS
