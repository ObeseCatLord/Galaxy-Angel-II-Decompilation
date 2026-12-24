// Synthetic event resource state and pending-list behavior.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if GA2_DISC_IS(EIGOU_1)
using namespace ::t115test;
using ::ga2::gptr;
void event383(bool guest) {
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t self=0x900000, table=0x910000, slots=0x920000, generations=0x930000;
    constexpr uint32_t entry=0x940000, args=0x950000, owners=0x960000, a=0x970000, b=0x980000, node=0x990000;
    put32(0x2e0a40,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,entry); put32(self+0x14,1);
    const auto run=[&](uint64_t mode) { env.prepare(); return invoke<&C03758>(env,guest,kAddr_C03758,gptr<void>(self),0ull,1ull,mode,gptr<int32_t>(args)); };
    GA2T_CHECK(run(3)==4);
    put32(entry+0xa4,6); GA2T_CHECK(run(4)==1);
    put32(entry+0xa4,7); GA2T_CHECK(run(4)==0);
    put32(self+4,4); put32(0x2f80c0,owners); put32(owners,a); put32(owners+4,b);
    put32(a+0x78,node+0x88); put32(node+0x88,a+0x78); put32(node+0x94,1);
    put32(b+0x78,b+0x78);
    // Zero flags mean ready. Both pending node states must keep the event waiting.
    for(uint32_t flags : {1u,4u}) {
        put32(node+0x90,flags);
        GA2T_CHECK(run(4)==1 && (get32(self+4)&4)!=0);
        GA2T_CHECK(get32(node+0x90)==flags && get32(node+0x94)==1);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW383Event() {
    const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
    for(bool guest:{false,true}) event383(guest);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW383Event);
}
GA2_END_DISC_NS
