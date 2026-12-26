#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1f7a40, mugen-1 0x210fe0, mugen-2 0x1f94e8, eigou-1 0x21d678, eigou-2 0x211d40; cluster C03942
// Collects two nearby record indices from the selected handle record, then computes and stores their route.
void Game_CollectRoutePair_C03942(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandles = 0x2b64c0u, kFramework = 0x2d3be4u;
    constexpr uint32_t kPairCount = 0x2cdb4cu, kPairs = 0x2cdb50u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandles = 0x2d29c0u, kFramework = 0x2f01e4u;
    constexpr uint32_t kPairCount = 0x2ea17cu, kPairs = 0x2ea180u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandles = 0x2b7fc0u, kFramework = 0x2d56e4u;
    constexpr uint32_t kPairCount = 0x2cf66cu, kPairs = 0x2cf670u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandles = 0x2e0a40u, kFramework = 0x2fe2e4u;
    constexpr uint32_t kPairCount = 0x2f827cu, kPairs = 0x2f8280u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kHandles = 0x2d3a40u, kFramework = 0x2f12a4u;
    constexpr uint32_t kPairCount = 0x2eb22cu, kPairs = 0x2eb230u;
#endif
    ::ga2::GuestFrame frame(0x140u);
    w114::save(frame, 0x110u, w114::kS0);
    w114::save(frame, 0x118u, w114::kS1);
    w114::save(frame, 0x120u, w114::kS2);
    w114::save(frame, 0x128u, w114::kS3);
    w114::save(frame, 0x130u, w114::kRa);

    uint32_t table = field<uint32_t>(gptr<void>(kHandles), 0);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        field<uint32_t>(gptr<void>(kHandles), 0) = table;
    }
    const uint32_t record = HandleTable_GetValue(gptr<void>(table), field<uint32_t>(self, 0x24));

    uint32_t framework = field<uint32_t>(gptr<void>(kFramework), 0);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        field<uint32_t>(gptr<void>(kFramework), 0) = framework;
    }
    const gptr<void> children = Common_ElementAddr50(gptr<void>(framework), 0);
    if (Common_AnyChildVfn10_C00347(children, 0x10u) == 0)
        return;

    const uint32_t actor = field<uint32_t>(self, 0x14);
    const uint32_t selectedRecord = record + 0x50u;
    const int32_t found = Game_FindNearestRecordInRange_C03905(
        field<float>(gptr<void>(selectedRecord), 0), field<float>(gptr<void>(selectedRecord), 8), 2.0f,
        gptr<void>(actor), static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(gptr<void>(selectedRecord), 0x10))));
    if (found < 0)
        return;

    const uint32_t count = field<uint32_t>(gptr<void>(kPairCount), 0);
    const uint32_t slot = kPairs + count * 4u;
    field<uint32_t>(gptr<void>(slot), 0) = static_cast<uint32_t>(found);
    const uint32_t next = count + 1u;
    field<uint32_t>(gptr<void>(kPairCount), 0) = next;
    if (next != 2u)
        return;

    field<uint32_t>(gptr<void>(kPairCount), 0) = 0u;
    const int32_t routeCount = Game_FindRouteCached_C03892(
        gptr<void>(actor), field<uint32_t>(gptr<void>(kPairs), 0), field<uint32_t>(gptr<void>(kPairs + 4u), 0),
        gptr<void>(frame.addr()));
    int32_t remaining = routeCount;
    while (remaining > 0)
        remaining = static_cast<int32_t>(static_cast<uint32_t>(remaining) - 1u);
    Game_StoreWordList_C03907(gptr<void>(actor), gptr<void>(frame.addr()),
                              static_cast<int64_t>(static_cast<int32_t>(routeCount)));
}
GA2_END_DISC_NS
#endif
