// Wave t122, game: C03815, an event mode command handler (a3 = argument count, t0 = argument words) that creates the RA handle
// table and the event mode object when missing and starts a slot effect on the object of the CEventMode table entry 2.
// The global addresses are the ones of wave t103 (the same two pointer words as C03819).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x001ee5a0, mugen-1 0x002075d0, mugen-2 0x001f0058, eigou-1 0x002138f0, eigou-2 0x00208310; cluster C03815
// Descriptive name: a command handler (a0 .. a2 unused). With the argument count a3 (whole register, signed) below 5 the result is
// 4 and nothing else happens. Otherwise the five argument words (t0[0] index, t0[1] kind, t0[2] and t0[3] ints turned into the
// floats x and y by cvt.s.w, t0[4] key; all lw) are read first, the RA handle table (kData_Word_2b64c0_t103, 0x144c bytes) and the
// event mode object (kData_Ptr_2d4814_t103, 0xf8 / 0x100 / 0x138 bytes by disc, AdvMode_CEventMode_CEventMode) are created when
// missing, and Game_CreateSlotEffect_C03488(node of the handle Game_GetTableWord14(event mode, 2), index, kind, key, x, y) runs.
// Returns 0. Frame 0x50 (s0 .. s7 at +0 .. +0x38, ra at +0x40), stored before the count test.
int32_t Game_EventModeCreateSlotEffectCommand_C03815(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, int64_t count, gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 8u; ++i)
        ::ga2::store<uint64_t>(frame.addr() + 8u * i, gpr(16u + i));
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, gpr(31));
    if (count < 5)
        return 4;
    const int32_t key = field<int32_t>(gptr<void>(args.addr), 0x10);
    const int32_t index = field<int32_t>(gptr<void>(args.addr), 0);
    uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);
    const int32_t kind = field<int32_t>(gptr<void>(args.addr), 4);
    const int32_t xInt = field<int32_t>(gptr<void>(args.addr), 8);
    const int32_t yInt = field<int32_t>(gptr<void>(args.addr), 0xC);
    if (table == 0u)
    {
        const gptr<void> block = C00059(0x144Cu);
        Common_InitRaHandleTables_C00077(block);
        at<uint32_t>(kData_Word_2b64c0_t103) = block.addr;
        table = block.addr;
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
        at<uint32_t>(kData_Ptr_2d4814_t103) = block.addr;
        eventMode = block.addr;
    }
    const uint32_t handle = Game_GetTableWord14(gptr<void>(eventMode), 2u);
    const uint32_t node = HandleTable_GetValue(gptr<void>(table), handle);
    Game_CreateSlotEffect_C03488(gptr<void>(node), static_cast<uint64_t>(static_cast<int64_t>(index)), static_cast<int64_t>(kind),
                                 static_cast<uint32_t>(key), static_cast<float>(xInt), static_cast<float>(yInt));
    return 0;
}
GA2_END_DISC_NS
