#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t frameworkSlots[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t sceneSlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t statusSlots[]={0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
void eventUpdate406(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t owner=0x900000, framework=0x910000, input=0x920000, keys=0x930000;
    constexpr uint32_t scene=0x940000, data=0x950000, text=0x970000;
    constexpr uint32_t textOffset=GA2_FAMILY_IS(A)?0x67c:GA2_DISC_IS(EIGOU_1)?0x6a8:0x680;
    constexpr uint32_t timerOffset=GA2_FAMILY_IS(A)?0x678:GA2_DISC_IS(EIGOU_1)?0x6a4:0x67c;
    put32(frameworkSlots[GA2_DISC],framework); put32(framework+0x24,input); put32(input+0x48,keys);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,data);
    put32(statusSlots[GA2_DISC],0x980000);
    put32(owner+textOffset,text);
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(owner+0x4c,4); put32(owner+timerOffset,0x12345678);
    invoke<&C03594>(env,guest,kAddr_C03594,0.25f,gptr<void>(owner));
    GA2T_CHECK(get32(owner+0x4c)==4 && get32(owner+timerOffset)==0x12345678);
    put32(owner+0x4c,2); put32(owner+0x48,1); put32(owner+timerOffset,0x12345678);
    invoke<&C03594>(env,guest,kAddr_C03594,0.25f,gptr<void>(owner));
    GA2T_CHECK(get32(owner+0x4c)==3 && get32(owner+timerOffset)==0);
    put32(owner+0x4c,1); put32(owner+0x48,0x402); put32(owner+timerOffset,0x12345678);
    invoke<&C03594>(env,guest,kAddr_C03594,0.25f,gptr<void>(owner));
    GA2T_CHECK(get32(owner+0x4c)==3 && get32(owner+timerOffset)==0);
    // Negative sound skips playback; mode 2 skips the slot record and still advances.
    put32(data+0xae9c,1); put32(owner+0x6c,1); put32(owner+0x78,2);
    put32(owner+0x7c,0xffffffffu); put32(owner+0x48,2); put32(owner+0x4c,1);
    invoke<&C03594>(env,guest,kAddr_C03594,0.25f,gptr<void>(owner));
    GA2T_CHECK((get32(owner+0x48)&0x400u)!=0 && get32(owner+0x4c)==3);
    put32(owner+0x4c,3); put32(owner+0x48,0x102); put32(owner+timerOffset,floatBitsOf(0.125f));
    invoke<&C03594>(env,guest,kAddr_C03594,0.125f,gptr<void>(owner));
    GA2T_CHECK(get32(owner+0x4c)==3 && get32(owner+timerOffset)==floatBitsOf(0.25f));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW406EventUpdate()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) eventUpdate406(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW406EventUpdate);
}
GA2_END_DISC_NS
