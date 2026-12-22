// t198: two libcdvd wrappers: the file search on layer 0 and the N command drive ready query.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x0024c158, mugen-1 0x00265d58, mugen-2 0x0024dc08, eigou-1 0x00272ad0, eigou-2 0x00266dc8; cluster C05206
// Descriptive name: sceCdLayerSearchFile on layer 0. Frame 0x10: ra +0.
int32_t Sce_CdSearchFileLayer0_C05206(gptr<void> file, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    return sceCdLayerSearchFile(file, path, 0u);
}

// orig zettai 0x0024c2d0, mugen-1 0x00265ed0, mugen-2 0x0024dd80, eigou-1 0x00272c48, eigou-2 0x00266f40; cluster C05208
// sceCdNcmdDiskReady (SDK symbol database match): N command 0xe asks the drive state; 0 when the command may not be sent
// or the call fails, else the answer, read uncached before the semaphore is given back. Frame 0x30: s0 +0x10, ra +0x20.
int32_t sceCdNcmdDiskReady()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20, w114::kRa);
    w114::save(frame, 0x10, w114::kS0);
    if (_sceCd_ncmd_prechk(2u) == 0)
        return 0;
    const uint32_t receive = kData_Buf_CdNcmdReceive_t198;
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    const int32_t status = sceSifCallRpc(gptr<void>(kData_Sif_ClientCdNcmd_t190), 0xeu, 0u, 0u, 0,
                                         static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(receive))), 4, 0u,
                                         0u);
    const auto signal = [] {
        (void)SignalSema(static_cast<uint64_t>(
            static_cast<int64_t>(::ga2::load<int32_t>(kData_Word_CdNcmdSema_t190))));
    };
    if (status < 0)
    {
        signal();
        return 0;
    }
    const uint32_t id = ::ga2::load<uint32_t>(kData_Word_CdNcmdSema_t190);
    const int32_t answer = ::ga2::load<int32_t>(receive | 0x20000000u);
    (void)SignalSema(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(id))));
    return answer;
}
GA2_END_DISC_NS
