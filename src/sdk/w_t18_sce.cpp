// SDK function of wave t18: sceSifWriteBackDCache (the SDK symbol database matches C05860 on all five discs).
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig zettai 0x002729f8, mugen-1 0x0028e5f8, mugen-2 0x002744b8, eigou-1 0x0029b378, eigou-2 0x0028f678; cluster C05860
// sceSifWriteBackDCache(addr, size) (SDK symbol match): writes back the data cache lines of [addr, addr + size) with
// `sync; cache 0x18; sync` per 64-byte line (the range is widened to whole lines, size <= 0 (the whole register) does
// nothing). The reference executes CACHE and SYNC as no-ops on the flat guest memory (the translator emits "CACHE
// instruction (ignored)"; ga2::cop0::sync() does nothing), so the counted loops have no effect on guest memory, registers the
// caller reads, or other functions: there is nothing to write back and the function returns without touching anything.
// The scratch registers t0-t3 and t9 of the original are not an interface.
void Sce_SifWriteBackDCache(gptr<void> addr, int64_t size)
{
    (void)addr;
    (void)size;
}
GA2_END_DISC_NS
