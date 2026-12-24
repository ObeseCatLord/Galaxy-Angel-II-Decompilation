// Synthetic texture view timing and scrolling on each disc.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void texture383(bool guest) {
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t self=0x940000, framework=0x950000, controls=0x960000, texture=0x970000;
    constexpr uint32_t slots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    put32(slots[GA2_DISC],framework); put32(framework+0x24,controls);
    put32(self+0x44,texture); put16(texture+0x54,800); put16(texture+0x56,600);
    put32(self,2); put32(self+0x4c,floatBitsOf(10.f));
    put32(self+0x50,floatBitsOf(1.f)); put32(self+0x54,floatBitsOf(-200.f));
    put32(self+0x58,floatBitsOf(5.f));
    invoke<&C01119>(env,guest,kAddr_C01119,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x50)==floatBitsOf(1.5f));
    GA2T_CHECK(get32(self+0x54)==floatBitsOf(-160.f));
    GA2T_CHECK(get32(self+0x58)==floatBitsOf(0.f));
    put32(self,3); put32(self+0x50,floatBitsOf(9.5f)); env.prepare();
    invoke<&C01119>(env,guest,kAddr_C01119,gptr<void>(self),1.f);
    GA2T_CHECK(get32(self)==0 && get32(self+0x50)==floatBitsOf(10.f));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW383Texture() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) texture383(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW383Texture);
}
GA2_END_DISC_NS
