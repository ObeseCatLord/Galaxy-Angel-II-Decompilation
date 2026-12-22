// Wave t186, sdk: libmpeg on the IPU and its DMA channels. C05252 and C05305 are SDK symbol database matches; C05275 is
// descriptive. Every register access of the listing, in its order.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kIpuCmd186 = 0x10002000u, kIpuCtrl186 = 0x10002010u;
    constexpr uint32_t kDStat186 = 0x1000e010u;
    constexpr uint32_t kD3Chcr186 = 0x1000b000u, kD3Madr186 = 0x1000b010u, kD3Qwc186 = 0x1000b020u;
    constexpr uint32_t kD4Chcr186 = 0x1000b400u, kD4Madr186 = 0x1000b410u, kD4Qwc186 = 0x1000b420u;

    // the to-IPU DMA handler C05277 (not native: the kernel calls it)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kToIpuHandler186 = 0x00250680u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kToIpuHandler186 = 0x0026a280u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kToIpuHandler186 = 0x00252130u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kToIpuHandler186 = 0x00276ff8u;
#else
    constexpr uint32_t kToIpuHandler186 = 0x0026b2f0u;
#endif

    void waitIpu186()
    {
        while (static_cast<int32_t>(load<uint32_t>(kIpuCtrl186)) < 0)
            ::ga2::abi::spin(8u);
    }
    // the command word left by an IPU command: its class decides the word at +0x828
    void noteCommand186(uint32_t decoder, uint64_t command)
    {
        const uint64_t kind = command & 0xfffffffff0000000ull;
        store<uint32_t>(decoder + 0x82cu, static_cast<uint32_t>(kind));
        const bool quiet = kind == 0x20000000u || kind == 0x30000000u || kind == 0x40000000u;
        store<uint32_t>(decoder + 0x828u, quiet ? 0u : 1u);
    }
}

// orig zettai 0x0024ee20, mugen-1 0x00268a20, mugen-2 0x002508d0, eigou-1 0x00275798, eigou-2 0x00269a90; cluster C05252
// sceMpegReset(mpeg): clears the stream words of the decoder (at mpeg +0x40) and of mpeg +8, resets the IPU side
// (_clearEach) and replaces the IPU_CTRL bit 23. Returns 1. Frame 0x20: s0 +0, ra +0x10.
int32_t sceMpegReset(::ga2::gptr<void> mpeg)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10, w114::kRa);
    w114::save(frame, 0x00, w114::kS0);
    const uint32_t decoder = load<uint32_t>(mpeg.addr + 0x40u);
    store<uint32_t>(decoder + 0x878u, 0u);
    store<uint32_t>(decoder, 0u);
    store<uint32_t>(decoder + 4u, 0u);
    store<uint32_t>(decoder + 8u, 0u);
    store<uint32_t>(mpeg.addr + 8u, 0u);
    store<uint32_t>(decoder + 0xc0u, 0u);
    store<uint32_t>(decoder + 0x98u, 0xffffffffu);
    (void)_clearEach(gptr<void>(decoder));
    store<uint32_t>(decoder + 0x858u, 0u);
    store<uint32_t>(decoder + 0x128u, 0u);
    const uint32_t ctrl = load<uint32_t>(kIpuCtrl186);
    store<uint32_t>(kIpuCtrl186, (ctrl & 0xff7fffffu) | 0x00800000u);
    return 1;
}

// orig zettai 0x00255f50, mugen-1 0x0026fb50, mugen-2 0x00257a00, eigou-1 0x0027c8d0, eigou-2 0x00270bc0; cluster C05305
// _sceMpegFlushBuf(dec, command): waits for the IPU, issues command | 0x40000000, records its class (+0x82c, +0x828, taken
// from the whole register), waits again and keeps the IPU position (+0x848) with +0x84c = 32. v0 is that position.
// Frame 0x30: s0 +0, s1 +0x10, ra +0x20.
int32_t _sceMpegFlushBuf(::ga2::gptr<void> dec, uint64_t command)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x20, w114::kRa);
    (void)Sce_WaitIpuIdle_C05306(dec);
    const uint64_t issued = command | 0x40000000u;
    store<uint32_t>(kIpuCmd186, static_cast<uint32_t>(issued));
    noteCommand186(dec.addr, issued);
    const uint32_t position = static_cast<uint32_t>(_sceMpegWaitIpuIdle64(dec));
    store<uint32_t>(dec.addr + 0x84cu, 0x20u);
    store<uint32_t>(dec.addr + 0x848u, position);
    return static_cast<int32_t>(position);
}

// orig zettai 0x00250060, mugen-1 0x00269c60, mugen-2 0x00251b10, eigou-1 0x002769d8, eigou-2 0x0026acd0; cluster C05275
// Unnamed libmpeg routine: colour conversion of the picture `params` (+0 data, +0xc and +0x10 size in macroblocks) through
// the IPU. Reports callback event 2, resets the IPU, then feeds the data to toIPU: 0x18 quadwords a macroblock, in one
// transfer up to 0xffff quadwords and else in pieces queued by the DMA handler on the stack's {address, remaining} pair.
// Below 1024 macroblocks the CSC command and the fromIPU transfer are issued here (event 4, then both waits); else
// _doCSC2 does it. Ends with callback event 3; v0 is its result. Frame 0xD0: event at +0, the handler pair at +0x20,
// the second event at +0x30.
uint64_t Sce_MpegColorConvert_C05275(uint64_t mpeg, ::ga2::gptr<void> params)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0x80, w114::kS3);
    w114::save(frame, 0x70, w114::kS2);
    w114::save(frame, 0x50, w114::kS0);
    w114::save(frame, 0xc0, w114::kRa);
    w114::save(frame, 0xb0, 22u);
    w114::save(frame, 0xa0, w114::kS5);
    w114::save(frame, 0x90, w114::kS4);
    w114::save(frame, 0x60, w114::kS1);
    const uint32_t sp = frame.addr();
    const uint32_t decoder = static_cast<uint32_t>(mpeg);
    const auto event = [&](uint32_t slot, uint32_t kind) {
        const uint32_t owner = load<uint32_t>(decoder + 0x868u);
        store<uint32_t>(sp + slot, kind);
        return _sceMpegDispatchMpegCallback(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(owner))),
                                            gptr<int32_t>(sp + slot));
    };
    const uint32_t height = load<uint32_t>(params.addr + 0xcu);
    const uint32_t width = load<uint32_t>(params.addr + 0x10u);
    const uint32_t blocks = height * width;
    (void)event(0u, 2u);
    if ((load<uint32_t>(kIpuCtrl186) & 0x4000u) != 0u)
        store<uint32_t>(kIpuCtrl186, 0x40000000u);
    const bool small = static_cast<int32_t>(blocks) < 0x400;
    waitIpu186();
    store<uint32_t>(kIpuCmd186, 0u);
    store<uint32_t>(decoder + 0x828u, 1u);
    store<uint32_t>(decoder + 0x82cu, 0u);
    waitIpu186();
    (void)FlushCache(0u);
    const uint32_t source = load<uint32_t>(params.addr);
    const uint32_t quadwords = blocks * 0x18u;
    store<uint32_t>(sp + 0x24u, source & 0x0fffffffu);
    store<uint32_t>(sp + 0x20u, quadwords);
    const bool chunked = static_cast<uint32_t>(quadwords) > 0xffffu;

    const auto startToIpu = [](uint32_t address, uint32_t count) {
        store<uint32_t>(kD4Madr186, address);
        store<uint32_t>(kD4Qwc186, count);
        store<uint32_t>(kD4Chcr186, 0x101u);
    };
    // the conversion command with its fromIPU transfer: issued here (event 4 and the waits) or by _doCSC2
    const auto convert = [&] {
        const uint32_t destination = load<uint32_t>(decoder + 0xecu);
        waitIpu186();
        const int32_t wasEnabled = DIntr();
        store<uint32_t>(kD3Madr186, destination & 0x0fffffffu);
        store<uint32_t>(kD3Qwc186, blocks << 6u);
        store<uint32_t>(kD3Chcr186, 0x100u);
        if (wasEnabled != 0)
            (void)EIntr();
        const uint64_t command = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(blocks))) | 0x70000000u;
        store<uint32_t>(kIpuCmd186, static_cast<uint32_t>(command));
        noteCommand186(decoder, command);
        (void)event(0x30u, 4u);
        while (((load<uint32_t>(kD3Chcr186) >> 8u) & 1u) != 0u)
            ::ga2::abi::spin(8u);
        waitIpu186();
    };
    const auto convertLarge = [&] {
        (void)_doCSC2(mpeg, load<uint32_t>(decoder + 0xecu), static_cast<int32_t>(blocks));
    };

    if (chunked)
    {
        const int32_t handler = AddDmacHandler2(4u, kToIpuHandler186, 0u, sp + 0x20u);
        store<uint32_t>(kDStat186, 0x10u);
        (void)EnableDmac(4u);
        const int32_t wasEnabled = DIntr();
        startToIpu(load<uint32_t>(sp + 0x24u), 0xffffu);
        if (wasEnabled != 0)
            (void)EIntr();
        const uint32_t address = load<uint32_t>(sp + 0x24u);
        const uint32_t remaining = load<uint32_t>(sp + 0x20u);
        store<uint32_t>(sp + 0x24u, (address + 0x000ffff0u) & 0x0fffffffu);
        store<uint32_t>(sp + 0x20u, remaining - 0xffffu);
        if (small)
            convert();
        else
            convertLarge();
        (void)DisableDmac(4u);
        (void)RemoveDmacHandler(4u, static_cast<uint64_t>(static_cast<int64_t>(handler)));
    }
    else
    {
        const int32_t wasEnabled = DIntr();
        const uint32_t address = load<uint32_t>(params.addr) & 0x0fffffffu;
        store<uint32_t>(kD4Madr186, address);
        store<uint32_t>(kD4Qwc186, load<uint32_t>(sp + 0x20u));
        store<uint32_t>(kD4Chcr186, 0x101u);
        if (wasEnabled != 0)
            (void)EIntr();
        store<uint32_t>(sp + 0x20u, 0u);
        if (small)
            convert();
        else
            convertLarge();
    }
    return event(0u, 3u);
}
GA2_END_DISC_NS
