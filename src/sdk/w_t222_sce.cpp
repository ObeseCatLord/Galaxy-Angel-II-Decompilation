// t222: sceRename (C05918) over the file service and sceSifStopModule (C05942) over the load-file service.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx222r(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // Copies the string into the 0x400 bytes at `to`, the terminator included; a string that fills them is cut at the last.
    void copyPath222(uint32_t to, uint32_t from)
    {
        uint32_t length = 0;
        const uint8_t first = load<uint8_t>(from);
        store<uint8_t>(to, first);
        if (first != 0u)
        {
            while (static_cast<int32_t>(++length) < 0x400)
            {
                const uint8_t byte = load<uint8_t>(from + length);
                store<uint8_t>(to + length, byte);
                if (byte == 0u)
                    break;
            }
        }
        if (length == 0x400u)
            store<uint8_t>(to + 0x3ffu, 0u);
    }

    // The 0xfc argument bytes: seven rounds of four doublewords (all loaded, then all stored), then three doublewords and a
    // word, all loaded first.
    void copyArgs222(uint32_t to, uint32_t from)
    {
        for (uint32_t round = 0; round < 7u; ++round, from += 0x20u, to += 0x20u)
        {
            uint64_t q[4];
            for (uint32_t i = 0; i < 4u; ++i)
                q[i] = load<uint64_t>(from + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                store<uint64_t>(to + 8u * i, q[i]);
        }
        uint64_t q[3];
        for (uint32_t i = 0; i < 3u; ++i)
            q[i] = load<uint64_t>(from + 8u * i);
        const uint32_t word = load<uint32_t>(from + 0x18u);
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint64_t>(to + 8u * i, q[i]);
        store<uint32_t>(to + 0x18u, word);
    }
}

// orig zettai 0x00276860, mugen-1 0x00292460, mugen-2 0x00278320, eigou-1 0x0029f1e0, eigou-2 0x002934e0; cluster C05918
// sceRename (SDK symbol database match): function 0x11 of the file service, the two paths at +0xc and +0x40c of the request
// (0x80c bytes). -11 when the call or the IOP fails, else the result the command handler leaves at sp+0x30. Frame 0xc0.
int32_t sceRename(gptr<const char> from, gptr<const char> to)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0xb0u, w114::kRa);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202, receive = kData_FsReceive_t202;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    copyPath222(send + 0xcu, from.addr);
    copyPath222(send + 0x40cu, to.addr);
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_Str_RenameSema_t222);
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sx222r(sp + 0x10u)));
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(send, sema);
    Sce_SifWriteBackDCache(gptr<void>(send), 0x80c);
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, 0u);
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), 0x11u, 0u, sx222r(send), 0x80c, sx222r(receive), 4, 0u, 0u,
                               0) < 0)
    {
        (void)DeleteSema(sx222r(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sx222r(sema));
        return -11;
    }
    (void)WaitSema(sx222r(sema));
    (void)DeleteSema(sx222r(sema));
    return load<int32_t>(sp + 0x30u);
}

// orig zettai 0x002780b8, mugen-1 0x00293cb8, mugen-2 0x00279b78, eigou-1 0x002a0a38, eigou-2 0x00294d38; cluster C05942
// sceSifStopModule (SDK symbol database match): function 7 of the load-file service for module `id` with at most 0xfc bytes
// of arguments. -65536 when the client cannot be bound, -65540 when the SIF state check fails, -65537 when the call fails;
// else the word at +0 of the answer, the word at +4 going to *result. Frame 0x90.
int32_t sceSifStopModule(int32_t id, int64_t argLength, gptr<const void> args, gptr<int32_t> result)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x70u, 22u);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x80u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS5);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x30u, w114::kS2);
    if (_lf_bind() < 0)
        return -65536;
    if (Sce_ThreeWordsAllDiffer() != 0)
        return -65540;
    const uint32_t block = kData_Buf_LfReceive_t190;
    store<uint32_t>(block, static_cast<uint32_t>(id));
    if (args.addr == 0u)
        store<uint32_t>(block + 4u, 0u);
    else if (argLength >= 0xfd)
    {
        copyArgs222(block + 0x104u, args.addr);
        store<uint32_t>(block + 4u, 0xfcu);
    }
    else
    {
        (void)Libc_memcpy(gptr<void>(block + 0x104u), args, static_cast<uint32_t>(argLength));
        store<uint32_t>(block + 4u, static_cast<uint32_t>(argLength));
    }
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientLf_t190), 7u, 0u, sx222r(block), 0x200, sx222r(block), 8, 0u, 0u) < 0)
        return -65537;
    const int32_t second = load<int32_t>(block + 4u);
    const int32_t first = load<int32_t>(block);
    store<int32_t>(result.addr, second);
    return first;
}
GA2_END_DISC_NS
