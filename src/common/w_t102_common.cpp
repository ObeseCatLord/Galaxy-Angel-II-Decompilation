// t102, common: the tail-jump wrapper of the lower-case device path builder.
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x0010a3d0, mugen-1 0x0010a430, mugen-2 0x0010a450, eigou-1 0x0010a430, eigou-2 0x0010a430; cluster C00173
// Descriptive name: the listing reloads ra and jumps (j) to Common_BuildLowerPath_C00169 with a0..a2 untouched (cap is the whole
// register a2), so the callee's result is the result.
int32_t Common_BuildLowerPathTail_C00173(::ga2::gptr<char> dst, ::ga2::gptr<const char> src, int64_t cap)
{
    return Common_BuildLowerPath_C00169(dst, src, cap);
}
GA2_END_DISC_NS
