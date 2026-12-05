// The CAtomicObj constructor (N6, group F, ordinary native: its divide trap tests the constant 10000).
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00118218, mugen-1 0x00118330, mugen-2 0x00118298, eigou-1 0x00118330, eigou-2 0x00118330; cluster 435
// CAtomicObj::CAtomicObj (class from RTTI, db/classes.tsv; constructor by its stores): sets the state word +0 to 2, clears
// +4 +8 +0xc +0x10 +0x14 +0x18 +0x28 +0x2c, stores the CAtomicObj virtual table at +0x1c, `a1` at +0x24 and `a2` at +0x20. With a2
// nonzero it takes the value v of Common_GetWord4OfWord10OfWord20(this) (word +4 of the object +0x10 of the object +0x20) and
// reads its decimal digits: with v > 0 and the digit d = v / 10000 - (v / 100000) * 10 (signed divisions) positive it sets +0x10 and
// +0x28 to 1 and, for d == 1 or 2, +0x30 = d (other digits leave +0x30 alone); otherwise +0x30 = 0 (the original's divide
// trap `break 0, 7` tests the constant 10000: unreachable). The original also leaves LO/HI/LO1/HI1 (DIV, DIV1).
void CAtomicObj_CAtomicObj(gptr<void> self, uint32_t a1, uint32_t a2)
{
    field<uint32_t>(self, 0x0) = 2;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0xc) = 0;
    field<uint32_t>(self, 0x1c) = kData_Vtbl_CAtomicObj;
    field<uint32_t>(self, 0x24) = a1;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x20) = a2;
    field<uint32_t>(self, 0x28) = 0;
    field<uint32_t>(self, 0x2c) = 0;
    if (a2 == 0u)
        return;
    const int32_t v = static_cast<int32_t>(Common_GetWord4OfWord10OfWord20(self));
    const int32_t digit = v / 10000 - (v / 100000) * 10; // the original's two divisions (LO of DIV, LO1 of DIV1)
    if (v <= 0)
    {
        field<uint32_t>(self, 0x30) = 0;
        return;
    }
    if (digit <= 0)
    {
        field<uint32_t>(self, 0x30) = 0;
        return;
    }
    field<uint32_t>(self, 0x10) = 1;
    field<uint32_t>(self, 0x28) = 1;
    if (digit == 1)
    {
        field<int32_t>(self, 0x30) = digit;
        return;
    }
    if (digit != 2)
        return;
    field<int32_t>(self, 0x30) = digit;
}

GA2_END_DISC_NS
