#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x001d2f08u;
constexpr uint32_t kCount = 0x2cd9c4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x001eb138u;
constexpr uint32_t kCount = 0x2e9ff4u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x001d49a8u;
constexpr uint32_t kCount = 0x2cf4e4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x001f5128u;
constexpr uint32_t kCount = 0x2f80e4u;
#else
constexpr uint32_t kEntry = 0x001ebd18u;
constexpr uint32_t kCount = 0x2eb0a4u;
#endif

uint64_t read64(uint32_t address)
{
    uint64_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}
uint32_t read32(uint32_t address)
{
    uint32_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}

void runInitializedCache(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    clearArena();
    put32(kCount, 1u);
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    (void)invoke<&C03347>(env, guest, kEntry);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(read32(kCount) == 1u);

    const uint32_t frame = initialSp - 0x120u;
    constexpr uint32_t regOffsets[] = {0xb0u,0xb8u,0xc0u,0xc8u,0xd0u,0xd8u,0xe0u,0xe8u,0xf0u,0xf8u};
    constexpr uint32_t regNumbers[] = {16u,17u,18u,19u,20u,21u,22u,23u,30u,31u};
    for (uint32_t i = 0u; i < 10u; ++i)
        GA2T_CHECK(read64(frame + regOffsets[i]) == (i == 9u ? kReturn : pattern(regNumbers[i])));
    GA2T_CHECK(read32(frame + 0x100u) == ga2::bitsOfFloat(env.ctx.f[20]));
    GA2T_CHECK(read32(frame + 0x108u) == ga2::bitsOfFloat(env.ctx.f[21]));
    GA2T_CHECK(read32(frame + 0x110u) == ga2::bitsOfFloat(env.ctx.f[22]));
}
}

int runW508C03347()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        runInitializedCache(guest);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW508C03347);
}
GA2_END_DISC_NS
