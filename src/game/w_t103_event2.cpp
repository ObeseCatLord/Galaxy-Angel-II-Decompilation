// Wave t103, game: the event mode command C03822 (slot visibility test through the RA handle table and the lazily created event mode
// object). Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001eebc0, mugen-1 0x00207bf0, mugen-2 0x001f0678, eigou-1 0x00213f10, eigou-2 0x00208930; cluster C03822
// descriptive name: a command handler (a0..a2 unused, a3 = argument count compared as the whole register, t0 = argument words).
// Returns 4 unless the count is 1. Otherwise the RA handle table (kData_Word_2b64c0_t103) and the event mode object
// (kData_Ptr_2d4814_t103, size 0xf8 / 0x100 / 0x138 by disc) are created when missing, the node is
// HandleTable_GetValue(table, Game_GetTableWord14(event mode, 3)), idx = word 0 of the arguments: 0 when
// Game_TestVisibleOfSlot(node, idx) is 0, else 1 exactly when Game_IsSlotNotKind4WithBit8(node, idx) is 0.
int32_t Game_EventModeSlotCheckCommand_C03822(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, int64_t count, gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    if (count != 1)
        return 4;
    uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);
    if (table == 0u)
    {
        const gptr<void> block = C00059(0x144Cu);
        Common_InitRaHandleTables_C00077(block);
        table = block.addr;
        at<uint32_t>(kData_Word_2b64c0_t103) = table;
    }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t kEventModeSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kEventModeSize = 0x138u;
#else
    constexpr uint64_t kEventModeSize = 0xF8u;
#endif
    uint32_t eventMode = at<uint32_t>(kData_Ptr_2d4814_t103);
    if (eventMode == 0u)
    {
        const gptr<void> block = C00059(kEventModeSize);
        AdvMode_CEventMode_CEventMode(block);
        eventMode = block.addr;
        at<uint32_t>(kData_Ptr_2d4814_t103) = eventMode;
    }
    const uint32_t handle = Game_GetTableWord14(gptr<void>(eventMode), 3u);
    const gptr<void> node(HandleTable_GetValue(gptr<void>(table), handle));
    const uint32_t idx = field<uint32_t>(args, 0);
    if (Game_TestVisibleOfSlot(node, idx) == 0u)
        return 0;
    return Game_IsSlotNotKind4WithBit8(node, idx) == 0u ? 1 : 0;
}
GA2_END_DISC_NS
