#include "ga2gen.h"

#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x1fc9f0u, kTable = 0x2e5f88u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x215fa0u, kTable = 0x303718u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x1fe498u, kTable = 0x2e7c28u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x222918u, kTable = 0x311f58u;
#else
constexpr uint32_t kEntry = 0x216d00u, kTable = 0x304b98u;
#endif
constexpr uint32_t kSelf = 0x00c20000u, kRing = 0x00c21000u, kList = 0x00c22000u;

void put32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, sizeof(v)); }
uint32_t get32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), sizeof(v)); return v; }
uint64_t get64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), sizeof(v)); return v; }

void runEmptyResult(bool guest, bool tableHit)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    installArena();
    std::memset(mem(kTable), 0, 0x58u);
    std::memset(mem(kSelf), 0, 0x20u);
    std::memset(mem(kRing), 0, 0x50u);
    std::memset(mem(kList), 0, 0x20u);
    const uint32_t selector = 0x76543210u;
    // Both a table miss and a matching entry selecting 14 reach C03983's zero-size result.
    if (tableHit) { put32(kTable, selector); put32(kTable + 4u, 14u); }
    put32(kSelf + 4u, kRing);
    put32(kRing + 0x20u, kList);
    put32(kRing + 0x28u, 0x00c30000u);
    put32(kRing + 0x2cu, 0x100u);
    put32(kRing + 0x34u, 0x00c30000u);
    put32(kList + 0x10u, kList + 0x10u);
    put32(kList + 0x14u, kList + 0x10u);

    const uint32_t initialSp = get(env.ctx, 29u);
    (void)invoke<&C04037>(env, guest, kEntry, gptr<void>(kSelf), selector);
    GA2T_CHECK(get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    const uint32_t frame = initialSp - 0x80u;
    GA2T_CHECK(get64(frame + 0x60u) == pattern(16u));
    GA2T_CHECK(get64(frame + 0x68u) == pattern(17u));
    GA2T_CHECK(get64(frame + 0x70u) == pattern(18u));
    GA2T_CHECK(get64(frame + 0x78u) == kReturn);
    GA2T_CHECK(get32(kList + 0x18u) == 0u);
    GA2T_CHECK(get32(kRing + 0x38u) == 0u);
}
}

int runW562C04037()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
    {
        runEmptyResult(guest, false);
        runEmptyResult(guest, true);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW562C04037);
}
GA2_END_DISC_NS
#endif
