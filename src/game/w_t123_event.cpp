// Wave t123, game: two event mode command handlers (C03814, C03818) that create a slot effect on the node of the RA handle table
// slot 2 of the lazily created event mode object. Names are descriptive (no symbols); every number that differs between the discs is
// taken from that disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t kEventModeSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kEventModeSize = 0x138u;
#else
    constexpr uint64_t kEventModeSize = 0xF8u;
#endif

    // The listing's lazily created pair: the RA handle table (word kData_Word_2b64c0_t103, already read by the caller as `table`;
    // created and stored when 0) and the event mode object (kData_Ptr_2d4814_t103), then HandleTable_GetValue(table,
    // Game_GetTableWord14(eventMode, 2)) is the node.
    gptr<void> slotNode(uint32_t table)
    {
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Word_2b64c0_t103) = table;
        }
        uint32_t eventMode = at<uint32_t>(kData_Ptr_2d4814_t103);
        if (eventMode == 0u)
        {
            const gptr<void> block = C00059(kEventModeSize);
            AdvMode_CEventMode_CEventMode(block);
            eventMode = block.addr;
            at<uint32_t>(kData_Ptr_2d4814_t103) = eventMode;
        }
        const uint32_t handle = Game_GetTableWord14(gptr<void>(eventMode), 2u);
        return gptr<void>(HandleTable_GetValue(gptr<void>(table), handle));
    }
}

// orig zettai 0x001ee4b0, mugen-1 0x002074e0, mugen-2 0x001eff68, eigou-1 0x00213800, eigou-2 0x00208220; cluster C03814
// descriptive name: a command handler (a0..a2 unused, a3 = argument count compared as the whole register, t0 = argument words).
// Returns 4 when the count is below 3 (signed). Otherwise index = word 0, kind = word 1 and key = word 2 of the arguments (the
// key masked to 16 bits when it is not negative; all three sign-extended) go to Game_CreateEventSlotEffect_C03487 on the node of
// slot 2 (the words are read before the table and the event mode object are created). Returns 0. Frame 0x40: s0..s5 at +0..+0x28,
// ra +0x30 (stored before the count test).
int32_t Game_EventModeCreateSlotEffectCommand_C03814(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, int64_t count,
                                                     gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 6u; ++i)
        ::ga2::store<uint64_t>(frame.addr() + 8u * i, gpr(16u + i));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(31u));
    if (count < 3)
        return 4;
    uint32_t key = field<uint32_t>(args, 8u);                      // s2
    const uint32_t index = field<uint32_t>(args, 0u);              // s5
    const uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);   // s1
    const uint32_t kind = field<uint32_t>(args, 4u);               // s4
    if (static_cast<int32_t>(key) >= 0)
        key &= 0xFFFFu;
    const gptr<void> node = slotNode(table);
    Game_CreateEventSlotEffect_C03487(node, widen(index), static_cast<int64_t>(widen(kind)), widen(key));
    return 0;
}

// orig zettai 0x001ee860, mugen-1 0x00207890, mugen-2 0x001f0318, eigou-1 0x00213bb0, eigou-2 0x002085d0; cluster C03818
// descriptive name: a command handler (a0..a2 unused, a3 = argument count compared as the whole register, t0 = argument words).
// Returns 4 unless the count is 1. Otherwise Game_CreateSlotEffect_C03488(node of slot 2, word 0 of the arguments (read before the
// creations), 0xc8, 0x6bc, 0.0f, 0.0f); returns 0. Frame 0x30: s0..s3 at +0..+0x18, ra +0x20 (stored before the count test).
int32_t Game_EventModeCreateSlotEffectAtOriginCommand_C03818(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t count,
                                                             gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 4u; ++i)
        ::ga2::store<uint64_t>(frame.addr() + 8u * i, gpr(16u + i));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(31u));
    if (count != 1u)
        return 4;
    const uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103); // s1
    const uint32_t index = field<uint32_t>(args, 0u);            // s3
    const gptr<void> node = slotNode(table);
    Game_CreateSlotEffect_C03488(node, widen(index), 0xC8, 0x6BCu, 0.0f, 0.0f);
    return 0;
}

GA2_END_DISC_NS
