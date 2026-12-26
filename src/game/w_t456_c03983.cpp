#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kHandlesGlobal = 0x2b64c0u, kInterfaceGlobal = 0x2d481cu, kEventGlobal = 0x2d4814u;
constexpr uint32_t kInterfaceBytes = 0x48u, kEventBytes = 0xf8u, kLengthBias = 0x41u, kFixedLarge = 0x1c4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kHandlesGlobal = 0x2d29c0u, kInterfaceGlobal = 0x2f0e60u, kEventGlobal = 0x2f0e68u;
constexpr uint32_t kInterfaceBytes = 0x48u, kEventBytes = 0x100u, kLengthBias = 0x4du, kFixedLarge = 0x1d0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kHandlesGlobal = 0x2b7fc0u, kInterfaceGlobal = 0x2d631cu, kEventGlobal = 0x2d6314u;
constexpr uint32_t kInterfaceBytes = 0x48u, kEventBytes = 0xf8u, kLengthBias = 0x41u, kFixedLarge = 0x1c4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kHandlesGlobal = 0x2e0a40u, kInterfaceGlobal = 0x2feff0u, kEventGlobal = 0x2feff8u;
constexpr uint32_t kInterfaceBytes = 0x4cu, kEventBytes = 0x138u, kLengthBias = 0x81u, kFixedLarge = 0x1e0u;
#else
constexpr uint32_t kHandlesGlobal = 0x2d3a40u, kInterfaceGlobal = 0x2f1f20u, kEventGlobal = 0x2f1f28u;
constexpr uint32_t kInterfaceBytes = 0x48u, kEventBytes = 0x100u, kLengthBias = 0x4du, kFixedLarge = 0x1d0u;
#endif

uint32_t handleTable()
{
    uint32_t table = field<uint32_t>(gptr<void>(kHandlesGlobal), 0);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        field<uint32_t>(gptr<void>(kHandlesGlobal), 0) = table;
    }
    return table;
}

uint32_t eventMode()
{
    uint32_t event = field<uint32_t>(gptr<void>(kEventGlobal), 0);
    if (event == 0u)
    {
        event = C00059(kEventBytes).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        field<uint32_t>(gptr<void>(kEventGlobal), 0) = event;
    }
    return event;
}

uint32_t aligned(uint32_t value) { return (value + 0x0fu) & 0xfffffff0u; }
}

// orig zettai 0x1fa1f0, mugen-1 0x2137a0, mugen-2 0x1fbc98, eigou-1 0x220118, eigou-2 0x214500; cluster C03983
// Return the 16-byte-aligned size selected by the 1-based resource selector.
uint32_t Game_AlignedResourceSize_C03983(uint32_t selector)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);

    const uint32_t index = selector - 1u;
    if (index >= 0x0du)
        return aligned(0u);

    uint32_t value = 0u;
    switch (selector)
    {
    case 1u:
    {
        const uint32_t table = handleTable();
        uint32_t interface = field<uint32_t>(gptr<void>(kInterfaceGlobal), 0);
        if (interface == 0u)
        {
            interface = C00059(kInterfaceBytes).addr;
            AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(interface));
            field<uint32_t>(gptr<void>(kInterfaceGlobal), 0) = interface;
        }
        const uint32_t handle = Game_GetTableWord4OrDefault(gptr<void>(interface), 0u);
        const uint32_t resource = HandleTable_GetValue(gptr<void>(table), handle);
        value = Game_StrlenAtD3(gptr<void>(resource)) + kLengthBias;
        break;
    }
    case 2u:
        value = kFixedLarge;
        break;
    case 3u:
    case 13u:
        value = 6u;
        break;
    case 4u:
        value = 0x0cu;
        break;
    case 5u:
    {
        const uint32_t event = eventMode();
        value = static_cast<uint32_t>(C04507(gptr<void>(Game_GetWord8_C03725(gptr<void>(event)))));
        break;
    }
    case 6u:
        value = 0x14u;
        break;
    case 7u:
    {
        const uint32_t table = handleTable();
        const uint32_t event = eventMode();
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 3u);
        value = Game_CountReadyEntriesSize(gptr<void>(HandleTable_GetValue(gptr<void>(table), handle)));
        break;
    }
    case 8u:
    {
        const uint32_t table = handleTable();
        const uint32_t event = eventMode();
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 4u);
        value = Game_AlignedSizeOfActiveEntries(gptr<void>(HandleTable_GetValue(gptr<void>(table), handle)));
        break;
    }
    case 9u:
    {
        const uint32_t table = handleTable();
        const uint32_t event = eventMode();
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 2u);
        value = static_cast<uint32_t>(Game_CountReadySlots16_C03490(
            gptr<void>(HandleTable_GetValue(gptr<void>(table), handle))));
        break;
    }
    case 10u:
    {
        const uint32_t table = handleTable();
        const uint32_t event = eventMode();
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 0u);
        value = Game_AlignedSizeOfNonNullPair(gptr<void>(HandleTable_GetValue(gptr<void>(table), handle)));
        break;
    }
    case 11u:
        value = Game_CodeIfFloat44Negative(gptr<void>(eventMode()));
        break;
    case 12u:
    {
        const uint32_t table = handleTable();
        const uint32_t event = eventMode();
        const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 5u);
        value = Game_SumStringSlotSizes(gptr<void>(HandleTable_GetValue(gptr<void>(table), handle)));
        break;
    }
    default:
        value = 0u;
        break;
    }
    return aligned(value);
}
GA2_END_DISC_NS
#endif
