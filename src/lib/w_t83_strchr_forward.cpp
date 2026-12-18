// t83: the strchr forwarder of the C library (C05633).
#include "ga2gen.h"

#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x00266480, mugen-1 0x00282088, mugen-2 0x00267f30, eigou-1 0x0028ee08, eigou-2 0x002830f8; cluster C05633
// Forwards s (a0) and c (a1) unchanged to Libc_strchr (C05670) and returns its result: the listing opens a frame, saves and
// restores ra and leaves with a plain `j` to the callee. Descriptive name (the listing gives no symbol).
::ga2::gptr<char> Libc_StrchrForward_C05633(::ga2::gptr<const char> s, int32_t c)
{
    return Libc_strchr(s, c);
}
GA2_END_DISC_NS
