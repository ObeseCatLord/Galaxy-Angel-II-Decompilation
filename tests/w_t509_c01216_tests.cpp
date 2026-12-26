#include "ga2gen.h"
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
using ::ga2::gptr;
constexpr uint32_t kSelf = 0x00c80000u;
constexpr uint32_t kEntries = 0x00c81000u;
constexpr uint32_t kReference = 0x00c82000u;
constexpr uint32_t kAsset = 0x00c82100u;
constexpr uint32_t kScene = 0x00c83000u;
constexpr uint32_t kSceneData = 0x00c84000u;
constexpr uint32_t kIndex = 1u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x00147898u, kSceneSlot = 0x2d3be8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x0014a610u, kSceneSlot = 0x2f01e8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x00148140u, kSceneSlot = 0x2d56e8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x0014b940u, kSceneSlot = 0x2fe2e8u;
#else
constexpr uint32_t kEntry = 0x0014b1d8u, kSceneSlot = 0x2f12a8u;
#endif

uint32_t read32(uint32_t address)
{
    uint32_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}
uint64_t read64(uint32_t address)
{
    uint64_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}

void seedRefreshFixture()
{
    installArena();
    std::memset(mem(kSelf), 0, 0x180u);
    std::memset(mem(kEntries), 0, 0x300u);
    std::memset(mem(kReference), 0, 0x40u);
    std::memset(mem(kAsset), 0, 0x40u);
    std::memset(mem(kScene), 0, 0x40u);
    std::memset(mem(kSceneData), 0, 0x2200u);
    put32(kSceneSlot, kScene);
    put32(kScene + 0x1cu, kSceneData);
#if GA2_FAMILY_IS(A)
    // C06757 resolves entry[index]+0x98 and replaces self+0x1c's +0x28 reference.
    put32(kSelf + 0x3cu, kIndex);
    put32(kSelf + 0x40u, 0u);
    put32(kSelf + 0x64u, kEntries);
    put32(kEntries + kIndex * 0x9cu + 0x98u, kAsset);
    put32(kSelf + 0x1cu, kReference);
#else
    // The B-family refresh resolves the selected row's reference and then clears totals
    // when count is zero; scene/index tables are still set to valid synthetic storage.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selected = 0xdcu, count = 0xe0u, entries = 0x108u, stride = 0xbcu, ref = 0xb8u;
#else
    constexpr uint32_t selected = 0xbcu, count = 0xc0u, entries = 0xe8u;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t stride = 0xa0u, ref = 0x9cu;
#else
    constexpr uint32_t stride = 0xb8u, ref = 0xb4u;
#endif
#endif
    put32(kSelf + selected, kIndex);
    put32(kSelf + count, 0u);
    put32(kSelf + entries, kEntries);
    put32(kEntries + kIndex * stride + ref, kAsset);
    put32(kSelf + 0x20u, kReference);
#endif
}

void runRefresh(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seedRefreshFixture();
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    (void)invoke<&C01216>(env, guest, kEntry, gptr<void>(kSelf));
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(read64(initialSp - 0x10u) == kReturn);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(read32(kReference + 0x28u) == kAsset);
    GA2T_CHECK(read32(kSelf + 0x5cu) == 0u);
#else
    GA2T_CHECK(read32(kReference + 0x28u) == kAsset);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(read32(kSelf + 0xfcu) == 0u);
    GA2T_CHECK(read32(kSelf + 0x100u) == 0u);
#else
    GA2T_CHECK(read32(kSelf + 0xdcu) == 0u);
    GA2T_CHECK(read32(kSelf + 0xe0u) == 0u);
#endif
#endif
    GA2T_CHECK(read32(kAsset + 0x18u) == 1u);
}
}

int runW509C01216()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
        runRefresh(guest);
    return counters().failures - before;
}
GA2T_REGISTER(runW509C01216);
}
GA2_END_DISC_NS
