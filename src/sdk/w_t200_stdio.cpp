// t200: two SDK file I/O calls sent to the IOP's file server: the generic "name" call and sceWrite.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    inline uint64_t wordValue200(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
}

// orig zettai 0x275958, mugen-1 0x291558, mugen-2 0x277418, eigou-1 0x29e2d8, eigou-2 0x2925d8; cluster C05906
// _sceCallCode: copies the name (at most 0x3FF characters and the terminator) into the send block, waits for the server
// by a semaphore it creates, and calls file server function `function`. Returns the word the reply leaves on the stack,
// or -11 when the call or the server refuses.
int32_t _sceCallCode(gptr<const char> name, uint32_t function)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0xa0, 22u);
    w114::save(frame, 0x50, w114::kS1);
    w114::save(frame, 0xb0, 23u);
    w114::save(frame, 0x70, w114::kS3);
    w114::save(frame, 0xc0, w114::kRa);
    w114::save(frame, 0x90, w114::kS5);
    w114::save(frame, 0x80, w114::kS4);
    w114::save(frame, 0x60, w114::kS2);
    w114::save(frame, 0x40, w114::kS0);
    const uint32_t send = kData_Buf_FsSend_t200;
    const uint32_t text = name.addr;
    (void)_sceFsWaitS();
    if (::ga2::load<uint32_t>(kData_Word_FsInitDone_t200) == 0u)
        (void)sceFsInit();

    uint32_t length = 0u;
    const uint8_t first = ::ga2::load<uint8_t>(text);
    ::ga2::store<uint8_t>(send + 0xcu, first);
    if (first != 0u)
    {
        while (++length < 0x400u)
        {
            const uint8_t c = ::ga2::load<uint8_t>(text + length);
            ::ga2::store<uint8_t>(send + 0xcu + length, c);
            if (c == 0u)
                break;
        }
    }
    if (length == 0x400u)
    {
        ::ga2::store<uint8_t>(send + 0x40bu, 0u);
        length = 0x3ffu;
    }

    const uint32_t param = frame.addr() + 0x10u;
    ::ga2::store<uint32_t>(frame.addr() + 0x14u, 1u);
    ::ga2::store<uint32_t>(frame.addr() + 0x24u, kData_Str_CodeSema_t200);
    ::ga2::store<uint32_t>(frame.addr() + 0x18u, 0u);
    const int32_t sema = CreateSema(wordValue200(param));
    ::ga2::store<uint32_t>(send + 4u, frame.addr() + 0x30u);
    ::ga2::store<uint32_t>(send, static_cast<uint32_t>(sema));
    ::ga2::store<uint32_t>(send + 8u, 4u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    ::ga2::store<uint32_t>(frame.addr() + 8u, 0u);
    const uint64_t semaValue = wordValue200(static_cast<uint32_t>(sema));
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_Sif_ClientFs_t200), function, 0u, send,
                               static_cast<int64_t>(length) + 0xd, kData_Buf_FsReceive_t200, 4, 0u, 0u, 0) < 0)
    {
        (void)DeleteSema(semaValue);
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t accepted = ::ga2::load<uint32_t>(kData_Buf_FsReceive_t200 | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (accepted == 0u)
    {
        (void)DeleteSema(semaValue);
        return -11;
    }
    (void)WaitSema(semaValue);
    (void)DeleteSema(semaValue);
    return ::ga2::load<int32_t>(frame.addr() + 0x30u);
}

// orig zettai 0x275128, mugen-1 0x290d28, mugen-2 0x276be8, eigou-1 0x29daa8, eigou-2 0x291da8; cluster C05903
// sceWrite: file server function 3 on an open descriptor (-9 otherwise). The bytes up to the next 16-byte boundary of
// `buffer` travel in the send block, read through the uncached alias after the cache is written back (unless the flag
// word says the buffer is uncached already). With flag 0x8000 the call does not wait: the semaphore id is noted in a
// free slot of the pending table and sent negated, and 0 is returned at once.
int32_t sceWrite(uint64_t fd, gptr<const void> buffer, int64_t size)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0xa0, 22u);
    w114::save(frame, 0x50, w114::kS1);
    w114::save(frame, 0xc0, 30u);
    w114::save(frame, 0x60, w114::kS2);
    w114::save(frame, 0x40, w114::kS0);
    w114::save(frame, 0xd0, w114::kRa);
    w114::save(frame, 0xb0, 23u);
    w114::save(frame, 0x90, w114::kS5);
    w114::save(frame, 0x80, w114::kS4);
    w114::save(frame, 0x70, w114::kS3);
    const uint32_t send = kData_Buf_FsSend_t200;
    const uint32_t entry = get_iob(fd).addr;
    (void)_sceFsWaitS();
    uint32_t flags = 0u;
    if (::ga2::load<uint32_t>(kData_Word_FsInitDone_t200) != 0u && entry != 0u)
        flags = ::ga2::load<uint32_t>(entry + 4u);
    if (flags == 0u)
    {
        (void)Sce_SignalFioSema_C05892();
        return -9;
    }

    const uint32_t file = ::ga2::load<uint32_t>(entry);
    ::ga2::store<uint32_t>(send + 0xcu, file);
    ::ga2::store<uint32_t>(send + 0x2cu,
                           static_cast<uint32_t>(static_cast<int32_t>(entry - kData_Table_FsIob_t200) >> 4));
    ::ga2::store<uint32_t>(frame.addr() + 0x14u, 1u);
    ::ga2::store<uint32_t>(frame.addr() + 0x24u, kData_Str_WriteSema_t200);
    const uint32_t noWait = flags & 0x8000u;
    uint32_t address = buffer.addr;
    ::ga2::store<uint32_t>(send + 0x14u, static_cast<uint32_t>(size));
    ::ga2::store<uint32_t>(send + 0x10u, address);
    ::ga2::store<uint32_t>(frame.addr() + 0x18u, 0u);
    const int32_t sema = CreateSema(wordValue200(frame.addr() + 0x10u));
    const uint64_t semaValue = wordValue200(static_cast<uint32_t>(sema));
    ::ga2::store<uint32_t>(send + 8u, 4u);
    ::ga2::store<uint32_t>(send + 4u, frame.addr() + 0x30u);
    ::ga2::store<uint32_t>(send, static_cast<uint32_t>(sema));

    if (noWait != 0u)
    {
        (void)WaitSema(wordValue200(::ga2::load<uint32_t>(kData_Word_QueueSema_t200)));
        for (uint32_t i = 0u; i < 0x20u; ++i)
        {
            const uint32_t slot = kData_Table_WriteSema_t200 + 4u * i;
            if (::ga2::load<int32_t>(slot) == -1)
            {
                const uint32_t pending = ::ga2::load<uint32_t>(send);
                ::ga2::store<uint32_t>(slot, pending);
                ::ga2::store<uint32_t>(send, 0u - pending);
                break;
            }
        }
        (void)SignalSema(wordValue200(::ga2::load<uint32_t>(kData_Word_QueueSema_t200)));
    }

    int64_t head = (address & 0xfu) != 0u ? static_cast<int64_t>(0x10u - (address & 0xfu)) : 0;
    if (size < head)
        head = size;
    if ((flags & 0x20000000u) == 0u)
        Sce_SifWriteBackDCache(gptr<void>(address), size);
    address |= 0x20000000u;
    ::ga2::store<uint32_t>(send + 0x18u, static_cast<uint32_t>(head));
    if (head > 0)
    {
        uint32_t i = 0u;
        do
        {
            ::ga2::store<uint8_t>(send + 0x1cu + i, ::ga2::load<uint8_t>(address + i));
            ++i;
        } while (static_cast<int64_t>(static_cast<int32_t>(i)) < head);
    }

    ::ga2::store<uint32_t>(frame.addr(), 0u);
    ::ga2::store<uint32_t>(frame.addr() + 8u, noWait);
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_Sif_ClientFs_t200), 3u, 0u, send, 0x30, kData_Buf_FsReceive_t200, 4,
                               0u, 0u, static_cast<int32_t>(noWait)) < 0)
    {
        (void)DeleteSema(semaValue);
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t accepted = ::ga2::load<uint32_t>(kData_Buf_FsReceive_t200 | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (accepted == 0u)
    {
        (void)DeleteSema(semaValue);
        return -11;
    }
    if (noWait != 0u)
    {
        (void)DeleteSema(semaValue);
        return 0;
    }
    (void)WaitSema(semaValue);
    (void)DeleteSema(semaValue);
    return ::ga2::load<int32_t>(frame.addr() + 0x30u);
}

GA2_END_DISC_NS
