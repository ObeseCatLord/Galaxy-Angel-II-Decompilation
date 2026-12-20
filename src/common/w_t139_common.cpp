// Wave t139, common: the queue wrapper with the full range (C00099).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x106140, mugen-1 0x1061a0, mugen-2 0x1061c8, eigou-1 0x1061a0, eigou-2 0x1061a0; cluster C00099
// Descriptive name: Common_QueueNodeListsInRangeWrapper_C00100(self, 0, 0x100), i.e. every list of the 0x100 entries. Void: v0 is the
// callee's leftover. Frame 0x10: ra at +0.
void Common_QueueAllNodeLists_C00099(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    Common_QueueNodeListsInRangeWrapper_C00100(self, 0, 0x100);
}

GA2_END_DISC_NS
