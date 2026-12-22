// Wave t186, sdk: the SIF RPC server loop, a one-word RPC call and the pad library's DMA callback setter. Names are the SDK
// symbol database matches of the dossiers, except C05930 (descriptive).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
}

// orig zettai 0x00273b20, mugen-1 0x0028f720, mugen-2 0x002755e0, eigou-1 0x0029c4a0, eigou-2 0x002907a0; cluster C05883
// sceSifRpcLoop(qd) (SDK symbol match): serves the requests of the queue one after another and sleeps while there is none.
// Never returns. Frame 0x20: s0 +0, ra +0x10.
void sceSifRpcLoop(::ga2::gptr<void> qd)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    for (;;)
    {
        const gptr<void> request = sceSifGetNextRequest(qd);
        if (request.addr != 0u)
            (void)sceSifExecRequest(request);
        else
            (void)SleepThread();
    }
}

// orig zettai 0x00277910, mugen-1 0x00293510, mugen-2 0x002793d0, eigou-1 0x002a0290, eigou-2 0x00294590; cluster C05930
// Unnamed SDK routine: 0 while the gate word is negative; else sends the one word `value` as RPC function 2 and returns the
// word received, or -1 when the call fails. Frame 0x30: ninth argument +0, s0 +0x10, ra +0x20.
int32_t Sce_RpcCallWord_C05930(uint32_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20, w114::kRa);
    w114::save(frame, 0x10, w114::kS0);
    if (load<int32_t>(kData_Word_PadRpcReady_t186) < 0)
        return 0;
    store<uint32_t>(kData_Buf_RpcWordSend_t186, value);
    store<uint32_t>(frame.addr(), 0u);
    const int32_t status = sceSifCallRpc(gptr<void>(kData_Sif_ClientWord_t186), 2u, 0u, kData_Buf_RpcWordSend_t186, 4,
                                         kData_Buf_RpcWordReceive_t186, 4, 0u, 0u);
    const int32_t received = load<int32_t>(kData_Buf_RpcWordReceive_t186);
    return status < 0 ? -1 : received;
}

// orig zettai 0x0024b628, mugen-1 0x00265228, mugen-2 0x0024d0d8, eigou-1 0x00271fa0, eigou-2 0x00266298; cluster C05192
// scePadSetDmaCallback(callback) (SDK symbol match): returns the previous callback. Setting none (the whole register is 0)
// clears the word and tells the IOP (packet 0x18, 0); setting the first one tells it (0x18, 1) and, like replacing one,
// records gp and stores the callback with interrupts disabled. A refused RPC is repeated. The routines behind the return
// are not part of this function. Frame 0x80.
int32_t scePadSetDmaCallback(uint64_t callback)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x20, w114::kS1);
    w114::save(frame, 0x70, w114::kRa);
    w114::save(frame, 0x60, w114::kS5);
    w114::save(frame, 0x40, w114::kS3);
    w114::save(frame, 0x10, w114::kS0);
    const uint32_t sp = frame.addr(), packet = kData_Buf_PadPacket_t186;
    const int32_t previous = load<int32_t>(kData_Word_PadDmaCallback_t186);
    const auto send = [&] {
        while (sceSifCallRpc(gptr<void>(kData_Sif_ClientPad_t186), 1u, 0u, packet, 0x80, packet, 0x80, 0u, 0u) < 0)
        {
            store<uint32_t>(sp, 0u);
            ::ga2::abi::spin(8u);
        }
    };
    if (callback == 0u)
    {
        store<uint32_t>(packet, 0x18u);
        store<uint32_t>(kData_Word_PadDmaCallback_t186, 0u);
        store<uint32_t>(packet + 4u, 0u);
        store<uint32_t>(sp, 0u);
        send();
        return previous;
    }
    if (previous == 0)
    {
        store<uint32_t>(packet, 0x18u);
        store<uint32_t>(packet + 4u, 1u);
        store<uint32_t>(sp, 0u);
        send();
    }
    const int32_t wasEnabled = DIntr();
    store<uint32_t>(kData_Word_PadCallbackGp_t186, static_cast<uint32_t>(w114::reg(28u)));
    store<uint32_t>(kData_Word_PadDmaCallback_t186, static_cast<uint32_t>(callback));
    if (wasEnabled == 1)
        (void)EIntr();
    return previous;
}
GA2_END_DISC_NS
