// Synthetic checks of the C03099 common post-update helper.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "game/w_t410_effect_tail.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void effectTail410(uint32_t animationFlags,bool alternate)
{
    constexpr uint32_t self=0x900000, model=0x910000, animation=0x920000;
    constexpr uint32_t record=0x930000, params=0x940000;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(self+0x64,model); put32(model+4,animation);
    put32(animation,animationFlags); put32(animation+4,floatBitsOf(8.f));
    put32(self+0x140,record); put32(self+0x104,2);
    put32(record+0x24,floatBitsOf(1.5f)); put32(record+0x30,params);
    put32(record+0x58,alternate?1:0);
    put32(params+0x34,floatBitsOf(alternate?1.f:3.f));
    put32(params+0xc4,floatBitsOf(alternate?3.f:1.f));
    env.prepare();
    effect410::finishFrame(gptr<void>(self),0.5f);
    GA2T_CHECK(get32(record+0x24)==floatBitsOf(2.f));
    GA2T_CHECK(get32(animation)==1);
    GA2T_CHECK(get32(animation+4)==floatBitsOf(animationFlags?8.f:0.f));
    GA2T_CHECK(get32(self+0x104)==2);
}
}
int runW410EffectTail()
{
    const int before=::ga2test::counters().failures;
    for(uint32_t active:{0u,1u}) for(bool alternate:{false,true}) effectTail410(active,alternate);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW410EffectTail);
}
GA2_END_DISC_NS
#endif
