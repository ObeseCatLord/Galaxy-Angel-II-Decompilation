// Synthetic inactive CUnitCrest state checks.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t59.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test; using ::ga2::gptr;
void unit394(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000, game=0x910000, sub=0x920000, table=0x930000, result=0x940000;
    constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t state=GA2_DISC_IS(EIGOU_1)?0x354:GA2_FAMILY_IS(B)?0x334:0x2f4;
    constexpr uint32_t flag=GA2_DISC_IS(EIGOU_1)?0xb7c:GA2_FAMILY_IS(B)?0xa7c:0x99c;
    constexpr uint32_t subOff=GA2_DISC_IS(EIGOU_1)?0x764:GA2_FAMILY_IS(B)?0x684:0x624;
    put32(games[GA2_DISC],game); put32(object+0x160,0); put32(object+subOff,sub);
    vtableSlot(sub,table,0x60,-8,stubAddress(0));
#if GA2_DISC_IS(EIGOU_1)
    put32(kData_Flag_C02200,0);
#endif
    for (uint32_t value:{3u,4u,5u,6u}) {
        stubs().reset(); stubs().results[0]={result};
        put32(object+state,value); put32(object+flag,0xdeadbeef); put32(result,0x12345678);
        env.prepare();
        invoke<&CUnitCrest_vfn_2>(env,guest,kAddr_CUnitCrest_vfn_2,gptr<void>(object),0.25f);
        GA2T_CHECK(get32(object+flag)==(value==4 || value==5 ? 1u : 0u));
        GA2T_CHECK(get32(result)==0 && stubs().seen.size()==1 && stubs().seen[0].a0==sub-8);
        GA2T_CHECK(!guest || env.preserved());
    }
}
}
int runW394Unit()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) unit394(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW394Unit);
}
GA2_END_DISC_NS
