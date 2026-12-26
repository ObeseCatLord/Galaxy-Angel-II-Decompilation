#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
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
constexpr uint32_t kSelf = 0x00c90000u, kActor = 0x00ca0000u, kMeta = 0x00cb0000u;
constexpr uint32_t kSelectedRecord = kMeta + 0x50u;
constexpr uint32_t kNodes = 0x00cc0000u, kTable = 0x00cd0000u, kSlots = 0x00cd1000u, kGeneration = 0x00cd2000u;
constexpr uint32_t kFramework = 0x00ce0000u, kChildren = 0x00ce1000u, kChild = 0x00ce2000u, kVtable = 0x00ce3000u;
constexpr uint32_t kTree = 0x00cf0000u, kHead = 0x00cf1000u, kPool = 0x00a00000u, kPoolBytes = 0x10000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x001f7a40u, kHandleGlobal = 0x2b64c0u, kFrameworkGlobal = 0x2d3be4u;
constexpr uint32_t kCounter = 0x2cdb4cu, kPairs = 0x2cdb50u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x00210fe0u, kHandleGlobal = 0x2d29c0u, kFrameworkGlobal = 0x2f01e4u;
constexpr uint32_t kCounter = 0x2ea17cu, kPairs = 0x2ea180u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x001f94e8u, kHandleGlobal = 0x2b7fc0u, kFrameworkGlobal = 0x2d56e4u;
constexpr uint32_t kCounter = 0x2cf66cu, kPairs = 0x2cf670u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x0021d678u, kHandleGlobal = 0x2e0a40u, kFrameworkGlobal = 0x2fe2e4u;
constexpr uint32_t kCounter = 0x2f827cu, kPairs = 0x2f8280u;
#else
constexpr uint32_t kEntry = 0x00211d40u, kHandleGlobal = 0x2d3a40u, kFrameworkGlobal = 0x2f12a4u;
constexpr uint32_t kCounter = 0x2eb22cu, kPairs = 0x2eb230u;
#endif

void putFloat(uint32_t at, uint32_t bits) { put32(at, bits); }
void seed()
{
    installArena();
    seedHeap(kData_Heap_Default, kPool, kPoolBytes);
    std::memset(mem(kSelf), 0, 0x40u);
    std::memset(mem(kActor), 0, 0x1800u);
    std::memset(mem(kMeta), 0, 0x80u);
    std::memset(mem(kNodes), 0, 2u * 0x60u);
    std::memset(mem(kTable), 0, 0x40u);
    std::memset(mem(kFramework), 0, 0x80u);
    std::memset(mem(kChildren), 0, 0x50u);
    std::memset(mem(kChild), 0, 0x20u);
    std::memset(mem(kVtable), 0, 0x30u);
    std::memset(mem(kTree), 0, 0x100u);
    std::memset(mem(kHead), 0, 0x20u);
    put32(kHandleGlobal, kTable);
    put32(kTable + 4u, kSlots);
    put32(kTable + 8u, kSlots + 4u);
    put32(kTable + 0x14u, kGeneration);
    put32(kGeneration, 1u);
    put32(kSlots, kMeta);
    put32(kSelf + 0x14u, kActor);
    put32(kSelf + 0x24u, 0x00010000u);
    put32(kFrameworkGlobal, kFramework);
    put32(kFramework + 0x24u, kChildren);
    put32(kChildren, kChild);
    put32(kChild, kVtable);
    put16(kVtable + 0x10u, 0u);
    put32(kVtable + 0x14u, stubAddress(0));
    put32(kActor + 0x1614u, kNodes);
    put32(kActor + 0x1618u, kNodes + 2u * 0x60u);
    put32(kActor + 0x1620u, 0u); put32(kActor + 0x1624u, 0u);
    put32(kActor + 0x1628u, 1u); put32(kActor + 0x162cu, 1u);
    put32(kNodes + 0x20u, 0u); put32(kNodes + 0x24u, 1u);
    put32(kNodes + 0x60u + 0x20u, 1u); put32(kNodes + 0x60u + 0x24u, 1u);
    put32(kNodes + 0x2cu, 1u);
    put32(kNodes + 0x30u, kNodes + 0x60u);
    putFloat(kNodes + 0x44u, 0x3f800000u); // edge cost 1
    putFloat(kNodes + 0x10u, 0x3f400000u); putFloat(kNodes + 0x18u, 0x00000000u);
    putFloat(kNodes + 0x70u, 0x3fa00000u); putFloat(kNodes + 0x78u, 0x00000000u);
    putFloat(kSelectedRecord, 0x3f400000u); putFloat(kSelectedRecord + 8u, 0x00000000u); put32(kSelectedRecord + 0x10u, 0u);
    put32(kActor + 0x1640u, kTree);
    put32(kTree + 4u, kHead); put32(kHead + 8u, kHead); put32(kHead + 0xcu, kHead);
    put32(kCounter, 0u);
    stubs().reset();
    stubs().results[0] = {1u, 1u};
}

void exercise(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed();
    invoke<&Game_CollectRoutePair_C03942>(env, guest, kEntry, gptr<void>(kSelf));
    GA2T_CHECK(get32(kCounter) == 1u);
    GA2T_CHECK(get32(kPairs) == 0u);
    GA2T_CHECK(get32(kActor + 0x1744u) == 0u);
    putFloat(kSelectedRecord, 0x3fa00000u);
    put32(kSelectedRecord + 0x10u, 1u);
    invoke<&Game_CollectRoutePair_C03942>(env, guest, kEntry, gptr<void>(kSelf));
    GA2T_CHECK(get32(kCounter) == 0u);
    GA2T_CHECK(get32(kPairs) == 0u && get32(kPairs + 4u) == 1u);
    GA2T_CHECK(get32(kActor + 0x1644u) == 0u);
    GA2T_CHECK(get32(kActor + 0x1648u) == 1u);
    GA2T_CHECK(get32(kActor + 0x1744u) == 2u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u)
    {
        GA2T_CHECK(stubs().seen[0].a0 == kChild && stubs().seen[0].a1 == 0x10u);
        GA2T_CHECK(stubs().seen[1].a0 == kChild && stubs().seen[1].a1 == 0x10u);
    }
    GA2T_CHECK(get32(kSelectedRecord) == 0x3fa00000u && get32(kNodes + 0x10u) == 0x3f400000u);
    GA2T_CHECK(env.preserved());
}

void exerciseBlocked(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed();
    put32(kChildren + 0x40u, 1u);
    invoke<&Game_CollectRoutePair_C03942>(env, guest, kEntry, gptr<void>(kSelf));
    GA2T_CHECK(get32(kCounter) == 0u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(get32(kActor + 0x1744u) == 0u);
    GA2T_CHECK(env.preserved());
}

void exerciseNoRoute(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed();
    invoke<&Game_CollectRoutePair_C03942>(env, guest, kEntry, gptr<void>(kSelf));
    putFloat(kSelectedRecord, 0x3fa00000u);
    put32(kSelectedRecord + 0x10u, 1u);
    put32(kNodes + 0x2cu, 0u);
    invoke<&Game_CollectRoutePair_C03942>(env, guest, kEntry, gptr<void>(kSelf));
    GA2T_CHECK(get32(kCounter) == 0u);
    GA2T_CHECK(get32(kActor + 0x1744u) == 0xffffffffu);
    GA2T_CHECK(env.preserved());
}

void exerciseNoNearbyRecord(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed();
    put32(kActor + 0x1630u, 1u);
    put32(kActor + 0x1634u, 0u);
    put32(kSelectedRecord + 0x10u, 2u);
    invoke<&Game_CollectRoutePair_C03942>(env, guest, kEntry, gptr<void>(kSelf));
    GA2T_CHECK(get32(kCounter) == 0u);
    GA2T_CHECK(get32(kActor + 0x1744u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    GA2T_CHECK(env.preserved());
}
}

int runW450C03942()
{
    const int before = counters().failures;
    exercise(false);
    exercise(true);
    exerciseBlocked(false);
    exerciseBlocked(true);
    exerciseNoRoute(false);
    exerciseNoRoute(true);
    exerciseNoNearbyRecord(false);
    exerciseNoNearbyRecord(true);
    return counters().failures - before;
}
GA2T_REGISTER(runW450C03942);
}
GA2_END_DISC_NS
#endif
