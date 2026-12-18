// Small common-area routine of wave t85: the counting walk C06108 run with a counter that lives in the caller's frame and is dropped.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00106750, mugen-1 0x001067b0, mugen-2 0x001067d8, eigou-1 0x001067b0, eigou-2 0x001067b0; cluster C00117
// descriptive name: runs Common_CountChainObjects_C06108(self, counter, first, last) with a zeroed word of this function's own
// 0x20 byte frame as the counter (sp + 0) and drops it: nothing but the callee's own effects remains. first and last are whole
// registers (daddu moves a1 and a2 up to a2 and a3 untouched).
void Common_CountChainObjectsDiscard_C00117(gptr<void> self, int64_t first, int64_t last)
{
    ::ga2::GuestFrame frame(0x20u);
    const gptr<void> counter = frame.ptr<void>();
    field<uint32_t>(counter, 0) = 0u;
    Common_CountChainObjects_C06108(self, counter, first, last);
}
GA2_END_DISC_NS
