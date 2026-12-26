// Synthetic allocation, flag, ring-link and guest-frame checks for C00419.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kOwner419 = 0x00950000u;
constexpr uint32_t kHead419 = 0x00950100u;
constexpr uint32_t kTail419 = 0x00950200u;
constexpr uint32_t kPath419 = 0x00951000u;
constexpr uint32_t kFrameSize419 = 0x60u;
constexpr uint32_t kEntry419[]{0x00117820u, 0x001178f8u, 0x001178a0u, 0x001178f8u, 0x001178f8u};

void runCase419(bool guest, uint64_t flags, bool empty)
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
    t36test::seedHeap(kData_Heap_Default, 0x00a00000u, 0x10000u);
    t44idx::setupLibc();
    t157test::seedStdio();
    std::memset(mem(kOwner419), 0, 0x40u);
    std::memset(mem(kHead419), 0, 0x10u);
    std::memset(mem(kTail419), 0, 0x10u);
    std::strcpy(reinterpret_cast<char *>(mem(kPath419)), "synthetic/");
    put32(kOwner419 + 0x2cu, kHead419);
    const uint32_t previous = empty ? kHead419 : kTail419;
    put32(kHead419, previous);
    put32(kHead419 + 4u, previous);
    put32(kTail419 + 4u, kHead419);
    put32(kTail419, kHead419);

    const uint64_t result = invoke<&C00419>(env, guest, kEntry419[GA2_DISC],
        gptr<void>(kOwner419), gptr<const char>(kPath419), flags);
    const uint32_t object = static_cast<uint32_t>(result);
    GA2T_CHECK(object != 0u);
    GA2T_CHECK(get32(object + 0x14u) == ((flags & 2u) ? 0u : ((flags & 1u) ? 1u : 0u)));
    GA2T_CHECK(get32(object + 0x18u) == ((flags & 2u) ? 1u : 0u));
    GA2T_CHECK(get32(kOwner419 + 0x2cu) == kHead419);
    const uint32_t node = get32(kHead419 + 4u);
    GA2T_CHECK(node != kHead419 && node != 0u);
    GA2T_CHECK(get32(kHead419) == (empty ? node : kTail419));
    GA2T_CHECK(get32(kTail419 + 4u) == kHead419);
    GA2T_CHECK(get32(previous) == node);
    GA2T_CHECK(get32(node) == kHead419);
    GA2T_CHECK(get32(node + 4u) == previous);
    GA2T_CHECK(get32(node + 8u) == object);

    const uint32_t frame = kStack - kFrameSize419;
    GA2T_CHECK(get32(frame + 0x10u) == kHead419);
    GA2T_CHECK(get32(frame + 0x20u) == object);
    GA2T_CHECK(get64(frame + 0x30u) == pattern(16u));
    GA2T_CHECK(get64(frame + 0x38u) == pattern(17u));
    GA2T_CHECK(get64(frame + 0x40u) == pattern(18u));
    GA2T_CHECK(get64(frame + 0x48u) == pattern(19u));
    GA2T_CHECK(get64(frame + 0x50u) == kReturn);
    GA2T_CHECK(get(env.ctx, 29u) == kStack && get(env.ctx, 31u) == kReturn && env.preserved());
}
}

int runW560C00419()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (uint64_t flags : {0u, 1u, 2u, 3u})
            for (bool empty : {false, true})
                runCase419(guest, flags, empty);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW560C00419);
}
GA2_END_DISC_NS
#endif
