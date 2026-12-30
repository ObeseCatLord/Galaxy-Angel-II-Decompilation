// libmpeg's IPU idle wait and its no-data callback dispatcher (N7). Names from the analyzer's SDK symbol database
// (analysis/<disc>/analyzer.toml). This replaces N6's fast-path native (declined whenever the IPU was busy): the wait
// loop and the callback's `jalr` are native now, the callback is called with ga2::call (native or recompiled).
//   0x10002000 IPU_CMD (64-bit read: bit 63 = busy)   0x10002010 IPU_CTRL (bit 14 = ECD)   0x10002020 IPU_BP
//   0x1000b420 D4_QWC (to-IPU DMA quadword count)
#include "ga2gen.h"

#include "ga2/field.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0024eff0, mugen-1 0x00268bf0, mugen-2 0x00250aa0, eigou-1 0x00275968, eigou-2 0x00269c60; cluster 5258
// Calls the decoder's no-data callback: `mpeg` (the object at decoder +0x868) has a callback table at +0x40 (zero = none)
// whose +0x18 is the function (zero = none), +0x20 the gp it runs with, +0x1c / +0x28... one argument slot per entry (12
// bytes each from +0x10; the entry used is index 1, held in a local). The callback is `fn(mpeg, &index, slot argument)`
// with gp switched to the table's, and gp restored afterwards. The original's frame is 0x40 bytes: its local at sp+0 is
// what the callback receives the address of. Result: always 1.
int32_t _sceMpegDispatchMpegCbNodata(gptr<void> mpeg)
{
    ::ga2::GuestFrame frame(0x40);
    store<int32_t>(frame.addr(), 1);
    if (mpeg.addr != 0u)
    {
        const uint32_t table = field<uint32_t>(mpeg, 0x40);
        if (table != 0u)
        {
            const uint32_t fn = load<uint32_t>(table + 0x18u);
            if (fn != 0u)
            {
                const uint32_t tableGp = load<uint32_t>(table + 0x20u);
                const int32_t index = load<int32_t>(frame.addr());
                const uint32_t argument = load<uint32_t>(table + static_cast<uint32_t>(index * 12) + 0x10u);
                ::ga2::GpScope gp(tableGp);
                ::ga2::call<void(gptr<void>, gptr<int32_t>, uint32_t)>(fn, mpeg, frame.ptr<int32_t>(), argument);
            }
        }
    }
    return 1;
}

// orig zettai 0x00255c58, mugen-1 0x0026f858, mugen-2 0x00257708, eigou-1 0x0027c5d8, eigou-2 0x002708c8; cluster 5302
// Waits until the IPU has finished its command (decoder state `dec`: +0x82c the DMA mode word, +0x868 the mpeg object
// for the callback, +0x878 a stop request). IPU_CMD is read once (64 bits: it can pull input and pump the IPU); idle (bit 63
// clear) or an error (IPU_CTRL.ECD) ends it at once. Otherwise it loops: when the mode word is one of the three DMA modes
// (0x20000000, 0x30000000, 0x40000000), the IPU's FIFO holds less than 0x20 quadwords (IPU_BP: ((bp & 0xff00) >> 1) +
// ((bp & 0x30000) >> 9) - (bp & 0x7f)) and the to-IPU DMA has nothing queued (D4_QWC = 0), or after more than 500 turns
// without it, the no-data callback is called (and the turn counter restarts); a stop request in +0x878 afterwards stops the
// IPU DMA and ends the wait. Then IPU_CMD is read again (idle ends it) and IPU_CTRL (ECD ends it); each turn that goes on
// is a back edge of the original (32 cycles and a scheduler checkpoint: ga2::abi::spin). The mode word is cleared on every
// way out. Result: the last IPU_CMD value (all of v0).
uint64_t _sceMpegWaitIpuIdle64(gptr<void> dec)
{
    // The no-data callback receives a pointer into the guest stack below this frame.
    ::ga2::GuestFrame frame(0xa0u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u * i, w114::kS0 + i);
    w114::save(frame, 0x80u, 30u);
    w114::save(frame, 0x90u, w114::kRa);
    int32_t turns = 0;
    int64_t cmd = static_cast<int64_t>(load<uint64_t>(0x10002000u));
    if (cmd >= 0 || (load<uint32_t>(0x10002010u) & 0x4000u) != 0u)
    {
        field<int32_t>(dec, 0x82c) = 0;
        return static_cast<uint64_t>(cmd);
    }
    for (;;)
    {
        const uint32_t bp = load<uint32_t>(0x10002020u);
        const int32_t mode = field<int32_t>(dec, 0x82c);
        if (mode == 0x20000000 || mode == 0x30000000 || mode == 0x40000000)
        {
            const uint32_t fifo = ((bp & 0xff00u) >> 1) + ((bp & 0x30000u) >> 9) - (bp & 0x7fu);
            if (fifo < 0x20u && load<uint32_t>(0x1000b420u) == 0u)
            {
                _sceMpegDispatchMpegCbNodata(field<gptr<void>>(dec, 0x868));
                turns = 0;
                if (field<int32_t>(dec, 0x878) != 0)
                {
                    _sceMpegStopIpuDma();
                    field<int32_t>(dec, 0x82c) = 0;
                    return static_cast<uint64_t>(cmd);
                }
            }
        }
        const bool late = turns > 500;
        ++turns;
        if (late)
        {
            _sceMpegDispatchMpegCbNodata(field<gptr<void>>(dec, 0x868));
            turns = 0;
            if (field<int32_t>(dec, 0x878) != 0)
            {
                _sceMpegStopIpuDma();
                field<int32_t>(dec, 0x82c) = 0;
                return static_cast<uint64_t>(cmd);
            }
        }
        cmd = static_cast<int64_t>(load<uint64_t>(0x10002000u));
        if (cmd >= 0)
        {
            field<int32_t>(dec, 0x82c) = 0;
            return static_cast<uint64_t>(cmd);
        }
        if ((load<uint32_t>(0x10002010u) & 0x4000u) != 0u)
        {
            field<int32_t>(dec, 0x82c) = 0;
            return static_cast<uint64_t>(cmd);
        }
        ::ga2::abi::spin();
    }
}

GA2_END_DISC_NS
