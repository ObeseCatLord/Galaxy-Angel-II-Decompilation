// t187: SDK routines: kill of the own process, the file system's retrying RPC call, the IOP heap allocation, the MPEG bit
// peek and the DMA send of a given quadword count.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sign187(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x0026fef8, mugen-1 0x0028baf8, mugen-2 0x002719b8, eigou-1 0x00298878, eigou-2 0x0028cb78; cluster C05805
// Kill of process `pid`: only process 1 exists, and killing it exits with `status`; result 0. Frame 0x10.
int32_t Libc_Kill_C05805(int64_t pid, uint64_t status)
{
    ::ga2::GuestFrame frame(0x10u);
    if (pid == 1)
        Sce_Exit_C05982(status);
    return 0;
}

// orig zettai 0x00273cd8, mugen-1 0x0028f8d8, mugen-2 0x00275798, eigou-1 0x0029c658, eigou-2 0x00290958; cluster C05887
// sceSifCallRpc, repeated while it reports an error: up to 101 calls with a delay of 1000 us that doubles up to 128000 us.
// noWait != 0 gives up after the first failed call. Result 0 on success, else 1. Frame 0xc0.
int32_t sceFsSifCallRpc_C05887(gptr<void> client, uint32_t function, uint32_t mode, uint64_t send, int64_t sendSize,
                               uint64_t receive, int64_t receiveSize, uint64_t endFunction, uint32_t endParameter, int32_t noWait)
{
    ::ga2::GuestFrame frame(0xc0u);
    uint32_t step = 1u;
    uint32_t tries = 0u;
    for (;;)
    {
        const int32_t result = sceSifCallRpc(client, function, mode, send, sendSize, receive, receiveSize, endFunction,
                                             endParameter);
        if (result >= 0)
            return 0;
        if (noWait != 0)
            return 1;
        (void)DelayThread(sign187(step * 1000u));
        if (step < 127u)
            step <<= 1;
        ++tries;
        if (tries >= 101u)
            return 1;
    }
}

// orig zettai 0x00277820, mugen-1 0x00293420, mugen-2 0x002792e0, eigou-1 0x002a01a0, eigou-2 0x002944a0; cluster C05928
// Allocates `size` bytes of IOP heap through the heap service; 0 when the service is not bound or the call fails.
// Frame 0x30.
uint32_t sceSifAllocIopHeap_C05928(uint32_t size)
{
    ::ga2::GuestFrame frame(0x30u);
    if (at<int32_t>(kData_Word_IopHeapReady_t187) < 0)
        return 0u;
    at<uint32_t>(kData_Obj_IopHeapSend_t187) = size;
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    const int32_t result = sceSifCallRpc(gptr<void>(kData_Obj_IopHeapClient_t187), 1u, 0u, kData_Obj_IopHeapSend_t187, 4,
                                         kData_Obj_IopHeapReceive_t187, 4, 0u, 0u);
    if (result < 0)
        return 0u;
    return at<uint32_t>(kData_Obj_IopHeapReceive_t187);
}

// orig zettai 0x00255ec0, mugen-1 0x0026fac0, mugen-2 0x00257970, eigou-1 0x0027c840, eigou-2 0x00270b30; cluster C05304
// The next `n` bits of the MPEG stream without consuming them: when fewer than n are cached (or the cache is stale) the
// IPU is asked for the next 32 bits (command FDEC, 0x40000000) and the answer is cached. Frame 0x30.
uint32_t _sceMpegPeepBit_C05304(gptr<void> decoder, int64_t n)
{
    ::ga2::GuestFrame frame(0x30u);
    if (!(field<uint32_t>(decoder, 0x828) == 0u && !(static_cast<int64_t>(field<int32_t>(decoder, 0x84c)) < n)))
    {
        (void)Sce_WaitIpuIdle_C05306(decoder);
        ::ga2::store<uint32_t>(0x10002000u, 0x40000000u);
        field<uint32_t>(decoder, 0x828) = 0u;
        field<uint32_t>(decoder, 0x82c) = 0x40000000u;
        const uint64_t bits = _sceMpegWaitIpuIdle64(decoder);
        field<uint32_t>(decoder, 0x848) = static_cast<uint32_t>(bits);
        field<uint32_t>(decoder, 0x84c) = 0x20u;
    }
    return field<uint32_t>(decoder, 0x848) >> ((0u - static_cast<uint32_t>(n)) & 31u);
}

// orig zettai 0x00248fb0, mugen-1 0x00262bb0, mugen-2 0x0024aa60, eigou-1 0x0026f928, eigou-2 0x00263c20; cluster C05136
// Starts a normal DMA of `count` quadwords from `address` (scratchpad addresses are converted) on `channel`, after the
// channel is idle. Frame 0x40.
void sceDmaSendN_C05136(gptr<uint32_t> channel, uint32_t address, uint32_t count)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t madr = Sce_DmaAddrFromScratchpad(address);
    (void)Sce_WaitDma_C05128(channel);
    const uint32_t ch = channel.addr;
    if (::ga2::load<uint32_t>(ch + 0x10u) != 0xffffffffu)
        ::ga2::store<uint32_t>(ch + 0x10u, madr);
    const uint32_t chcr = ::ga2::load<uint32_t>(ch);
    ::ga2::store<uint32_t>(ch + 0x20u, count);
    ::ga2::store<uint32_t>(ch, (chcr & ~0xcu) | 0x101u);
}
GA2_END_DISC_NS
