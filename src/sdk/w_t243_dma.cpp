// t243: libdma's receive start and watch, and the pad library's port count query and interrupt handler. Names are SDK
// symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/ee.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx243d(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x002490a0, mugen-1 0x00262ca0, mugen-2 0x0024ab50, eigou-1 0x0026fa18, eigou-2 0x00263d10; cluster C05138
// sceDmaRecv: waits for the channel, clears QWC and starts a chain transfer to memory (CHCR: direction bit cleared,
// mode chain, start). Frame 0x20: s0 +0, ra +0x10.
void sceDmaRecv(gptr<uint32_t> channel)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_WaitDma_C05128(channel);
    const uint32_t ch = channel.addr;
    const uint32_t chcr = load<uint32_t>(ch);
    store<uint32_t>(ch + 0x20u, 0u);
    store<uint32_t>(ch, (chcr & 0xfffffff2u) | 0x104u);
}

// orig zettai 0x00249220, mugen-1 0x00262e20, mugen-2 0x0024acd0, eigou-1 0x0026fb98, eigou-2 0x00263e90; cluster C05142
// sceDmaWatch: with mode 1 does not wait and returns 1 while the channel's MADR is below `address` (unsigned, whole
// registers); with any other mode waits in WatchDma and returns 0. Frame 0x10: ra at +0.
int32_t sceDmaWatch(gptr<uint32_t> channel, uint64_t address, uint64_t mode, uint64_t limit)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    if (mode == 1u)
        return sx243d(load<uint32_t>(channel.addr + 0x10u)) < address ? 1 : 0;
    (void)WatchDma(channel, address, limit);
    return 0;
}

// orig zettai 0x0024b488, mugen-1 0x00265088, mugen-2 0x0024cf38, eigou-1 0x00271e00, eigou-2 0x002660f8; cluster C05188
// scePadGetPortMax: command 0xc to the pad module; the word +0xc of the answer, or 0 when the call fails. Frame 0x30:
// ninth argument +0, s0 +0x10, ra +0x20.
int32_t scePadGetPortMax()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t buffer = kData_Buf_PadRpc_t189;
    store<uint32_t>(buffer, 0xcu);
    store<uint32_t>(frame.addr(), 0u);
    const int32_t sent = sceSifCallRpc(gptr<void>(kData_Obj_PadClient_t189), 1u, 0u, sx243d(buffer), 0x80,
                                       sx243d(buffer), 0x80, 0u, 0u);
    if (sent >= 0)
        return load<int32_t>(buffer + 0xcu);
    return 0;
}

// orig zettai 0x0024a1a0, mugen-1 0x00263da0, mugen-2 0x0024bc50, eigou-1 0x00270b18, eigou-2 0x00264e10; cluster C05168
// _pad_intr_hdr: when the pad DMA callback is set, calls it under the recorded gp with the word at +0xc of the packet; a1
// passes through. Then enables interrupts. Frame 0x20: s0 +0, ra +0x10.
void _pad_intr_hdr(gptr<void> packet, uint64_t data)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t callback = load<uint32_t>(kData_Word_PadDmaCallback_t186);
    w114::save(frame, 0x10u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    if (callback != 0u)
    {
        ::ga2::GpScope gp(load<uint32_t>(kData_Word_PadCallbackGp_t186));
        (void)::ga2::call<uint64_t(int32_t, uint64_t)>(callback, load<int32_t>(packet.addr + 0xcu), data);
    }
    ::ga2::cop0::sync();
    ::ga2::cop0::ei();
}
GA2_END_DISC_NS
