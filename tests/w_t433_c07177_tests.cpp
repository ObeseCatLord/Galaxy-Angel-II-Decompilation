// C07177: actual empty-result probe routes, transform update, and timer decrement.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t64.h"
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, model=0x910000u, transform=0x920000u;
constexpr uint32_t source=0x930000u, game=0x940000u;

void emptyProbe(bool guest, uint32_t route)
{
    Env env;
    if(!env.ok) return;
    clearArena(); env.prepare();
    put32(kData_Holder_t64,game);
    put32(game+0x54cu,route);
    put32(game+0x448u,4u); // Invalid probe mode: each assigned probe callee returns zero by its own mode branch.
    put32(game+0x174u,source);
    put32(game+0x5f0u,0u);
    put32(source+0x168u,0u);
    put32(source+0x278u,floatBitsOf(1.f));
    put32(self+0x64u,model); put32(self+0x80u,source);
    put32(self+0x88u,transform); put32(self+0x8cu,source);
    put32(self+0x84u,floatBitsOf(3.5f));
    put32(model+0x0cu,floatBitsOf(2.f));
    const float m[16]{1.f,0.f,0.f,2.f, 0.f,1.f,0.f,0.f,
                      0.f,0.f,1.f,0.f, 10.f,20.f,30.f,1.f};
    std::memcpy(mem(transform),m,sizeof m);
    const float dt=0.5f;
    invoke<&C07177>(env,guest,kAddr_C07177,gptr<void>(self),dt);
    GA2T_CHECK(get32(self+0x68u)==floatBitsOf(10.f));
    GA2T_CHECK(get32(self+0x6cu)==floatBitsOf(20.f));
    GA2T_CHECK(get32(self+0x70u)==floatBitsOf(30.f));
    GA2T_CHECK(get32(self+0x74u)==floatBitsOf(10.f));
    GA2T_CHECK(get32(self+0x78u)==floatBitsOf(20.f));
    GA2T_CHECK(get32(self+0x7cu)==floatBitsOf(32.f));
    GA2T_CHECK(get32(kStack-0xd0u+0x38u)==floatBitsOf(32.f));
    GA2T_CHECK(get32(self+0x84u)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x8cu)==source); // A zero probe result does not clear the queued owner.
    GA2T_CHECK(env.preserved());
}
}
int runW433C07177()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        emptyProbe(guest,0u); // C06807 route
        emptyProbe(guest,1u); // C06806 route
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW433C07177);
}
GA2_END_DISC_NS
#endif
