// t54: the expf wrapper of the C library (mugen-1, eigou-1 and eigou-2 only, like __ieee754_expf C05490 it jumps to).
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x002776d8, eigou-1 0x00284458, eigou-2 0x00278748; cluster C05485
// Forwards x (f12) unchanged to Libc_ieee754_expf (C05490) and returns its result: the listing opens a frame, saves and
// restores ra and leaves with a plain `j` to the callee (no errno handling of a newlib w_exp wrapper).
float Libc_ExpfWrapper_C05485(float x)
{
    return Libc_ieee754_expf(x);
}
#endif
GA2_END_DISC_NS
