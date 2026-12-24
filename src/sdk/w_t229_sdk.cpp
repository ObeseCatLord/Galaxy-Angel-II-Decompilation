// t229: two memory card calls, the sceSd remote callback thread and a SCREAM request.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t229.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx229s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The memory card client block (t188): bound flag +0x24, parameters +0x80, receive areas +0x500 and +0x1700,
    // result +0x15c0, the caller's buffer +0x3700.
    bool mcBound229() { return load<uint32_t>(kData_McClient_t188 + 0x24u) != 0u; }
    int32_t mcPoll229()
    {
#if GA2_DISC_IS(EIGOU_2)
        return PollSema_C07394(sx229s(load<uint32_t>(kData_Word_McSema_t188)));
#else
        return PollSema_C05772(sx229s(load<uint32_t>(kData_Word_McSema_t188)));
#endif
    }

    // The no-wait call with its ninth argument (0) in the frame. Success keeps the function number as the pending
    // operation, failure signals the semaphore; either way the call's own result is returned.
    int32_t mcSend229(const ::ga2::GuestFrame &frame, uint32_t function)
    {
        const uint32_t end = kAddr_Sce_mceIntrReadFixAlign_C05349 - 0x490u; // the plain end function, zettai 0x258eb0
        store<uint32_t>(frame.addr(), 0u);
        const int32_t sent = sceSifCallRpc(gptr<void>(kData_McClient_t188), function, 1u,
                                           sx229s(kData_McClient_t188 + 0x80u), 0x30,
                                           sx229s(kData_McClient_t188 + 0x15c0u), 4, sx229s(end), 0u);
        if (sent != 0)
            (void)SignalSema(sx229s(load<uint32_t>(kData_Word_McSema_t188)));
        else
            store<uint32_t>(kData_Word_McPending_t188, function);
        return sent;
    }

    // s0..s5 and ra of the two memory card calls' 0x80 byte frame.
    void mcSave229(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x50u, w114::kS4);
        w114::save(frame, 0x40u, w114::kS3);
        w114::save(frame, 0x30u, w114::kS2);
        w114::save(frame, 0x20u, w114::kS1);
        w114::save(frame, 0x70u, w114::kRa);
        w114::save(frame, 0x60u, w114::kS5);
        w114::save(frame, 0x10u, w114::kS0);
    }

    int32_t print229(uint32_t format)
    {
        return Libc_printf(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                           0.0f);
    }
}

// orig zettai 0x0025a968, mugen-1 0x00274568, mugen-2 0x0025c418, eigou-1 0x002812e8, eigou-2 0x002755d8; cluster C05372
// sceMcReadFast (SDK symbol match): the data arrives in the client's own area (+0x1700, 0x1000 bytes, written back); the
// caller's buffer address is kept at +0x3700. -100 unbound, -200 busy. Frame 0x80: the ninth argument +0, s0..s5
// +0x10..+0x60, ra +0x70.
int32_t sceMcReadFast(uint32_t fd, uint32_t buffer, uint32_t size)
{
    ::ga2::GuestFrame frame(0x80u);
    mcSave229(frame);
    if (!mcBound229())
        return -100;
    if (mcPoll229() < 0)
        return -200;
    const uint32_t params = kData_McClient_t188 + 0x80u;
    const uint32_t area = kData_McClient_t188 + 0x1700u;
    store<uint32_t>(params, fd);
    store<uint32_t>(params + 0xcu, size);
    store<uint32_t>(params + 0x1cu, kData_McClient_t188 + 0x500u);
    store<uint32_t>(params + 0x18u, area);
    store<uint32_t>(kData_McClient_t188 + 0x3700u, buffer);
    Sce_SifWriteBackDCache(gptr<void>(area), 0x1000);
    return mcSend229(frame, 0x16u);
}

// orig zettai 0x0025aa78, mugen-1 0x00274678, mugen-2 0x0025c528, eigou-1 0x002813f8, eigou-2 0x002756e8; cluster C05373
// sceMcWriteFast (SDK symbol match): the buffer is written back and sent by address. -100 unbound, -200 busy.
// Frame 0x80 as sceMcReadFast's.
int32_t sceMcWriteFast(uint32_t fd, gptr<void> buffer, int64_t size)
{
    ::ga2::GuestFrame frame(0x80u);
    mcSave229(frame);
    if (!mcBound229())
        return -100;
    if (mcPoll229() < 0)
        return -200;
    const uint32_t params = kData_McClient_t188 + 0x80u;
    store<uint32_t>(params, fd);
    store<uint32_t>(params + 0x1cu, kData_McClient_t188 + 0x500u);
    store<uint32_t>(params + 0x18u, buffer.addr);
    store<uint32_t>(params + 0xcu, static_cast<uint32_t>(size));
    Sce_SifWriteBackDCache(buffer, size);
    return mcSend229(frame, 0x1bu);
}

// orig zettai 0x0024dc70, mugen-1 0x00267870, mugen-2 0x0024f720, eigou-1 0x002745e8, eigou-2 0x002688e0; cluster C05235
// sceSdRemoteCallbackInit (SDK symbol match): once, clears its nine words, sets up the remote side and starts the
// callback thread (C05237) at `priority`. Returns the thread id, or -1 (already started, or no thread).
// Frame 0x60: the thread parameters +0, s0 +0x30, s1 +0x40, ra +0x50.
int32_t sceSdRemoteCallbackInit(uint32_t priority)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kEntry = 0x0024dea8u, kGp = 0x004ee3f0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kEntry = 0x00267aa8u, kGp = 0x0050bf70u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEntry = 0x0024f958u, kGp = 0x004f0070u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEntry = 0x00274820u, kGp = 0x0051a7f0u;
#else
    constexpr uint32_t kEntry = 0x00268b18u, kGp = 0x0050d3f0u;
#endif
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x40u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x50u, w114::kRa);
    const uint32_t sp = frame.addr();
    if (load<int32_t>(kData_Word_SdRemoteThread_t229) >= 0)
        return -1;
    for (const uint32_t offset : {8u, 0u, 4u, 0xcu, 0x10u, 0x14u, 0x18u, 0x1cu, 0x20u})
        store<uint32_t>(kData_Tab_SdRemoteWords_t229 + offset, 0u);
    // a2..t3 still hold the upper half (lui) of the words just cleared
    const uint64_t left = sx229s((kData_Tab_SdRemoteWords_t229 + 0x8000u) & 0xffff0000u);
    (void)sceSdRemote(1u, 0xe620u, left, left, left, left, left, left);
    store<uint32_t>(sp + 4u, kEntry);
    store<uint32_t>(sp + 8u, kData_Buf_SdRemoteStack_t229);
    store<uint32_t>(sp + 0xcu, 0x1000u);
    store<uint32_t>(sp + 0x14u, priority);
    store<uint32_t>(sp + 0x20u, kData_Str_SdRemoteOption_t229);
    store<uint32_t>(sp + 0x10u, kGp);
    const int32_t id = CreateThread(sx229s(sp));
    store<int32_t>(kData_Word_SdRemoteThread_t229, id);
    if (id < 0)
        return -1;
    store<int32_t>(sp + 0x20u, id);
    const int32_t started = StartThread(sx229s(static_cast<uint32_t>(id)), 0u);
    const int32_t kept = load<int32_t>(sp + 0x20u);
    if (started >= 0)
        return kept;
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_SdRemoteThreadFail_t229), 0u, 0u, 0u, 0u, 0u, 0u,
                                              0u);
    return -1;
}

// orig zettai 0x0025b918, mugen-1 0x00275518, mugen-2 0x0025d3c8, eigou-1 0x00282298, eigou-2 0x00276588; cluster C05388
// descriptive name: once, sends the word `first` by RPC function 0x3c (keeping the other two arguments for the end of
// it), waiting for the client first. A later call only reports it (the quiet word, else a message) and returns that.
// Frame 0x60: the ninth argument +0, ra +0x10, s3..s0 (quadwords) +0x20..+0x50.
int32_t Sce_ScreamRequestOnce_C05388(uint32_t first, uint32_t keptWord, uint64_t keptLong)
{
    ::ga2::GuestFrame frame(0x60u);
    auto save128 = [&](uint32_t offset, unsigned r) { ::ga2::store128(frame.addr() + offset, ::ga2::g_env.ctx->r[r]); };
    const uint32_t started = load<uint32_t>(kData_Word_ScreamBankStarted_t229);
    save128(0x50u, 16u);
    save128(0x40u, 17u);
    save128(0x30u, 18u);
    save128(0x20u, 19u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(kData_Word_ScreamBankClear_t229, 0u);
    if (started != 0u)
    {
        const uint32_t quiet = load<uint32_t>(kData_Word_QueueQuiet_t186);
        if (quiet != 0u)
            return static_cast<int32_t>(quiet);
        return print229(kData_Str_ScreamBankAlready_t229);
    }
    const uint32_t send = kData_Buf_ScreamBankSend_t229, receive = kData_Buf_ScreamBankReceive_t229,
                   client = kData_Obj_ScreamBankClient_t229;
    store<uint32_t>(kData_Obj_ScreamBankArgs_t229, keptWord);
    store<uint64_t>(kData_Obj_ScreamBankArgs_t229 + 8u, keptLong);
    store<uint32_t>(receive, 0xffffffffu);
    store<uint32_t>(send, first);
    while (sceSifCheckStatRpc(gptr<void>(client)) != 0)
    {
        if (load<uint32_t>(kData_Word_QueueQuiet_t186) == 0u)
            (void)print229(kData_Str_ScreamBankBusy_t229);
        (void)Sce_ScreamPollCallbacks_C05375();
        (void)FlushCache(0u);
        ::ga2::abi::spin(11u);
    }
    store<uint32_t>(kData_Word_ScreamBankStarted_t229, 1u);
    store<uint32_t>(frame.addr(), 0u);
    return sceSifCallRpc(gptr<void>(client), 0x3cu, 1u, sx229s(send), 4, sx229s(receive), 4, 0u, 0u);
}

GA2_END_DISC_NS
