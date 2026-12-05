// Small accessors, a constructor and a few object predicates of the common library (N5, group B). The objects' classes
// are not decompiled yet, so members are named by offset; names are descriptive except CAxo::CAxo (the virtual table it
// stores is the one of class 4CAxo in db/classes.tsv) and the two Cg_ functions (link-order family of
// common/cgman_obj.cpp).
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00114e68, mugen-1 0x00114f30, mugen-2 0x00114ee8, eigou-1 0x00114f30, eigou-2 0x00114f30; cluster 369
// Stores a word at +0x4c.
void Common_SetWord4C(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x4c) = value;
}

// orig zettai 0x0011ad38, mugen-1 0x0011af50, mugen-2 0x0011adb8, eigou-1 0x0011af50, eigou-2 0x0011af50; cluster 506
// The word at +0x10 of the object the pointer at +0 names.
uint32_t Common_GetWord10OfWord0(gptr<void> self)
{
    const uint32_t p = field<uint32_t>(self, 0);
    return at<uint32_t>(p + 0x10u);
}

// orig zettai 0x00117308, mugen-1 0x001173e0, mugen-2 0x00117388, eigou-1 0x001173e0, eigou-2 0x001173e0; cluster 403
// Follows the current entry (the array at +0x44, index at +0x50) to its table index, looks that up in the table at
// +0x24 and returns the word +0x1c of the object the record's word +4 names; 0 when the record is null. (Sibling of
// Common_CurrentRecordWord4, which returns the record's word +4 itself.)
uint32_t Common_CurrentRecordTableWord1C(gptr<void> self)
{
    const uint32_t entry = at<uint32_t>(field<uint32_t>(self, 0x44) + field<uint32_t>(self, 0x50) * 4u);
    const uint32_t record = at<uint32_t>(field<uint32_t>(self, 0x24) + at<uint32_t>(entry) * 4u);
    if (record == 0u)
        return 0u;
    const uint32_t table = at<uint32_t>(record + 4u);
    return at<uint32_t>(table + 0x1cu);
}

// orig zettai 0x00119060, mugen-1 0x001191b8, mugen-2 0x001190e0, eigou-1 0x001191b8, eigou-2 0x001191b8; cluster 454
// The float at +0xa0.
float Common_GetFloatA0(gptr<void> self)
{
    return field<float>(self, 0xa0);
}

// orig zettai 0x00118fb8, mugen-1 0x00119110, mugen-2 0x00119038, eigou-1 0x00119110, eigou-2 0x00119110; cluster 452
// The address of the member at +0xa0 (sibling of Common_GetFloatA0).
gptr<void> Common_AddressOfA0(gptr<void> self)
{
    return gptr<void>(self.addr + 0xa0u);
}

// orig zettai 0x001188b0, mugen-1 0x00118a08, mugen-2 0x00118930, eigou-1 0x00118a08, eigou-2 0x00118a08; cluster 439
// Follows +0x20, then +0x10 of that object, and returns the word +4 of the result.
uint32_t Common_GetWord4OfWord10OfWord20(gptr<void> self)
{
    const uint32_t a = field<uint32_t>(self, 0x20);
    const uint32_t b = at<uint32_t>(a + 0x10u);
    return at<uint32_t>(b + 4u);
}

// orig zettai 0x0011a298, mugen-1 0x0011a3f0, mugen-2 0x0011a318, eigou-1 0x0011a3f0, eigou-2 0x0011a3f0; cluster 475
// The word +0x30 of the object the pointer at +4 names (Common_GetWord30 reads +0x30 of the object itself).
uint32_t Common_GetWord30OfWord4(gptr<void> self)
{
    const uint32_t p = field<uint32_t>(self, 4);
    return at<uint32_t>(p + 0x30u);
}

// orig zettai 0x0011b0f8, mugen-1 0x0011b310, mugen-2 0x0011b178, eigou-1 0x0011b310, eigou-2 0x0011b310; cluster 512
// CAxo::CAxo: clears +0 and +4 and stores the virtual table of CAxo at +8 (class 4CAxo, db/classes.tsv; the same
// table address is the zettai 0x2d4008 the class list gives).
void CAxo_CAxo(gptr<void> self)
{
    field<uint32_t>(self, 0) = 0;
    field<uint32_t>(self, 4) = 0;
    field<uint32_t>(self, 8) = kData_Vtbl_CAxo;
}

// orig zettai 0x00109ca8, mugen-1 0x00109d08, mugen-2 0x00109d28, eigou-1 0x00109d08, eigou-2 0x00109d08; cluster 164
// The global pointer names an object whose word at +4 is a kind: 0 when there is no object or its kind is 1 or 5,
// else 1.
uint32_t Common_GlobalKindIsOther()
{
    const uint32_t obj = at<uint32_t>(kData_GlobalObjectPtr);
    if (obj == 0u)
        return 0u;
    const int32_t kind = at<int32_t>(obj + 4u);
    if (kind == 1)
        return 0u;
    if (kind != 5)
        return 1u;
    return 0u;
}

// orig zettai 0x00121fe0, mugen-1 0x001221f8, mugen-2 0x00122060, eigou-1 0x001221f8, eigou-2 0x001221f8; cluster 596
// Cg family (the image manager's objects, see common/cgman_obj.cpp: manager first and not used, then the object, kind at
// +8, flag word at +0x10). 1 when the object has kind 4 and bit 8 (0x100) of its flag word is set; else 0 (also for a
// null object).
uint32_t Cg_TestKind4Bit8(gptr<void> mgr, gptr<void> obj)
{
    if (obj.addr == 0u)
        return 0u;
    if (field<uint32_t>(obj, 8) != 4u)
        return 0u;
    return (field<uint32_t>(obj, 0x10) & 0x100u) != 0u ? 1u : 0u;
}

// orig zettai 0x00122450, mugen-1 0x00122668, mugen-2 0x001224d0, eigou-1 0x00122668, eigou-2 0x00122668; cluster 609
// Cg family (as Cg_SetFloats54, C00608, and Cg_SetFloatPair, C00591: floats first, then the unused manager and the
// object). Stores the two floats at +0x60 (a) and +0x64 (b) and returns 1 when the object is not null and its kind (+8)
// is 0, 1 or 2; returns 0 (storing nothing) otherwise.
uint32_t Cg_SetFloats60(float a, float b, gptr<void> mgr, gptr<void> obj)
{
    if (obj.addr == 0u)
        return 0u;
    const uint32_t kind = field<uint32_t>(obj, 8);
    if (kind != 0u && kind != 1u && kind != 2u)
        return 0u;
    field<float>(obj, 0x64) = b;
    field<float>(obj, 0x60) = a;
    return 1u;
}
GA2_END_DISC_NS
