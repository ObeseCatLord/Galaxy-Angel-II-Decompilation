// t222: sceCdDiskReady (C05214), and the thread that runs the libcdvd completion callback (C05199).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx222c(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void print222c(uint32_t format, uint64_t arg1 = 0u, uint64_t arg2 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, arg2, 0u, 0u, 0u, 0u, 0u);
    }

    void delay222c()
    {
        for (int32_t wait = 0xfffff; wait != -1; --wait)
            ::ga2::abi::spin(7u); // the seven instructions of one round
    }

    void signal222c() { (void)SignalSema(sx222c(load<uint32_t>(kData_Word_CdRcmdSema_t107))); }
}

// orig zettai 0x0024cb80, mugen-1 0x00266780, mugen-2 0x0024e630, eigou-1 0x002734f8, eigou-2 0x002677f0; cluster C05214
// sceCdDiskReady (SDK symbol database match): asks server 0x8000059c whether the drive is ready. 6 (-1 for mode 8) when
// another command holds the semaphore or the call fails. After 17 rounds without a server the old form is used instead.
// Frame 0x90: s0..s6 +0x10..+0x70, ra +0x80.
int32_t sceCdDiskReady(uint64_t mode)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x70u, 22u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x80u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS5);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    if (load<int32_t>(kData_Word_CdDebug_t192) > 0)
        print222c(kData_Str_CdDiskReady_t222);
    cmd_sem_init();
    const uint32_t id = load<uint32_t>(kData_Word_CdRcmdSema_t107);
#if GA2_DISC_IS(EIGOU_2)
    const int32_t taken = PollSema_C07394(sx222c(id));
#else
    const int32_t taken = PollSema_C05772(sx222c(id));
#endif
    if (static_cast<uint32_t>(taken) != load<uint32_t>(kData_Word_CdRcmdSema_t107))
        return mode == 8u ? -1 : 6;
    (void)sceSifInitRpc_C05861();
    const uint32_t client = kData_Sif_ClientCdReady_t192, send = kData_Buf_CdReadySend_t192,
                   answer = kData_Buf_CdDiskReceive_t222;
    if (load<int32_t>(kData_Word_CdReadyBound_t192) < 0)
    {
        int32_t rounds = 0;
        for (;;)
        {
            if (sceSifBindRpc(gptr<void>(client), 0x8000059cu, 0u) < 0)
            {
                if (load<int32_t>(kData_Word_CdDebug_t192) > 0)
                    print222c(kData_Str_CdReadyBindErr_t192);
                delay222c();
                continue;
            }
            if (load<uint32_t>(client + 0x24u) != 0u)
                break;
            if (!(rounds < 0x11))
            {
                signal222c();
                return sceCdDiskReady_old(mode);
            }
            delay222c();
            ++rounds;
        }
        store<uint32_t>(kData_Word_CdReadyBound_t192, 0u);
    }
    const int32_t wasEnabled = DIntr();
    store<uint32_t>(kData_Word_CdReadyFlag_t192, 0u);
    if (wasEnabled != 0)
        (void)EIntr();
    store<uint32_t>(send, static_cast<uint32_t>(mode));
    Sce_SifWriteBackDCache(gptr<void>(send), 4);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(client), 0u, 0u, sx222c(send), 4, sx222c(answer), 4, 0u, 0u) < 0)
    {
        signal222c();
        return mode == 8u ? -1 : 6;
    }
    if (load<int32_t>(kData_Word_CdDebug_t192) > 0)
        print222c(kData_Str_CdReadyEnded_t192);
    const int32_t result = load<int32_t>(answer | 0x20000000u);
    signal222c();
    return result;
}

// orig zettai 0x0024b958, mugen-1 0x00265558, mugen-2 0x0024d408, eigou-1 0x002722d0, eigou-2 0x002665c8; cluster C05199
// The loop of the callback thread: waits for its semaphore, ends the thread when the thread id word is -1 (clearing the
// three state words first), otherwise calls the registered function with its argument under the registered gp. Frame 0xa0:
// s0..s7 and fp +0..+0x80, ra +0x90. The other entry points in the cluster's range are separate functions.
void Sce_CdCallbackThread_C05199()
{
    ::ga2::GuestFrame frame(0xa0u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u * i, w114::kS0 + i);
    w114::save(frame, 0x80u, 30u);
    w114::save(frame, 0x90u, w114::kRa);
    for (;;)
    {
        (void)WaitSema(sx222c(load<uint32_t>(kData_Word_CdCallbackSema_t222)));
        if (load<uint32_t>(kData_Word_CdCallbackThread_t222) == 0xffffffffu)
        {
            store<uint32_t>(kData_Word_CdCallbackBusy_t222, 0u);
            store<uint32_t>(kData_Word_CdCallbackThread_t222, 0u);
            store<uint32_t>(kData_Word_CdCallbackStarted_t222, 0u);
            store<uint32_t>(kData_Word_CdCallbackExit_t222, 0u);
            ExitDeleteThread();
        }
        if (load<int32_t>(kData_Word_CdDebug_t192) > 0)
            print222c(kData_Str_CdCallback_t222, sx222c(load<uint32_t>(kData_Ptr_CdCallback_t222)),
                      sx222c(load<uint32_t>(kData_Word_CdCallbackArg_t222)));
        const uint32_t function = load<uint32_t>(kData_Ptr_CdCallback_t222);
        if (function != 0u && load<uint32_t>(kData_Word_CdCallbackArg_t222) != 0u)
        {
            ::ga2::GpScope gp(load<uint32_t>(kData_Word_CdCallbackGp_t222));
            ::ga2::call<void(uint64_t)>(function, sx222c(load<uint32_t>(kData_Word_CdCallbackArg_t222)));
        }
        store<uint32_t>(kData_Word_CdCallbackBusy_t222, 0u);
    }
}
GA2_END_DISC_NS
