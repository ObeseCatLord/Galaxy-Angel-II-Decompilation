// Small functions of the common library (wave t9): word accessors, table slots, vtable stores of CSceneControl and
// CDeviceController, a few state-checked setters, and wrappers around finished natives. Names are descriptive (the objects'
// classes are not decompiled) except the RTTI virtual slots CSceneControl::vfn_4/5/7 (db/vtables.tsv).
#include "ga2gen.h"

#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001037b8, mugen-1 0x00103818, mugen-2 0x00103840, eigou-1 0x00103818, eigou-2 0x00103818; cluster C00054
// CSceneControl virtual slot 7 (RTTI class 13CSceneControl, db/vtables.tsv): the vector of 8-byte records ends at the word
// +0x1c and begins at +0x18; for an index below the record count, the word at (end - idx * 8 - 8), else 0.
uint32_t CSceneControl_vfn_7(gptr<void> self, uint32_t idx)
{
    const uint32_t begin = field<uint32_t>(self, 0x18);
    const uint32_t end = field<uint32_t>(self, 0x1c);
    const uint32_t pos = end - (idx << 3);
    const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3);
    if (!(idx < count))
        return 0;
    return at<uint32_t>(pos - 8u);
}

// orig zettai 0x0010d178, mugen-1 0x0010d1e0, mugen-2 0x0010d1f8, eigou-1 0x0010d1e0, eigou-2 0x0010d1e0; cluster C00209
// Returns 0.
uint32_t Common_ReturnZero()
{
    return 0u;
}

// orig zettai 0x00113c30, mugen-1 0x00113ce0, mugen-2 0x00113cb0, eigou-1 0x00113ce0, eigou-2 0x00113ce0; cluster C00331
// Stores 0 in the word at +4 and the virtual table of CDeviceController (kData_Vtbl_CDeviceController) at +0.
void Common_InitCDeviceControllerVtbl(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0) = kData_Vtbl_CDeviceController;
}

// orig zettai 0x00113c48, mugen-1 0x00113cf8, mugen-2 0x00113cc8, eigou-1 0x00113cf8, eigou-2 0x00113cf8; cluster C00332
// Stores a word at +4.
void Common_SetWord4(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 4) = value;
}

// orig zettai 0x00114620, mugen-1 0x001146e8, mugen-2 0x001146a0, eigou-1 0x001146e8, eigou-2 0x001146e8; cluster C00357
// Stores the value in the first zero word of a table of 16 words; returns 1, or 0 when the table is full.
uint32_t Common_StoreInFirstFreeSlot16(gptr<void> table, uint32_t value)
{
    for (uint32_t i = 0; i != 0x10u; ++i)
    {
        if (field<uint32_t>(table, i * 4u) == 0u)
        {
            field<uint32_t>(table, i * 4u) = value;
            return 1u;
        }
    }
    return 0u;
}

// orig zettai 0x00119208, mugen-1 0x00119360, mugen-2 0x00119288, eigou-1 0x00119360, eigou-2 0x00119360; cluster C00458
// Common_SetRowPair on the element idx * 0x90 of the array (a1..a3 and f12 passed on as its idx, a, b and f); then, when the
// word at +0x90 of the array equals idx, that word is set to -1. The callee reads f12 as the caller left it.
void Common_SetRowPairOfElement(gptr<void> self, uint32_t idx, uint32_t rowIdx, gptr<const void> a, gptr<const void> b, float f)
{
    Common_SetRowPair(gptr<void>(self.addr + idx * 0x90u), rowIdx, a, b, f);
    if (idx == field<uint32_t>(self, 0x90))
        field<uint32_t>(self, 0x90) = 0xffffffffu;
}

// orig zettai 0x0011a2a8, mugen-1 0x0011a400, mugen-2 0x0011a328, eigou-1 0x0011a400, eigou-2 0x0011a400; cluster C00476
// Stores the 64-bit value clamped to 0 .. 0x3fff at +8.
void Common_SetWord8Clamped14(gptr<void> self, int64_t value)
{
    uint32_t r;
    if (value < 0)
        r = 0u;
    else if (value < 0x4000)
        r = static_cast<uint32_t>(value);
    else
        r = 0x3fffu;
    field<uint32_t>(self, 8) = r;
}

// orig zettai 0x0011aca8, mugen-1 0x0011aec0, mugen-2 0x0011ad28, eigou-1 0x0011aec0, eigou-2 0x0011aec0; cluster C00501
// The signed halfword idx + 1 of the array whose address is the word at +8 of the object the word at +0 names.
int16_t Common_GetHalfOfWord0Obj(gptr<void> self, int32_t idx)
{
    const uint32_t obj = field<uint32_t>(self, 0);
    const uint32_t base = at<uint32_t>(obj + 8u);
    return at<int16_t>(base + (static_cast<uint32_t>(idx) << 1) + 2u);
}

// orig zettai 0x001221e0, mugen-1 0x001223f8, mugen-2 0x00122260, eigou-1 0x001223f8, eigou-2 0x001223f8; cluster C00603
// Method (self unused): when obj is not null and its state word (+8) is 0 or 2, stores two ints converted to float at +0x3c
// (a) and +0x40 (b) and returns 1; else 0.
uint32_t Common_SetFloatPairIfState0Or2(uint32_t unusedSelf, gptr<void> obj, int32_t a, int32_t b)
{
    (void)unusedSelf;
    if (obj.addr == 0u)
        return 0u;
    const uint32_t state = field<uint32_t>(obj, 8);
    if (state != 0u && state != 2u)
        return 0u;
    field<float>(obj, 0x3c) = static_cast<float>(a);
    field<float>(obj, 0x40) = static_cast<float>(b);
    return 1u;
}

// orig zettai 0x001226a0, mugen-1 0x001228b8, mugen-2 0x00122720, eigou-1 0x001228b8, eigou-2 0x001228b8; cluster C00616
// Method (self unused): the word at +0x28 of obj when obj is not null and its state word (+8) is 0; else 0.
uint32_t Common_GetWord28IfState0(uint32_t unusedSelf, gptr<void> obj)
{
    (void)unusedSelf;
    if (obj.addr == 0u)
        return 0u;
    if (field<uint32_t>(obj, 8) != 0u)
        return 0u;
    return field<uint32_t>(obj, 0x28);
}

// orig zettai 0x00123940, mugen-1 0x00123bd8, mugen-2 0x001239c0, eigou-1 0x00123bd8, eigou-2 0x00123bd8; cluster C00633
// Stores a word in the controller flag word array (kData_DeviceControllerFlagWords) at the index.
void Common_SetDeviceFlagWord(int32_t idx, uint32_t value)
{
    at<uint32_t>(kData_DeviceControllerFlagWords + (static_cast<uint32_t>(idx) << 2)) = value;
}

// orig zettai 0x00138550, mugen-1 0x001390c8, mugen-2 0x00138d78, eigou-1 0x00139228, eigou-2 0x00139de0; cluster C00971
// 1 when the words kData_Word_2bcabc and kData_Word_2bce74 are equal, else 0.
uint32_t Common_WordsEqual_2bcabc_2bce74()
{
    const uint32_t a = at<uint32_t>(kData_Word_2bcabc);
    const uint32_t b = at<uint32_t>(kData_Word_2bce74);
    return (a ^ b) == 0u ? 1u : 0u;
}

// orig zettai 0x0027db88, mugen-1 0x002996e8, mugen-2 0x0027f648, eigou-1 0x002a6468, eigou-2 0x0029a768; cluster C06076
// CSceneControl virtual slot 4 (RTTI, db/vtables.tsv): stores a2 at +0xc, a1 at +8 and 2 at +4.
void CSceneControl_vfn_4(gptr<void> self, uint32_t a1, uint32_t a2)
{
    field<uint32_t>(self, 0xc) = a2;
    field<uint32_t>(self, 8) = a1;
    field<uint32_t>(self, 4) = 2u;
}

// orig zettai 0x0027dba0, mugen-1 0x00299700, mugen-2 0x0027f660, eigou-1 0x002a6480, eigou-2 0x0029a780; cluster C06077
// CSceneControl virtual slot 5 (RTTI, db/vtables.tsv): stores a1 at +0xc and 3 at +4.
void CSceneControl_vfn_5(gptr<void> self, uint32_t a1)
{
    field<uint32_t>(self, 0xc) = a1;
    field<uint32_t>(self, 4) = 3u;
}

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x00128728; cluster C06708
// The word at +0x7864 when bit 0 of the word at +0x7878 is set, else the word at +0x7840.
uint32_t Common_GetWord7864Or7840(gptr<void> self)
{
    if ((field<uint32_t>(self, 0x7878) & 1u) != 0u)
        return field<uint32_t>(self, 0x7864);
    return field<uint32_t>(self, 0x7840);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00132570, mugen-2 0x00132c30; cluster C06712
// Common_CopyWordAndFloats4(self, src), then Common_AcquireEntryAngle on self + 0x20 with the word at +0 of src, 0x400 and
// zeros (the original tail-calls it, so its result is returned).
int32_t Common_CopyWordAndFloats4ThenAcquireAngle(gptr<void> self, gptr<const void> src)
{
    Common_CopyWordAndFloats4(self, src);
    return Common_AcquireEntryAngle(gptr<void>(self.addr + 0x20u), field<int32_t>(src, 0), 0x400u, 0, 0u, 0u);
}
#endif
GA2_END_DISC_NS
