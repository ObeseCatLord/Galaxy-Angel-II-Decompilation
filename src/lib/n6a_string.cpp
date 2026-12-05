// libc string functions (N6, group A).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00268ab0, mugen-1 0x002846b8, mugen-2 0x0026a560, eigou-1 0x00291438, eigou-2 0x00285728; cluster 5669
// strcat (SDK symbol database): finds the end of dst, copies src there with Libc_strcpy, returns dst. The original finds the
// terminator by words (8 or 16 bytes at a time when dst is 8 byte aligned) and then bytewise: only reads, the same pointer.
gptr<char> Libc_strcat(gptr<char> dst, gptr<const char> src)
{
    gptr<char> end = dst;
    while (*end != 0)
        end = gptr<char>(end.addr + 1u);
    Libc_strcpy(end, src);
    return dst;
}
GA2_END_DISC_NS
