// t241: the sound server's thread routine and a table lookup that sends a sound command. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/data_addr_wave_t241.h"
#include "ga2/data_addr_wave_t87.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t sx241s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00213778, mugen-1 0x0022cfa8, mugen-2 0x00215228, eigou-1 0x00239ca8, eigou-2 0x0022e018; cluster C04321
// The table has a count at +8 and 16 byte entries from +0xC. An index (whole register, unsigned against the
// sign-extended count) not below the count prints two diagnostics and gives -1. Else, when the entry's word +0 is
// set, command 0x1C (C04245) is sent with `value` and base + the entry's word +8; returns 0. Frame 0x10: s0 +0, ra +8.
int32_t Game_SoundSendTableEntry_C04321(uint64_t index, uint32_t value, gptr<void> table, uint32_t base)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t count = load<uint32_t>(table.addr + 8u);
    const uint32_t entry = table.addr + 0xcu + (static_cast<uint32_t>(index) << 4u);
    if (!(index < sx241s(count)))
    {
        // the first print gets what the registers still hold
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_SndEntryRange_t241), sx241s(value),
                                                  sx241s(entry), sx241s(base), sx241s(value), 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7188), sx241s(count), 0u, 0u, 0u, 0u, 0u,
                                                  0u);
        return -1;
    }
    if (load<uint32_t>(entry) != 0u)
    {
        const uint32_t key = base + load<uint32_t>(entry + 8u);
        (void)Game_SoundCommand1C_C04245(value, static_cast<int64_t>(static_cast<int32_t>(key)));
    }
    return 0;
}

// orig zettai 0x00215a38, mugen-1 0x0022f268, mugen-2 0x002174e8, eigou-1 0x0023bf68, eigou-2 0x002302d8; cluster C04372
// The thread C04274 starts: registers service 0x12344321 with C04275 as its routine on this thread's queue and serves
// it (the server loop is a tail call and never returns). The queue and server record are the ones w_t226 names after
// the fast load server. Frame 0x10: s0 +0, ra +8.
void Game_SoundRpcThread_C04372()
{
    const uint32_t queue = kData_Obj_FastLoadQueue_t226;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kRa);
        const int32_t thread = GetThreadId();
        (void)sceSifSetRpcQueue(gptr<void>(queue), static_cast<uint32_t>(thread));
        (void)sceSifRegisterRpc(gptr<void>(kData_Obj_FastLoadServer_t226), 0x12344321u,
                                kAddr_Common_SetRequestBlock_C04275, kData_Buf_SoundRpcRecv_t241, 0u, 0u,
                                gptr<void>(queue));
    }
    sceSifRpcLoop(gptr<void>(queue));
}
GA2_END_DISC_NS
