#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kEntry1419[]{0x155ca0u, 0x159c10u, 0x156598u, 0x15bbd8u, 0x15aa80u};
constexpr uint32_t kFrameworkSlot1419[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kTypeTable1419[]{0x2deb80u, 0x2fb6d0u, 0x2e0730u, 0x309ac0u, 0x2fcaf0u};
constexpr int32_t kLastIndex1419[]{4, 14, 4, 6, 14};
constexpr uint32_t kVtableOffset1419[]{0x8b48u, 0x9d94u, 0x8b50u, 0xaea8u, 0x9d98u};
constexpr uint32_t kFramework = 0x00900000u;
constexpr uint32_t kScene = 0x00910000u;
constexpr uint32_t kVtable = 0x00920000u;
constexpr uint32_t kHeapBlock = 0x00a00000u;
constexpr uint32_t kTargetType = 0xdeadbeefu;

#if GA2_FAMILY_IS(A)
constexpr uint32_t kTextureBlockOffset1419 = 0xa8u;
constexpr uint32_t kTextureSizeOffset1419 = 0xacu;
constexpr uint32_t kEmbeddedHeapOffset1419 = 0x38u;
#else
constexpr uint32_t kTextureBlockOffset1419 = 0xacu;
constexpr uint32_t kTextureSizeOffset1419 = 0xb0u;
constexpr uint32_t kEmbeddedHeapOffset1419 = 0x3cu;
#endif

void setup1419(Env &env, bool matchingEntries)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();

    const uint32_t frameworkSlot = kFrameworkSlot1419[GA2_DISC];
    const uint32_t sceneSlot = frameworkSlot + 4u;
    const uint32_t entries = static_cast<uint32_t>(kLastIndex1419[GA2_DISC] + 1);
    const uint32_t matchValue = matchingEntries ? kTargetType : 0xabcdef01u;
    put32(frameworkSlot, kFramework);
    put32(sceneSlot, kScene);
    put32(kFramework + kTextureBlockOffset1419, 0u);
    put32(kFramework + kTextureSizeOffset1419, 0u);
    put32(kScene + 0x1cu, kVtable);
    put32(kVtable + kVtableOffset1419[GA2_DISC], matchValue);

    for (uint32_t i = 0; i < entries; ++i)
    {
        uint32_t type = 0x10000000u + i;
        uint32_t size = 0x3000u + i * 0x100u;
        if (matchingEntries && i == 1u)
        {
            type = kTargetType;
            size = 0x2000u;
        }
        if (matchingEntries && i == entries - 1u)
        {
            type = kTargetType;
            size = 0x1000u;
        }
        put32(kTypeTable1419[GA2_DISC] + i * 8u, type);
        put32(kTypeTable1419[GA2_DISC] + i * 8u + 4u, size);
    }

    std::memset(mem(kData_BlockTable_7f96e8), 0, 0x2040u);
    seedHeap(kData_Heap_t173, kHeapBlock, 0x700000u);
}

void earlyReturn(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kFrameworkSlot1419[GA2_DISC], kFramework);
    put32(kFramework + kTextureSizeOffset1419, 0x600000u);
    put32(kFramework + kTextureBlockOffset1419, 0x12340000u);
    put32(kFrameworkSlot1419[GA2_DISC] + 4u, 0u);

    invoke<&CScene_SlgNowLoading_vfn_6>(env, guest, kEntry1419[GA2_DISC]);
    GA2T_CHECK(get32(kFramework + kTextureSizeOffset1419) == 0x600000u);
    GA2T_CHECK(get32(kFramework + kTextureBlockOffset1419) == 0x12340000u);
    GA2T_CHECK(get32(kFrameworkSlot1419[GA2_DISC] + 4u) == 0u);
    GA2T_CHECK(env.preserved());
}

void scanAndInstall(bool guest, bool matchingEntries)
{
    Env env;
    if (!env.ok) return;
    setup1419(env, matchingEntries);
    invoke<&CScene_SlgNowLoading_vfn_6>(env, guest, kEntry1419[GA2_DISC]);

    const uint32_t expectedSize = matchingEntries ? 0x1000u : 0x600000u;
    const uint32_t block = get32(kFramework + kTextureBlockOffset1419);
    GA2T_CHECK(get32(kFramework + kTextureSizeOffset1419) == expectedSize);
    GA2T_CHECK(block >= kHeapBlock && block < kHeapBlock + 0x700000u);
    GA2T_CHECK((block & 0x3fu) == 0u);
    const uint32_t embedded = kFramework + kEmbeddedHeapOffset1419;
    GA2T_CHECK(get32(embedded + 0x20u) == block);
    GA2T_CHECK(get32(embedded + 0x24u) == expectedSize);
    GA2T_CHECK(get32(kData_BlockTable_7f96e8 + 0x2020u) == embedded);
    GA2T_CHECK(get32(kData_BlockTable_7f96e8 + 0x2024u) == kAddr_C00025);
    GA2T_CHECK(get32(kData_BlockTable_7f96e8 + 0x2028u) == kAddr_C00026);
    GA2T_CHECK(env.preserved());
}
}

int runW468C01419()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        earlyReturn(guest);
        scanAndInstall(guest, true);  // two matches: the final table pair supplies 0x1000.
        scanAndInstall(guest, false); // no match: retain C00305's 0x600000 default.
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW468C01419);
}
GA2_END_DISC_NS
