#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kOutput556 = 0x00c20000u;
constexpr uint32_t kEvent556 = 0x00c40000u;
constexpr uint32_t kTable556 = 0x00c60000u;
constexpr uint32_t kScene556 = 0x00c62000u;
constexpr uint32_t kSceneObject556 = 0x00c63000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry556 = 0x001faa38u, kRenderGlobal556 = 0x2d4810u, kEventGlobal556 = 0x2d4814u, kTableGlobal556 = 0x2b64c0u, kSceneGlobal556 = 0x2d3be8u, kSceneWord556 = 0x5d74u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry556 = 0x00213fe8u, kRenderGlobal556 = 0x2f0e64u, kEventGlobal556 = 0x2f0e68u, kTableGlobal556 = 0x2d29c0u, kSceneGlobal556 = 0x2f01e8u, kSceneWord556 = 0x7444u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry556 = 0x001fc4e0u, kRenderGlobal556 = 0x2d6310u, kEventGlobal556 = 0x2d6314u, kTableGlobal556 = 0x2b7fc0u, kSceneGlobal556 = 0x2d56e8u, kSceneWord556 = 0x5d7cu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry556 = 0x00220960u, kRenderGlobal556 = 0x2feff4u, kEventGlobal556 = 0x2feff8u, kTableGlobal556 = 0x2e0a40u, kSceneGlobal556 = 0x2fe2e8u, kSceneWord556 = 0x77bcu;
#else
constexpr uint32_t kEntry556 = 0x00214d48u, kRenderGlobal556 = 0x2f1f24u, kEventGlobal556 = 0x2f1f28u, kTableGlobal556 = 0x2d3a40u, kSceneGlobal556 = 0x2f12a8u, kSceneWord556 = 0x7448u;
#endif

uint64_t read64(uint32_t at)
{
    uint64_t value;
    std::memcpy(&value, mem(at), sizeof(value));
    return value;
}
uint32_t read32(uint32_t at)
{
    uint32_t value;
    std::memcpy(&value, mem(at), sizeof(value));
    return value;
}

void seedOutput556()
{
    installArena();
    std::memset(mem(kOutput556), 0xa5, 0x100u);
    std::memset(mem(kEvent556), 0, 0x300u);
    std::memset(mem(kTable556), 0, 0x1500u);
    std::memset(mem(kScene556), 0, 0x40u);
    std::memset(mem(kSceneObject556), 0, 0x100u);
    put32(kEventGlobal556, kEvent556);
    put32(kTableGlobal556, kTable556);
    put32(kSceneGlobal556, kScene556);
    put32(kScene556 + 0x1cu, kSceneObject556);
    put32(kSceneObject556 + kSceneWord556, 0x56781234u);
}

void runAppend556(bool guest, uint32_t selector, uint64_t includeEmpty)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedOutput556();
    env.prepare();
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    const uint64_t s0 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[16]));
    const uint64_t s1 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[17]));
    const uint64_t s2 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[18]));
    const uint64_t ra = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[31]));
    const auto result = invoke<&Game_AppendAlignedResourceRecord_C03993>(
        env, guest, kEntry556, selector, gptr<void>(kOutput556), includeEmpty);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(read64(initialSp - 0x20u) == s0);
    GA2T_CHECK(read64(initialSp - 0x18u) == s1);
    GA2T_CHECK(read64(initialSp - 0x10u) == s2);
    GA2T_CHECK(read64(initialSp - 0x08u) == ra);
    if (selector == 3u)
    {
        GA2T_CHECK(result == kOutput556 + 0x20u);
        GA2T_CHECK(read32(kOutput556) == 3u && read32(kOutput556 + 4u) == 0x20u);
        GA2T_CHECK(read32(kOutput556 + 0x10u) == 0x56781234u);
        GA2T_CHECK(read32(kOutput556 + 0x14u) == 0xa5a50000u);
    }
    else if (includeEmpty == 0u)
    {
        GA2T_CHECK(result == kOutput556);
        for (uint32_t i = 0; i < 0x20u; ++i) GA2T_CHECK(mem(kOutput556 + i)[0] == 0xa5u);
    }
    else
    {
        GA2T_CHECK(result == kOutput556 + 0x10u);
        GA2T_CHECK(read32(kOutput556) == 0u && read32(kOutput556 + 4u) == 0x10u);
        for (uint32_t i = 0x10u; i < 0x20u; ++i) GA2T_CHECK(mem(kOutput556 + i)[0] == 0xa5u);
    }
}
}

int runW556C03993()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        runAppend556(guest, 3u, 0u);
        runAppend556(guest, 0u, 0u);
        runAppend556(guest, 0u, 0x100000000ull);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW556C03993);
}
GA2_END_DISC_NS
#endif
