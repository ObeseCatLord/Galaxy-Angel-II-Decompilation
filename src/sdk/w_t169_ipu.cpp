// Wave t169, sdk: the IPU functions that reach the hardware registers: sceIpuSync, sceIpuInit, libmpeg's _clearOnce and
// _sceMpegWaitIpuIdle. Names are SDK symbol database matches. Every register access of the listing, in its order.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t169.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kIpuCmd169 = 0x10002000u;
    constexpr uint32_t kIpuCtrl169 = 0x10002010u;
    constexpr uint32_t kIpuBp169 = 0x10002020u;
    constexpr uint32_t kIpuInFifo169 = 0x10007010u;
    constexpr uint32_t kD4Qwc169 = 0x1000b420u;

    // lw $v0, IPU_CTRL; bltz back: waits while the IPU is busy, returns the first idle value
    uint32_t waitCtrlIdle169()
    {
        uint32_t ctrl;
        while (static_cast<int32_t>(ctrl = load<uint32_t>(kIpuCtrl169)) < 0)
            ::ga2::abi::spin(8u);
        return ctrl;
    }
    // sd $reg, offset($sp) of the prologue: callees run below this frame
    void save169(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])));
    }
    uint64_t reg169(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }
}

// orig zettai 0x00258850, mugen-1 0x00272450, mugen-2 0x0025a300, eigou-1 0x0027f1d0, eigou-2 0x002734c0; cluster C05339
// sceIpuSync(mode) (SDK symbol match): mode 0 waits while IPU_CTRL.BUSY (bit 31) and returns 0; mode 1 returns that bit;
// any other mode returns 0 without touching the IPU. The whole 64-bit mode is compared.
int32_t sceIpuSync(int64_t mode)
{
    if (mode == 0)
    {
        while (load<int32_t>(kIpuCtrl169) < 0)
            ::ga2::abi::spin(8u);
        return 0;
    }
    if (mode == 1)
        return static_cast<int32_t>(load<uint32_t>(kIpuCtrl169) >> 31);
    return 0;
}

// orig zettai 0x00258930, mugen-1 0x00272530, mugen-2 0x0025a3e0, eigou-1 0x0027f2b0, eigou-2 0x002735a0; cluster C05341
// sceIpuInit (SDK symbol match): stops the to-IPU DMA (setD4_CHCR(1)), resets the IPU, clears its input buffer (BCLR), loads
// the intra matrix (four quadwords at the table) and the non-intra matrix (the quadword at +0x40, four times) with SETIQ, the
// VQCLUT (two quadwords at +0x50) with SETVQ, the thresholds with SETTH 0, and resets and clears again. Every command is
// waited for on IPU_CTRL.BUSY. v0 is left holding the last IPU_CTRL value.
int32_t sceIpuInit()
{
    constexpr uint32_t table = kData_Obj_IpuInitTables_t169;
    const auto push = [](uint32_t offset) { ::ga2::store128(kIpuInFifo169, ::ga2::load128(table + offset)); };

    (void)setD4_CHCR(1u);
    store<uint32_t>(kIpuCtrl169, 0x40000000u);
    (void)waitCtrlIdle169();
    store<uint32_t>(kIpuCmd169, 0u);
    (void)waitCtrlIdle169();
    push(0x00u);
    push(0x10u);
    push(0x20u);
    push(0x30u);
    push(0x40u);
    push(0x40u);
    push(0x40u);
    push(0x40u);
    store<uint32_t>(kIpuCmd169, 0x50000000u);
    (void)waitCtrlIdle169();
    store<uint32_t>(kIpuCmd169, 0x58000000u);
    (void)waitCtrlIdle169();
    push(0x50u);
    push(0x60u);
    store<uint32_t>(kIpuCmd169, 0x60000000u);
    (void)waitCtrlIdle169();
    store<uint32_t>(kIpuCmd169, 0x90000000u);
    (void)waitCtrlIdle169();
    store<uint32_t>(kIpuCtrl169, 0x40000000u);
    (void)waitCtrlIdle169();
    store<uint32_t>(kIpuCmd169, 0u);
    return static_cast<int32_t>(waitCtrlIdle169());
}

// orig zettai 0x0024e010, mugen-1 0x00267c10, mugen-2 0x0024fac0, eigou-1 0x00274988, eigou-2 0x00268c80; cluster C05239
// _clearOnce(mpeg) (SDK symbol match): sets IPU_CTRL.MP1 (bit 23), then sets up the decoder's four work buffer words
// (+0x5a0, +0x5a4, +0x6e0, +0x6e4, +0x830) and clears +0x820. Word +0x87c: 0 = scratchpad buffers (v0 0x70003600), 1 = the
// three buffers inside the object at +0x880, +0xb80 (both uncached) and +0xe80 (v0); anything else tail-calls
// _sceMpegError(mpeg, message) with a2 = 0x800000, a3 = mpeg and t0..t3 as they came in.
uint64_t _clearOnce(uint64_t mpeg)
{
    const gptr<void> self(static_cast<uint32_t>(mpeg));
    store<uint32_t>(kIpuCtrl169, (load<uint32_t>(kIpuCtrl169) & 0xff7fffffu) | 0x00800000u);
    const int32_t mode = field<int32_t>(self, 0x87cu);
    if (mode == 0)
    {
        field<uint32_t>(self, 0x830u) = 0x70003600u;
        field<uint32_t>(self, 0x5a0u) = 0x70000000u;
        field<uint32_t>(self, 0x5a4u) = 0x70001800u;
        field<uint32_t>(self, 0x6e0u) = 0x70001b00u;
        field<uint32_t>(self, 0x6e4u) = 0x70003300u;
        field<uint32_t>(self, 0x820u) = 0u;
        return 0x70003600u;
    }
    if (mode == 1)
    {
        const uint32_t third = self.addr + 0xe80u;
        field<uint32_t>(self, 0x830u) = third;
        field<uint32_t>(self, 0x5a4u) = ((self.addr + 0x880u) & 0x0fffffffu) | 0x30000000u;
        field<uint32_t>(self, 0x6e4u) = ((self.addr + 0xb80u) & 0x0fffffffu) | 0x30000000u;
        field<uint32_t>(self, 0x820u) = 0u;
        field<uint32_t>(self, 0x5a0u) = 0u;
        field<uint32_t>(self, 0x6e0u) = 0u;
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(third)));
    }
    return _sceMpegError(mpeg, kData_Str_ClearOnce_t169, 0x800000u, mpeg, reg169(8u), reg169(9u), reg169(10u), reg169(11u));
}

// orig zettai 0x00255af0, mugen-1 0x0026f6f0, mugen-2 0x002575a0, eigou-1 0x0027c470, eigou-2 0x00270760; cluster C05301
// _sceMpegWaitIpuIdle(dec) (SDK symbol match), the 32-bit sibling of C05302: while IPU_CTRL is busy without an error
// (CTRL & 0x80004000 == 0x80000000). Per turn: IPU_BP gives the input FIFO's fill in bits (IFC * 128 + FP * 128 - BP); in the three DMA modes of +0x82c with
// fewer than 0x20 bits and nothing queued on D4_QWC the no-data callback runs; after more than 5000 turns without it,
// too. A stop request (+0x878) after a callback stops the IPU DMA and ends the wait with its result. The mode word is
// cleared on every way out. Result: the masked CTRL value (0x80000000 when the IPU was idle or in error on entry).
// Frame 0xa0: s0..s7 +0 .. +0x70, fp +0x80, ra +0x90.
int32_t _sceMpegWaitIpuIdle(gptr<void> dec)
{
    ::ga2::GuestFrame frame(0xa0u);
    for (unsigned i = 0u; i < 8u; ++i)
        save169(frame, 0x10u * i, 16u + i);
    save169(frame, 0x80u, 30u);
    save169(frame, 0x90u, 31u);

    if ((load<uint32_t>(kIpuCtrl169) & 0x80004000u) != 0x80000000u)
    {
        field<uint32_t>(dec, 0x82cu) = 0u;
        return static_cast<int32_t>(0x80000000u);
    }
    int32_t turns = 0;
    for (;;)
    {
        const uint32_t bp = load<uint32_t>(kIpuBp169);
        const uint32_t mode = field<uint32_t>(dec, 0x82cu);
        const uint32_t fifo = ((bp & 0xff00u) >> 1) + ((bp & 0x30000u) >> 9) - (bp & 0x7fu);
        bool stop = false;
        if (mode == 0x20000000u || mode == 0x30000000u || mode == 0x40000000u)
        {
            if (fifo < 0x20u && load<uint32_t>(kD4Qwc169) == 0u)
            {
                (void)_sceMpegDispatchMpegCbNodata(field<gptr<void>>(dec, 0x868u));
                stop = field<uint32_t>(dec, 0x878u) != 0u;
                turns = 0;
            }
        }
        if (!stop)
        {
            const bool late = turns >= 0x1389;
            ++turns;
            if (late)
            {
                (void)_sceMpegDispatchMpegCbNodata(field<gptr<void>>(dec, 0x868u));
                stop = field<uint32_t>(dec, 0x878u) != 0u;
                turns = 0;
            }
        }
        if (stop)
        {
            const int32_t result = _sceMpegStopIpuDma();
            field<uint32_t>(dec, 0x82cu) = 0u;
            return result;
        }
        const uint32_t masked = load<uint32_t>(kIpuCtrl169) & 0x80004000u;
        if (masked != 0x80000000u)
        {
            field<uint32_t>(dec, 0x82cu) = 0u;
            return static_cast<int32_t>(masked);
        }
        ::ga2::abi::spin();
    }
}
GA2_END_DISC_NS
