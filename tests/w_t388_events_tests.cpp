// Synthetic event resource and panel visibility fixtures.
#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test; using ::ga2::gptr;
void events388(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000,handles=0x910000,slots=0x920000,gen=0x930000;
    constexpr uint32_t event=0x940000,panel=0x950000,listed=0x960000;
    constexpr uint32_t first=0x970000,second=0x980000,cg=0x990000;
    constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
    constexpr uint32_t listSlots[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
    put32(handleSlots[GA2_DISC],handles); put32(eventSlots[GA2_DISC],event);
    put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,gen);
    put32(gen+4,1); put32(slots+4,panel); put32(event+0x18,0x10001);
    put32(listSlots[GA2_DISC],listed); put32(listed,first); put32(listed+4,second);
    put32(first+0x78,first+0x78); put32(second+0x78,second+0x78);
    put32(object+0x38,cg); put32(cg+0x10,0x20000001u);
    env.prepare();
    const auto waiting=invoke<&C03765>(env,guest,kAddr_C03765,gptr<void>(object),1ull,gptr<void>(0),0,0ull);
    GA2T_CHECK(waiting==1 && get32(cg+0x10)==0x20000001u);
    put32(object+4,4);
    env.prepare();
    const auto complete=invoke<&C03765>(env,guest,kAddr_C03765,gptr<void>(object),1ull,gptr<void>(0),0,0ull);
    GA2T_CHECK(complete==0 && (get32(object+4)&4u)==0);
    GA2T_CHECK(get32(cg+0x10)==1);
    GA2T_CHECK(!guest || env.preserved());
    // A ready positive entry updates the matching key even if the target's
    // own slot update is inhibited. The next negative entry retires a slot.
    constexpr uint32_t entries=0x9a0000, retiring=0x9b0000;
    put32(panel+0x48,1); put32(object+4,4);
    put32(object+0xb0,0x13); put32(object+0xb8,0x31);
    put32(entries,1); put32(entries+4,0x13); put32(entries+8,0x31);
    put32(entries+0xc,0x7654); put32(entries+0x10,10);
    env.prepare();
    const auto matched=invoke<&C03765>(env,guest,kAddr_C03765,gptr<void>(object),1ull,gptr<void>(entries),int64_t(1),0ull);
    GA2T_CHECK(matched==0 && get32(object+0xb4)==0x7654);
    put32(object+4,4); put32(entries+4,0xffffffffu);
    put32(panel+0x58,retiring); put32(panel+0x5c,0);
    env.prepare();
    const auto retired=invoke<&C03765>(env,guest,kAddr_C03765,gptr<void>(object),1ull,gptr<void>(entries),int64_t(1),1ull);
    GA2T_CHECK(retired==0 && get32(panel+0x58)==0 && get32(panel+0x5c)==retiring);
    GA2T_CHECK(!guest || env.preserved());
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    put32(panel+0x48,1); put32(object+0x50,cg); put32(cg+0x10,0);
    env.prepare();
    const auto result=invoke<&C03572>(env,guest,kAddr_C03572,gptr<void>(object),0x13u,0x27u);
    GA2T_CHECK(result==1 && get32(object+0x54)==0x13 && get32(object+0x58)==0x27);
    GA2T_CHECK((get32(cg+0x10)&0x40000000u)!=0);
    GA2T_CHECK(!guest || env.preserved());
#endif
}
}
int runW388Events()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) events388(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW388Events);
}
GA2_END_DISC_NS
