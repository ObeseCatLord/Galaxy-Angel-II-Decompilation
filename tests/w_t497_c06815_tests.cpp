#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t15.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x00164bc0u, kSceneSlot = 0x2d3be8u, kMapWords = 0x2dff48u;
constexpr uint32_t kKeyedRecords = 0x2cca70u, kSceneChildOffset = 0x5c54u;
#else
constexpr uint32_t kEntry = 0x00166660u, kSceneSlot = 0x2d56e8u, kMapWords = 0x2e1be8u;
constexpr uint32_t kKeyedRecords = 0x2ce590u, kSceneChildOffset = 0x5c5cu;
#endif
constexpr uint32_t kScene = 0x00900000u, kChild = 0x00910000u;
constexpr uint32_t kManager = 0x00920000u, kKeyRecords = 0x00921000u;
constexpr uint32_t kEntries = 0x00922000u, kRange = 0x00923000u;
constexpr uint32_t kIndex = 2u;

void runCase(bool guest, int64_t index, uint32_t mapSelection)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;

    clearArena();
    env.prepare();
    put32(kSceneSlot, kScene);
    put32(kScene + 0x1cu, kChild);
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(kChild + kSceneChildOffset, 0xabcdefu);
    put32(kMapWords + static_cast<uint32_t>(kIndex) * 4u, 3u);

    // The fixed global contains a pointer to the keyed-record object. Its +4/+8
    // delimit the 0x14-byte vector; each key record stores begin/end at +8/+0xc.
    put32(kKeyedRecords, kManager);
    put32(kManager + 4u, kKeyRecords);
    put32(kManager + 8u, kKeyRecords + 0x14u);
    put32(kKeyRecords, kIndex);
    put32(kKeyRecords + 8u, kEntries);
    put32(kKeyRecords + 0x0cu, kEntries + 0x18u);
    put32(kRange + 4u, 0x13572468u); // no matching ring item
    put32(kEntries + 0x0cu, kRange);
    put32(kEntries + 0x10u, kRange + 0x20u);
    mem(kRange + 0x0du)[0] = 1u; // the selected range record contributes one item
    mem(kRange + 0x0eu)[0] = 0u; // threshold for selection zero
    put32(kManager + 0xbcu + 0x84u, 0xffffffffu);
    for (uint32_t i = 0; i < 6u; ++i)
        put32(kData_Table6_2e0260 + i * 4u, i == 0u ? 0u : (i < 4u ? 1u : 2u));
    put32(kChild + kSceneChildOffset + 12u, mapSelection);

    stubs().reset();
    const uint64_t s0 = get(env.ctx, 16u), s1 = get(env.ctx, 17u), s2 = get(env.ctx, 18u), s3 = get(env.ctx, 19u);
    const uint64_t entryRa = get(env.ctx, 31u);
    const int32_t result = invoke<&Game_CountSceneMapKeyEntries_C06815>(
        env, guest, kEntry, gptr<void>(0x00930000u), index, int64_t(0));

    const uint32_t indexWord = static_cast<uint32_t>(index);
    const bool mapIndexValid = index >= 0 && indexWord - 1u < 5u;
    const uint32_t selection = mapIndexValid ? mapSelection : 0u;
    const int32_t expected = static_cast<int32_t>(index) == static_cast<int32_t>(kIndex) && selection < 6u ? 1 : 0;
    GA2T_CHECK(result == expected);
    GA2T_CHECK(get(env.ctx, 29u) == kStack);
    GA2T_CHECK(env.preserved());
    const uint32_t frame = kStack - 0x30u;
    // C06815 releases its frame before the tail jump. A selected range
    // reuses those slots for the first index, end index and sum.
    if (expected == 1) {
        GA2T_CHECK(get32(frame) == 0u && get32(frame + 4u) == 1u);
        GA2T_CHECK(get32(frame + 8u) == 1u && get32(frame + 12u) == static_cast<uint32_t>(s1 >> 32u));
        GA2T_CHECK(mem(kRange + 0x0fu)[0] == 0u);
    } else {
        GA2T_CHECK(get64(frame) == s0);
        GA2T_CHECK(get64(frame + 8u) == s1);
    }
    GA2T_CHECK(get64(frame + 0x10u) == s2);
    GA2T_CHECK(get64(frame + 0x18u) == s3);
    GA2T_CHECK(get64(frame + 0x20u) == entryRa);
    GA2T_CHECK(stubs().seen.empty());
}
}

int runW497C06815()
{
    const int before = counters().failures;
    for (const bool guest : {false, true})
    {
        runCase(guest, -1, 0u);
        runCase(guest, 0, 0u);
        runCase(guest, 2, 0u);
        runCase(guest, 2, 6u);
        runCase(guest, 6, 0u);
        runCase(guest, 0x100000002ll, 0u);
        runCase(guest, 0x100000002ll, 6u);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW497C06815);
}
GA2_END_DISC_NS
#endif
