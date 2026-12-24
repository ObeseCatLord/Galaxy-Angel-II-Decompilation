// t243: libmpeg's buffer type setter, the program stream demultiplexer without a ring buffer and the two default DMA
// callbacks that sceMpegCreate installs.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0024ef30, mugen-1 0x00268b30, mugen-2 0x002509e0, eigou-1 0x002758a8, eigou-2 0x00269ba0; cluster C05256
// sceMpegSetBuffType (SDK symbol database match): for type 0 or 1 (unsigned, whole register) stores it at work +0x87c,
// sets the work buffers up again and returns 1; else -1. The work area is the word at mpeg +0x40. Frame 0x10: ra at +0.
// The unreferenced routine after the return (the getter) is not translated.
int32_t sceMpegSetBuffType(gptr<void> mpeg, uint64_t type)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const uint32_t work = load<uint32_t>(mpeg.addr + 0x40u);
    if (type >= 2u)
        return -1;
    store<uint32_t>(work + 0x87cu, static_cast<uint32_t>(type));
    (void)_clearOnce(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(work))));
    return 1;
}

// orig zettai 0x00253358, mugen-1 0x0026cf58, mugen-2 0x00254e08, eigou-1 0x00279cd0, eigou-2 0x0026dfc8; cluster C05283
// Descriptive name: sceMpegDemuxPssRing without a ring (ring 0, ring size -1). Frame 0x10: ra at +0.
int32_t Sce_MpegDemuxPss_C05283(uint64_t mpeg, gptr<void> data, int32_t bytes)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return sceMpegDemuxPssRing(mpeg, data, bytes, gptr<void>(0u), -1);
}

// orig zettai 0x0024f390, mugen-1 0x00268f90, mugen-2 0x00250e40, eigou-1 0x00275d08, eigou-2 0x0026a000; cluster C05267
// Descriptive name: callback installed by sceMpegCreate: stops the IPU DMA into the record at work +0x68; returns 1.
// Frame 0x10: ra at +0.
int32_t Sce_MpegStopDmaCallback_C05267(gptr<void> mpeg)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    (void)sceIpuStopDMA(gptr<void>(load<uint32_t>(mpeg.addr + 0x40u) + 0x68u));
    return 1;
}

// orig zettai 0x0024f3b8, mugen-1 0x00268fb8, mugen-2 0x00250e68, eigou-1 0x00275d30, eigou-2 0x0026a028; cluster C05268
// Descriptive name: the counterpart, restarting the DMA from the same record; returns 1. Frame 0x10: ra at +0.
int32_t Sce_MpegRestartDmaCallback_C05268(gptr<void> mpeg)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    (void)sceIpuRestartDMA(gptr<void>(load<uint32_t>(mpeg.addr + 0x40u) + 0x68u));
    return 1;
}
GA2_END_DISC_NS
