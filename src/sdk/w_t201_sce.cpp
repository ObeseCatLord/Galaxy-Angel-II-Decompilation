// t201: libcdvd and libfileio (sceOpen, sceClose) functions and the reentrant raise wrapper. Names with "SDK symbol
// database" are matches of that database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t201.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx201(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The stack-argument call of the file service: endParameter and noWait are 0 (sp+0 and sp+8 of the caller).
    int32_t fioCall201(uint32_t sp, uint32_t function, uint32_t sendSize)
    {
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 8u, 0u);
        return sceFsSifCallRpc_C05887(gptr<void>(kData_Sif_ClientFio_t201), function, 0u, sx201(kData_Buf_FioPacket_t201),
                                      static_cast<int64_t>(sendSize), sx201(kData_Buf_FioReply_t201), 4, 0u, 0u, 0);
    }
}

// orig zettai 0x0024d018, mugen-1 0x00266c18, mugen-2 0x0024eac8, eigou-1 0x00273990, eigou-2 0x00267c88; cluster C05217
// SDK symbol database name sceCdGetDiskType: the disk type, with -1 (the failed query) turned into 0.
int32_t sceCdGetDiskType()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const int32_t type = sceCdGetDiskType2();
    return type == -1 ? 0 : type;
}

// orig zettai 0x0024d5e0, mugen-1 0x002671e0, mugen-2 0x0024f090, eigou-1 0x00273f58, eigou-2 0x00268250; cluster C05230
// SDK symbol database name sceCdStStat: stream command 6, with a message first when the debug level is positive.
int32_t sceCdStStat()
{
    ::ga2::GuestFrame frame(0x10u);
    const int32_t level = load<int32_t>(kData_Word_CdStreamDebug_t201);
    w114::save(frame, 0x0u, w114::kRa);
    if (level > 0)
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_CdStreamStat_t201), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    return sceCdStream(0u, 0u, 0u, 6u, sx201(kData_Buf_CdStreamMode_t201));
}

// orig zettai 0x00268518, mugen-1 0x00284120, mugen-2 0x00269fc8, eigou-1 0x00290ea0, eigou-2 0x00285190; cluster C05657
// descriptive name (newlib raise): _raise_r with the program's reentrancy pointer.
int32_t Libc_raise_C05657(uint64_t signal)
{
    return _raise_r(gptr<void>(load<uint32_t>(kData_Ptr_Reent_t201)), signal);
}

// orig zettai 0x00274870, mugen-1 0x00290470, mugen-2 0x00276330, eigou-1 0x0029d1f0, eigou-2 0x002914f0; cluster C05899
// SDK symbol database name sceOpen(path, flags, mode): -65540 when the three words check fails, -19 without a free file
// table entry, -11 when the call fails or the reply word is 0, the service's negative result, else the entry's index.
// Frame 0x150: semaphore parameters at +0x10, the result word the service writes at +0x30. Variadic: only a2 (the mode)
// is read; the variable arguments are stored at +0x120.
int32_t sceOpen(gptr<const char> path, uint32_t flags, uint64_t mode, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6,
                uint64_t a7)
{
    ::ga2::GuestFrame frame(0x150u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0xb0u, 23u);
    w114::save(frame, 0xc0u, 30u);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0xd0u, w114::kRa);
    w114::save(frame, 0xa0u, 22u);
    w114::save(frame, 0x90u, w114::kS5);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x60u, w114::kS2);
    store<uint64_t>(sp + 0x120u, mode);
    store<uint64_t>(sp + 0x128u, a3);
    store<uint64_t>(sp + 0x130u, a4);
    store<uint64_t>(sp + 0x138u, a5);
    store<uint64_t>(sp + 0x140u, a6);
    store<uint64_t>(sp + 0x148u, a7);
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_Word_FioInit_t201) == 0u)
        (void)sceFsInit();
    if (Sce_ThreeWordsAllDiff_C05895() != 0)
    {
        (void)Sce_SignalFioSema_C05892();
        return static_cast<int32_t>(0xfffefffcu);
    }
    const uint32_t entry = new_iob().addr;
    if (entry == 0u)
    {
        (void)Sce_SignalFioSema_C05892();
        return -19;
    }
    const uint32_t packet = kData_Buf_FioPacket_t201;
    const uint8_t first = load<uint8_t>(path.addr);
    store<uint8_t>(packet + 0x14u, first);
    if (first != 0u)
    {
        uint32_t i = 0u;
        for (;;)
        {
            ++i;
            if (i >= 0x400u)
                break;
            const uint8_t ch = load<uint8_t>(path.addr + i);
            store<uint8_t>(packet + 0x14u + i, ch);
            if (ch == 0u)
                break;
        }
        if (i == 0x400u)
            store<uint8_t>(packet + 0x413u, 0u);
    }
    const int32_t index = static_cast<int32_t>(entry - kData_Table_FioIob_t201) >> 4;
    store<uint32_t>(packet + 0xcu, flags & 0x7fffffffu);
    store<uint32_t>(packet + 0x10u, static_cast<uint32_t>(mode));
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_Str_SceOpenSema_t201);
    store<uint32_t>(packet + 0x414u, static_cast<uint32_t>(index));
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sx201(sp + 0x10u)));
    store<uint32_t>(packet + 4u, sp + 0x30u);
    store<uint32_t>(packet, sema);
    store<uint32_t>(packet + 8u, 4u);
    if (fioCall201(sp, 0u, 0x418u) < 0)
    {
        (void)DeleteSema(sx201(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t reply = load<uint32_t>(kData_Buf_FioReply_t201 | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sx201(sema));
        return -11;
    }
    (void)WaitSema(sx201(sema));
    (void)DeleteSema(sx201(sema));
    if (load<int32_t>(sp + 0x30u) < 0)
    {
        (void)WaitSema(sx201(load<uint32_t>(kData_Word_FioIobSema_t201)));
        store<uint32_t>(entry + 4u, 0u);
        (void)SignalSema(sx201(load<uint32_t>(kData_Word_FioIobSema_t201)));
        return load<int32_t>(sp + 0x30u);
    }
    (void)WaitSema(sx201(load<uint32_t>(kData_Word_FioIobSema_t201)));
    const uint32_t used = load<uint32_t>(entry + 4u);
    const uint32_t handle = load<uint32_t>(sp + 0x30u);
    const uint32_t tableSema = load<uint32_t>(kData_Word_FioIobSema_t201);
    store<uint32_t>(entry + 4u, used | flags);
    store<uint32_t>(entry, handle);
    (void)SignalSema(sx201(tableSema));
    return index;
}

// orig zettai 0x00274b00, mugen-1 0x00290700, mugen-2 0x002765c0, eigou-1 0x0029d480, eigou-2 0x00291780; cluster C05900
// SDK symbol database name sceClose(fd): -9 for a bad or closed descriptor or an uninitialised service, -11 when the call
// fails or the reply word is 0, else the service's result when negative and 0 otherwise. Frame 0xa0.
int32_t sceClose(uint64_t fd)
{
    ::ga2::GuestFrame frame(0xa0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x90u, w114::kRa);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS1);
    const uint32_t entry = get_iob(fd).addr;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_Word_FioInit_t201) == 0u || entry == 0u || load<uint32_t>(entry + 4u) == 0u)
    {
        (void)Sce_SignalFioSema_C05892();
        return -9;
    }
    const uint32_t packet = kData_Buf_FioPacket_t201;
    const uint32_t handle = load<uint32_t>(entry);
    const int32_t index = static_cast<int32_t>(entry - kData_Table_FioIob_t201) >> 4;
    store<uint32_t>(packet + 0xcu, handle);
    store<uint32_t>(packet + 0x10u, static_cast<uint32_t>(index));
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_Str_SceCloseSema_t201);
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sx201(sp + 0x10u)));
    store<uint32_t>(packet, sema);
    store<uint32_t>(packet + 4u, sp + 0x30u);
    store<uint32_t>(packet + 8u, 4u);
    if (fioCall201(sp, 1u, 0x14u) < 0)
    {
        (void)DeleteSema(sx201(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    store<uint32_t>(entry + 4u, 0u);
    const uint32_t reply = load<uint32_t>(kData_Buf_FioReply_t201 | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sx201(sema));
        return -11;
    }
    (void)WaitSema(sx201(sema));
    (void)DeleteSema(sx201(sema));
    const int32_t result = load<int32_t>(sp + 0x30u);
    return result < 0 ? result : 0;
}
GA2_END_DISC_NS
