#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t201.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x217dc0, mugen-1 0x2315f0, mugen-2 0x219870, eigou-1 0x23e2f0, eigou-2 0x232660; cluster C04415
// Service the pause transition and flush commands; when running, advance the pending stream lists.
void Axl_MsService_C04415()
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x60u, w114::kRa);
    const uint32_t ms = kData_State_AxlMs_t201;
    const int32_t state = load<int32_t>(ms + 0x1d4u);
    if (state == 1)
    {
        const uint32_t now = Common_GetGlobalWord_2cdc60();
        if (load<uint32_t>(ms + 0x1d8u) + 2u < now)
        {
            (void)Game_SoundGetStreamInfo_C04258(0, gptr<void>(frame.addr()));
            if (load<uint8_t>(frame.addr() + 8u) == 0u)
            {
                (void)C04336();
                (void)C04337();
                (void)Game_SoundFlushIOPCommand_C04241(0u);
                store<uint32_t>(ms + 0x1d4u, 2u);
            }
        }
        (void)Game_SoundCommand9_C04231(-1, 0u);
    }
    else if (state == 0)
    {
        (void)Game_SoundResetStep_C04262();
        const uint32_t command = Axl_GetGlobalWord_2cdc5c();
        (void)Game_SoundCommand9_C04231(static_cast<int32_t>(command), 0u);
    }
    else if (state == 2)
        (void)Game_SoundCommand9_C04231(-1, 0u);

    (void)Game_SoundFlushIOPCommand_C04241(1u);
    if (load<uint32_t>(ms + 0x1d4u) == 0u)
    {
        (void)Game_StartQueuedStream_C04453();
        Axl_CompletePendingStreamEntry_C04454();
        Axl_PollMsRequest_C04446();
    }
}
GA2_END_DISC_NS
