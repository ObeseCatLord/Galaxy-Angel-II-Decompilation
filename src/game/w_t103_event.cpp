// Wave t103, game: the event mode command C03819 (RA handle table plus the lazily created event mode object). Names are descriptive
// (no symbols) except the constructor of AdvMode::CEventMode (existing native); every number that differs between the discs is
// taken from that disc's instruction listing.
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

// orig zettai 0x001ee938, mugen-1 0x00207968, mugen-2 0x001f03f0, eigou-1 0x00213c88, eigou-2 0x002086a8; cluster C03819
// descriptive name: a command handler (a0 / a1 unused, a2 = flag register, a3 = argument count, t0 = argument words). Returns 4 when
// the low word of a3 minus 1 (addiu, sign extended, unsigned compare) is not 0 or 1; 0 when a2 (the whole register) is not 0.
// Otherwise idx = sign extended word 0 of the arguments and flag = 1 when a3 (the whole register, signed) is below 2, else
// word 1 != 0. The RA handle table (kData_Word_2b64c0_t103, 0x144c bytes) and the event mode object (kData_Ptr_2d4814_t103, size
// 0xf8 / 0x100 / 0x138 by disc, AdvMode_CEventMode_CEventMode) are created when missing; the handle is
// Game_GetTableWord14(event mode, 3), its node HandleTable_GetValue(table, handle) goes to Game_StartCgOrSetBitsOfSlot(node, idx,
// flag). Returns 0.
int32_t Game_EventModeStartCgCommand_C03819(uint64_t unk_a0, uint64_t unk_a1, uint64_t flags, int64_t count, gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    if (!(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(count) - 1u))) < 2u))
        return 4;
    if (flags != 0u)
        return 0;
    const uint64_t idx = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(field<uint32_t>(args, 0))));
    uint64_t flag = 1u;
    if (!(count < 2))
        flag = field<uint32_t>(args, 4) != 0u ? 1u : 0u;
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
    const uint32_t node = HandleTable_GetValue(gptr<void>(table), handle);
    Game_StartCgOrSetBitsOfSlot(gptr<void>(node), idx, static_cast<int64_t>(flag));
    return 0;
}
GA2_END_DISC_NS
