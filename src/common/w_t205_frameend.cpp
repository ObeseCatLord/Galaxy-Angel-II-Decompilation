// t205: the framework's frame end.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00112dc0, mugen-1 0x00112e50, mugen-2 0x00112e40, eigou-1 0x00112e50, eigou-2 0x00112e50; cluster C00297
// End of a frame: flushes the GS state, draws the full screen rectangle, runs the scene's table method, finishes and
// waits for the packets, stores the frame time in vertical blank units at +0x18 (at most the limit at +0x20), expires
// delayed records, saves the state word, flips the display and kicks the pending list. Returns 1.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Common_FrameEnd_C00297(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    Axl_SubmitGsStatePacket_C04663();
    Axl_DrawFullScreenRect_C04662(0u, 0u, 0u, 0u, 0u, 1u, 1u);
    const uint32_t object = load<uint32_t>(self.addr + 4u);
    const uint32_t entry = load<uint32_t>(object + 0x14u) + 0x18u;
    const int32_t adjust = static_cast<int16_t>(load<uint16_t>(entry));
    const uint32_t method = load<uint32_t>(entry + 4u);
    ::ga2::call<void(uint32_t, uint32_t)>(method, object + static_cast<uint32_t>(adjust), object);
    Axl_FinishPacketBuffer();
    (void)Axl_UpdateBlockSlotState();
    while (Axl_WaitPacketSlot_C04591(1u) != 0)
        ::ga2::abi::spin();
    (void)sceGsSyncPath(0u);
    const uint64_t now = Timer_ReadTicks(Axl_GetStateMember98OrNull());
    const uint32_t mode = Axl_GetLow2BitsOfIndirectWord(Axl_GetStateMember98OrNull());
    const float elapsed = Timer_ConvertTicksScaled(now - load<uint64_t>(self.addr + 0x10u), mode);
    const uint32_t units = static_cast<uint32_t>(::ga2::cvtWS(::ga2::fdivS(elapsed, 100.0f))) + 1u;
    const uint32_t limit = load<uint32_t>(self.addr + 0x20u);
    store<uint32_t>(self.addr + 0x18u, units);
    if (units < limit)
        store<uint32_t>(self.addr + 0x18u, limit);
    (void)Common_ExpireDelayedRecords_C00019(gptr<void>(kData_Obj_DelayedRecords_t205), 1);
    (void)Game_C04835();
    store<uint64_t>(kData_Word_FrameState_t205, Axl_GetState64());
    (void)Game_FlipDisplay_C04649();
    (void)Gs_KickPendingList_C04576(0u);
    return 1;
}
GA2_END_DISC_NS
