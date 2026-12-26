#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry[5]={0x1e1a38u,0x1fa018u,0x1e34e0u,0x2047c0u,0x1fabf8u};
constexpr uint32_t kSelf=0x00960000u;
void run(bool guest,int32_t initial,int32_t expected)
{
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    constexpr uint32_t slots[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    put32(slots[GA2_DISC],0x980000u);
    put32(0x980024u,0x981000u);
    std::memset(mem(kSelf),0,0x800u);put32(kSelf+0x4cu,static_cast<uint32_t>(initial));
    put32(kSelf+0xe4u,floatBitsOf(0.1875f));
    put32(kSelf+0xb8u,floatBitsOf(8.0f));
    const uint32_t sp=get(e.ctx,29u);const float f20=e.ctx.f[20],f21=e.ctx.f[21];
    invoke<&C03641>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),0.125f);
    GA2T_CHECK(::ga2::load<int32_t>(kSelf+0x4cu)==expected);
    GA2T_CHECK(get32(kSelf+0xe4u)==floatBitsOf(0.25f));
    GA2T_CHECK(get32(kSelf+0xe0u)==floatBitsOf(0.125f));
    GA2T_CHECK(get32(kSelf+0xb8u)==floatBitsOf(32.0f));
    GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
    for(uint32_t i=0;i<7u;++i)GA2T_CHECK(get64(sp-0x60u+0x10u+8u*i)==pattern(16u+i));
    GA2T_CHECK(get64(sp-0x60u+0x48u)==kReturn);
    GA2T_CHECK(e.ctx.f[20]==f20&&e.ctx.f[21]==f21);
}
}}
namespace tests {
int runW744C03641(){const int before=::ga2test::counters().failures;run(false,0,0);run(true,0,0);run(false,2,0);run(true,2,0);run(true,7,7);run(false,7,7);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW744C03641);
}
GA2_END_DISC_NS
