// t236: the load-file service's unload and search calls, and libfileio's sceDopen. Names are SDK symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t190.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx236l(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // One word in, one word out: -65536 when the client cannot be bound, -65540 when the SIF state check fails, -65537
    // when the call fails, else the word the service leaves. Frame 0x40: s0 +0x10, s1 +0x20, ra +0x30.
    int32_t lfWord236(uint32_t function, uint32_t value)
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x20u, w114::kS1);
        w114::save(frame, 0x30u, w114::kRa);
        w114::save(frame, 0x10u, w114::kS0);
        if (_lf_bind() < 0)
            return -65536;
        if (Sce_ThreeWordsAllDiffer() != 0)
            return -65540;
        const uint32_t block = kData_Buf_LfReceive_t190;
        store<uint32_t>(block, value);
        store<uint32_t>(frame.addr(), 0u);
        if (sceSifCallRpc(gptr<void>(kData_Sif_ClientLf_t190), function, 0u, sx236l(block), 4, sx236l(block), 4, 0u, 0u) < 0)
            return -65537;
        return load<int32_t>(block);
    }
}

// orig zettai 0x002760d0, mugen-1 0x00291cd0, mugen-2 0x00277b90, eigou-1 0x0029ea50, eigou-2 0x00292d50; cluster C05913
// sceDopen: opens a directory (file server function 9) and returns the number of its file table entry; -19 when the table
// is full, the server's negative result otherwise (the entry is freed again). Frame 0x40: s0 +0, s1 +0x10, s2 +0x20,
// ra +0x30.
int32_t sceDopen(gptr<const char> name)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS1);
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_Word_FsInitDone_t190) == 0u)
        (void)sceFsInit();
    (void)Sce_SignalFioSema_C05892();
    const uint32_t entry = new_iob().addr;
    if (entry == 0u)
        return -19;
    const int32_t result = _sceCallCode(name, 9u);
    const uint32_t semaphore = kData_Word_2d25c8_t119;
    if (result < 0)
    {
        (void)WaitSema(sx236l(load<uint32_t>(semaphore)));
        store<uint32_t>(entry + 4u, 0u);
        (void)SignalSema(sx236l(load<uint32_t>(semaphore)));
        return result;
    }
    (void)WaitSema(sx236l(load<uint32_t>(semaphore)));
    store<int32_t>(entry, result);
    const uint32_t id = load<uint32_t>(semaphore);
    const int32_t number = static_cast<int32_t>(entry - kData_Table_833980_t119) >> 4;
    (void)SignalSema(sx236l(id));
    return number;
}

// orig zettai 0x002782c0, mugen-1 0x00293ec0, mugen-2 0x00279d80, eigou-1 0x002a0c40, eigou-2 0x00294f40; cluster C05943
// sceSifUnloadModule: function 8 with the module id.
int32_t sceSifUnloadModule(int32_t id) { return lfWord236(8u, static_cast<uint32_t>(id)); }

// orig zettai 0x002783f0, mugen-1 0x00293ff0, mugen-2 0x00279eb0, eigou-1 0x002a0d70, eigou-2 0x00295070; cluster C05945
// sceSifSearchModuleByAddress: function 0xa with the address.
int32_t sceSifSearchModuleByAddress(uint32_t address) { return lfWord236(0xau, address); }

// orig zettai 0x00278350, mugen-1 0x00293f50, mugen-2 0x00279e10, eigou-1 0x002a0cd0, eigou-2 0x00294fd0; cluster C05944
// sceSifSearchModuleByName: function 9 with the name (at most 0xfc characters) at +8 of the block and a terminator at
// +0x103. Frame 0x30: s0 +0x10, ra +0x20.
int32_t sceSifSearchModuleByName(gptr<const char> name)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    if (_lf_bind() < 0)
        return -65536;
    if (Sce_ThreeWordsAllDiffer() != 0)
        return -65540;
    const uint32_t block = kData_Buf_LfReceive_t190;
    (void)Libc_strncpy(gptr<char>(block + 8u), name, 0xfcu);
    store<uint8_t>(block + 0x103u, 0u);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientLf_t190), 9u, 0u, sx236l(block), 0x200, sx236l(block), 4, 0u, 0u) < 0)
        return -65537;
    return load<int32_t>(block);
}
GA2_END_DISC_NS
