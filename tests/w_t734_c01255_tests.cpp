#include "w_t734_adv_setup.h"
#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"
#include "w_t181_support.h"

#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry[5] = {0x148e40u, 0x14be30u, 0x1496a8u, 0x14d190u, 0x14c9b8u};
constexpr uint32_t kFrameworkSlot[5] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kSelf = 0x00960000u;

void run(bool guest, uint64_t mode)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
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
    std::memset(mem(kSelf), 0, 0x400u);
    put32(kSelf + 0x10u, 0x13572468u);
    put32(kSelf + 0x1cu, 0x2468ace0u);

    const uint32_t oldSp = static_cast<uint32_t>(get(env.ctx, 29u));
    const uint64_t oldRa = get(env.ctx, 31u);
    (void)invoke<&C01255>(env, guest, kEntry[GA2_DISC], gptr<void>(kSelf), mode);
    t734fixture::checkAdvInstall(kSelf);

    GA2T_CHECK(get(env.ctx, 29u) == oldSp && get(env.ctx, 31u) == oldRa && env.preserved());
    GA2T_CHECK(load<uint32_t>(kSelf + 8u) == 1u);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(load<uint8_t>(kSelf + 0x20u) == (mode == 2u));
#endif
    GA2T_CHECK(load<uint32_t>(kSelf + 0x0cu) != 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x10u) != 0u);
    const uint32_t framework = load<uint32_t>(kFrameworkSlot[GA2_DISC]);
    GA2T_CHECK(framework != 0u && load<uint32_t>(framework + 0x1cu) == 1u);
}
}

int runW734C01255()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        run(guest, 0u);
#if GA2_DISC_IS(EIGOU_1)
        run(guest, 2u);
        run(guest, 6u);
#elif GA2_DISC_IS(EIGOU_2)
        for (auto mode : {1u, 2u, 3u, 5u, 6u})
            run(guest, mode);
#endif
        run(guest, 4u);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW734C01255);
}
GA2_END_DISC_NS
