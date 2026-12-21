// Wave t146, game: C01852, the per-frame step of a sway effect record of the slg_sys_modelcol_to_rescache gap area (no symbols: the name is
// descriptive).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::bitsOfFloat;
    using ::ga2::gptr;

    // swc1 $f20, offset($sp) of the original's prologue
    void spillF20(const ::ga2::GuestFrame &frame, uint32_t offset)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, bitsOfFloat(::ga2::g_env.ctx->f[20]));
    }
}

// orig zettai 0x0016b878, mugen-1 0x00176268, mugen-2 0x0016d318, eigou-1 0x00179f28, eigou-2 0x00176d88; cluster C01852
// Descriptive name: advances the sway record at self + 0x60 by `step` (f12). Nothing happens while the flag word +0x3c has bit 1 set, nor
// (the queue entry is submitted for self, Game_QueueTableEntryIfGlobalWord_C01856, and the step ends) when the state word +0x88 differs
// from the state word of the game object kData_Ptr_C01852_Game_t146 holds (Game_GetWord448 on zettai and mugen-2; the word +0x450 /
// +0x4f0 loaded inline on mugen-1 / eigou-1 / eigou-2) or the count +0x84 is not positive; a non-zero word +0x64 ends it silently.
// Otherwise Game_BuildSwayMatrix_C01840 runs for the object the owner's table (+0xc of kData_Ptr_C01852_Owner_t146's word) holds at
// the state, with the record's time +0x7c, amplitudes / frequencies +0x6c..+0x78, table +0x60 and slot +0x80; the time then grows by
// `step`, and once it reaches the float +4 of the 0x38 byte entry `slot` of the table kData_Ptr_C01852_Table_t146 points to (0x10
// bytes per group `table`, word +4) the slot advances: past the last one the queue entry is submitted, else the time restarts at 0 and
// the four values +0x6c..+0x78 are redrawn (C01847 .. C01850). Frame: 0x30 (s0 +0 .. s3 +0x18, ra +0x20, f20 +0x28) on zettai and
// mugen-2, 0x20 (s0 +0, s1 +8, ra +0x10, f20 +0x18) elsewhere. self is a u64: the whole a0 register goes to C01856.
void Game_StepSwayRecord_C01852(float step, uint64_t self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    spillF20(frame, 0x28);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    spillF20(frame, 0x18);
    w114::save(frame, 0x10, w114::kRa);
#endif
    const uint32_t object = static_cast<uint32_t>(self);
    if ((at<uint32_t>(object + 0x3Cu) & 2u) != 0u)
        return;
    const uint32_t rec = object + 0x60u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t state = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_C01852_Game_t146)));
    if (at<uint32_t>(object + 0x88u) != state)
    {
        Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(self));
        return;
    }
#else
    const uint32_t game = at<uint32_t>(kData_Ptr_C01852_Game_t146);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t state = at<uint32_t>(game + 0x4F0u);
#else
    const uint32_t state = at<uint32_t>(game + 0x450u);
#endif
    if (at<uint32_t>(object + 0x88u) != state)
    {
        Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(self));
        return;
    }
#endif
    if (at<uint32_t>(rec + 4u) != 0u)
        return;
    if (static_cast<int32_t>(at<uint32_t>(rec + 0x24u)) <= 0)
    {
        Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(self));
        return;
    }
    const uint32_t owner = at<uint32_t>(kData_Ptr_C01852_Owner_t146);
    const uint32_t slotObject = at<uint32_t>(at<uint32_t>(owner + 0xCu) +
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                                              (Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_C01852_Game_t146))) << 2));
#else
                                              (state << 2));
#endif
    Game_BuildSwayMatrix_C01840(at<float>(rec + 0x1Cu), at<float>(rec + 0xCu), at<float>(rec + 0x10u), at<float>(rec + 0x14u),
                                at<float>(rec + 0x18u), gptr<void>(slotObject), static_cast<int32_t>(at<uint32_t>(rec)),
                                static_cast<int32_t>(at<uint32_t>(rec + 0x20u)));
    const float time = at<float>(rec + 0x1Cu) + step;
    const uint32_t table = at<uint32_t>(rec);
    const uint32_t slot = at<uint32_t>(rec + 0x20u);
    at<float>(rec + 0x1Cu) = time;
    const uint32_t entry = at<uint32_t>(at<uint32_t>(kData_Ptr_C01852_Table_t146) + (table << 4) + 4u) + slot * 0x38u;
    if (!(at<float>(entry + 4u) <= time))
        return;
    const uint32_t next = slot + 1u;
    at<uint32_t>(rec + 0x20u) = next;
    if (!(static_cast<int32_t>(next) < static_cast<int32_t>(at<uint32_t>(rec + 0x24u))))
    {
        Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(self));
        return;
    }
    at<uint32_t>(rec + 0x1Cu) = 0u;
    at<float>(rec + 0xCu) = Game_RandomFloatInRecord_C01847(static_cast<int32_t>(table), static_cast<int32_t>(next));
    at<float>(rec + 0x10u) = Game_RandomInRangeRecord_C01848(static_cast<int32_t>(at<uint32_t>(rec)), static_cast<int32_t>(at<uint32_t>(rec + 0x20u)));
    at<float>(rec + 0x14u) = Game_RandomInRangeRecord_C01849(static_cast<int32_t>(at<uint32_t>(rec)), static_cast<int32_t>(at<uint32_t>(rec + 0x20u)));
    at<float>(rec + 0x18u) = Game_RandomInRangeRecord_C01850(static_cast<int32_t>(at<uint32_t>(rec)), static_cast<int32_t>(at<uint32_t>(rec + 0x20u)));
}
GA2_END_DISC_NS
