// Wave t188, sdk: sceDmaSync, scePadInit2 (SDK symbol database matches) and the RPC exit (descriptive name).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x272c48, mugen-1 0x28e848, mugen-2 0x274708, eigou-1 0x29b5c8, eigou-2 0x28f8c8; cluster C05862
// Descriptive name: ends the SIF command layer (sceSifExitCmd) and clears the RPC layer's word.
void Sce_ExitSifRpc_C05862()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    (void)sceSifExitCmd();
    at<uint32_t>(kData_Word_SifRpcBound_t188) = 0u;
}

// orig zettai 0x2491e8, mugen-1 0x262de8, mugen-2 0x24ac98, eigou-1 0x26fb60, eigou-2 0x263e58; cluster C05141
// sceDmaSync: mode 1 (the whole register) returns the channel's start bit, any other waits for the channel and returns 0.
int32_t sceDmaSync(gptr<uint32_t> channel, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    if (mode == 1u)
        return static_cast<int32_t>((::ga2::load<uint32_t>(channel.addr) >> 8) & 1u);
    (void)Sce_WaitDma_C05128(channel);
    return 0;
}

// orig zettai 0x24a1e8, mugen-1 0x263de8, mugen-2 0x24bc98, eigou-1 0x270b60, eigou-2 0x264e58; cluster C05169
// scePadInit2: clears the four port records, asks the pad server to start (RPC function 1) and installs the handler of
// command 0x80000019 with interrupts disabled. Returns the server's result word, or 0 when the call fails.
int32_t scePadInit2()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    uint32_t record = kData_PadPorts_t188 + 0x84u;
    for (int32_t left = 3; left >= 0; --left, record += 0x1cu)
    {
        at<uint32_t>(record - 0x74u) = 0u;
        at<uint32_t>(record - 0x6cu) = 0u;
        at<uint32_t>(record - 0x70u) = 0u;
        at<uint32_t>(record - 4u) = 0u;
        at<uint32_t>(record + 4u) = 0u;
        at<uint32_t>(record) = 0u;
    }
    const uint32_t buffer = kData_PadBuffer_t188;
    const uint32_t version = at<uint32_t>(kData_Word_PadVersion_t188);
    at<uint32_t>(buffer + 0x10u) = 0u;
    at<uint32_t>(buffer) = 0x10u;
    at<uint32_t>(buffer + 0x14u) = version;
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_PadClient_t188), 1u, 0u, buffer, 0x80, buffer, 0x80, 0u, 0u) < 0)
        return 0;
    at<uint32_t>(kData_Word_PadInitialised_t188) = 0u;
    const int32_t enabled = DIntr();
    // the handler is in the gap before this function, 0x48 below it on every disc (zettai 0x24a1a0, cluster C05168)
    sceSifAddCmdHandler(static_cast<int32_t>(0x80000019u), kAddr_scePadInit2 - 0x48u, 0u);
    if (enabled == 1)
        (void)EIntr();
    return at<int32_t>(buffer + 0xcu);
}
GA2_END_DISC_NS
