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

constexpr uint32_t kTimer = 0x00c80000u;
constexpr uint32_t kSelf = 0x00c90000u, kOwner = 0x00ca0000u, kTable = 0x00cb0000u;
constexpr uint32_t kSlots = 0x00cb1000u, kGenerations = 0x00cb2000u, kSelected = 0x00cc0000u, kNode = 0x00cd0000u;
constexpr uint32_t kRootObject = 0x00ce0000u, kRootChildren = 0x00ce1000u, kCopyObject = 0x00ce2000u;
constexpr uint32_t kEndChild = 0x00ce3000u, kEndVtable = 0x00ce4000u, kFramework = 0x00ce5000u;
constexpr uint32_t kCgManager = 0x00cf0000u, kCgFirst = 0x00cf1000u, kCgSecond = 0x00cf2000u, kTextObject = 0x00cf3000u;
constexpr uint32_t kPool = 0x00d00000u;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x001f6760u, kHandlesGlobal = 0x2b64c0u, kInterfaceGlobal = 0x2d481cu;
constexpr uint32_t kRootGlobal = 0x2b6640u, kCompareA = 0x2b6610u, kCompareB = 0x2b6614u;
constexpr uint32_t kFrameworkGlobal = 0x2d3be4u, kXYGlobal = 0x2cdb44u;
constexpr uint32_t kActiveOff = 0x10cu, kPairOff = 0x90u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x0020fc50u, kHandlesGlobal = 0x2d29c0u, kInterfaceGlobal = 0x2f0e60u;
constexpr uint32_t kRootGlobal = 0x2d2b40u, kCompareA = 0x2d2b10u, kCompareB = 0x2d2b14u;
constexpr uint32_t kFrameworkGlobal = 0x2f01e4u, kXYGlobal = 0x2ea174u;
constexpr uint32_t kActiveOff = 0x364u, kPairOff = 0x16cu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x001f8218u, kHandlesGlobal = 0x2b7fc0u, kInterfaceGlobal = 0x2d631cu;
constexpr uint32_t kRootGlobal = 0x2b8140u, kCompareA = 0x2b8170u, kCompareB = 0x2b8174u;
constexpr uint32_t kFrameworkGlobal = 0x2d56e4u, kXYGlobal = 0x2cf664u;
constexpr uint32_t kActiveOff = 0x10cu, kPairOff = 0x90u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x0021c278u, kHandlesGlobal = 0x2e0a40u, kInterfaceGlobal = 0x2feff0u;
constexpr uint32_t kRootGlobal = 0x2e0bc0u, kCompareA = 0x2e0b90u, kCompareB = 0x2e0b94u;
constexpr uint32_t kFrameworkGlobal = 0x2fe2e4u, kXYGlobal = 0x2f8274u;
constexpr uint32_t kActiveOff = 0x364u, kPairOff = 0x16cu;
#else
constexpr uint32_t kEntry = 0x002109b0u, kHandlesGlobal = 0x2d3a40u, kInterfaceGlobal = 0x2f1f20u;
constexpr uint32_t kRootGlobal = 0x2d3bc0u, kCompareA = 0x2d3b90u, kCompareB = 0x2d3b94u;
constexpr uint32_t kFrameworkGlobal = 0x2f12a4u, kXYGlobal = 0x2eb224u;
constexpr uint32_t kActiveOff = 0x364u, kPairOff = 0x16cu;
#endif

void seed(bool selected)
{
    installArena();
    std::memset(mem(kSelf), 0, 0x100u);
    std::memset(mem(kOwner), 0, 0x80u);
    std::memset(mem(kTable), 0, 0x40u);
    std::memset(mem(kSlots), 0, 0x20u);
    std::memset(mem(kGenerations), 0, 0x20u);
    std::memset(mem(kSelected), 0, 0x500u);
    std::memset(mem(kNode), 0, 0x100u);
    std::memset(mem(kRootObject), 0, 0x40u);
    std::memset(mem(kRootChildren), 0, 0x40u);
    std::memset(mem(kCopyObject), 0, 0x140u);
    std::memset(mem(kEndChild), 0, 0x100u);
    std::memset(mem(kEndVtable), 0, 0x40u);
    std::memset(mem(kFramework), 0, 0x100u);
    std::memset(mem(kCgManager), 0, 0x40u);
    std::memset(mem(kCgFirst), 0, 0x100u);
    std::memset(mem(kCgSecond), 0, 0x100u);
    std::memset(mem(kTextObject), 0, 0x80u);

    put32(kHandlesGlobal, kTable);
    put32(kTable + 4u, kSlots);
    put32(kTable + 8u, kSlots + 8u);
    put32(kTable + 0x14u, kGenerations);
    put32(kGenerations, 1u); put32(kGenerations + 4u, 1u);
    put32(kSlots, kSelected); put32(kSlots + 4u, kNode);
    put32(kInterfaceGlobal, 0x00d10000u);
    std::memset(mem(0x00d10000u), 0, 0x80u);
    put32(0x00d10000u + 0x1cu, selected ? 0x00010000u : 0u);
    put32(kSelf + 0x10u, kOwner);
    put32(kSelf + 0x28u, 0x00010001u);
    put32(kSelf + 0x68u, 1u);

    put32(kRootGlobal, kRootObject);
    put32(kRootObject + 0x0cu, kRootChildren);
    put32(kRootChildren, kEndChild);
    put32(kRootChildren + 0x0cu, kCopyObject);
    put32(kEndChild + 0xc8u, kEndVtable);
    put32(kCopyObject + 0xc8u, kEndVtable);
    put16(kEndVtable + 0x10u, 0u);
    put32(kEndVtable + 0x14u, stubAddress(0));
    put32(kEndChild + 0x124u, 0u);
    put32(kCompareA, 7u); put32(kCompareB, 7u);
    put32(kFrameworkGlobal, kFramework);
    // C03938 reads both of these offsets on different families; identical dimensions keep the fixture portable.
    put32(kFramework + 0xb4u, 2u); put32(kFramework + 0xb8u, 2u); put32(kFramework + 0xbcu, 4u);
    put32(kRootGlobal, kRootObject);
    put32(kSelf + 8u, kCgManager);
    put32(kSelf + 0x6cu, kCgFirst); put32(kSelf + 0x70u, kCgSecond);
    put32(kCgFirst + 8u, 0u); put32(kCgSecond + 8u, 0u);
    put32(kXYGlobal, 0x3f800000u); put32(kXYGlobal + 4u, 0x3f800000u);
    put32(kCopyObject + 0x110u, 0xc1d00000u); // -26.0f
    put32(kCopyObject + 0x114u, 0xc1200000u); // -10.0f
    put32(kTextObject + 0x14u, 0u); // real formatter returns after its enable test
    put32(kTextObject, 0u);
    put32(kSelected + 0x50u, 1u);
    put32(kSelected + 0x54u, 0x77u);
    put32(kSelected + kActiveOff + 4u, 1u);
    put32(kSelected + kPairOff, 1u);
    put32(kNode + 0x74u, 0x77u);
    put32(kNode + 0x78u, 1u);
    put32(kSelf + 0x18u, kTimer);
    put32(kSelf + 0x20u, 0x12345678u);
    put32(kTimer, 0u);
    put32(kTimer + 4u, 0u);
    put32(kTimer + 8u, 0x3e800000u);
    put32(kTimer + 0xcu, 0x3f800000u);
    put32(kHandlesGlobal, kTable);
    stubs().reset();
}

void runCase(bool guest, bool selected)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed(selected);
    invoke<&Game_UpdateRamblingScene_C03935>(env, guest, kEntry, gptr<void>(kSelf), 0.25f);

    GA2T_CHECK(get32(kTimer + 8u) == 0x3f000000u);
    GA2T_CHECK(get32(kTimer) == 0u && get32(kSelf + 0x18u) == kTimer);
    GA2T_CHECK(get32(kSelf + 0x20u) == 0x12345678u);
    GA2T_CHECK(get32(kCgFirst + 0x38u) == 0x80ffffffu);
    GA2T_CHECK(get32(kCgSecond + 0x38u) == 0x80ffffffu);
    GA2T_CHECK(get32(kCgFirst + 0x60u) == 0x3f800000u);
    GA2T_CHECK(get32(kCgSecond + 0x60u) == 0x3f800000u);
    // Unit scale leaves a zero displacement. C03938 negates the vertical result.
    GA2T_CHECK(get32(kCgFirst + 0x3cu) == 0u && get32(kCgFirst + 0x40u) == 0x80000000u);
    GA2T_CHECK(get32(kCgSecond + 0x3cu) == 0u && get32(kCgSecond + 0x40u) == 0x80000000u);
    GA2T_CHECK(get32(kRootChildren + 0x18u) == 0xffffffffu);
    GA2T_CHECK(get32(kSelected + kPairOff) == 1u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u)
    {
        GA2T_CHECK(stubs().seen[0].a0 == kEndChild);
        GA2T_CHECK(stubs().seen[1].a0 == kCopyObject && stubs().seen[1].f12 == 0x3e800000u);
        GA2T_CHECK(stubs().seen[0].f12 == 0x3e800000u);
        GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].frame[4]) == 0x3e800000u);
    }
    GA2T_CHECK(env.preserved());
}
}

int runW437C03935()
{
    const int before = counters().failures;
    runCase(false, false);
    runCase(true, false);
    runCase(false, true);
    runCase(true, true);
    return counters().failures - before;
}
GA2T_REGISTER(runW437C03935);
}
GA2_END_DISC_NS
#endif
