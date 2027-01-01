// Wave t176, sdk: libdma and libipu/libmpeg functions on the DMA controller and the IPU. Names are SDK symbol database
// matches. Every register access of the listing, in its order.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t176.h"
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

    constexpr uint32_t kIpuCmd176 = 0x10002000u;
    constexpr uint32_t kIpuCtrl176 = 0x10002010u;
    constexpr uint32_t kIpuBp176 = 0x10002020u;
    constexpr uint32_t kEnableR176 = 0x1000f520u, kEnableW176 = 0x1000f590u;
    constexpr uint32_t kD3Chcr176 = 0x1000b000u, kD3Madr176 = 0x1000b010u, kD3Qwc176 = 0x1000b020u;
    constexpr uint32_t kD4Chcr176 = 0x1000b400u, kD4Madr176 = 0x1000b410u, kD4Qwc176 = 0x1000b420u, kD4Tadr176 = 0x1000b430u;
    constexpr uint32_t kD9Chcr176 = 0x1000d400u, kD9Qwc176 = 0x1000d420u;
    constexpr uint32_t kDStat176 = 0x1000e010u;

    uint64_t reg176i(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }

    // lw IPU_CTRL; bltz back: the first idle value
    uint32_t waitIpu176()
    {
        uint32_t ctrl;
        while (static_cast<int32_t>(ctrl = load<uint32_t>(kIpuCtrl176)) < 0)
            ::ga2::abi::spin(8u);
        return ctrl;
    }
}

// orig zettai 0x248b30, mugen-1 0x262730, mugen-2 0x24a5e0, eigou-1 0x26f4a8, eigou-2 0x2637a0; cluster C05129
// WatchDma(channel, address, limit) (SDK symbol match): waits until the channel's MADR (+0x10) reaches `address` (unsigned,
// whole registers). After `limit` turns (0: 0x1000000) every further turn prints "libdma: sync timeout" and pauses the
// channel; it never gives up. v0 = 0.
int32_t WatchDma(::ga2::gptr<uint32_t> channel, uint64_t address, uint64_t limit)
{
    ::ga2::GuestFrame frame(0x50u);
    int32_t turns = limit != 0u ? static_cast<int32_t>(static_cast<uint32_t>(limit)) : 0x01000000;
    const auto below = [&] {
        return static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(channel.addr + 0x10u))) < address;
    };
    if (!below())
        return 0;
    const auto down = [](int32_t value) { return static_cast<int32_t>(static_cast<uint32_t>(value) - 1u); };
    turns = down(turns);
    bool again;
    do
    {
        if (turns < 0)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_DmaSyncTimeout_t176), address, limit, 0u, 0u,
                                                      0u, 0u, 0u);
            (void)sceDmaPause(channel);
        }
        again = below();
        turns = down(turns);
        if (again)
            ::ga2::abi::spin(8u);
    } while (again);
    return 0;
}

// orig zettai 0x24e418, mugen-1 0x268018, mugen-2 0x24fec8, eigou-1 0x274d90, eigou-2 0x269088; cluster C05242
// _clearEach(dec) (SDK symbol match): +0x828 = 1, +0x1c0 = 0; with the DMA controller suspended stops the from-IPU, to-IPU
// and to-scratchpad channels, clears their QWC, resets the IPU and tail-calls sceIpuSync(0).
int32_t _clearEach(::ga2::gptr<void> dec)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        field<uint32_t>(dec, 0x828u) = 1u;
        field<uint32_t>(dec, 0x1c0u) = 0u;
        const int32_t wasEnabled = DIntr();
        store<uint32_t>(kEnableW176, load<uint32_t>(kEnableR176) | 0x10000u);
        store<uint32_t>(kD3Chcr176, 0u);
        store<uint32_t>(kD4Chcr176, 0u);
        store<uint32_t>(kD9Chcr176, 0u);
        store<uint32_t>(kEnableW176, load<uint32_t>(kEnableR176) & 0xfffeffffu);
        if (wasEnabled != 0)
            (void)EIntr();
        store<uint32_t>(kD3Qwc176, 0u);
        store<uint32_t>(kD4Qwc176, 0u);
        store<uint32_t>(kD9Qwc176, 0u);
        store<uint32_t>(kIpuCtrl176, 0x40000000u);
    }
    return sceIpuSync(0);
}

// orig zettai 0x258118, mugen-1 0x271d18, mugen-2 0x259bc8, eigou-1 0x27ea98, eigou-2 0x272d88; cluster C05327
// _waitIpuIdle(dec) (SDK symbol match): while IPU_CTRL is busy without an error, tail-calls _sceMpegWaitIpuIdle(dec); else
// v0 is the lui 0x80000000 it compared with.
int32_t _waitIpuIdle(::ga2::gptr<void> dec)
{
    if ((load<uint32_t>(kIpuCtrl176) & 0x80004000u) == 0x80000000u)
        return _sceMpegWaitIpuIdle(dec);
    return static_cast<int32_t>(0x80000000u);
}

// orig zettai 0x258618, mugen-1 0x272218, mugen-2 0x25a0c8, eigou-1 0x27ef98, eigou-2 0x273288; cluster C05337
// sceIpuStopDMA(env) (SDK symbol match): stops the to-IPU DMA, saves D4 MADR, TADR, QWC, CHCR at env +0 .. +0xc, waits for
// the input FIFO to drain (IPU_CTRL.IFC), stops the from-IPU DMA and saves D3 MADR, QWC, CHCR, IPU_BP, IPU_CTRL at
// +0x10 .. +0x20. v0 = the IPU_CTRL value saved.
int32_t sceIpuStopDMA(::ga2::gptr<void> env)
{
    ::ga2::GuestFrame frame(0x20u);
    (void)setD4_CHCR_C05336(1u);
    field<uint32_t>(env, 0x0u) = load<uint32_t>(kD4Madr176);
    field<uint32_t>(env, 0x4u) = load<uint32_t>(kD4Tadr176);
    field<uint32_t>(env, 0x8u) = load<uint32_t>(kD4Qwc176);
    field<uint32_t>(env, 0xcu) = load<uint32_t>(kD4Chcr176);
    while ((load<uint32_t>(kIpuCtrl176) & 0xf0u) != 0u)
        ::ga2::abi::spin(8u);
    (void)setD3_CHCR(0u);
    field<uint32_t>(env, 0x10u) = load<uint32_t>(kD3Madr176);
    field<uint32_t>(env, 0x14u) = load<uint32_t>(kD3Qwc176);
    field<uint32_t>(env, 0x18u) = load<uint32_t>(kD3Chcr176);
    field<uint32_t>(env, 0x1cu) = load<uint32_t>(kIpuBp176);
    const uint32_t ctrl = load<uint32_t>(kIpuCtrl176);
    field<uint32_t>(env, 0x20u) = ctrl;
    return static_cast<int32_t>(ctrl);
}

// orig zettai 0x258700, mugen-1 0x272300, mugen-2 0x25a1b0, eigou-1 0x27f080, eigou-2 0x273370; cluster C05338
// sceIpuRestartDMA(env) (SDK symbol match): restarts what sceIpuStopDMA saved: the from-IPU DMA (only with a MADR and QWC),
// BCLR with the saved bit position, then the to-IPU DMA backed up by the quadwords the IPU had taken into its FIFO
// (IFC + FP). v0 is setD4_CHCR's after a to-IPU restart, else the idle IPU_CTRL value.
int32_t sceIpuRestartDMA(::ga2::gptr<void> env)
{
    uint32_t madr, qwc, ctrl;
    {
        ::ga2::GuestFrame frame(0x50u);
        const uint32_t bp = field<uint32_t>(env, 0x1cu);
        const uint32_t savedQwc = field<uint32_t>(env, 0x8u);
        const uint32_t savedMadr = field<uint32_t>(env, 0x0u);
        const uint32_t outMadr = field<uint32_t>(env, 0x10u);
        const uint32_t fifo = ((bp >> 16) & 0x3u) + ((bp >> 8) & 0xfu);
        qwc = savedQwc + fifo;
        madr = savedMadr - (fifo << 4);
        if (outMadr != 0u && field<uint32_t>(env, 0x14u) != 0u)
        {
            store<uint32_t>(kD3Madr176, outMadr);
            store<uint32_t>(kD3Qwc176, field<uint32_t>(env, 0x14u));
            (void)setD3_CHCR(field<uint32_t>(env, 0x18u) | 0x100u);
        }
        (void)waitIpu176();
        store<uint32_t>(kIpuCmd176, bp & 0x7fu);
        ctrl = waitIpu176();
    }
    if (madr == 0u || qwc == 0u)
        return static_cast<int32_t>(ctrl);
    store<uint32_t>(kD4Madr176, madr);
    store<uint32_t>(kD4Tadr176, field<uint32_t>(env, 0x4u));
    store<uint32_t>(kD4Qwc176, qwc);
    return setD4_CHCR_C05336(field<uint32_t>(env, 0xcu) | 0x100u);
}

// orig zettai 0x24fea0, mugen-1 0x269aa0, mugen-2 0x251950, eigou-1 0x276818, eigou-2 0x26ab10; cluster C05274
// _doCSC2(mpeg, destination, blocks) (SDK symbol match): colour-converts `blocks` macroblocks with the from-IPU DMA handler
// _ch3dmaCSC, whose work block {taken, error, left, destination, expected} is on the stack at +0x20. Starts the first 0x3ff
// blocks, dispatches callback event 4 and waits for the expected number of interrupts (blocks / 0x3ff + 1). The error word is
// read before that wait. v0 = RemoveDmacHandler's.
int32_t _doCSC2(uint64_t mpeg, uint32_t destination, int32_t blocks)
{
    ::ga2::GuestFrame frame(0x80u);
    const uint32_t sp = frame.addr();
    const int32_t parts = blocks / 0x3ff;
    store<uint32_t>(sp + 0x28u, static_cast<uint32_t>(blocks));
    store<uint32_t>(sp + 0x2cu, (destination + 0x000ffc00u) & 0x0fffffffu);
    store<uint32_t>(sp + 0x24u, 0u);
    store<uint32_t>(sp + 0x20u, 0u);
    store<uint32_t>(sp + 0x30u, static_cast<uint32_t>(parts) + 1u);
    (void)waitIpu176();
    const int32_t handler = AddDmacHandler2(3u, kAddr__ch3dmaCSC, 0u, sp + 0x20u);
    store<uint32_t>(kDStat176, 8u);
    (void)EnableDmac(3u);
    const int32_t wasEnabled = DIntr();
    store<uint32_t>(kD3Madr176, destination & 0x0fffffffu);
    store<uint32_t>(kD3Qwc176, 0xffc0u);
    store<uint32_t>(kD3Chcr176, 0x100u);
    if (wasEnabled != 0)
        (void)EIntr();
    store<uint32_t>(kIpuCmd176, 0x700003ffu);
    const int32_t owner = field<int32_t>(gptr<void>(static_cast<uint32_t>(mpeg)), 0x868u);
    store<uint32_t>(sp, 4u);
    (void)_sceMpegDispatchMpegCallback(static_cast<uint64_t>(static_cast<int64_t>(owner)), gptr<int32_t>(sp));
    const uint32_t error = load<uint32_t>(sp + 0x24u);
    const int32_t expected = load<int32_t>(sp + 0x30u);
    // DMA callbacks can run while this frame is suspended. The profile includes
    // that time. Count it once, including the back edges already charged by spin.
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const uint64_t start = scheduler.eeCycleCount();
    const uint64_t paid = ::ga2::g_env.liveCycles;
    while (load<int32_t>(sp + 0x20u) < expected)
        ::ga2::abi::spin(8u);
    const uint64_t elapsed = scheduler.eeCycleCount() - start;
    if (elapsed > ::ga2::g_env.liveCycles - paid)
        ::ga2::g_env.liveCycles = paid + elapsed;
    if (error != 0u)
        (void)_sceMpegError(mpeg, kData_Str_CscHandlerError_t176, reg176i(6u), reg176i(7u), reg176i(8u), reg176i(9u),
                            reg176i(10u), reg176i(11u));
    (void)waitIpu176();
    (void)DisableDmac(3u);
    return RemoveDmacHandler(3u, static_cast<uint64_t>(static_cast<int64_t>(handler)));
}
GA2_END_DISC_NS
