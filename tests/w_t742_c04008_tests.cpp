#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::t115test;
using ::ga2::gptr;

namespace
{
constexpr uint32_t kFramework = 0x00900000u;
constexpr uint32_t kInput = 0x00910000u;
constexpr uint32_t kChild = 0x00920000u;
constexpr uint32_t kVtable = 0x00930000u;
constexpr uint32_t kIndexTable = 0x00940000u;
constexpr uint32_t kSelf = 0x00950000u;
constexpr uint32_t kList = 0x00960000u;
constexpr uint32_t kCount = 2u;
constexpr uint32_t kCursor[] = {0x2cdb7cu, 0x2ea1acu, 0x2cf69cu, 0x2f82acu, 0x2eb25cu};
constexpr uint32_t kFrameworkSlot[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kTextA[] = {0x2b6610u, 0x2d2b10u, 0x2b8110u, 0x2e0b90u, 0x2d3b90u};
constexpr uint32_t kTextB[] = {0x2b6614u, 0x2d2b14u, 0x2b8114u, 0x2e0b94u, 0x2d3b94u};
constexpr uint32_t kEntries[] = {0x1fbcc8u, 0x215278u, 0x1fd770u, 0x221bf0u, 0x215fd8u};

void setupFramework()
{
    put32(kFrameworkSlot[GA2_DISC], kFramework);
    put32(kFramework + 0x24u, kInput);
    put32(kInput + 0x48u, kIndexTable);
    put32(kIndexTable + 4u, 1u);
    put32(kIndexTable + 8u, 1u);
    put32(kInput + 0x40u, 0u);
    put32(kInput + 0x4cu, 1u);
    put32(kInput, kChild);
    vtableSlot(kChild, kVtable, 0x08u, 0, stubAddress(0));
    vtableSlot(kChild, kVtable, 0x10u, 0, stubAddress(2));
    vtableSlot(kChild, kVtable, 0x20u, 0, stubAddress(1));
    put32(kSelf + 4u, kList);
    put32(kList + 0x10u, kList + 0x10u);
    put32(kList + 0x14u, kList + 0x10u);
    put32(kList + 0x18u, kCount);
    put32(kTextA[GA2_DISC], 1u);
    put32(kTextB[GA2_DISC], 2u);
}

void frameOk()
{
    GA2T_CHECK(get64(kStack - 0x40u + 0x00u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x40u + 0x08u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x40u + 0x10u) == pattern(18u));
    GA2T_CHECK(get64(kStack - 0x40u + 0x18u) == pattern(19u));
    GA2T_CHECK(get64(kStack - 0x40u + 0x20u) == pattern(20u));
    GA2T_CHECK(get64(kStack - 0x40u + 0x28u) == pattern(21u));
    GA2T_CHECK(get64(kStack - 0x40u + 0x30u) == kReturn);
}

void earlyNoInput(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    setupFramework();
    // No child means C00346 reports false and C04008 returns before list navigation.
    put32(kInput, 0u);
    put32(kCursor[GA2_DISC], 9u);
    const uint32_t result = static_cast<uint32_t>(invoke<&C04008>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf)));
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(get32(kCursor[GA2_DISC]) == 9u);
    GA2T_CHECK(stubs().seen.empty());
    frameOk();
    GA2T_CHECK(env.preserved());
}

void activeNoSelection(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    setupFramework();
    put32(kSelf + 0x0cu, 0u);
    stubs().results[0] = {1u}; // slot 8: there is an active input child
    stubs().results[1] = {0u, 0u}; // indexed next and previous controls are idle
    stubs().results[2] = {0u}; // final slot-0x10 control is idle
    const uint32_t result = static_cast<uint32_t>(invoke<&C04008>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf)));
    GA2T_CHECK(result == 1u);
    GA2T_CHECK(get32(kCursor[GA2_DISC]) == kCount - 1u);
    GA2T_CHECK(get32(kSelf + 0x0cu) == 0u);
    GA2T_CHECK(stubs().seen.size() == 4u);
    if (stubs().seen.size() == 4u)
    {
        GA2T_CHECK(stubs().seen[0].stub == 0u);
        GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a1 == 1u);
        GA2T_CHECK(stubs().seen[2].stub == 1u && stubs().seen[2].a1 == 1u);
        GA2T_CHECK(stubs().seen[3].stub == 2u && stubs().seen[3].a1 == 0x40u);
    }
    frameOk();
    GA2T_CHECK(env.preserved());
}

void nextToEmptyList(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    setupFramework();
    put32(kSelf + 0x0cu, 1u);
    put32(kCursor[GA2_DISC], 0u);
    stubs().results[0] = {1u};
    stubs().results[1] = {1u, 0u};
    stubs().results[2] = {0u};
    const uint32_t result = static_cast<uint32_t>(invoke<&C04008>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf)));
    GA2T_CHECK(result == 1u);
    GA2T_CHECK(get32(kCursor[GA2_DISC]) == 1u);
    GA2T_CHECK(get32(kSelf + 0x0cu) == 1u);
    // The forward branch skips the previous-button probe.
    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() == 3u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u);
        GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a1 == 1u);
        GA2T_CHECK(stubs().seen[2].stub == 2u && stubs().seen[2].a1 == 0x40u);
    }
    frameOk();
    GA2T_CHECK(env.preserved());
}

void zeroCount(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    setupFramework();
    put32(kList + 0x18u, 0u);
    put32(kSelf + 0x0cu, 0u);
    put32(kCursor[GA2_DISC], 7u);
    stubs().results[0] = {1u}; // Active input child.
    stubs().results[2] = {0u}; // Final slot-0x10 control is idle.

    const uint32_t result = static_cast<uint32_t>(invoke<&C04008>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf)));
    GA2T_CHECK(result == 1u);
    // The native listing initializes the cursor to count - 1, then skips both navigation probes.
    GA2T_CHECK(get32(kCursor[GA2_DISC]) == 0xffffffffu);
    GA2T_CHECK(get32(kSelf + 0x0cu) == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u)
    {
        GA2T_CHECK(stubs().seen[0].stub == 0u);
        GA2T_CHECK(stubs().seen[1].stub == 2u && stubs().seen[1].a1 == 0x40u);
    }
    frameOk();
    GA2T_CHECK(env.preserved());
}
}

int runW742C04008()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
    {
        earlyNoInput(guest);
        activeNoSelection(guest);
        nextToEmptyList(guest);
        zeroCount(guest);
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW742C04008);
}
GA2_END_DISC_NS
