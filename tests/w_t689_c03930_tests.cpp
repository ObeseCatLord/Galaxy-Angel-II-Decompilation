#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t115test;
using namespace t181test;
constexpr uint32_t self=0x00950000u;
constexpr uint32_t entry[5]={0x001f5a48u,0x0020ee88u,0x001f7500u,0x0021b4b0u,0x0020fbe8u};

void rejectedSelection(bool guest) {
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(self),0,0x90u);
    put32(self+4u,0xa5a5a5a5u);
    put32(self+0x74u,0x12345678u);
    const uint32_t beforeFlags=get32(self+4u),beforeSelection=get32(self+0x74u);
    const uint32_t stack=get(env.ctx,29u);
    const uint64_t result=invoke<&C03930>(env,guest,entry[GA2_DISC],gptr<void>(self),
        0xffffffffffffffffull,0u,1u);
    GA2T_CHECK(result==0u);
    GA2T_CHECK(get32(self+4u)==beforeFlags);
    GA2T_CHECK(get32(self+0x74u)==beforeSelection);
    GA2T_CHECK(get(env.ctx,29u)==stack);
    GA2T_CHECK(get(env.ctx,31u)==kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW689C03930() {
    const int before=::ga2test::counters().failures;
    rejectedSelection(false);
    rejectedSelection(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW689C03930);
}
GA2_END_DISC_NS
