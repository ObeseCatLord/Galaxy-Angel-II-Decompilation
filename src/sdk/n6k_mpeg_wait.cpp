// libmpeg's IPU idle wait (N6, fast path with fall-back). Name from the analyzer's SDK symbol database
// (analysis/<disc>/analyzer.toml). 0x10002000 IPU_CMD (64-bit read: bit 63 = busy), 0x10002010 IPU_CTRL.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00255c58, mugen-1 0x0026f858, mugen-2 0x00257708, eigou-1 0x0027c5d8, eigou-2 0x002708c8; cluster 5302
// Waits until the IPU has finished its command. The original reads IPU_CMD (64 bits, one device read: it can pull input
// and pump the IPU); with the busy bit (63) clear it clears the decoder word +0x82c and returns the value. Otherwise it
// checks IPU_CTRL.ECD (bit 14) and then busy-waits, dispatching the no-data callback (_sceMpegDispatchMpegCbNodata,
// a `jalr`) and _sceMpegStopIpuDma on the way: that path is the original's. The native takes the idle case (almost
// every call) and declines the busy one after the read, which is handed to the original (ga2::peek), so the device is
// read once. Result: the IPU_CMD value (all of v0).
uint64_t _sceMpegWaitIpuIdle64(gptr<void> dec)
{
    const uint64_t cmd = ::ga2::peek<uint64_t>(0x10002000u);
    if (static_cast<int64_t>(cmd) < 0)
        ::ga2::decline("IPU busy: wait loop with jalr C05258"); // the original runs from its entry, its first load is this one
    field<int32_t>(dec, 0x82c) = 0;
    return cmd;
}

GA2_END_DISC_NS
