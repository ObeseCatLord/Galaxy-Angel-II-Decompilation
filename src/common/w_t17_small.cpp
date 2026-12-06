// Small functions of the common library (wave t17): word accessors and setters, two object initialisers, a forwarding
// wrapper with an index reset and the state setup of the two discs that have C07342. Names are descriptive (the objects'
// classes are not decompiled); members are named by offset only.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t17.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001133a0, mugen-1 0x00113450, mugen-2 0x00113420, eigou-1 0x00113450, eigou-2 0x00113450; cluster C00310
// Replaces the word at +0x20 with `value`, passes `value` to Axl_SetWord_2cf774 and returns the old word.
int32_t Common_ExchangeWord20AndSetAxlWord(gptr<void> self, uint32_t value)
{
    const int32_t old = field<int32_t>(self, 0x20);
    field<uint32_t>(self, 0x20) = value;
    Axl_SetWord_2cf774(value);
    return old;
}

// orig zettai 0x00119188, mugen-1 0x001192e0, mugen-2 0x00119208, eigou-1 0x001192e0, eigou-2 0x001192e0; cluster C00456
// Common_InitFloatBlock80(self), then the word at +0x90 = -1.
void Common_InitFloatBlock80AndResetIndex90(gptr<void> self)
{
    Common_InitFloatBlock80(self);
    field<int32_t>(self, 0x90) = -1;
}

// orig zettai 0x00119268, mugen-1 0x001193c0, mugen-2 0x001192e8, eigou-1 0x001193c0, eigou-2 0x001193c0; cluster C00459
// Copies four floats (Common_CopyFloats4To70) into the 0x90-byte record number `index` of the array at `self`; when `index`
// equals the word at +0x90 (the original compares the whole 64-bit register with the sign-extended word) the word is set to -1.
// The record address is computed in 32 bits: (index * 9) << 4.
void Common_CopyFloatsToRecord90(gptr<void> self, int64_t index, gptr<const void> src)
{
    const uint32_t record = self.addr + (((static_cast<uint32_t>(index) << 3) + static_cast<uint32_t>(index)) << 4);
    Common_CopyFloats4To70(gptr<void>(record), src);
    if (index == static_cast<int64_t>(field<int32_t>(self, 0x90)))
        field<int32_t>(self, 0x90) = -1;
}

// orig zettai 0x0011ac50, mugen-1 0x0011ae68, mugen-2 0x0011acd0, eigou-1 0x0011ae68, eigou-2 0x0011ae68; cluster C00498
// self holds a pointer to a record; when the record's word +4 is not 0 its word +0xc is set to 1. (v0 is 1 on return, set by
// the delay slot of the branch; not meaningful.)
void Common_SetFlagWordCIfWord4(gptr<void> self)
{
    const uint32_t record = field<uint32_t>(self, 0);
    if (field<int32_t>(gptr<void>(record), 4) != 0)
        field<uint32_t>(gptr<void>(record), 0xc) = 1;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0011af20; cluster C00504
// self holds a pointer to a record whose word +8 is the address of a byte table; returns the byte at table + index + 2.
// (The function exists on eigou-1 only.)
uint8_t Common_GetByte2OfTableAtWord8(gptr<void> self, int32_t index)
{
    const uint32_t record = field<uint32_t>(self, 0);
    const uint32_t table = field<uint32_t>(gptr<void>(record), 8);
    return at<uint8_t>(table + static_cast<uint32_t>(index) + 2u);
}

// orig eigou-1 0x001272c8; cluster C00665
// Stores the four arguments at +0xb0, +0xb4, +0xb8 and +0xbc (the fourth, passed in t0, first). (Only on eigou-1.)
void Common_SetWordsB0ToBC(gptr<void> self, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3)
{
    field<uint32_t>(self, 0xbc) = w3;
    field<uint32_t>(self, 0xb0) = w0;
    field<uint32_t>(self, 0xb4) = w1;
    field<uint32_t>(self, 0xb8) = w2;
}
#endif

// orig zettai 0x001380d8, mugen-1 0x00138c50, mugen-2 0x00138900, eigou-1 0x00138db0, eigou-2 0x00139950; cluster C00961
// Stores `value` in the program word kData_Word_2bcac0 and returns 1.
int32_t Common_SetWord2bcac0(uint32_t value)
{
    at<uint32_t>(kData_Word_2bcac0) = value;
    return 1;
}

// orig zettai 0x001381b0, mugen-1 0x00138d28, mugen-2 0x001389d8, eigou-1 0x00138e88, eigou-2 0x00139a28; cluster C00963
// Sets kData_Word_2bcac0 to 6 and returns 1.
int32_t Common_SetWord2bcac0To6()
{
    at<uint32_t>(kData_Word_2bcac0) = 6;
    return 1;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0011a808, mugen-2 0x0011a888; cluster C06691
// Initialises an object: +0 = the virtual table of CPadVibrateManager (kData_Vtbl_CPadVibrateManager, db/classes.tsv), the
// words +4 .. +0x18 zero (the +0x18 and +4 stores first, the pointer third). (Only on zettai and mugen-2; the other discs'
// object is Common_InitObjectWithTable1C.)
void Common_InitObjectWithTable18(gptr<void> self)
{
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x04) = 0;
    field<uint32_t>(self, 0x00) = kData_Vtbl_CPadVibrateManager;
    field<uint32_t>(self, 0x08) = 0;
    field<uint32_t>(self, 0x0c) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
}
#endif

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x00128950; cluster C06710
// Returns the word at +0x7844. (Only on zettai.)
uint32_t Common_GetWord7844(gptr<void> self)
{
    return field<uint32_t>(self, 0x7844);
}
#endif

#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
// orig mugen-2 0x00135440, eigou-2 0x001357d8; cluster C07342
// Sets up program state words (the values differ per disc: 0x43/2 on mugen-2, 0x45/3 on eigou-2), then clears the word +0x20
// of each of the 0x24-byte entries of the table at kData_Block_2be7a0 + 0x1f4 (the count at +0x1f0 is read first, and again
// after every entry; signed compare), clears one more word and returns 1. (Only on mugen-2 and eigou-2.)
int32_t Common_InitStateWordsAndClearEntries()
{
    const int32_t s2 = at<int32_t>(kData_Block_2be7a0 + 0x1f0u);
#if GA2_DISC_IS(MUGEN_2)
    const uint32_t kValueC4 = 0x43u, kValue580 = 2u;
#else
    const uint32_t kValueC4 = 0x45u, kValue580 = 3u;
#endif
    at<uint32_t>(kData_Block_2be580 + 0x08u) = 0x31u;
    at<uint32_t>(kData_Block_2be580 + 0x00u) = kValue580;
    at<uint32_t>(kData_Block_2be580 + 0x04u) = 7u;
    at<uint32_t>(kData_Block_2be580 + 0x1cu) = 0xffffffffu;
    at<uint32_t>(kData_Block_7ec9c4 + 0x04u) = 1u;
    at<uint32_t>(kData_Block_7ec9c4 + 0x00u) = kValueC4;
    at<uint32_t>(kData_Block_2be580 + 0x30u) = 0u;
    at<uint32_t>(kData_Block_2be580 + 0x3cu) = 0u;
    at<uint32_t>(kData_Block_2be580 + 0x18u) = 0xffffffffu;
    at<uint32_t>(kData_Block_7ec9c4 + 0x08u) = 0u;
    if (s2 > 0)
    {
        const uint32_t table = at<uint32_t>(kData_Block_2be7a0 + 0x1f4u);
        uint32_t entry = table + 0x20u;
        int32_t index = 0;
        int32_t more;
        do
        {
            at<uint32_t>(entry) = 0u;
            index = index + 1;
            more = index < at<int32_t>(kData_Block_2be7a0 + 0x1f0u) ? 1 : 0;
            entry = entry + 0x24u;
        } while (more != 0);
    }
    at<uint32_t>(kData_Word_7ec5c0) = 0u;
    return 1;
}
#endif
GA2_END_DISC_NS
