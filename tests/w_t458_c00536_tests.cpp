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

constexpr uint32_t kPath = 0x00950000u;
constexpr uint32_t kName = 0x00950100u;
constexpr uint32_t kHeader = 0x00950200u;
constexpr uint32_t kEntry = 0x00950300u;
constexpr uint32_t kData = 0x00950400u;
constexpr uint32_t kCallbackObject = 0x00950500u;
constexpr uint32_t kAllocSlots[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kAllocType[5] = {0x002da1f0u, 0x002f6a00u, 0x002dbd70u, 0x00304c80u, 0x002f7b00u};
constexpr uint32_t kAllocName[5] = {0x002da1d8u, 0x002f69e8u, 0x002dbd58u, 0x00304c68u, 0x002f7ae8u};
constexpr uint32_t kReleaseType[5] = {0x002da290u, 0x002f6aa0u, 0x002dbe10u, 0x00304d20u, 0x002f7ba0u};
constexpr uint32_t kPool[5] = {0x002b6690u, 0x002d2b90u, 0x002b8190u, 0x002e0c10u, 0x002d3c10u};
constexpr uint32_t kEntries[5] = {0x0011e4f8u, 0x0011e710u, 0x0011e578u, 0x0011e710u, 0x0011e710u};
constexpr unsigned d = GA2_DISC;
uint64_t seenT0 = 0, seenT1 = 0;
uint32_t swapSlot = 0u, swapObject = 0u;
void capture(unsigned, R5900Context *ctx)
{
    seenT0 = get(*ctx, 8u);
    seenT1 = get(*ctx, 9u);
    if (swapSlot != 0u) {
        store<uint32_t>(swapSlot, swapObject);
        swapSlot = swapObject = 0u;
    }
}

void reset(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    stubs().effect = &capture;
    seenT0 = seenT1 = 0;
    swapSlot = swapObject = 0u;
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memcpy(mem(kPath), "folder/file.bin", 16u);
    std::memcpy(mem(kName), "folder/file.bin", 16u);
    put32(kData_NamedTables + 4u, kHeader);
    put32(kData_NamedTables + 8u, kEntry);
    put32(kData_NamedTables + 0xcu, kData);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader + 4u, 1u);
    put32(kEntry, kName);
    put32(kEntry + 4u, 0u);
    put32(kEntry + 8u, 65u);
    put32(kEntry + 0xcu, 0u);
    put32(kAllocSlots[d], kCallbackObject);
    put32(kCallbackObject, 0x00950600u);
    put32(kCallbackObject + 4u, stubAddress(0));
    put32(kCallbackObject + 8u, stubAddress(1));
    stubs().results[0] = {0u};
}

void allocatorFailure(Env &env, bool guest)
{
    reset(env);
    const auto result = invoke<&C00536>(env, guest, kEntries[d], gptr<const char>(kPath),
                                        0x8899aabbccddeeffull, 0x12345678u, 0x76543210u, 0xfedcba98u);
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        const auto &s = stubs().seen[0];
        GA2T_CHECK(s.a0 == 0x00950600u && s.a1 == 128u && s.a2 == 0x40u);
        GA2T_CHECK(s.a3 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kAllocType[d]))));
        GA2T_CHECK(seenT0 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kAllocName[d]))) && seenT1 == 0xdeu);
        const uint32_t nativeSp = static_cast<uint32_t>(s.sp) + (s.ra == 0x10u ? kCalloutGap : 0u);
        GA2T_CHECK(nativeSp == kStack - 0x140u);
        GA2T_CHECK(get64(nativeSp + 0x100u) == pattern(16u));
        GA2T_CHECK(get64(nativeSp + 0x108u) == pattern(17u));
        GA2T_CHECK(get64(nativeSp + 0x110u) == pattern(18u));
        GA2T_CHECK(get64(nativeSp + 0x118u) == pattern(19u));
        GA2T_CHECK(get64(nativeSp + 0x120u) == pattern(20u));
        GA2T_CHECK(get64(nativeSp + 0x128u) == pattern(21u));
        GA2T_CHECK(get64(nativeSp + 0x130u) == pattern(22u));
        GA2T_CHECK(get64(nativeSp + 0x138u) == kReturn);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(nativeSp)), "folder/") == 0);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(nativeSp + 0x80u)), ".bin") == 0);
    }
    GA2T_CHECK(env.preserved());
}

void readThenRelease(Env &env, bool guest)
{
    reset(env);
    constexpr uint32_t owner = 0x00950700u;
    constexpr uint32_t replacement = 0x00950800u;
    std::memset(mem(kData), 0, 65u);
    put32(kPool[d] + 0xcu, 0u);
    put32(kPool[d] + 0x10u, 0u);
    put32(replacement, 0x00950900u);
    put32(replacement + 8u, stubAddress(1));
    swapSlot = kAllocSlots[d];
    swapObject = replacement;
    stubs().results[0] = {owner};
    const auto result = invoke<&C00536>(env, guest, kEntries[d], gptr<const char>(kPath),
                                        0x1122334455667788ull, 0x10203040u, 0x50607080u, 0x90a0b0c0u);
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(std::memcmp(mem(owner), mem(kData), 65u) == 0);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u) {
        const auto &allocate = stubs().seen[0];
        const auto &release = stubs().seen[1];
        GA2T_CHECK(allocate.stub == 0u && allocate.a1 == 128u);
        GA2T_CHECK(release.stub == 1u && release.a0 == 0x00950900u);
        GA2T_CHECK(release.a1 == owner && release.a2 == kReleaseType[d] && release.a3 == 0x4dau);
    }
    GA2T_CHECK(env.preserved());
}

void rejectedBeforeAllocation(Env &env, bool guest, const char *path, size_t n)
{
    reset(env);
    std::memcpy(mem(kPath), path, n);
    const auto result = invoke<&C00536>(env, guest, kEntries[d], gptr<const char>(kPath), 1u, 2u, 3u, 4u);
    GA2T_CHECK(result == 0u && stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}
}

int runW458C00536()
{
    const int before=::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return ::ga2test::counters().failures-before;
    allocatorFailure(env, false);
    allocatorFailure(env, true);
    readThenRelease(env, false);
    readThenRelease(env, true);
    rejectedBeforeAllocation(env, false, "folder/", 8u);
    rejectedBeforeAllocation(env, true, "folder/", 8u);
    char longExtension[180] = "folder/file.";
    std::memset(longExtension + 12u, 'x', 140u);
    longExtension[152] = '\0';
    rejectedBeforeAllocation(env, false, longExtension, 153u);
    rejectedBeforeAllocation(env, true, longExtension, 153u);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW458C00536);
}
}
