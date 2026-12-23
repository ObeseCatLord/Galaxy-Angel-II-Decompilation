// t189: the pad library's version query, two memory card library calls and libkernel's LoadExecPS2 wrapper. Names are
// from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxSdk189(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t wordSdk189(uint32_t address) { return ::ga2::load<uint32_t>(address); }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kMcEnd189 = 0x00258eb0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kMcEnd189 = 0x00272ab0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kMcEnd189 = 0x0025a960u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMcEnd189 = 0x0027f830u;
#else
    constexpr uint32_t kMcEnd189 = 0x00273b20u;
#endif

    int32_t pollSema189(uint32_t id)
    {
#if GA2_DISC_IS(EIGOU_2)
        return PollSema_C07394(sxSdk189(id));
#else
        return PollSema_C05772(sxSdk189(id));
#endif
    }

    // The memory card call of function `number` with its argument words already in the send buffer: nothing without a
    // bound client (-0x64) or with the semaphore taken (-0xc8); else the RPC (no wait, result in one word): 0 and the
    // command recorded, or the semaphore given back and -0x5b.
    template <class Store>
    int32_t memoryCard189(uint32_t number, uint32_t sp, Store &&store)
    {
        const uint32_t client = kData_Obj_McClient_t189;
        if (wordSdk189(client + 0x24u) == 0u)
            return -100;
        if (pollSema189(wordSdk189(kData_Word_McSema_t189)) < 0)
            return -200;
        store(kData_Buf_McSend_t189);
        ::ga2::store<uint32_t>(sp, 0u);
        const int32_t sent = sceSifCallRpc(gptr<void>(client), number, 1u, sxSdk189(kData_Buf_McSend_t189), 0x30,
                                           sxSdk189(kData_Buf_McResult_t189), 4, sxSdk189(kMcEnd189), 0u);
        if (sent != 0)
        {
            SignalSema(sxSdk189(wordSdk189(kData_Word_McSema_t189)));
            return -91;
        }
        ::ga2::store<uint32_t>(kData_Word_McCommand_t189, number);
        return 0;
    }
}

// orig zettai 0x0024b558, mugen-1 0x00265158, mugen-2 0x0024d008, eigou-1 0x00271ed0, eigou-2 0x002661c8; cluster C05190
// scePadGetModVersion: command 0x12 to the pad module; the word +0xc of the answer, or 0 when the call fails.
int32_t scePadGetModVersion()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t buffer = kData_Buf_PadRpc_t189;
    ::ga2::store<uint32_t>(buffer, 0x12u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    const int32_t sent = sceSifCallRpc(gptr<void>(kData_Obj_PadClient_t189), 1u, 0u, sxSdk189(buffer), 0x80,
                                       sxSdk189(buffer), 0x80, 0u, 0u);
    if (sent >= 0)
        return static_cast<int32_t>(wordSdk189(buffer + 0xcu));
    return 0;
}

// orig zettai 0x002591a0, mugen-1 0x00272da0, mugen-2 0x0025ac50, eigou-1 0x0027fb20, eigou-2 0x00273e10; cluster C05347
// sceMcClose: memory card function 3 with the file descriptor at send +0.
int32_t sceMcClose(uint32_t fd)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x40u, w114::kRa);
    w114::save(frame, 0x30u, w114::kS2);
    return memoryCard189(3u, frame.addr(), [fd](uint32_t send) { ::ga2::store<uint32_t>(send, fd); });
}

// orig zettai 0x00259cb0, mugen-1 0x002738b0, mugen-2 0x0025b760, eigou-1 0x00280630, eigou-2 0x00274920; cluster C05358
// sceMcFormat: memory card function 0x10 with port and slot at send +4 and +8.
int32_t sceMcFormat(uint32_t port, uint32_t slot)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x50u, w114::kRa);
    w114::save(frame, 0x40u, w114::kS3);
    return memoryCard189(0x10u, frame.addr(), [port, slot](uint32_t send) {
        ::ga2::store<uint32_t>(send + 4u, port);
        ::ga2::store<uint32_t>(send + 8u, slot);
    });
}

// orig zettai 0x00279398, mugen-1 0x00294f98, mugen-2 0x0027ae58, eigou-1 0x002a1d18, eigou-2 0x00296018; cluster C05981
// LoadExecPS2: copies the name and the arguments into the kernel area (C05979), sets the TLB up again (C05980) and
// tail-calls _LoadExecPS2 (kernel call 6) with the copies; returns what that returns (on the console it does not).
int32_t LoadExecPS2(uint64_t name, int64_t count, gptr<void> argv)
{
    // the port serves this SDK entry itself: a direct call from another native must not go around that
    if (::ga2::native::replaced(kAddr_LoadExecPS2))
        return ::ga2::abi::callout<int32_t>(kAddr_LoadExecPS2, name, count, argv);
    uint64_t copied;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x10u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x20u, w114::kRa);
        copied = sxSdk189(static_cast<uint32_t>(Sce_CopyArgsToKernel_C05979(name, count, argv)));
        (void)Sce_JumpInitTLB_C05980();
    }
    const uint32_t area = wordSdk189(kData_Word_KernelArgBase_t159) + 4u;
    return _LoadExecPS2(copied, static_cast<uint64_t>(count), sxSdk189(area));
}
GA2_END_DISC_NS
