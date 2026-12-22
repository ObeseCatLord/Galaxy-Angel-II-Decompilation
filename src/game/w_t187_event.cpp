// t187: two event mode commands that release thumbnail entries through the CEventMode handle table.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The handle table object and the CEventMode object are made on first use; result: the entry that the object's table
    // word 3 names.
    uint32_t eventModeNode187()
    {
        uint32_t table = at<uint32_t>(kData_Ptr_EventHandles_t187);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Ptr_EventHandles_t187) = table;
        }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint64_t kEventModeSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t kEventModeSize = 0x138u;
#else
        constexpr uint64_t kEventModeSize = 0xf8u;
#endif
        uint32_t eventMode = at<uint32_t>(kData_Ptr_EventModeObj_t187);
        if (eventMode == 0u)
        {
            const gptr<void> block = C00059(kEventModeSize);
            AdvMode_CEventMode_CEventMode(block);
            eventMode = block.addr;
            at<uint32_t>(kData_Ptr_EventModeObj_t187) = eventMode;
        }
        const uint32_t handle = Game_GetTableWord14(gptr<void>(eventMode), 3u);
        return HandleTable_GetValue(gptr<void>(table), handle);
    }
}

// orig zettai 0x001eea30, mugen-1 0x00207a60, mugen-2 0x001f04e8, eigou-1 0x00213d80, eigou-2 0x002087a0; cluster C03820
// Command with exactly one argument (else 4): when flags are 0, releases the thumbnail entry it names. Frame 0x30.
int32_t Game_EventModeReleaseThumbnailCommand_C03820(uint64_t unk_a0, uint64_t unk_a1, uint64_t flags, int64_t count,
                                                     gptr<uint32_t> args)
{
    ::ga2::GuestFrame frame(0x30u);
    (void)unk_a0;
    (void)unk_a1;
    if (count != 1)
        return 4;
    if (flags != 0u)
        return 0;
    const int32_t index = static_cast<int32_t>(*args);
    const uint32_t node = eventModeNode187();
    Game_ReleaseThumbnailEntry_C04140(gptr<void>(node), static_cast<uint64_t>(static_cast<int64_t>(index)));
    return 0;
}

// orig zettai 0x001eeb00, mugen-1 0x00207b30, mugen-2 0x001f05b8, eigou-1 0x00213e50, eigou-2 0x00208870; cluster C03821
// Command without arguments (else 4): when flags are 0, releases all thumbnail entries. Frame 0x20.
int32_t Game_EventModeReleaseThumbnailsCommand_C03821(uint64_t unk_a0, uint64_t unk_a1, uint64_t flags, int64_t count)
{
    ::ga2::GuestFrame frame(0x20u);
    (void)unk_a0;
    (void)unk_a1;
    if (count != 0)
        return 4;
    if (flags != 0u)
        return 0;
    const uint32_t node = eventModeNode187();
    Game_ReleaseThumbnailEntries_C04141(gptr<void>(node));
    return 0;
}
GA2_END_DISC_NS
