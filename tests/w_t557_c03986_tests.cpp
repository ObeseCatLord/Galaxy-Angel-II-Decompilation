#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t104.h"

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
constexpr uint32_t kOutput557 = 0x00c20000u;
constexpr uint32_t kEvent557 = 0x00c40000u;
constexpr uint32_t kTable557 = 0x00c60000u;
constexpr uint32_t kScene557 = 0x00c62000u;
constexpr uint32_t kSceneObject557 = 0x00c63000u;
constexpr uint32_t kState557 = 0x00c70000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry557 = 0x001fa800u, kSceneGlobal557 = 0x2d3be8u, kEventGlobal557 = 0x2d4814u, kTableGlobal557 = 0x2b64c0u, kSceneWord557 = 0x5d74u, kSelectorList557 = 0x2cdb58u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry557 = 0x00213db0u, kSceneGlobal557 = 0x2f01e8u, kEventGlobal557 = 0x2f0e68u, kTableGlobal557 = 0x2d29c0u, kSceneWord557 = 0x7444u, kSelectorList557 = 0x2ea188u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry557 = 0x001fc2a8u, kSceneGlobal557 = 0x2d56e8u, kEventGlobal557 = 0x2d6314u, kTableGlobal557 = 0x2b7fc0u, kSceneWord557 = 0x5d7cu, kSelectorList557 = 0x2cf678u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry557 = 0x00220728u, kSceneGlobal557 = 0x2fe2e8u, kEventGlobal557 = 0x2feff8u, kTableGlobal557 = 0x2e0a40u, kSceneWord557 = 0x77bcu, kSelectorList557 = 0x2f8288u;
#else
constexpr uint32_t kEntry557 = 0x00214b10u, kSceneGlobal557 = 0x2f12a8u, kEventGlobal557 = 0x2f1f28u, kTableGlobal557 = 0x2d3a40u, kSceneWord557 = 0x7448u, kSelectorList557 = 0x2eb238u;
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

void seedPack557(uint32_t state, bool includeSelector)
{
    installArena();
    std::memset(mem(kOutput557), 0xa5, 0x1000u);
    std::memset(mem(kEvent557), 0, 0x300u);
    std::memset(mem(kTable557), 0, 0x1500u);
    std::memset(mem(kScene557), 0, 0x40u);
    std::memset(mem(kSceneObject557), 0, 0x100u);
    put32(kEventGlobal557, kEvent557);
    put32(kTableGlobal557, kTable557);
    put32(kSceneGlobal557, kScene557);
    put32(kScene557 + 0x1cu, kSceneObject557);
    put32(kSceneObject557 + kSceneWord557, 0x56781234u);
    put32(kData_Ptr_StateOwner_t104, kState557);
    put32(kState557 + 0x4cu, state);
    for (uint32_t i = 0; i < 9u; ++i) put32(kSelectorList557 + 4u * i, 0u);
    if (includeSelector) put32(kSelectorList557 + 4u * 4u, 3u);
}

void runPack557(bool guest, uint32_t state, bool includeSelector)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    seedPack557(state, includeSelector);
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    const uint64_t s0 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[16]));
    const uint64_t s1 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[17]));
    const uint64_t s2 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[18]));
    const uint64_t s3 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[19]));
    const uint64_t s4 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[20]));
    const uint64_t ra = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[31]));
    const int32_t length = invoke<&Game_PackAlignedResourceRecords_C03986>(
        env, guest, kEntry557, gptr<void>(kOutput557));
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    const uint32_t frame = initialSp - 0x30u;
    GA2T_CHECK(read64(frame + 0x00u) == s0);
    GA2T_CHECK(read64(frame + 0x08u) == s1);
    GA2T_CHECK(read64(frame + 0x10u) == s2);
    GA2T_CHECK(read64(frame + 0x18u) == s3);
    GA2T_CHECK(read64(frame + 0x20u) == s4);
    GA2T_CHECK(read64(frame + 0x28u) == ra);
    if (state == 2u)
    {
        GA2T_CHECK(length == 0x50);
        GA2T_CHECK(read32(kOutput557) == 3u && read32(kOutput557 + 4u) == 0x20u);
        GA2T_CHECK(read32(kOutput557 + 0x10u) == 0x56781234u);
        GA2T_CHECK(read32(kOutput557 + 0x14u) == 0xa5a50000u);
        GA2T_CHECK(read32(kOutput557 + 0x20u) == 3u && read32(kOutput557 + 0x24u) == 0x20u);
        GA2T_CHECK(read32(kOutput557 + 0x30u) == 0x56781234u);
        GA2T_CHECK(read32(kOutput557 + 0x34u) == 0xa5a50000u);
        GA2T_CHECK(read32(kOutput557 + 0x40u) == 0x0eu && read32(kOutput557 + 0x44u) == 0x10u);
    }
    else
    {
        GA2T_CHECK(length == 0x20);
        GA2T_CHECK(read32(kOutput557) == 0x0eu && read32(kOutput557 + 4u) == 0x10u);
        GA2T_CHECK(read32(kOutput557 + 0x10u) == 0x0eu && read32(kOutput557 + 0x14u) == 0x10u);
    }
}
}

int runW557C03986()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        runPack557(guest, 2u, true);
        runPack557(guest, 5u, false);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW557C03986);
}
GA2_END_DISC_NS
#endif
