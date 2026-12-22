// t202: sceLseek and sceRead over the file service: the request block, the per-call semaphore, the table of no-wait
// semaphores and the RPC to the IOP. Names from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxFs202(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The semaphore of this request (parameter block at sp+0x10, its name string at +0x14 of it), the pointer to the result
    // slot (sp+0x30) and the id in the request block. Returns the id.
    uint32_t openRequest202(uint32_t sp, uint32_t name)
    {
        store<uint32_t>(sp + 0x14u, 1u);
        store<uint32_t>(sp + 0x24u, name);
        store<uint32_t>(sp + 0x18u, 0u);
        return static_cast<uint32_t>(CreateSema(sxFs202(sp + 0x10u)));
    }

    // The semaphore of a no-wait request goes into the first free word of the 32 word table and is sent negated. With no
    // free word it is sent as it is.
    void keepNoWaitSema202()
    {
        (void)WaitSema(sxFs202(load<uint32_t>(kData_FsNowaitSema_t202)));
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
        (void)SignalSema(sxFs202(load<uint32_t>(kData_FsNowaitSema_t202)));
    }

    // The RPC, the reply word (read uncached, before the FIO semaphore is given back) and, for a waiting request, the
    // result the command handler leaves at sp+0x30. -11 when the call or the IOP fails.
    int32_t finishRequest202(uint32_t sp, uint32_t function, int64_t sendSize, uint32_t sema, uint32_t noWait)
    {
        const uint32_t receive = kData_FsReceive_t202;
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 8u, noWait);
        if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), function, 0u, sxFs202(kData_FsSend_t202), sendSize,
                                   sxFs202(receive), 4, 0u, 0u, static_cast<int32_t>(noWait)) < 0)
        {
            (void)DeleteSema(sxFs202(sema));
            (void)Sce_SignalFioSema_C05892();
            return -11;
        }
        const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
        (void)Sce_SignalFioSema_C05892();
        if (reply == 0u)
        {
            (void)DeleteSema(sxFs202(sema));
            return -11;
        }
        if (noWait != 0u)
        {
            (void)DeleteSema(sxFs202(sema));
            return 0;
        }
        (void)WaitSema(sxFs202(sema));
        (void)DeleteSema(sxFs202(sema));
        return load<int32_t>(sp + 0x30u);
    }
}

// orig zettai 0x00274c78, mugen-1 0x00290878, mugen-2 0x00276738, eigou-1 0x0029d5f8, eigou-2 0x002918f8; cluster C05901
// sceLseek (SDK symbol database match): function 4 of the file service. -9 for a descriptor that is not open (or before
// sceFsInit), -11 when the call fails; a no-wait descriptor (flag 0x8000) returns 0. Frame 0xc0.
int32_t sceLseek(uint64_t fd, int32_t offset, int32_t whence)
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
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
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
    store<uint32_t>(send + 0x10u, static_cast<uint32_t>(offset));
    store<uint32_t>(send + 0x14u, static_cast<uint32_t>(whence));
    store<uint32_t>(send + 0x18u, static_cast<uint32_t>(static_cast<int32_t>(entry - kData_FsIobTable_t202) >> 4));
    const uint32_t noWait = flags & 0x8000u;
    const uint32_t sema = openRequest202(sp, kData_StrLseekSema_t202);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send, sema);
    if (noWait != 0u)
        keepNoWaitSema202();
    return finishRequest202(sp, 4u, 0x1c, sema, noWait);
}

// orig zettai 0x00274eb8, mugen-1 0x00290ab8, mugen-2 0x00276978, eigou-1 0x0029d838, eigou-2 0x00291b38; cluster C05902
// sceRead (SDK symbol database match): function 2 of the file service, the same protocol as sceLseek. The data buffer is
// written back first unless the descriptor carries flag 0x20000000. Frame 0xe0.
int32_t sceRead(uint64_t fd, gptr<void> buffer, int64_t size)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xd0u, w114::kRa);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x60u, w114::kS2);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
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
    store<uint32_t>(send + 0x1cu, static_cast<uint32_t>(static_cast<int32_t>(entry - kData_FsIobTable_t202) >> 4));
    const uint32_t noWait = flags & 0x8000u;
    store<uint32_t>(send + 0x10u, buffer.addr);
    store<uint32_t>(send + 0x14u, static_cast<uint32_t>(size));
    const uint32_t sema = openRequest202(sp, kData_StrReadSema_t202);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send, sema);
    if (noWait != 0u)
        keepNoWaitSema202();
    if ((flags & 0x20000000u) == 0u)
        Sce_SifWriteBackDCache(buffer, size);
    Sce_SifWriteBackDCache(gptr<void>(send), 0x20);
    return finishRequest202(sp, 2u, 0x20, sema, noWait);
}
GA2_END_DISC_NS
