// Common-area routine of wave t82: the deleting destructor of the BGM table object (bgmmgr.cpp). Name descriptive.
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00128270, mugen-1 0x001287b0, mugen-2 0x00128640, eigou-1 0x00128910, eigou-2 0x001287b0; cluster C00692
// descriptive name: the deleting destructor of the table object of Common_TeardownBgmTable_C00693: tears the table down, then
// releases the object itself through C00060 (a tail call) when bit 0 of flags is set. v0 is not defined on the other path.
void Common_DeleteBgmTable_C00692(gptr<void> self, uint64_t flags)
{
    Common_TeardownBgmTable_C00693(self);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
