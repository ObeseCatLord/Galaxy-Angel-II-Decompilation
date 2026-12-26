#include "ga2gen.h"
#include "ga2/data_addr_wave_t30.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t kEntry[5]={0x1fd9e0u,0x217160u,0x1ff488u,0x223c10u,0x217fd0u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kSelf=0x00970000u;

void inactiveState(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf),0,0x100u);
    put32(kSelf+0x20u,0x4a2b19c7u);
    store<uint32_t>(kData_PostEffectGlobalReturn_t30,0u);

    const uint32_t sp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint32_t result=static_cast<uint32_t>(invoke<&C04047>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf)));
    GA2T_CHECK(result==0u);
    GA2T_CHECK(get(env.ctx,29u)==sp && env.preserved());
    GA2T_CHECK(load<uint32_t>(kSelf+0x20u)==0x4a2b19c7u);
    GA2T_CHECK(load<uint32_t>(kSceneSlot[GA2_DISC])==0u);
}
}}
namespace tests {
int runW726C04047()
{
    const int before=::ga2test::counters().failures;
    inactiveState(false);
    inactiveState(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW726C04047);
}
GA2_END_DISC_NS
