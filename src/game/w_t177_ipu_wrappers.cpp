// Wave t177, game: two wrappers around the IPU stream object of w_t169_ipu_stream.cpp. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00246d18, mugen-1 0x00260918, mugen-2 0x002487c8, eigou-1 0x0026d658, eigou-2 0x00261988; cluster C05097
// descriptive name: clears the object's word (C05100), sets the stream up (C05080) with the same a1..a3, returns 1.
int32_t Game_ClearAndInitIpuStream_C05097(gptr<void> self, uint32_t base, uint32_t tags, uint32_t blocks)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
    Unknown_ClearWord_C05100(self);
    (void)Game_InitIpuStream_C05080(self, base, tags, blocks);
    return 1;
}

// orig zettai 0x00246db0, mugen-1 0x002609b0, mugen-2 0x00248860, eigou-1 0x0026d6f0, eigou-2 0x00261a20; cluster C05101
// descriptive name: tears the stream down (C05087) and returns 1. The three words after its jr (+0x20: store 1 to a0+0x50)
// are unreferenced on every disc and are not part of this function's execution.
int32_t Game_ShutdownIpuStreamDone_C05101(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    (void)Game_ShutdownIpuStream_C05087(self);
    return 1;
}
GA2_END_DISC_NS
