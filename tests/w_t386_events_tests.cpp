// Event text polling and invalid-slot start fixtures.
#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void event386(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0x900000, handles=0x910000, slots=0x920000;
    constexpr uint32_t generations=0x930000, event=0x940000, panel=0x950000;
    constexpr uint32_t framework=0x960000, node=0x970000;
    constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t index=GA2_DISC_IS(EIGOU_1)?0xec:0xc8;
    put32(handleSlots[GA2_DISC],handles); put32(eventSlots[GA2_DISC],event);
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,framework+0x100);
    put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,generations);
    put32(generations+4,1); put32(slots+4,panel); put32(event+0x28,0x10001);
    put32(panel+0x50,node); put32(node+0x1c08,1); put32(node+4,0);
    auto run=[&](uint64_t mode) {
        env.prepare();
#if GA2_DISC_IS(EIGOU_1)
        invoke<&C03778>(env,guest,kAddr_C03778,gptr<void>(object),mode,gptr<const char>(0));
#else
        invoke<&C07220>(env,guest,kAddr_C07220,gptr<void>(object),mode,gptr<const char>(0));
#endif
        GA2T_CHECK(!guest || env.preserved());
    };
    put32(object+index,0);
    run(1);
    GA2T_CHECK(get32(object+index)==0);
    put32(node+0x1c08,0);
    run(1);
    GA2T_CHECK(get32(object+index)==0xffffffffu);
    // A slot outside the four valid entries skips the text setup.
    put32(object+index,4);
#if GA2_DISC_IS(EIGOU_1)
    put32(object+0x120,floatBitsOf(3.5f));
#endif
    run(0);
    GA2T_CHECK(get32(object+index)==4);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(object+0x120)==0);
#endif
}
}
int runW386Events()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) event386(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW386Events);
}
GA2_END_DISC_NS
