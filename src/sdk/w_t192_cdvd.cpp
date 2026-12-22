// t192: two libcdvd RPC calls: the file search (sceCdLayerSearchFile) and the old disk ready query.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx192(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void print192(uint32_t format, uint64_t arg1 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    bool debugging192() { return load<int32_t>(kData_Word_CdDebug_t192) > 0; }

    int32_t poll192(uint32_t id)
    {
#if GA2_DISC_IS(EIGOU_2)
        return PollSema_C07394(sx192(id));
#else
        return PollSema_C05772(sx192(id));
#endif
    }

    void signal192(uint32_t idWord) { (void)SignalSema(sx192(load<uint32_t>(idWord))); }

    void delay192()
    {
        for (int32_t wait = 0xfffff; wait != -1; --wait)
            ::ga2::abi::spin(7u); // the seven instructions of one round
    }

    // Binds the client to IOP server `sid` once, retrying with a delay until the server answers.
    void bind192(uint32_t boundWord, uint32_t client, uint32_t sid, uint32_t errorText)
    {
        if (load<int32_t>(boundWord) >= 0)
            return;
        for (;;)
        {
            if (sceSifBindRpc(gptr<void>(client), sid, 0u) >= 0)
            {
                if (load<uint32_t>(client + 0x24u) != 0u)
                    break;
            }
            else if (debugging192())
                print192(errorText);
            delay192();
        }
        store<uint32_t>(boundWord, 0u);
    }
}

// orig zettai 0x0024be58, mugen-1 0x00265a58, mugen-2 0x0024d908, eigou-1 0x002727d0, eigou-2 0x00266ac8; cluster C05205
// sceCdLayerSearchFile (SDK symbol database match): finds `path` (at most 255 characters) on disc layer `layer` and copies
// the 0x24 byte file record to `file`. Returns the server's answer; 0 when the semaphore or the drive is busy or the call
// fails. Frame 0xc0: the ninth argument of the RPC call at +0, the layer at +0x10.
int32_t sceCdLayerSearchFile(gptr<void> file, gptr<const char> path, uint32_t layer)
{
    ::ga2::GuestFrame frame(0xc0u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x20u + 0x10u * i, 16u + i);
    w114::save(frame, 0xa0u, 30u);
    w114::save(frame, 0xb0u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x10u, layer);
    cmd_sem_init();
    const int32_t taken = poll192(load<uint32_t>(kData_Word_CdSearchSema_t192));
    if (static_cast<uint32_t>(taken) != load<uint32_t>(kData_Word_CdSearchSema_t192))
        return 0;
    store<uint32_t>(kData_Word_CdSearchBusy_t192, 1u);
    if (sceCdSync(1u) != 0)
    {
        signal192(kData_Word_CdSearchSema_t192);
        return 0;
    }
    (void)sceSifInitRpc_C05861();
    const uint32_t client = kData_Sif_ClientCdSearch_t192, block = kData_Buf_CdSearchSend_t192,
                   answer = kData_Buf_CdSearchReceive_t192;
    bind192(kData_Word_CdSearchBound_t192, client, 0x80000597u, kData_Str_CdSearchBindErr_t192);

    // the name, at block +0x24
    uint32_t length = 0u;
    {
        const uint8_t first = load<uint8_t>(path.addr);
        store<uint8_t>(block + 0x24u, first);
        if (first != 0u)
            for (length = 1u; length < 0x100u; ++length)
            {
                const uint8_t c = load<uint8_t>(path.addr + length);
                store<uint8_t>(block + 0x24u + length, c);
                if (c == 0u)
                    break;
            }
    }
    if (length == 0x100u)
        store<uint8_t>(block + 0x123u, 0u);
    if (debugging192())
        print192(kData_Str_CdSearchCmd_t192, sx192(block + 0x24u));
    store<uint32_t>(block + 0x128u, load<uint32_t>(frame.addr() + 0x10u));
    store<uint32_t>(block + 0x124u, block);
    Sce_SifWriteBackDCache(gptr<void>(block), 0x12c);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(client), 0u, 0u, sx192(block), 0x12c, sx192(answer), 4, 0u, 0u) < 0)
    {
        signal192(kData_Word_CdSearchSema_t192);
        return 0;
    }

    const uint32_t uncached = block | 0x20000000u, out = file.addr;
    uint64_t record[4];
    for (uint32_t i = 0; i < 4u; ++i)
        record[i] = load<uint64_t>(uncached + 8u * i);
    for (uint32_t i = 0; i < 4u; ++i)
        store<uint64_t>(out + 8u * i, record[i]);
    store<uint32_t>(out + 0x20u, load<uint32_t>(uncached + 0x20u));
    if (debugging192())
        print192(kData_Str_CdSearchName_t192, sx192(out + 8u));
    if (debugging192())
        print192(kData_Str_CdSearchSize_t192, sx192(load<uint32_t>(out + 4u)));
    if (debugging192())
        print192(kData_Str_CdSearchLbn_t192, sx192(load<uint32_t>(out)));
    const int32_t result = load<int32_t>(answer | 0x20000000u);
    signal192(kData_Word_CdSearchSema_t192);
    return result;
}

// orig zettai 0x0024c968, mugen-1 0x00266568, mugen-2 0x0024e418, eigou-1 0x002732e0, eigou-2 0x002675d8; cluster C05213
// sceCdDiskReady_old (SDK symbol database match): asks the server whether the drive is ready (`mode` sent as a word).
// Returns its answer; 6 when the semaphore is busy, and when the drive is busy or the call fails 6, or -1 for mode 8
// (whole register). Frame 0xa0: the ninth argument of the RPC call at +0.
int32_t sceCdDiskReady_old(uint64_t mode)
{
    ::ga2::GuestFrame frame(0xa0u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + 0x10u * i, 16u + i);
    w114::save(frame, 0x90u, w114::kRa);
    if (debugging192())
        print192(kData_Str_CdReadyOld_t192);
    const int32_t wasEnabled = DIntr();
    store<uint32_t>(kData_Word_CdReadyFlag_t192, 1u);
    if (wasEnabled != 0)
        (void)EIntr();
    cmd_sem_init();
    const int32_t taken = poll192(load<uint32_t>(kData_Word_CdReadySema_t192));
    if (static_cast<uint32_t>(taken) != load<uint32_t>(kData_Word_CdReadySema_t192))
        return 6;
    if (sceCdSyncS(1u) == 0)
    {
        (void)sceSifInitRpc_C05861();
        const uint32_t client = kData_Sif_ClientCdReady_t192, send = kData_Buf_CdReadySend_t192,
                       answer = kData_Buf_CdReadyReceive_t192;
        bind192(kData_Word_CdReadyBound_t192, client, 0x8000059au, kData_Str_CdReadyBindErr_t192);
        store<uint32_t>(send, static_cast<uint32_t>(mode));
        Sce_SifWriteBackDCache(gptr<void>(send), 4);
        store<uint32_t>(frame.addr(), 0u);
        if (sceSifCallRpc(gptr<void>(client), 0u, 0u, sx192(send), 4, sx192(answer), 4, 0u, 0u) >= 0)
        {
            if (debugging192())
                print192(kData_Str_CdReadyEnded_t192);
            const int32_t result = load<int32_t>(answer | 0x20000000u);
            signal192(kData_Word_CdReadySema_t192);
            return result;
        }
    }
    signal192(kData_Word_CdReadySema_t192);
    return mode == 8u ? -1 : 6;
}
GA2_END_DISC_NS
