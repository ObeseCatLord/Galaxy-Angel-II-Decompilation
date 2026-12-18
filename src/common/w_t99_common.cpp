// t99, common: thin wrappers around the link-entry routines (C06105 flag chains, C00110 bit 0 range, C06108 chain count) that fix
// the entry range to 0 .. 0x100, and the wrapper that applies Common_SetMatrixSource to the object the keyed entry table
// pointer variable refers to. Names are descriptive (no symbols); every per-disc number comes from the disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00106258, mugen-1 0x001062b8, mugen-2 0x001062e0, eigou-1 0x001062b8, eigou-2 0x001062b8; cluster C00104
// descriptive name: stores the low word of `value` in a word of this function's own 0x20 byte frame (sp + 0) and runs
// Common_ApplyFlagToLinkChains_C06105(self, that word's address, first, last); first and last pass through as whole registers.
void Common_ApplyFlagValueToLinkChains_C00104(gptr<void> self, uint32_t value, int64_t first, int64_t last)
{
    ::ga2::GuestFrame frame(0x20u); // the original's frame size
    const gptr<void> slot = frame.ptr<void>();
    field<uint32_t>(slot, 0) = value;
    Common_ApplyFlagToLinkChains_C06105(self, slot, first, last);
}

// orig zettai 0x001064a0, mugen-1 0x00106500, mugen-2 0x00106528, eigou-1 0x00106500, eigou-2 0x00106500; cluster C00108
// descriptive name: as C00104 with the range fixed to the entries 0 .. 0x100 (a2 = 0, a3 = 0x100).
void Common_ApplyFlagValueToAllLinkChains_C00108(gptr<void> self, uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u); // the original's frame size
    const gptr<void> slot = frame.ptr<void>();
    field<uint32_t>(slot, 0) = value;
    Common_ApplyFlagToLinkChains_C06105(self, slot, 0, 0x100);
}

// orig zettai 0x001064c8, mugen-1 0x00106528, mugen-2 0x00106550, eigou-1 0x00106528, eigou-2 0x00106528; cluster C00109
// descriptive name: Common_SetWordBit0Range_C00110(self, set, 0, 0x100); `set` passes through as the whole register (a1).
void Common_SetWordBit0AllEntries_C00109(gptr<void> self, int64_t set)
{
    Common_SetWordBit0Range_C00110(self, set, 0, 0x100);
}

// orig zettai 0x00106730, mugen-1 0x00106790, mugen-2 0x001067b8, eigou-1 0x00106790, eigou-2 0x00106790; cluster C00116
// descriptive name: Common_CountChainObjectsDiscard_C00117(self, 0, 0x100).
void Common_CountChainObjectsDiscardAll_C00116(gptr<void> self)
{
    Common_CountChainObjectsDiscard_C00117(self, 0, 0x100);
}

// orig zettai 0x00131f00, mugen-1 0x00132880, mugen-2 0x001325c0, eigou-1 0x001329e0, eigou-2 0x00132880; cluster C00892
// descriptive name: Common_SetMatrixSource on the object at +4 of the object the pointer variable kData_KeyedEntryTablePtr
// (the one Common_SetMatrixSourceOfGlobal, C00893, reads) points to; the first argument is replaced, the matrix and the mode
// (a1, a2) pass through.
void Common_SetMatrixSourceOfGlobal_C00892(gptr<void> unused, gptr<void> matrix, uint32_t mode)
{
    (void)unused;
    const gptr<void> global(at<uint32_t>(kData_KeyedEntryTablePtr));
    Common_SetMatrixSource(gptr<void>(field<uint32_t>(global, 4)), matrix, mode);
}
GA2_END_DISC_NS
