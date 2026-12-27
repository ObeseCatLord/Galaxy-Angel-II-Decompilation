#include "w_t734_adv_setup.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t kEntry[5]={0x149478u,0x14c6e0u,0x149ce0u,0x14db38u,0x14d2f8u};
constexpr uint32_t kSource[5]={0x2b645cu,0x2d295cu,0x2b7f5cu,0x2e09dcu,0x2d39dcu};
constexpr uint32_t kDestination[5]={0x2bcf28u,0x2d9428u,0x2bea28u,0x2e74a8u,0x2da4d0u};
constexpr uint32_t kFrameworkSlot[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kSelf=0x00960000u;
void one(bool guest,int64_t mode)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t734test::ScopedCallbacks callbacks(env.scope.runtime);
    t734fixture::setup(env, callbacks);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t targets[] = {0x14d91cu, 0x14d808u, 0x14d820u, 0x14d830u, 0x14d888u, 0x14d8f8u};
    for (unsigned i = 0; i < 6; ++i)
        put32(0x308a70u + 4u*i, targets[i]);
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t targets[] = {0x14d138u, 0x14d0b0u, 0x14d0c8u, 0x14d0e0u, 0x14d0f8u, 0x14d0b0u};
    for (unsigned i = 0; i < 6; ++i)
        put32(0x2fb9a0u + 4u*i, targets[i]);
#endif
    std::memset(mem(kSelf),0,0x400u);
    put32(kSelf+0x10u,0x13572468u);
    put32(kSelf+0x1cu,0x2468ace0u);
    put32(kSource[GA2_DISC],0x80012345u);
    put32(kDestination[GA2_DISC],0xdeadbeefu);
    const uint32_t oldSp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t oldRa=get(env.ctx,31u);
    (void)invoke<&CScene_Adv_vfn_1_C01259>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),mode);
    t734fixture::checkAdvInstall(kSelf);
    GA2T_CHECK(load<uint32_t>(kDestination[GA2_DISC])==0x80012345u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x0cu)!=0u && load<uint32_t>(kSelf+0x10u)!=0u);
    const uint32_t framework=load<uint32_t>(kFrameworkSlot[GA2_DISC]);
    GA2T_CHECK(framework!=0u && load<uint32_t>(framework+0x1cu)==1u);
    GA2T_CHECK(get(env.ctx,29u)==oldSp && get(env.ctx,31u)==oldRa && env.preserved());
}
}
int runW736C01259()
{
    const int before=::ga2test::counters().failures;
    one(false,0);
    one(true,0);
    one(false,4);
    one(true,4);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW736C01259);
}
GA2_END_DISC_NS
