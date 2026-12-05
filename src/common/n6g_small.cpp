// A small division helper (N6, group F, ordinary native: the original's divide trap tests a constant divisor).
#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x00213400, mugen-1 0x0022cc30, mugen-2 0x00214eb0, eigou-1 0x00239930, eigou-2 0x0022dca0; cluster 4314
// (x << 12) / 48000 as an unsigned 32-bit division (the 48000 Hz sample rate: x scaled by 4096 per second of samples).
// Descriptive name. The original's `break 0, 7` tests the constant divisor 0xbb80: unreachable.
int32_t Common_ShiftedDiv48000(int32_t x)
{
    const uint32_t shifted = static_cast<uint32_t>(x) << 12;
    return static_cast<int32_t>(shifted / 48000u);
}

GA2_END_DISC_NS
