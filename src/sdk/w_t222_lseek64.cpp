// t222: sceLseek64 over the file service (C05923), the protocol of sceLseek (t202) with a 64-bit offset and result.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx222l(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The semaphore of a no-wait request goes into the first free word of the 32 word table and is sent negated; with no
    // free word it is sent as it is.
    void keepNoWaitSema222()
    {
        (void)WaitSema(sx222l(load<uint32_t>(kData_FsNowaitSema_t202)));
        for (uint32_t i = 0u; i < 32u; ++i)
        {
            const uint32_t slot = kData_FsNowaitTable_t202 + 4u * i;
            if (load<uint32_t>(slot) == 0xffffffffu)
            {
                const uint32_t id = load<uint32_t>(kData_FsSend_t202);
                store<uint32_t>(slot, id);
                store<uint32_t>(kData_FsSend_t202, 0u - id);
                break;
            }
        }
        (void)SignalSema(sx222l(load<uint32_t>(kData_FsNowaitSema_t202)));
    }
}

// orig zettai 0x00276ed8, mugen-1 0x00292ad8, mugen-2 0x00278998, eigou-1 0x0029f858, eigou-2 0x00293b58; cluster C05923
// sceLseek64 (SDK symbol database match): function 0x16 of the file service, 0x20 bytes sent and 4 received. -9 for a
// descriptor that is not open (or before sceFsInit), -11 when the call fails; a no-wait descriptor (flag 0x8000) returns 0,
// otherwise the 64-bit position the command handler leaves at sp+0x30. Frame 0xc0.
int64_t sceLseek64(uint64_t fd, int64_t offset, int32_t whence)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xb0u, w114::kRa);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x60u, w114::kS2);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202, receive = kData_FsReceive_t202;
    const uint32_t entry = get_iob(fd).addr;
    (void)_sceFsWaitS();
    uint32_t flags = 0u;
    if (load<uint32_t>(kData_FsInitDone_t202) != 0u && entry != 0u)
        flags = load<uint32_t>(entry + 4u);
    if (flags == 0u)
    {
        (void)Sce_SignalFioSema_C05892();
        return -9;
    }
    store<uint32_t>(send + 0xcu, load<uint32_t>(entry));
    store<int64_t>(send + 0x10u, offset);
    store<uint32_t>(send + 0x18u, static_cast<uint32_t>(whence));
    store<uint32_t>(send + 0x1cu, static_cast<uint32_t>(static_cast<int32_t>(entry - kData_FsIobTable_t202) >> 4));
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_Str_Lseek64Sema_t222);
    const uint32_t noWait = flags & 0x8000u;
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sx222l(sp + 0x10u)));
    store<uint32_t>(send + 8u, 8u);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send, sema);
    if (noWait != 0u)
        keepNoWaitSema222();
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, noWait);
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), 0x16u, 0u, sx222l(send), 0x20, sx222l(receive), 4, 0u, 0u,
                               static_cast<int32_t>(noWait)) < 0)
    {
        (void)DeleteSema(sx222l(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sx222l(sema));
        return -11;
    }
    if (noWait != 0u)
    {
        (void)DeleteSema(sx222l(sema));
        return 0;
    }
    (void)WaitSema(sx222l(sema));
    (void)DeleteSema(sx222l(sema));
    return load<int64_t>(sp + 0x30u);
}
GA2_END_DISC_NS
