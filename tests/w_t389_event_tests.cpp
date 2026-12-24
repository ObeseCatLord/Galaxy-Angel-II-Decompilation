// Synthetic full-entry event status and count boundaries.
#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void event389(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000,words=0x910000,handles=0x920000,
        slots=0x930000,generations=0x940000,resource=0x950000;
    constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    put32(handleSlots[GA2_DISC],handles); put32(handles+4,slots); put32(handles+8,slots+4);
    put32(handles+0x14,generations); put32(generations,1); put32(slots,resource);
    put32(object+0x14,0x10000); put32(words,37); put32(object+4,0);
    auto run=[&](int64_t count) {
        env.prepare();
        return invoke<&C03755>(env,guest,kAddr_C03755,gptr<void>(object),uint64_t(0),
                               uint64_t(0x100000000ull),uint64_t(0x36),count,gptr<const uint32_t>(words));
    };
    GA2T_CHECK(run(0)==4);
    GA2T_CHECK(run(-1)==4);
    put32(resource+0xa4,GA2_DISC_IS(EIGOU_1)?7u:6u);
    GA2T_CHECK(run(1)==0);
    put32(resource+0xa4,5);
    GA2T_CHECK(run(1)==1);
    GA2T_CHECK(get32(object+4)==0);
    // A keyed node in state two keeps the transition pending.
    constexpr uint32_t pair=0x960000,owner=0x970000,node=0x980000;
    constexpr uint32_t listSlots[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
    put32(listSlots[GA2_DISC],pair); put32(pair,owner);
    put32(owner+0x78,node+0x88); put32(node+0x88,owner+0x78);
    put32(node+0x94,1); put32(node+0x90,1); put32(object+4,4);
    GA2T_CHECK(run(1)==1 && get32(object+4)==4);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW389Event()
{
    const int before=::ga2test::counters().failures;
    event389(false); event389(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW389Event);
}
GA2_END_DISC_NS
