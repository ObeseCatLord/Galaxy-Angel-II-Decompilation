// t219: sceFormat, sceChstat, sceMount and sceDevctl over the file service (the protocol of sceLseek, t202): the request
// block, the per-call semaphore, the RPC and the reply word. Names from the SDK symbol database. These four never use the
// no-wait table.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t219.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxFs219(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // A name of at most 0x3ff characters and its terminator, byte by byte (read, then written). Returns its length; a name
    // of 0x400 characters or more is cut to 0x3ff.
    uint32_t copyName219(uint32_t from, uint32_t to)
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
        {
            store<uint8_t>(to + 0x3ffu, 0u);
            length = 0x3ffu;
        }
        return length;
    }

    // Four doublewords are read (ldl / ldr) and then written (sdl / sdr).
    void move32_219(uint32_t to, uint32_t from)
    {
        uint8_t block[32];
        std::memcpy(block, &::ga2::at<uint8_t>(from), 32);
        std::memcpy(&::ga2::at<uint8_t>(to), block, 32);
    }

    // The semaphore of this request: the parameter block at sp+0x10 (1 at +4, the name at +0x14, 0 at +8).
    uint32_t openRequest219(uint32_t sp, uint32_t name)
    {
        store<uint32_t>(sp + 0x14u, 1u);
        store<uint32_t>(sp + 0x24u, name);
        store<uint32_t>(sp + 0x18u, 0u);
        return static_cast<uint32_t>(CreateSema(sxFs219(sp + 0x10u)));
    }

    // The RPC, the reply word (read uncached, before the FIO semaphore is given back) and the result the command handler
    // leaves at sp+0x30. -11 when the call or the IOP fails.
    int32_t finishRequest219(uint32_t sp, uint32_t function, int64_t sendSize, uint32_t sema)
    {
        const uint32_t receive = kData_FsReceive_t202;
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 8u, 0u);
        if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), function, 0u, sxFs219(kData_FsSend_t202), sendSize,
                                   sxFs219(receive), 4, 0u, 0u, 0) < 0)
        {
            (void)DeleteSema(sxFs219(sema));
            (void)Sce_SignalFioSema_C05892();
            return -11;
        }
        const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
        (void)Sce_SignalFioSema_C05892();
        if (reply == 0u)
        {
            (void)DeleteSema(sxFs219(sema));
            return -11;
        }
        (void)WaitSema(sxFs219(sema));
        (void)DeleteSema(sxFs219(sema));
        return load<int32_t>(sp + 0x30u);
    }
}

// orig zettai 0x00275d00, mugen-1 0x00291900, mugen-2 0x002777c0, eigou-1 0x0029e680, eigou-2 0x00292980; cluster C05910
// sceFormat (SDK symbol database match): function 0xe of the file service. -7 for an argument block over 0x400 bytes
// (signed 64-bit test; a negative length copies nothing but is sent). Frame 0xd0.
int32_t sceFormat(gptr<const char> device, gptr<const char> blockDevice, gptr<void> argument, int64_t length)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0xc0u, w114::kRa);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    (void)copyName219(device.addr, send + 0xcu);
    if (blockDevice.addr != 0u)
        (void)copyName219(blockDevice.addr, send + 0x40cu);
    else
        store<uint8_t>(send + 0x40cu, 0u);
    if (length > 0x400)
    {
        (void)Sce_SignalFioSema_C05892();
        return -7;
    }
    if (length > 0)
    {
        uint32_t i = 0u;
        do
        {
            const uint8_t byte = load<uint8_t>(argument.addr + i);
            store<uint8_t>(send + 0x80cu + i, byte);
            ++i;
        } while (static_cast<int64_t>(i) < length);
    }
    store<uint32_t>(send + 0xc0cu, static_cast<uint32_t>(length));
    const uint32_t sema = openRequest219(sp, kData_StrFormatSema_t219);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send, sema);
    Sce_SifWriteBackDCache(gptr<void>(send), 0xc10);
    return finishRequest219(sp, 0xeu, 0xc10, sema);
}

// orig zettai 0x00276610, mugen-1 0x00292210, mugen-2 0x002780d0, eigou-1 0x0029ef90, eigou-2 0x00293290; cluster C05917
// sceChstat (SDK symbol database match): function 0xd of the file service; the 64-byte status block goes to +0x10, the
// name to +0x50 and the request is as long as the name needs. Frame 0xe0.
int32_t sceChstat(gptr<const char> name, gptr<void> status, int32_t bits)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0xd0u, w114::kRa);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x50u, w114::kS1);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    const uint32_t length = copyName219(name.addr, send + 0x50u);
    move32_219(send + 0x10u, status.addr);
    move32_219(send + 0x30u, status.addr + 0x20u);
    store<uint32_t>(send + 0xcu, static_cast<uint32_t>(bits));
    const uint32_t sema = openRequest219(sp, kData_StrChstatSema_t219);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send, sema);
    Sce_SifWriteBackDCache(gptr<void>(send), 0x450);
    return finishRequest219(sp, 0xdu, static_cast<int64_t>(static_cast<int32_t>(length + 0x51u)), sema);
}

// orig zettai 0x00276c38, mugen-1 0x00292838, mugen-2 0x002786f8, eigou-1 0x0029f5b8, eigou-2 0x002938b8; cluster C05921
// sceMount (SDK symbol database match): function 0x14 of the file service. The two names at +0xc and +0x40c, the argument
// block at +0x80c, the flag and the length behind it; -7 as sceFormat. Frame 0xe0.
int32_t sceMount(gptr<const char> fileSystem, gptr<const char> blockDevice, int32_t flag, gptr<void> argument,
                 int64_t length)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0xd0u, w114::kRa);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    (void)copyName219(fileSystem.addr, send + 0xcu);
    (void)copyName219(blockDevice.addr, send + 0x40cu);
    if (length > 0x400)
    {
        (void)Sce_SignalFioSema_C05892();
        return -7;
    }
    if (length > 0)
    {
        uint32_t i = 0u;
        do
        {
            const uint8_t byte = load<uint8_t>(argument.addr + i);
            store<uint8_t>(send + 0x80cu + i, byte);
            ++i;
        } while (static_cast<int64_t>(i) < length);
    }
    store<uint32_t>(send + 0xc10u, static_cast<uint32_t>(length));
    store<uint32_t>(send + 0xc0cu, static_cast<uint32_t>(flag));
    const uint32_t sema = openRequest219(sp, kData_StrMountSema_t219);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send, sema);
    Sce_SifWriteBackDCache(gptr<void>(send), 0xc14);
    return finishRequest219(sp, 0x14u, 0xc14, sema);
}

// orig zettai 0x00277118, mugen-1 0x00292d18, mugen-2 0x00278bd8, eigou-1 0x0029fa98, eigou-2 0x00293d98; cluster C05924
// sceDevctl (SDK symbol database match): function 0x17 of the file service. -22 for an argument or result buffer over
// 0x400 bytes (unsigned 64-bit). The command 0x4601 has an argument record {?, count, buffer, unit}: nothing to do with a
// count of 0 (returns 0), -22 with a unit of 0; otherwise its buffer is written back and it goes as function 0x1c.
// Frame 0xe0: the result buffer pointer at +0x34.
int32_t sceDevctl(gptr<const char> device, uint64_t command, gptr<void> argument, uint64_t length, gptr<void> buffer,
                  uint64_t bufferLength)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0xd0u, w114::kRa);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x80u, w114::kS4);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    store<uint32_t>(sp + 0x34u, buffer.addr);
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    (void)copyName219(device.addr, send + 0xcu);
    if (!(length < 0x401u) || !(bufferLength < 0x401u))
    {
        (void)Sce_SignalFioSema_C05892();
        return -22;
    }
    if (command == 0x4601u)
    {
        if (load<uint32_t>(argument.addr + 4u) == 0u)
        {
            (void)Sce_SignalFioSema_C05892();
            return 0;
        }
        if (load<uint32_t>(argument.addr + 0xcu) == 0u)
        {
            (void)Sce_SignalFioSema_C05892();
            return -22;
        }
    }
    if (length != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint8_t byte = load<uint8_t>(argument.addr + i);
            store<uint8_t>(send + 0x40cu + i, byte);
            ++i;
        } while (static_cast<uint64_t>(i) < length);
    }
    store<uint32_t>(send + 0x810u, static_cast<uint32_t>(length));
    store<uint32_t>(send + 0x80cu, static_cast<uint32_t>(command));
    const uint32_t sema = openRequest219(sp, kData_StrDevctlSema_t219);
    store<uint32_t>(send + 0x818u, static_cast<uint32_t>(bufferLength));
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    const uint32_t result = load<uint32_t>(sp + 0x34u);
    store<uint32_t>(send, sema);
    store<uint32_t>(send + 0x814u, result);
    uint32_t function = 0x17u;
    if (command == 0x4601u)
    {
        const uint32_t unit = load<uint32_t>(argument.addr + 0xcu);
        function = 0x1cu;
        const uint32_t count = load<uint32_t>(argument.addr + 4u);
        const uint32_t bytes = count * unit;
        Sce_SifWriteBackDCache(gptr<void>(load<uint32_t>(argument.addr + 8u)),
                               static_cast<int64_t>(static_cast<int32_t>(bytes)));
    }
    Sce_SifWriteBackDCache(gptr<void>(send), 0x81c);
    return finishRequest219(sp, function, 0x81c, sema);
}

GA2_END_DISC_NS
