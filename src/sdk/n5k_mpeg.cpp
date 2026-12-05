// libmpeg's IPU DMA helpers (N5): the EE side of the movie decoder sets up the IPU's two DMA channels (3: from IPU,
// 4: to IPU) and the scratchpad channel with interrupts disabled. Names from the analyzer's SDK symbol database
// (analysis/<disc>/analyzer.toml). The DMA and IPU registers are hardware addresses: every access goes through
// ga2::load/store (one effect each, in the original's order).
//   0x1000b000/10/20  D3_CHCR/MADR/QWC (fromIPU)    0x1000b400/20  D4_CHCR/QWC (toIPU)
//   0x1000d400/20/30/80  D9_CHCR/QWC/TADR/SADR (toSPR)   0x1000f520/f590  D_ENABLER/D_ENABLEW   0x10002010  IPU_CTRL
#include "ga2gen.h"

#include "ga2/data_addr_n5_k.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00257108, mugen-1 0x00270d08, mugen-2 0x00258bb8, eigou-1 0x0027da88, eigou-2 0x00271d78; cluster 5316
// Starts the from-IPU DMA (channel 3) into `dst` for `size` bytes: MADR = dst (a scratchpad address 0x7xxxxxxx becomes
// 0x8xxxxxxx with the SPR bit, any other the physical address), QWC = size / 16, CHCR = 0x100 (start, normal mode).
// Result: v0 as the original leaves it, EIntr's result when interrupts were enabled, else the CHCR address.
int32_t receiveDataFromIPU(uint32_t dst, int32_t size)
{
    const int32_t wasEnabled = DIntr();
    uint32_t madr;
    if ((dst >> 28) == 7u)
        madr = (dst & 0x0fffffffu) | 0x80000000u;
    else
        madr = dst & 0x0fffffffu;
    store<uint32_t>(0x1000b010u, madr);
    store<uint32_t>(0x1000b020u, static_cast<uint32_t>(size >> 4));
    store<uint32_t>(0x1000b000u, 0x100u);
    if (wasEnabled != 0)
        return EIntr();
    return 0x1000b000;
}

// orig zettai 0x00253560, mugen-1 0x0026d160, mugen-2 0x00255010, eigou-1 0x00279ed8, eigou-2 0x0026e1d0; cluster 5286
// Stops both IPU DMA channels (CHCR = 0 with the DMA controller suspended through D_ENABLEW bit 16), clears their QWC and
// resets the IPU (IPU_CTRL = 0x40000000). Result: v0 as the original leaves it (0x40000000).
int32_t _sceMpegStopIpuDma()
{
    const int32_t wasEnabled = DIntr();
    store<uint32_t>(0x1000f590u, load<uint32_t>(0x1000f520u) | 0x10000u);
    store<uint32_t>(0x1000b000u, 0u);
    store<uint32_t>(0x1000b400u, 0u);
    store<uint32_t>(0x1000f590u, load<uint32_t>(0x1000f520u) & 0xfffeffffu);
    if (wasEnabled != 0)
        EIntr();
    store<uint32_t>(0x1000b020u, 0u);
    store<uint32_t>(0x1000b420u, 0u);
    store<uint32_t>(0x10002010u, 0x40000000u);
    return 0x40000000;
}

// orig zettai 0x00256298, mugen-1 0x0026fe98, mugen-2 0x00257d48, eigou-1 0x0027cc18, eigou-2 0x00270f08; cluster 5311
// Sends the current reference picture to the scratchpad by a DMA ref chain. Decoder state `dec` (members by offset):
// +0x87c nonzero = nothing to do (returned as is); +0x820 index of the current picture slot (0x140 bytes each from
// +0x5a0; per slot +0x6cc (= +0x12c of the slot) the number of rows, the row addresses at +0x8 and +0x18 of the slot,
// 4 bytes apart, the scratchpad address at +0x0). For each row two 16-byte DMA ref tags (QWC 0x30, ID ref / refe for the
// last row's second tag) are written through the uncached view of MpegRefTagBuffer; then channel 9 (toSPR) starts in
// chain mode from that buffer: SADR = the slot's word +0, TADR = the buffer, QWC = 0, CHCR = 0x105.
// Result: v0 as the original leaves it (the +0x87c word, or 0: DIntr's, or EIntr's after it).
int32_t dmaRefImage(gptr<void> dec)
{
    const int32_t skip = field<int32_t>(dec, 0x87c);
    if (skip != 0)
        return skip;
    const int32_t slot = field<int32_t>(dec, 0x820);
    const int32_t rows = field<int32_t>(dec, static_cast<uint32_t>(slot * 0x140) + 0x6ccu);
    uint32_t tag = (kData_MpegRefTagBuffer & 0x0fffffffu) | 0x20000000u; // uncached view
    if (rows > 0)
    {
        for (int32_t i = 0; i < rows; ++i)
        {
            const uint32_t off = static_cast<uint32_t>(i) * 4u + static_cast<uint32_t>(slot * 0x140);
            const uint64_t id = static_cast<uint64_t>(i == rows - 1 ? 0u : 3u) << 28;
            const uint32_t a = field<uint32_t>(dec, 0x5a8u + off) & 0x0fffffffu;
            const uint32_t b = field<uint32_t>(dec, 0x5b8u + off) & 0x0fffffffu;
            const uint64_t t0 = (static_cast<uint64_t>(a) << 32) | 0x30000000u | 0x30u;
            const uint64_t t1 = (static_cast<uint64_t>(b) << 32) | id | 0x30u;
            store<uint64_t>(tag, t0);
            store<uint64_t>(tag + 0x10u, t1);
            tag += 0x20u;
        }
    }
    const int32_t wasEnabled = DIntr();
    ::ga2::cop0::sync();
    const uint32_t sadr = field<uint32_t>(dec, 0x5a0u + static_cast<uint32_t>(field<int32_t>(dec, 0x820) * 0x140));
    store<uint32_t>(0x1000d480u, sadr);
    store<uint32_t>(0x1000d430u, kData_MpegRefTagBuffer);
    store<uint32_t>(0x1000d420u, 0u);
    store<uint32_t>(0x1000d400u, 0x105u);
    if (wasEnabled != 0)
        return EIntr();
    return wasEnabled;
}
GA2_END_DISC_NS
