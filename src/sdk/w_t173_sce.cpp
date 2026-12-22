// t173: the CD command sync polls, the IPU feed initialisation and StartThread.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sx173(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // the level above which the sync calls announce that they wait ("N cmd wait" / "S cmd wait": no conversions, so the
    // registers a1..t3, which the original leaves as they are, do not reach the output)
    void announceWait173(uint32_t message)
    {
        if (at<int32_t>(kData_Word_CdVerbose_t173) > 0)
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(message), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x0024c368, mugen-1 0x00265f68, mugen-2 0x0024de18, eigou-1 0x00272ce0, eigou-2 0x00266fd8; cluster C05209
// sceCdSync (SDK symbol database match). mode 0 (the whole register): waits, DelayThread(4000) per turn, until the busy
// word is 0 and the N command RPC client is idle, and returns 0. Any other mode: 1 when busy (the word, else the client),
// else 0, without waiting.
int32_t sceCdSync(uint64_t mode)
{
    const gptr<void> client(kData_Obj_CdNCmdClient_t173);
    if (mode == 0u)
    {
        announceWait173(kData_Str_CdNCmdWait_t173);
        for (;;)
        {
            if (at<uint32_t>(kData_Word_CdBusy_t173) == 0u && sceSifCheckStatRpc(client) == 0)
                return 0;
            (void)DelayThread(4000u);
            ::ga2::abi::spin();
        }
    }
    if (at<uint32_t>(kData_Word_CdBusy_t173) != 0u)
        return 1;
    return sceSifCheckStatRpc(client) != 0 ? 1 : 0;
}

// orig zettai 0x0024c408, mugen-1 0x00266008, mugen-2 0x0024deb8, eigou-1 0x00272d80, eigou-2 0x00267078; cluster C05210
// sceCdSyncS (SDK symbol database match). mode 0 (the whole register): waits, DelayThread(4000) per turn, until the S
// command RPC client is idle, and returns 0. Any other mode: the client's state (sceSifCheckStatRpc's result).
int32_t sceCdSyncS(uint64_t mode)
{
    const gptr<void> client(kData_Obj_CdSCmdClient_t173);
    if (mode != 0u)
        return sceSifCheckStatRpc(client);
    announceWait173(kData_Str_CdSCmdWait_t173);
    while (sceSifCheckStatRpc(client) != 0)
    {
        (void)DelayThread(4000u);
        ::ga2::abi::spin();
    }
    return 0;
}

// orig zettai 0x00243660, mugen-1 0x0025d260, mugen-2 0x00245110, eigou-1 0x00269f60, eigou-2 0x0025e2d0; cluster C05011
// Initialises the IPU feed state (the object in front of which its semaphore id lies): the stores of the listing, then,
// when the id word was negative before them, a semaphore (max 1, count 1; the other words of the parameter block are what
// the stack holds) whose id is stored; then Game_SetIpuFeedEnd_C05036(0), whose result is returned. eigou-1's layout has
// one more word, so the stores from +0x60 on differ there. Descriptive name. Frame 0x30: the parameter block at +0.
int32_t Game_InitIpuFeed_C05011()
{
    ::ga2::GuestFrame frame(0x30u);
    const int32_t previous = at<int32_t>(kData_Word_IpuFeedSema_t161);
    const gptr<void> state(kData_Obj_IpuFeed_t161);
    const auto sw = [&](uint32_t offset, uint32_t value) { field<uint32_t>(state, offset) = value; };
    sw(0x1a4, 0x3fffu);
    sw(0x1b4, 0x4000u);
    sw(0x1b8, 0x2000u);
    sw(0x1bc, 4u);
    sw(0x1c0, 0x80u);
    sw(0x1c8, 0x1e0u);
    sw(0x1cc, 0x280u);
    sw(0x1d4, 0x1c0u);
    sw(0x1d8, 0u);
    sw(0x0, 0u);
    sw(0x54, 0u);
    sw(0x58, 0u);
    sw(0x5c, 0u);
#if GA2_DISC_IS(EIGOU_1)
    sw(0x60, 0u);
    sw(0x64, 1u);
    sw(0x68, 1u);
    sw(0x6c, 0u);
    sw(0x70, 0u);
    sw(0x78, 0u);
    sw(0x7c, 0u);
    sw(0x80, 0u);
    sw(0x50, 0u);
    sw(0x84, 0u);
    sw(0x88, 0u);
#else
    sw(0x60, 1u);
    sw(0x64, 1u);
    sw(0x68, 0u);
    sw(0x6c, 0u);
    sw(0x74, 0u);
    sw(0x78, 0u);
    sw(0x7c, 0u);
    sw(0x50, 0u);
    sw(0x80, 0u);
    sw(0x84, 0u);
#endif
    sw(0x198, 0u);
    sw(0x19c, 1u);
    sw(0x1a0, 0x3fffu);
    sw(0x1a8, 0u);
    sw(0x1b0, 0u);
    field<uint16_t>(state, 0x11c) = 0u;
    sw(0x1c4, 0x280u);
    sw(0x1d0, 0u);
    if (previous < 0)
    {
        field<uint32_t>(frame.ptr<void>(), 0x8) = 1u;
        field<uint32_t>(frame.ptr<void>(), 0x4) = 1u;
        const int32_t id = CreateSema(sx173(frame.addr()));
        at<int32_t>(kData_Word_IpuFeedSema_t161) = id;
    }
    return Game_SetIpuFeedEnd_C05036(0u);
}

// orig zettai 0x00270860, mugen-1 0x0028c460, mugen-2 0x00272320, eigou-1 0x002991e0, eigou-2 0x0028d4e0; cluster C05827
// StartThread (SDK symbol database match). -1 when Status.IE is clear or DIntr says interrupts were off. ReferThreadStatus
// into the frame: its negative result is returned; a status other than 0x10 (dormant) gives -1. Else the 0x2a0 byte context
// below the top of the thread's stack is cleared (quadwords 0x00..0x1b0 and 0x200..0x270), the argument (low word, sign
// extended) stored at +0x40, the words at +0x1c0/+0x1d0/+0x1e0/+0x1f0 widened to doublewords followed by a zero
// doubleword, EIntr, and _StartThread with both whole argument registers. Frame 0x70: the thread status at +0.
int32_t StartThread(uint64_t id, uint64_t arg)
{
    ::ga2::GuestFrame frame(0x70u);
    if (Sce_StatusIeClear_C05812() != 0)
        return -1;
    if (DIntr() == 0)
        return -1;
    const int32_t referred = ReferThreadStatus(id, sx173(frame.addr()));
    const uint32_t status = field<uint32_t>(frame.ptr<void>(), 0x0);
    if (referred < 0)
    {
        (void)EIntr();
        return referred;
    }
    if (status != 0x10u)
    {
        (void)EIntr();
        return -1;
    }
    const uint32_t stack = field<uint32_t>(frame.ptr<void>(), 0x8);
    const uint32_t stackSize = field<uint32_t>(frame.ptr<void>(), 0xc);
    const uint32_t context = stack + stackSize - 0x2a0u;
    // sq ignores the low four bits of the address
    const auto clearQuad = [&](uint32_t offset) {
        const uint32_t quad = (context + offset) & ~0xfu;
        at<uint64_t>(quad) = 0u;
        at<uint64_t>(quad + 8u) = 0u;
    };
    for (uint32_t offset = 0x0u; offset <= 0x1b0u; offset += 0x10u)
        clearQuad(offset);
    for (uint32_t offset = 0x200u; offset <= 0x270u; offset += 0x10u)
        clearQuad(offset);
    at<uint64_t>(context + 0x40u) = sx173(static_cast<uint32_t>(arg));
    for (uint32_t offset = 0x1c0u; offset <= 0x1f0u; offset += 0x10u)
    {
        const uint32_t word = at<uint32_t>(context + offset);
        at<uint64_t>(context + offset) = sx173(word);
        at<uint64_t>(context + offset + 8u) = 0u;
    }
    (void)EIntr();
    return _StartThread(id, arg);
}
GA2_END_DISC_NS
