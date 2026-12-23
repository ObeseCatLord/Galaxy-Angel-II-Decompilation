// t224: sceMkdir, sceGetstat and sceSync over the file service (the protocol of sceLseek, t202): the request block, the
// per-call semaphore, the RPC and the reply word. Named after their semaphore strings (SceStdioMkdirSema,
// SceStdioGetstatSema, SceStdioSyncSema). None of the three writes the data cache back.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxFs224(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // A name of at most 0x3ff characters and its terminator, byte by byte (read, then written). Returns the number of
    // characters seen, 0x400 when no terminator came among the first 0x400.
    uint32_t copyName224(uint32_t from, uint32_t to)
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
        return length;
    }

    // The semaphore of this request: the parameter block at sp+0x10 (1 at +4, the name at +0x14, 0 at +8).
    uint32_t openRequest224(uint32_t sp, uint32_t name)
    {
        store<uint32_t>(sp + 0x14u, 1u);
        store<uint32_t>(sp + 0x24u, name);
        store<uint32_t>(sp + 0x18u, 0u);
        return static_cast<uint32_t>(CreateSema(sxFs224(sp + 0x10u)));
    }

    // The request head, the RPC, the reply word (read uncached, before the FIO semaphore is given back) and the result
    // the command handler leaves at sp+0x30. -11 when the call or the IOP fails.
    int32_t finishRequest224(uint32_t sp, uint32_t function, uint32_t sendSize, uint32_t sema)
    {
        const uint32_t send = kData_FsSend_t202, receive = kData_FsReceive_t202;
        store<uint32_t>(send + 4u, sp + 0x30u);
        store<uint32_t>(send, sema);
        store<uint32_t>(send + 8u, 4u);
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 8u, 0u);
        if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), function, 0u, sxFs224(send),
                                   static_cast<int64_t>(sendSize), sxFs224(receive), 4, 0u, 0u, 0) < 0)
        {
            (void)DeleteSema(sxFs224(sema));
            (void)Sce_SignalFioSema_C05892();
            return -11;
        }
        const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
        (void)Sce_SignalFioSema_C05892();
        if (reply == 0u)
        {
            (void)DeleteSema(sxFs224(sema));
            return -11;
        }
        (void)WaitSema(sxFs224(sema));
        (void)DeleteSema(sxFs224(sema));
        return load<int32_t>(sp + 0x30u);
    }

    void waitAndInit224()
    {
        (void)_sceFsWaitS();
        if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
            (void)sceFsInit();
    }

    // sceMkdir and sceGetstat: the name at +0x10, the second argument at +0xc, a request as long as the name needs.
    int32_t namedRequest224(uint32_t sp, uint32_t name, uint32_t argument, uint32_t function, uint32_t semaName)
    {
        const uint32_t send = kData_FsSend_t202;
        waitAndInit224();
        uint32_t length = copyName224(name, send + 0x10u);
        if (length == 0x400u)
        {
            store<uint8_t>(send + 0x40fu, 0u);
            length = 0x3ffu;
        }
        store<uint32_t>(send + 0xcu, argument);
        const uint32_t sema = openRequest224(sp, semaName);
        return finishRequest224(sp, function, length + 0x11u, sema);
    }

    void saveNamed224(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x50u, w114::kS1);
        w114::save(frame, 0xa0u, 22u);
        w114::save(frame, 0xb0u, 23u);
        w114::save(frame, 0x60u, w114::kS2);
        w114::save(frame, 0xc0u, w114::kRa);
        w114::save(frame, 0x90u, w114::kS5);
        w114::save(frame, 0x80u, w114::kS4);
        w114::save(frame, 0x70u, w114::kS3);
        w114::save(frame, 0x40u, w114::kS0);
    }
}

// orig zettai 0x00275b28, mugen-1 0x00291728, mugen-2 0x002775e8, eigou-1 0x0029e4a8, eigou-2 0x002927a8; cluster C05908
// sceMkdir: function 7 of the file service. Frame 0xd0.
int32_t sceMkdir(gptr<const char> name, int32_t mode)
{
    ::ga2::GuestFrame frame(0xd0u);
    saveNamed224(frame);
    return namedRequest224(frame.addr(), name.addr, static_cast<uint32_t>(mode), 7u, kData_Str_SceMkdirSema_t224);
}

// orig zettai 0x00276458, mugen-1 0x00292058, mugen-2 0x00277f18, eigou-1 0x0029edd8, eigou-2 0x002930d8; cluster C05916
// sceGetstat: function 0xc of the file service; the second argument is the address of the status block. Frame 0xd0.
int32_t sceGetstat(gptr<const char> name, gptr<void> status)
{
    ::ga2::GuestFrame frame(0xd0u);
    saveNamed224(frame);
    return namedRequest224(frame.addr(), name.addr, status.addr, 0xcu, kData_Str_SceGetstatSema_t224);
}

// orig zettai 0x00276a88, mugen-1 0x00292688, mugen-2 0x00278548, eigou-1 0x0029f408, eigou-2 0x00293708; cluster C05920
// sceSync: function 0x13 of the file service; the name at +0x14, the flag at +0x10, a request of 0x414 bytes. Frame 0xc0.
int32_t sceSync(gptr<const char> name, int32_t flag)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xb0u, w114::kRa);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x60u, w114::kS2);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    waitAndInit224();
    if (copyName224(name.addr, send + 0x14u) == 0x400u)
        store<uint8_t>(send + 0x413u, 0u);
    store<uint32_t>(send + 0x10u, static_cast<uint32_t>(flag));
    const uint32_t sema = openRequest224(sp, kData_Str_SceSyncSema_t224);
    return finishRequest224(sp, 0x13u, 0x414u, sema);
}

GA2_END_DISC_NS
