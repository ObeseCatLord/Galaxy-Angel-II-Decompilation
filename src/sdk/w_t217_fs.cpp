// t217: function 5 of the file service (ioctl).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t217.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxf217(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // 0x400 bytes in chunks of four doublewords, each chunk loaded before it is stored
    void copyArgument217(uint32_t to, uint32_t from)
    {
        for (uint32_t done = 0u; done < 0x400u; done += 0x20u)
        {
            const uint64_t a = load<uint64_t>(from + done);
            const uint64_t b = load<uint64_t>(from + done + 8u);
            const uint64_t c = load<uint64_t>(from + done + 0x10u);
            const uint64_t d = load<uint64_t>(from + done + 0x18u);
            store<uint64_t>(to + done, a);
            store<uint64_t>(to + done + 8u, b);
            store<uint64_t>(to + done + 0x10u, c);
            store<uint64_t>(to + done + 0x18u, d);
        }
    }
}

// orig zettai 0x002753e8, mugen-1 0x00290fe8, mugen-2 0x00276ea8, eigou-1 0x0029dd68, eigou-2 0x00292068; cluster C05904
// descriptive name (the file service's ioctl, function 5). -9 for a descriptor that is not open. Command 1 stores to
// `buffer` whether a no-wait request is still out; 2 and 3 store the current record's result (32 or 64 bits). Every
// other command (compared as 64 bits) goes to the IOP with 0x400 argument bytes copied from `buffer` when it is not zero
// (also as 64 bits); -11 when the call or the IOP fails, else the word the command handler leaves at sp+0x30.
// Frame 0xc0: the stack arguments +0, the semaphore block +0x10, the result +0x30.
int32_t Sce_FileIoctl_C05904(uint64_t fd, int64_t command, uint64_t buffer)
{
    ::ga2::GuestFrame frame(0xc0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xb0u, w114::kRa);
    const uint32_t send = kData_FsSend_t202;
    const uint32_t user = static_cast<uint32_t>(buffer);
    const uint32_t entry = get_iob(fd).addr;
    (void)_sceFsWaitS();
    store<uint32_t>(kData_FsUserBuffer_t217, user);
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    bool open = false;
    if (entry != 0u && load<uint32_t>(entry + 4u) != 0u)
    {
        store<uint32_t>(send + 0x414u, 0u);
        open = true;
    }
    if (!open)
    {
        (void)Sce_SignalFioSema_C05892();
        return -9;
    }
    store<uint32_t>(send + 0x418u, 0u);
    if (command == 1)
    {
        (void)WaitSema(sxf217(load<uint32_t>(kData_FsNowaitSema_t202)));
        uint32_t busy = 0u;
        for (; busy < 32u; ++busy)
            if (load<uint32_t>(kData_FsNowaitTable_t202 + 4u * busy) != 0xffffffffu)
                break;
        if (busy == 32u)
            store<uint32_t>(load<uint32_t>(kData_FsUserBuffer_t217), 0u);
        else
            store<uint32_t>(load<uint32_t>(kData_FsUserBuffer_t217), 1u);
        (void)SignalSema(sxf217(load<uint32_t>(kData_FsNowaitSema_t202)));
        (void)Sce_SignalFioSema_C05892();
        return 0;
    }
    if (command == 2 || command == 3)
    {
        const uint32_t record =
            (load<uint32_t>(kData_FsRecordIndex_t217) * 0x440u + kData_FsRecords_t217) | 0x20000000u;
        if (command == 2)
            store<uint32_t>(user, load<uint32_t>(record));
        else
            store<uint64_t>(user, load<uint64_t>(record));
        (void)Sce_SignalFioSema_C05892();
        return 0;
    }

    const uint32_t descriptor = load<uint32_t>(entry);
    store<uint32_t>(send + 0x10u, static_cast<uint32_t>(command));
    store<uint32_t>(send + 0xcu, descriptor);
    if (buffer == 0u)
        store<uint32_t>(send + 0x41cu, 0u);
    else
    {
        store<uint32_t>(send + 0x41cu, 0x400u);
        copyArgument217(send + 0x14u, user);
    }
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_Str_FsIoctlSema_t217);
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sxf217(sp + 0x10u)));
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send, sema);
    Sce_SifWriteBackDCache(gptr<void>{send}, 0x420);
    const uint32_t receive = kData_FsReceive_t202;
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, 0u);
    if (sceFsSifCallRpc_C05887(gptr<void>{kData_FsClient_t202}, 5u, 0u, sxf217(send), 0x420, sxf217(receive), 4, 0u, 0u,
                               0) < 0)
    {
        (void)DeleteSema(sxf217(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sxf217(sema));
        return -11;
    }
    (void)WaitSema(sxf217(sema));
    (void)DeleteSema(sxf217(sema));
    return load<int32_t>(sp + 0x30u);
}
GA2_END_DISC_NS
