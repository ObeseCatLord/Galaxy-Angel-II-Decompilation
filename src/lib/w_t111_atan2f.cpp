// t111, C library: the atan2f wrapper that jumps to __ieee754_atan2f (C05484).
#include "ga2gen.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x0025d860, mugen-1 0x002776c0, mugen-2 0x0025f310, eigou-1 0x00284440, eigou-2 0x00278730; cluster C05484
// Forwards y (f12) and x (f13) unchanged to Libc_ieee754_atan2f (C05489) and returns its result: the listing opens a frame,
// saves and restores ra and leaves with a plain `j` to the callee (the frame is gone before the jump; no errno handling).
float Libc_Atan2fWrapper_C05484(float y, float x)
{
    return Libc_ieee754_atan2f_C05489(y, x);
}

GA2_END_DISC_NS
