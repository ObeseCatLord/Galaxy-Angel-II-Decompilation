// t210: three Scream command wrappers, two libpad functions and the C library's exit.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t210.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0025c2a8, mugen-1 0x00275ea8, mugen-2 0x0025dd58, eigou-1 0x00282c28, eigou-2 0x00276f18; cluster C05422
// descriptive name: queues Scream command 0x14 without data. Frame 0x10: ra +0.
int32_t Sce_ScreamCommand14_C05422()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x14u, 0, gptr<const uint8_t>(0u), 0u, 0u);
}

// orig zettai 0x0025c338, mugen-1 0x00275f38, mugen-2 0x0025dde8, eigou-1 0x00282cb8, eigou-2 0x00276fa8; cluster C05425
// descriptive name: queues Scream command 0x42 with the word in a0. Frame 0x20: the word +0, ra +0x10.
int32_t Sce_ScreamCommand42_C05425(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), value);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x42u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x0025c390, mugen-1 0x00275f90, mugen-2 0x0025de40, eigou-1 0x00282d10, eigou-2 0x00277000; cluster C05427
// descriptive name: queues Scream command 0x15 with the word in a0 and the callback and user data in a1 and a2.
// Frame 0x20: the word +0, ra +0x10.
int32_t Sce_ScreamCommand15_C05427(uint32_t value, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), value);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x15u, 4, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x0024a2e0, mugen-1 0x00263ee0, mugen-2 0x0024bd90, eigou-1 0x00270c58, eigou-2 0x00264f50; cluster C05170
// scePadEnd (SDK symbol database match): 1 when the library is not up. Otherwise drops the DMA callback and sends
// request 0xf; a refused RPC gives 0. Else removes the command handler 0x80000019 and returns the answer word of the
// packet; an answer of 1 clears the state word. Frame 0x40: s0 +0x10, s1 +0x20, ra +0x30; the ninth argument at +0.
int32_t scePadEnd()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    if (load<uint32_t>(kData_Word_PadEndState_t210) == 0u)
        return 1;
    (void)scePadSetDmaCallback(0u);
    const uint32_t packet = kData_Buf_PadPacket_t186;
    store<uint32_t>(packet, 0xfu);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientPad_t186), 1u, 0u, packet, 0x80, packet, 0x80, 0u, 0u) < 0)
        return 0;
    Common_C05855(static_cast<int32_t>(0x80000019u));
    const int32_t answer = load<int32_t>(packet + 0xcu);
    if (answer == 1)
        store<uint32_t>(kData_Word_PadEndState_t210, 0u);
    store<uint32_t>(kData_Word_PadEndState2_t210, 0u);
    return answer;
}

// orig zettai 0x0024b1d8, mugen-1 0x00264dd8, mugen-2 0x0024cc88, eigou-1 0x00271b50, eigou-2 0x00265e48; cluster C05184
// scePadSetButtonInfo (SDK symbol database match): sends request 0xa for the port and slot; a refused RPC gives 0.
// An answer of 1 sets the request state to 2. Returns the answer word (read again after that call). Frame 0x50: the ninth
// argument +0, s0 +0x10, s1 +0x20, s2 +0x30, ra +0x40.
int32_t scePadSetButtonInfo(uint32_t port, uint32_t slot, uint32_t info)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t packet = kData_Buf_PadPacket_t186;
    store<uint32_t>(packet + 0xcu, info);
    store<uint32_t>(packet, 0xau);
    store<uint32_t>(packet + 4u, port);
    store<uint32_t>(packet + 8u, slot);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientPad_t186), 1u, 0u, packet, 0x80, packet, 0x80, 0u, 0u) < 0)
        return 0;
    int32_t answer = load<int32_t>(packet + 0x10u);
    if (answer == 1)
    {
        (void)scePadSetReqState(static_cast<int32_t>(port), static_cast<int32_t>(slot), 2u);
        answer = load<int32_t>(packet + 0x10u);
    }
    return answer;
}

// orig zettai 0x00265378, mugen-1 0x00280f80, mugen-2 0x00266e28, eigou-1 0x0028dd00, eigou-2 0x00281ff0; cluster C05617
// exit (SDK symbol database match): calls the registered exit functions of every block of the reent's list (+0x148: next
// +0, count +4, functions from +8, last first), then the cleanup function (+0x3c) with the reent, then ends the program
// with the status (tail call). Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, ra +0x28.
void Libc_exit_C05617(uint64_t status)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x28u, w114::kRa);
        uint32_t block = load<uint32_t>(load<uint32_t>(kData_Ptr_Reent_t210) + 0x148u);
        while (block != 0u)
        {
            int32_t index = static_cast<int32_t>(load<uint32_t>(block + 4u) - 1u);
            if (index >= 0)
            {
                uint32_t slot = block + 8u + (static_cast<uint32_t>(index) << 2);
                do
                {
                    const uint32_t function = load<uint32_t>(slot);
                    slot -= 4u;
                    --index;
                    ::ga2::call<void()>(function);
                } while (index >= 0);
            }
            block = load<uint32_t>(block);
        }
        const uint32_t reent = load<uint32_t>(kData_Ptr_Reent_t210);
        const uint32_t cleanup = load<uint32_t>(reent + 0x3cu);
        if (cleanup != 0u)
            ::ga2::call<void(uint64_t)>(cleanup,
                                        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(reent))));
    }
    Sce_ExitStub_C00002(status);
}
GA2_END_DISC_NS
