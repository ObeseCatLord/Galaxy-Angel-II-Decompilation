#include "ga2gen.h"
#include <optional>

#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kRenderStateGlobal = 0x2d4810u;
constexpr uint32_t kEventModeGlobal = 0x2d4814u;
constexpr uint32_t kHandleTableGlobal = 0x2b64c0u;
constexpr uint32_t kRenderStateBytes = 0x84u;
constexpr uint32_t kEventModeBytes = 0xf8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kRenderStateGlobal = 0x2f0e64u;
constexpr uint32_t kEventModeGlobal = 0x2f0e68u;
constexpr uint32_t kHandleTableGlobal = 0x2d29c0u;
constexpr uint32_t kRenderStateBytes = 0x88u;
constexpr uint32_t kEventModeBytes = 0x100u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kRenderStateGlobal = 0x2d6310u;
constexpr uint32_t kEventModeGlobal = 0x2d6314u;
constexpr uint32_t kHandleTableGlobal = 0x2b7fc0u;
constexpr uint32_t kRenderStateBytes = 0x84u;
constexpr uint32_t kEventModeBytes = 0xf8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kRenderStateGlobal = 0x2feff4u;
constexpr uint32_t kEventModeGlobal = 0x2feff8u;
constexpr uint32_t kHandleTableGlobal = 0x2e0a40u;
constexpr uint32_t kRenderStateBytes = 0x88u;
constexpr uint32_t kEventModeBytes = 0x138u;
#else
constexpr uint32_t kRenderStateGlobal = 0x2f1f24u;
constexpr uint32_t kEventModeGlobal = 0x2f1f28u;
constexpr uint32_t kHandleTableGlobal = 0x2d3a40u;
constexpr uint32_t kRenderStateBytes = 0x88u;
constexpr uint32_t kEventModeBytes = 0x100u;
#endif

uint32_t getEventMode()
{
    uint32_t event = load<uint32_t>(kEventModeGlobal);
    if (event == 0u)
    {
        event = C00059(kEventModeBytes).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(kEventModeGlobal, event);
    }
    return event;
}

uint32_t getHandleTable()
{
    uint32_t table = load<uint32_t>(kHandleTableGlobal);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kHandleTableGlobal, table);
    }
    return table;
}
}

// orig zettai 0x1f9760, mugen-1 0x212d10, mugen-2 0x1fb208, eigou-1 0x21f688, eigou-2 0x213a70; cluster C03981
// Dispatch the 13 rambling render selectors to their native record readers and packers.
void C03981(uint32_t selector, gptr<void> out)
{
    // Every dispatch ends in a tail jump with the caller stack restored.
    std::optional<::ga2::GuestFrame> frame(std::in_place, 0x30u);
    w114::save(*frame, 0x00u, w114::kS0);
    w114::save(*frame, 0x08u, w114::kS1);
    w114::save(*frame, 0x10u, w114::kS2);
    w114::save(*frame, 0x18u, w114::kS3);
    w114::save(*frame, 0x20u, w114::kRa);

    switch (selector)
    {
    case 1u:
        frame.reset();
        C03977(out);
        return;
    case 2u:
        frame.reset();
        C03979(out);
        return;
    case 3u:
    case 13u:
        frame.reset();
        C03975(out);
        return;
    case 4u:
    {
        uint32_t state = load<uint32_t>(kRenderStateGlobal);
        if (state == 0u)
        {
            state = C00059(kRenderStateBytes).addr;
            Game_InitObject2D6308(gptr<void>(state));
            store<uint32_t>(kRenderStateGlobal, state);
        }
        frame.reset();
        Game_ReadRenderState_C03971(gptr<void>(state), out);
        return;
    }
    case 5u:
    {
        const uint32_t event = getEventMode();
        const uint32_t resource = Game_GetWord8_C03725(gptr<void>(event));
        const uint32_t capacity = Game_AlignedResourceSize_C03983(5u);
        frame.reset();
        C04496(gptr<void>(resource), out, capacity);
        return;
    }
    case 6u:
    {
        const uint32_t event = getEventMode();
        const uint32_t resource = Game_GetWord8_C03725(gptr<void>(event));
        frame.reset();
        Common_GetEntryRecord(gptr<void>(resource), out);
        return;
    }
    case 7u:
    case 8u:
    case 9u:
    case 10u:
    case 12u:
    {
        const uint32_t handles = getHandleTable();
        const uint32_t event = getEventMode();
        uint32_t index = 0u;
        if (selector == 7u) index = 3u;
        else if (selector == 8u) index = 4u;
        else if (selector == 9u) index = 2u;
        else if (selector == 12u) index = 5u;
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), index);
        const uint32_t object = HandleTable_GetValue(gptr<void>(handles), handle);
        frame.reset();
        if (selector == 7u) Game_PackEntryRecords_C04130(gptr<void>(object), out);
        else if (selector == 8u) Game_CollectActiveEntries_C03546(gptr<void>(object), out);
        else if (selector == 9u) Game_CollectActiveChildRecords_C03491(gptr<void>(object), out);
        else if (selector == 10u) Game_BuildTwoEntryRecords_C03403(gptr<void>(object), out);
        else Game_PackStringSlotRecords_C03558(gptr<void>(object), out);
        return;
    }
    case 11u:
    {
        const uint32_t event = getEventMode();
        frame.reset();
        ShortC3_C03730(gptr<const void>(event), out);
        return;
    }
    default:
        return;
    }
}
GA2_END_DISC_NS
#endif
