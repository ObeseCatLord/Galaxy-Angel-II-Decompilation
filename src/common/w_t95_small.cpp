// Wave t95, common: the text appender with its view adjustment (C00294, gap file "dbcons") and CIdxReadObj::vfn_1 (C06345, the
// vtable slot 1 of 11CIdxReadObj in db/vtables.tsv). Names are descriptive unless the vtable gives one.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t95.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00112a50, mugen-1 0x00112ab8, mugen-2 0x00112ad0, eigou-1 0x00112ab8, eigou-2 0x00112ab8; cluster C00294
// descriptive name: when the buffer word +0x14 of the object is not 0, appends text to the rows (Common_AppendTextToRows_C00290; the
// text register reaches it unchanged) and then, when scroll word +0x28 + word +0x10 is less than word +0x24, calls
// ShortD3_C00295(self, word +0x24 - word +0x28 + word +0x10) (the listing's 32 bit subu / addu, sign-extended into the i64 delta).
void Common_AppendTextThenAdjust_C00294(gptr<void> self, gptr<const char> text)
{
    if (field<int32_t>(self, 0x14) == 0)
        return;
    Common_AppendTextToRows_C00290(self, text);
    const int32_t scroll = field<int32_t>(self, 0x28);
    const int32_t width = field<int32_t>(self, 0x10);
    const int32_t used = field<int32_t>(self, 0x24);
    if (static_cast<int32_t>(static_cast<uint32_t>(scroll) + static_cast<uint32_t>(width)) < used)
        ShortD3_C00295(self, static_cast<int32_t>((static_cast<uint32_t>(used) - static_cast<uint32_t>(scroll)) + static_cast<uint32_t>(width)));
}

// orig zettai 0x00289ac0, mugen-1 0x002a5ba8, mugen-2 0x0028b5d0, eigou-1 0x002b3860, eigou-2 0x002a6c28; cluster C06345
// CIdxReadObj::vfn_1 (db/vtables.tsv slot 1 of 11CIdxReadObj): stores the CIdxReadObj vtable at +0x10, runs the CIdxRead slot 1 body
// (CIdxRead_Delete_C00251(self, 0)) and, when bit 0 of flags is set, tail-calls the default heap release C00060(self). v0 is not
// meaningful when bit 0 is clear, so the result is void.
void CIdxReadObj_vfn_1(gptr<void> self, uint32_t flags)
{
    field<uint32_t>(self, 0x10) = kData_Vtbl_CIdxReadObj;
    CIdxRead_Delete_C00251(self, 0u);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
