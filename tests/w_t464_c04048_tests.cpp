#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t232.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kTable = 0x00910000u, kManager = 0x00920000u, kEvent = 0x00930000u;
constexpr uint32_t kSlots = 0x00940000u, kGenerations = 0x00950000u, kBgm = 0x00960000u;
constexpr uint32_t kScript = 0x00980000u, kObjects = 0x00a00000u, kHistory = 0x00b00000u;
constexpr uint32_t kRing = 0x00b10000u, kWindow = 0x00b20000u, kScene = 0x00b30000u;
constexpr uint32_t kSceneData = 0x00b40000u;
constexpr uint32_t kSceneSlots[5] = {0x002d3be8u, 0x002f01e8u, 0x002d56e8u, 0x002fe2e8u, 0x002f12a8u};
constexpr uint32_t kSceneRecordOffset[5] = {0x134u, 0x1804u, 0x13cu, 0x1b3cu, 0x1808u};
constexpr uint32_t kRecordSourceOffset[5] = {0x5c44u, 0x5c44u, 0x5c44u, 0x5c84u, 0x5c44u};
constexpr uint32_t kRecordDestOffset[5] = {0x5b20u, 0x5b20u, 0x5b20u, 0x5b60u, 0x5b20u};
constexpr uint32_t kStateWordOffset[5] = {0x5c40u, 0x5c40u, 0x5c40u, 0x5c80u, 0x5c40u};
constexpr uint32_t kEntry[5] = {0x001fdc60u, 0x00218328u, 0x001ff708u, 0x00223e90u, 0x00219398u};
constexpr uint32_t kDbSlots[5] = {0x002d4820u, 0x002f0e70u, 0x002d6320u, 0x002ff000u, 0x002f1f30u};
constexpr uint32_t kBitOffsets[5] = {0x134u, 0x1804u, 0x13cu, 0x1b3cu, 0x1808u};
constexpr uint32_t kPostSlots[5] = {0x002cdb80u, 0x002ea1b0u, 0x002cf6a0u, 0x002f82b0u, 0x002eb260u};
constexpr unsigned d = GA2_DISC;
constexpr uint32_t slotObject(uint32_t i) { return kObjects + 0x4000u * i; }
constexpr uint32_t handle(uint32_t i) { return 0x10000u + i; }

void setupWorld(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();

    put32(kData_Ptr_HistoryMgr_t232, kHistory);
    put32(kHistory + 4u, kRing);
    put32(kHistory + 0x10u, 19u);
    put32(kData_Ptr_EventMode_t104, kEvent);
    put32(kData_Ptr_RmbInfoWinMgr_t108, kWindow);
    put32(kData_Ptr_HandleTable_t104, kTable);
    put32(kData_Ptr_InterfaceMgr_t104, kManager);
    put32(kData_Ptr_Bgm_t232, kBgm);
    put32(kSceneSlots[d], kScene);
    put32(kScene + 0x1cu, kSceneData);
    put32(kSceneData + kBitOffsets[d], 3u);
    put32(kWindow + 0x74u, 0xffffffffu);

    put32(kTable + 4u, kSlots);
    put32(kTable + 8u, kSlots + 17u * 4u);
    put32(kTable + 0x14u, kGenerations);
    for (uint32_t i = 0; i < 17u; ++i) {
        put32(kGenerations + i * 4u, 1u);
        put32(kSlots + i * 4u, slotObject(i));
    }
    put32(kEvent + 0x18u, handle(7)); put32(kEvent + 0x1cu, handle(3));
    put32(kEvent + 0x20u, handle(6)); put32(kEvent + 0x24u, handle(4));
    put32(kEvent + 0x28u, handle(5)); put32(kEvent + 0x14u, handle(1));
    put32(kEvent + 0x2cu, handle(2));
    put32(kManager + 4u, handle(8)); put32(kManager + 8u, handle(9));
    put32(kManager + 12u, handle(10)); put32(kManager + 16u, handle(11));
    put32(kManager + 24u, handle(12));
    for (uint32_t i = 9u; i <= 12u; ++i) put32(kManager + 4u + 4u * i, handle(i + 4u));
    for (uint32_t i = 0; i < 8u; ++i) put32(slotObject(6) + 0x50u + 16u * i, 0xffffffffu);
    for (uint32_t i = 0; i < 4u; ++i) put32(slotObject(5) + 0x50u + i * 0xa0u, 0x00a80000u + i * 0x4000u);
    put32(slotObject(8) + 0x4cu, 0x7cu);
    put32(kEvent + 8u, kScript); put32(kScript + 4u, 0x123400u);
    put32(kScript + 8u, 0x80u); put32(kScript + 0x34u, kScript + 0x34u);
    put32(kEvent + 4u, 3u);
    put32(slotObject(15) + 0x5cu, 77u); put32(slotObject(16) + 0x5cu, 88u);
    put32(kSelf + 0x50u, 0x11223344u);

    constexpr uint32_t db = 0x00b60000u, root = 0x00b61000u, empty = 0x00b62000u;
    put32(kDbSlots[d], db);
    put32(db + 0x14cu, root);
    put32(root + 4u, empty);
    put32(root + 8u, empty);
    put32(kSceneData + kBitOffsets[d] + kStateWordOffset[d], 0xdeadbeefu);
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t clearOffset = GA2_DISC_IS(EIGOU_1) ? 0xaea4u :
                                     GA2_DISC_IS(MUGEN_1) ? 0x9d90u : 0x9d94u;
    put32(kSceneData + clearOffset, 42u);
#endif
    put32(kPostSlots[d], 0x00b70000u);
}

void runCase(bool guest, bool secondNotOne)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setupWorld(env);
    // Covers both the disc-specific (1,1) branch and the ordinary (1,2) path.
    (void)invoke<&C04048>(env, guest, kEntry[d], gptr<void>(kSelf), int64_t(1),
                          secondNotOne ? int64_t(2) : int64_t(1));

    GA2T_CHECK(env.preserved());
    // The (1,1) tail call reuses the caller's stack for C04046 or C04044.
    if (secondNotOne) {
        for (unsigned i = 0; i < 5; ++i)
            GA2T_CHECK(get64(kStack - 0x30u + 8u*i) == pattern(16u+i));
    } else {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        for (unsigned i = 0; i < 3; ++i)
            GA2T_CHECK(get64(kStack - 0x20u + 8u*i) == pattern(16u+i));
#else
        for (unsigned i = 0; i < 8; ++i)
            GA2T_CHECK(get64(kStack - 0x50u + 8u*i) == pattern(16u+i));
        GA2T_CHECK(get64(kStack - 0x10u) == pattern(30u));
#endif
    }
    GA2T_CHECK(get64(kStack - 8u) == kReturn);
    GA2T_CHECK(get32(kSceneSlots[d]) == kScene && get32(kScene + 0x1cu) == kSceneData);
    // C04045 clears bit 1. The copied record includes the state word at +0x120.
    GA2T_CHECK(get32(kSceneData + kBitOffsets[d]) == 1u);
    constexpr uint32_t resetState = GA2_DISC_IS(EIGOU_1) ? 0xdeadbeefu : 0x00010001u;
    GA2T_CHECK(get32(kSceneData + kBitOffsets[d] + kStateWordOffset[d]) ==
               (secondNotOne ? 0u : resetState));
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t clearOffset = GA2_DISC_IS(EIGOU_1) ? 0xaea4u :
                                     GA2_DISC_IS(MUGEN_1) ? 0x9d90u : 0x9d94u;
    GA2T_CHECK(get32(kSceneData + clearOffset) ==
#if GA2_DISC_IS(EIGOU_1)
               42u
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
               (secondNotOne ? 42u : 0u)
#endif
    );
#endif
    GA2T_CHECK(get32(kHistory + 0x10u) == 0u);
    GA2T_CHECK(get32(kSelf + 0x50u) == 0u);
}

void runGeneral(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setupWorld(env);
    const uint32_t source = kSceneData + kSceneRecordOffset[d] + 5u * 0x124u + kRecordSourceOffset[d];
    for (uint32_t i = 0; i < 0x124u; ++i) mem(source)[i] = static_cast<uint8_t>(i * 37u + 11u);
    (void)invoke<&C04048>(env, guest, kEntry[d], gptr<void>(kSelf), int64_t(2), int64_t(3));

    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x28u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x20u) == pattern(18u));
    GA2T_CHECK(get64(kStack - 0x18u) == pattern(19u));
    GA2T_CHECK(get64(kStack - 0x10u) == pattern(20u));
    GA2T_CHECK(get64(kStack - 0x08u) == kReturn);
    GA2T_CHECK(get32(kSceneData + kBitOffsets[d]) == 1u);
    GA2T_CHECK(get32(kSceneData + kBitOffsets[d] + kStateWordOffset[d]) == get32(source + 0x120u));
    GA2T_CHECK(std::memcmp(mem(kSceneData + kSceneRecordOffset[d] + kRecordDestOffset[d]), mem(source), 0x124u) == 0);
    GA2T_CHECK(get32(kHistory + 0x10u) == 0u);
    GA2T_CHECK(get32(kSelf + 0x50u) == 0u);
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t clearOffset = GA2_DISC_IS(EIGOU_1) ? 0xaea4u :
                                     GA2_DISC_IS(MUGEN_1) ? 0x9d90u : 0x9d94u;
    GA2T_CHECK(get32(kSceneData + clearOffset) == 42u);
#endif
}
}

int runW464C04048()
{
    const int before = ::ga2test::counters().failures;
    runCase(false, false);
    runCase(true, false);
    runCase(false, true);
    runCase(true, true);
    runGeneral(false);
    runGeneral(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW464C04048);
}
GA2_END_DISC_NS
