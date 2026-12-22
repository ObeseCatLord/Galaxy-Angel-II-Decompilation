// t206: SDK functions on the SIF: the CD stream stop, the IOP heap and remote sound driver RPC binds, and the pad
// library's per-port DMA to the IOP. Names from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t206.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxSif206(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The register delay loop between two bind attempts: `rounds` taken back-edges of seven instructions.
    void delaySif206(uint32_t rounds)
    {
        for (uint32_t left = rounds; left != 0u; --left)
            ::ga2::abi::spin(7u);
    }
}

// orig zettai 0x0024d378, mugen-1 0x00266f78, mugen-2 0x0024ee28, eigou-1 0x00273cf0, eigou-2 0x00267fe8; cluster C05226
// SDK symbol database name sceCdStStop: clears a word, then stream command 3 with no sectors and the mode block.
int32_t sceCdStStop()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    store<uint32_t>(kData_Word_CdStStop_t206, 0u);
    return sceCdStream(0u, 0u, 0u, 3u, kData_Buf_CdStMode_t206);
}

// orig zettai 0x00277798, mugen-1 0x00293398, mugen-2 0x00279258, eigou-1 0x002a0118, eigou-2 0x00294418; cluster C05927
// SDK symbol database name sceSifInitIopHeap: binds the IOP heap RPC server (retrying while the client's server word is
// 0), then clears a word. Returns -1 when a bind fails. Frame 0x30: s0 at +0, s1 at +0x10, ra at +0x20.
int32_t sceSifInitIopHeap()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    const uint32_t client = kData_Sif_ClientIopHeap_t206;
    for (;;)
    {
        if (sceSifBindRpc(gptr<void>(client), 0x80000003u, 0u) < 0)
            return -1;
        if (load<uint32_t>(client + 0x24u) != 0u)
            break;
        delaySif206(0x100000u);
    }
    store<uint32_t>(kData_Word_IopHeapReady_t206, 0u);
    return 0;
}

// orig zettai 0x0024d790, mugen-1 0x00267390, mugen-2 0x0024f240, eigou-1 0x00274108, eigou-2 0x00268400; cluster C05232
// SDK symbol database name sceSdRemoteInit: SIF RPC init, then binds the remote sound driver server (retrying while the
// client's server word is 0), clears two words and flushes the data cache. Returns -1 (after a message) when a bind
// fails. Frame 0x40: s0 at +0, s1 at +0x10, s2 at +0x20, ra at +0x30.
int32_t sceSdRemoteInit()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t client = kData_Sif_ClientSdRemote_t206;
    (void)sceSifInitRpc_C05861();
    for (;;)
    {
        if (sceSifBindRpc(gptr<void>(client), 0x80000701u, 0u) < 0)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_SdRemoteBindFailed_t206), 0u, 0u, 0u,
                                                      0u, 0u, 0u, 0u);
            return -1;
        }
        delaySif206(10000u);
        if (load<uint32_t>(client + 0x24u) != 0u)
            break;
    }
    store<uint32_t>(kData_Word_SdRemoteA_t206, 0u);
    store<uint32_t>(kData_Word_SdRemoteB_t206, 0u);
    (void)FlushCache(0u);
    return 0;
}

// orig zettai 0x0024a390, mugen-1 0x00263f90, mugen-2 0x0024be40, eigou-1 0x00270d08, eigou-2 0x00265000; cluster C05171
// SDK symbol database name _send_to_iop(port, slot): when the slot's last transfer is finished (or there was none),
// advances the block's counter and sends its 0x20 bytes to the half of the IOP buffer the counter selects; returns 1
// when the transfer was queued, else 0 (with a message when the message switch is set). Frame 0x150: the transfer
// descriptor at +0, s0 at +0x100, s1 at +0x110, s2 at +0x120, s3 at +0x130, ra at +0x140.
int32_t _send_to_iop(uint32_t port, uint32_t slot)
{
    ::ga2::GuestFrame frame(0x150u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x120u, w114::kS2);
    w114::save(frame, 0x100u, w114::kS0);
    w114::save(frame, 0x130u, w114::kS3);
    w114::save(frame, 0x140u, w114::kRa);
    w114::save(frame, 0x110u, w114::kS1);
    const uint32_t entry = kData_Table_PadSend_t206 + slot * 0x1cu + port * 0x70u;
    const uint32_t last = load<uint32_t>(entry + 0xcu);
    const uint32_t block = load<uint32_t>(entry + 4u);
    if (last == 0u || sceSifDmaStat(sxSif206(last)) < 0)
    {
        const uint32_t counter = load<uint32_t>(block) + 1u;
        const uint32_t destination = load<uint32_t>(entry + 8u) + ((counter & 1u) << 5);
        store<uint32_t>(block, counter);
        (void)Sce_WriteBackDataCacheRange_C05809(sxSif206(block), sxSif206(block + 0x1fu));
        store<uint32_t>(sp + 4u, destination);
        store<uint32_t>(sp, block);
        store<uint32_t>(sp + 8u, 0x20u);
        store<uint32_t>(sp + 0xcu, 0u);
        const int32_t id = sceSifSetDma(sxSif206(sp), 1u);
        if (id != 0)
        {
            store<uint32_t>(entry + 0xcu, static_cast<uint32_t>(id));
            return 1;
        }
    }
    if (load<uint32_t>(kData_Word_PadVerbose_t206) != 0u)
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_PadSendFailed_t206), 0u, 0u, 0u, 0u, 0u, 0u,
                                                  0u);
    return 0;
}
GA2_END_DISC_NS
