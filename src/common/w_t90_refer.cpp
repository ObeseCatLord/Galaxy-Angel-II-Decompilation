// Wave t90, common: the deleting destructor slot of CReferManager<CSLGModelCollision::CSLGModelColData> (C06320) and the record
// loop C06646 over the vectors of 0x2a byte records of Common_AssignRecordVector42_C06642.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t90.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / lw) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x00287278, mugen-1 0x002a3488, mugen-2 0x00288d88, eigou-1 0x002b03f8, eigou-2 0x002a4508; cluster C06320
// RTTI virtual slot 1 of CReferManager<CSLGModelCollision::CSLGModelColData> (Ghidra name; common/repalloc.h): the deleting
// destructor. The owned object map is cleared (Game_ClearOwnedObjectMap_C06321); when the count word +0xc is not 0 the tree below
// the header node (+8) is released (Common_ReleaseTreeNodes_C06334 with the heap member self + 4 and the header's word +4), the
// count is set to 0 and the header node becomes an empty ring (+8 and +0xc point to itself, +4 is 0). The header node then goes to
// C00024 on the default heap with the repalloc.h file string and line 0x86. Bit 0 of flags: tail call to C00060(self), whose
// result is returned; otherwise 0 (the original's v0 is the `andi` of the flag test).
uint64_t CReferManager_CSLGModelColData_vfn_1_C06320(gptr<void> self, uint64_t flags)
{
    Game_ClearOwnedObjectMap_C06321(self);
    if (field<uint32_t>(self, 0xC) != 0u)
    {
        Common_ReleaseTreeNodes_C06334(widen(self.addr + 4u), widen(field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 4)));
        field<uint32_t>(self, 0xC) = 0u;
        field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 8) = field<uint32_t>(self, 8);
        field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 4) = 0u;
        field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 0xC) = field<uint32_t>(self, 8);
    }
    C00024(gptr<void>(kData_Heap_2b6420_t90), gptr<void>(field<uint32_t>(self, 8)), kData_File_2dee68_t90, 0x86u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x00298010, mugen-1 0x002b44c8, mugen-2 0x00299b20, eigou-1 0x002c2538, eigou-2 0x002b5548; cluster C06646
// descriptive name: assigns `other` (Common_AssignRecordVector42_C06642) to every 0x10 byte vector object of [first, last). first,
// last and other are whole registers (beq / bne against first and last); the cursor advances with ADDIU. No value is returned (v0
// is the last assignment's result).
void Common_AssignRecordVectorRange_C06646(uint64_t first, uint64_t last, uint64_t other)
{
    uint64_t cursor = first;
    if (cursor == last)
        return;
    do
    {
        (void)Common_AssignRecordVector42_C06642(cursor, other);
        cursor = widen(static_cast<uint32_t>(cursor) + 0x10u);
    } while (cursor != last);
}
GA2_END_DISC_NS
