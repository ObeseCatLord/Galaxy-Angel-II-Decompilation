// t223: sceIoctl2, sceSymlink and sceReadlink over the file service (the protocol of sceLseek, t202): the request block,
// the per-call semaphore, the RPC and the reply word. Names from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxFs223(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // A name of at most 0x3ff characters and its terminator, byte by byte (read, then written); a name of 0x400
    // characters or more is cut to 0x3ff.
    void copyName223(uint32_t from, uint32_t to)
    {
        uint8_t byte = load<uint8_t>(from);
        store<uint8_t>(to, byte);
        uint32_t length = 0u;
        if (byte != 0u)
        {
            do
            {
                ++length;
                if (!(length < 0x400u))
                    break;
                byte = load<uint8_t>(from + length);
                store<uint8_t>(to + length, byte);
            } while (byte != 0u);
        }
        if (length == 0x400u)
            store<uint8_t>(to + 0x3ffu, 0u);
    }

    // The semaphore of this request: the parameter block at sp+0x10 (1 at +4, the name at +0x14, 0 at +8).
    uint32_t openRequest223(uint32_t sp, uint32_t name)
    {
        store<uint32_t>(sp + 0x14u, 1u);
        store<uint32_t>(sp + 0x24u, name);
        store<uint32_t>(sp + 0x18u, 0u);
        return static_cast<uint32_t>(CreateSema(sxFs223(sp + 0x10u)));
    }

    // The RPC, the reply word (read uncached, before the FIO semaphore is given back) and the result the command handler
    // leaves at sp+0x30. -11 when the call or the IOP fails.
    int32_t finishRequest223(uint32_t sp, uint32_t function, int64_t sendSize, uint32_t sema)
    {
        const uint32_t receive = kData_FsReceive_t202;
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 8u, 0u);
        if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), function, 0u, sxFs223(kData_FsSend_t202), sendSize,
                                   sxFs223(receive), 4, 0u, 0u, 0) < 0)
        {
            (void)DeleteSema(sxFs223(sema));
            (void)Sce_SignalFioSema_C05892();
            return -11;
        }
        const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
        (void)Sce_SignalFioSema_C05892();
        if (reply == 0u)
        {
            (void)DeleteSema(sxFs223(sema));
            return -11;
        }
        (void)WaitSema(sxFs223(sema));
        (void)DeleteSema(sxFs223(sema));
        return load<int32_t>(sp + 0x30u);
    }
}

// orig zettai 0x002773c0, mugen-1 0x00292fc0, mugen-2 0x00278e80, eigou-1 0x0029fd40, eigou-2 0x00294040; cluster C05925
// sceSymlink (SDK symbol database match): function 0x18 of the file service, the two names at +0xc and +0x40c. Frame 0xc0.
int32_t sceSymlink(gptr<const char> existing, gptr<const char> link)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0xb0u, w114::kRa);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    copyName223(existing.addr, send + 0xcu);
    copyName223(link.addr, send + 0x40cu);
    const uint32_t sema = openRequest223(sp, kData_StrSymlinkSema_t223);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send, sema);
    store<uint32_t>(send + 8u, 4u);
    return finishRequest223(sp, 0x18u, 0x80c, sema);
}

// orig zettai 0x002775b8, mugen-1 0x002931b8, mugen-2 0x00279078, eigou-1 0x0029ff38, eigou-2 0x00294238; cluster C05926
// sceReadlink (SDK symbol database match): function 0x19 of the file service, the name at +0x14, the buffer at +0x10 and
// its size at +0xc; a size of 0x400 or more (as 64 bits, unsigned) becomes 0x3ff. The buffer is written back from the
// data cache first. Frame 0xe0.
int32_t sceReadlink(gptr<const char> path, gptr<void> buffer, uint64_t size)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0xd0u, w114::kRa);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    copyName223(path.addr, send + 0x14u);
    if (!(size < 0x400u))
        size = 0x3ffu;
    store<uint32_t>(send + 0x10u, buffer.addr);
    store<uint32_t>(send + 0xcu, static_cast<uint32_t>(size));
    Sce_SifWriteBackDCache(buffer, static_cast<int64_t>(size));
    const uint32_t sema = openRequest223(sp, kData_StrReadlinkSema_t223);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send, sema);
    store<uint32_t>(send + 8u, 4u);
    return finishRequest223(sp, 0x19u, 0x80c, sema);
}

// orig zettai 0x00275770, mugen-1 0x00291370, mugen-2 0x00277230, eigou-1 0x0029e0f0, eigou-2 0x002923f0; cluster C05905
// sceIoctl2 (SDK symbol database match): function 0x1a of the file service. -9 for a descriptor that is not open, -22 for
// a block over 0x400 bytes (the lengths compared as 64 bits, unsigned). The request holds the IOP's descriptor (+0xc),
// the command (+0x10), the argument bytes (+0x14), the answer buffer and its size (+0x414, +0x418) and the argument
// length (+0x41c). Frame 0xd0.
int32_t sceIoctl2(uint64_t fd, uint32_t command, uint64_t argument, uint64_t length, uint32_t buffer, uint64_t bufferLength)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0xc0u, w114::kRa);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    const uint32_t entry = get_iob(fd).addr;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    if (entry == 0u || load<uint32_t>(entry + 4u) == 0u)
    {
        (void)Sce_SignalFioSema_C05892();
        return -9;
    }
    if (!(length < 0x401u) || !(bufferLength < 0x401u))
    {
        (void)Sce_SignalFioSema_C05892();
        return -22;
    }
    if (argument != 0u)
        (void)Libc_memcpy(gptr<void>(send + 0x14u), gptr<const void>(static_cast<uint32_t>(argument)),
                          static_cast<uint32_t>(length));
    else
        store<uint32_t>(send + 0x41cu, 0u);
    const uint32_t descriptor = load<uint32_t>(entry);
    store<uint32_t>(send + 0x10u, command);
    store<uint32_t>(send + 0xcu, descriptor);
    store<uint32_t>(send + 0x41cu, static_cast<uint32_t>(length));
    const uint32_t sema = openRequest223(sp, kData_StrIoctl2Sema_t223);
    store<uint32_t>(send + 0x418u, static_cast<uint32_t>(bufferLength));
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send + 0x414u, buffer);
    store<uint32_t>(send, sema);
    Sce_SifWriteBackDCache(gptr<void>(send), 0x420);
    return finishRequest223(sp, 0x1au, 0x420, sema);
}
GA2_END_DISC_NS
