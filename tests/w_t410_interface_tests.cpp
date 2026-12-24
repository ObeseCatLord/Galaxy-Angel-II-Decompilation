// Confirm the controller, event source and mode reach the right argument slots.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

void interfaceEvent410(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t callbackSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t controller=0x900000, object=0x910000, owner=0x920000, table=0x930000;
    put32(callbackSlots[GA2_DISC],owner+0x100);
    put32(owner+0x100,owner);
    vtableSlot(owner+0x34,table,0x20,-12,stubAddress(0));
    put32(controller+0xa0,0x55);
    put32(object+0xa0,0xaa);
    auto dispatch=[&](int64_t mode) {
        invoke<&Game_InterfaceEvent_C04066>(env,guest,kAddr_Game_InterfaceEvent_C04066,
            gptr<void>(object),mode,gptr<void>(controller));
    };
    dispatch(-1);
    put32(controller+0x48,0x81);
    dispatch(3);
    GA2T_CHECK(stubs().seen.empty() && get32(controller+0x48)==0x81);
    put32(controller+0x48,0x80);
    put32(object+0x6c,4);
    dispatch(5);
    GA2T_CHECK(stubs().seen.empty() && get32(controller+0xa0)==0x55);
    put32(object+0x6c,0);
    for (uint32_t state : {0u,2u}) {
        put32(object+0x74,state);
        stubs().reset();
        dispatch(5);
        GA2T_CHECK(get32(controller+0xa0)==(state==0 ? 2u : 1u));
        GA2T_CHECK(get32(object+0xa0)==0xaa && get32(controller+0x48)==0x80);
        GA2T_CHECK(stubs().seen.size()==1);
        if (stubs().seen.size()==1) {
            const auto &call=stubs().seen[0];
            GA2T_CHECK(call.a0==owner-12 && call.a3==owner);
            GA2T_CHECK(call.a1==(state==0 ? 9u : 5u) && call.a2==(state==0 ? 1u : 0u));
        }
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW410Interface()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true}) interfaceEvent410(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW410Interface);
}
GA2_END_DISC_NS
