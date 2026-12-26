#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
using ::ga2::store;

constexpr uint32_t kList = 0x00960000u;
constexpr uint32_t kOldA = 0x00960100u;
constexpr uint32_t kOldB = 0x00960180u;
constexpr uint32_t kOwner = 0x00950700u;
constexpr uint32_t kArray = 0x00950900u;
constexpr uint32_t kPath = 0x00950000u;
constexpr uint32_t kName = 0x00950100u;
constexpr uint32_t kHeader = 0x00950200u;
constexpr uint32_t kEntry = 0x00950300u;
constexpr uint32_t kData = 0x00950400u;
constexpr uint32_t kCallbackObject = 0x00950500u;
constexpr uint32_t kNodeMemory = 0x00951000u;
constexpr uint32_t kAllocatorSlots[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kNodePools[5] = {0x002b6690u, 0x002d2b90u, 0x002b8190u, 0x002e0c10u, 0x002d3c10u};
constexpr uint32_t kEntries[5] = {0x0011e8d8u, 0x0011eaf0u, 0x0011e958u, 0x0011eaf0u, 0x0011eaf0u};
constexpr uint32_t kAfterC00536[5] = {0x0011e914u, 0x0011eb2cu, 0x0011e994u, 0x0011eb2cu, 0x0011eb2cu};
constexpr uint32_t kAllocatorTypes[5] = {0x002da1f0u, 0x002f6a00u, 0x002dbd70u, 0x00304c80u, 0x002f7b00u};
constexpr uint32_t kStack = 0x01fc0000u;
constexpr unsigned d = GA2_DISC;

void reset(Env &env, bool success)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memcpy(mem(kPath), "folder/file.bin", 16u);
    std::memcpy(mem(kName), "folder/file.bin", 16u);
    put32(kData_NamedTables + 4u, kHeader);
    put32(kData_NamedTables + 8u, kEntry);
    put32(kData_NamedTables + 0x0cu, kData);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader + 4u, 1u);
    put32(kEntry, kName);
    put32(kEntry + 4u, 0u);
    put32(kEntry + 8u, 65u);
    put32(kEntry + 0x0cu, 0u);
    put32(kAllocatorSlots[d], kCallbackObject);
    put32(kCallbackObject, 0x00950600u);
    put32(kCallbackObject + 4u, stubAddress(0));
    put32(kCallbackObject + 8u, stubAddress(1));
    std::memset(mem(kData), 0, 65u);
    if (success)
    {
        AxlFixedMemPool_Init(gptr<void>(kNodePools[d]), kNodeMemory, 0x80u, 0x80u);
        stubs().results[0] = {kOwner, kArray};
    }
    else
        stubs().results[0] = {0u};
    put32(kList, kList);
    put32(kList + 4u, kList);
}

void linkOld(uint32_t node, uint32_t prev, uint32_t next, uint32_t key)
{
    put32(node, next);
    put32(node + 4u, prev);
    put32(node + 0x0cu, key);
}

void failedAllocator(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset(env, false);
    const auto result = invoke<&C00539>(env, guest, kEntries[d], gptr<void>(kList), gptr<const char>(kPath),
                                        static_cast<uint64_t>(kName), 0u, 17u);
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(get32(kList) == kList && get32(kList + 4u) == kList);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        const auto &call = stubs().seen[0];
        const uint32_t nativeSp = static_cast<uint32_t>(call.sp) + (call.ra == 0x10u ? kCalloutGap : 0u);
        GA2T_CHECK(nativeSp == kStack - 0x170u);
        GA2T_CHECK(get64(nativeSp + 0x138u) == kAfterC00536[d]);
        GA2T_CHECK(call.a0 == 0x00950600u && call.a1 == 128u && call.a2 == 0x40u);
        GA2T_CHECK(call.a3 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kAllocatorTypes[d]))));
    }
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(env.preserved());
}

void inserted(bool guest, uint32_t oldKey, uint32_t newKey, bool startCg)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset(env, true);
    uint32_t expectedNode = kNodeMemory;
    if (oldKey != 0xffffffffu)
    {
        linkOld(kOldA, kList, kList, oldKey);
        put32(kList, kOldA);
        put32(kList + 4u, kOldA);
    }
    const auto result = invoke<&C00539>(env, guest, kEntries[d], gptr<void>(kList), gptr<const char>(kPath),
                                        static_cast<uint64_t>(kName), startCg ? 1u : 0u, newKey);
    GA2T_CHECK(result == expectedNode);
    GA2T_CHECK(get32(expectedNode + 0x0cu) == newKey);
    if (oldKey == 0xffffffffu || newKey < oldKey)
    {
        GA2T_CHECK(get32(kList) == expectedNode && get32(expectedNode) == (oldKey == 0xffffffffu ? kList : kOldA));
        GA2T_CHECK(get32(expectedNode + 4u) == kList && get32(kList + 4u) == (oldKey == 0xffffffffu ? expectedNode : kOldA));
    }
    else
    {
        GA2T_CHECK(get32(kList) == kOldA && get32(kOldA) == expectedNode);
        GA2T_CHECK(get32(expectedNode) == kList && get32(expectedNode + 4u) == kOldA);
        GA2T_CHECK(get32(kList + 4u) == expectedNode);
    }
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (!stubs().seen.empty())
    {
        const auto &allocate = stubs().seen[0];
        const uint32_t nativeSp = static_cast<uint32_t>(allocate.sp) + (allocate.ra == 0x10u ? kCalloutGap : 0u);
        GA2T_CHECK(nativeSp == kStack - 0x170u);
        GA2T_CHECK(get64(nativeSp + 0x138u) == kAfterC00536[d]);
    }
    GA2T_CHECK(get32(expectedNode + 8u) == 4u);
    GA2T_CHECK(get32(expectedNode + 0x10u) == (startCg ? 0x60000f01u : 0x40000000u));
    if (startCg) GA2T_CHECK(get32(expectedNode + 0x30u) == 0u && get32(expectedNode + 0x34u) == 0u);
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(::t115test::get(env.ctx, 31u) == kReturn);
    GA2T_CHECK(env.preserved());
}

void insertionAfterCalleeMutation()
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset(env, true);
    // The allocator callback installs a list head while C00536 is running. C00539 must reload it afterward.
    stubs().effect = [](unsigned stub, R5900Context *) {
        if (stub == 0u && stubs().served[0] == 0u)
        {
            linkOld(kOldA, kList, kList, 20u);
            put32(kList, kOldA);
            put32(kList + 4u, kOldA);
        }
    };
    const auto result = invoke<&C00539>(env, true, kEntries[d], gptr<void>(kList), gptr<const char>(kPath),
                                        static_cast<uint64_t>(kName), 0u, 10u);
    GA2T_CHECK(result == kNodeMemory);
    GA2T_CHECK(get32(kList) == kNodeMemory && get32(kNodeMemory) == kOldA);
    GA2T_CHECK(get32(kNodeMemory + 4u) == kList && get32(kOldA + 4u) == kNodeMemory);
    GA2T_CHECK(env.preserved());
}

void insertedBetweenNodes()
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset(env, true);
    linkOld(kOldA, kList, kOldB, 10u);
    linkOld(kOldB, kOldA, kList, 30u);
    put32(kList, kOldA);
    put32(kList + 4u, kOldB);
    const auto result = invoke<&C00539>(env, true, kEntries[d], gptr<void>(kList), gptr<const char>(kPath),
                                        static_cast<uint64_t>(kName), 0u, 20u);
    GA2T_CHECK(result == kNodeMemory);
    GA2T_CHECK(get32(kList) == kOldA && get32(kOldA) == kNodeMemory);
    GA2T_CHECK(get32(kNodeMemory) == kOldB && get32(kNodeMemory + 4u) == kOldA);
    GA2T_CHECK(get32(kOldB + 4u) == kNodeMemory && get32(kList + 4u) == kOldB);
    GA2T_CHECK(env.preserved());
}
}

int runW507C00539()
{
    const int before = ::ga2test::counters().failures;
    failedAllocator(false);
    failedAllocator(true);
    inserted(false, 0xffffffffu, 17u, false);
    inserted(true, 0xffffffffu, 17u, true);
    inserted(false, 17u, 17u, false); // equal keys are inserted after the existing node
    inserted(true, 20u, 10u, false);
    insertedBetweenNodes();
    insertionAfterCalleeMutation();
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW507C00539);
}
GA2_END_DISC_NS
