// Small accessors, setters, initialisers and list helpers of the game proper (N5, group C). Vtable slots of CLODModel and
// CEnemyUnitModel return the address of a member inside another object (the original adds a constant to a pointer word).
// Nothing here calls recompiled code: the callees (Cg_Start, Cg_SetVisible, Common_GetTableWord, Common_SeekStream) are native.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x0028b548, mugen-1 0x002a77d8, mugen-2 0x0028d058, eigou-1 0x002b5688, eigou-2 0x002a8858; cluster 6395
// CLODModel vtable slot 13: the pointer word at +4 plus 0xd4.
gptr<void> CLODModel_GetAddrD4(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(self, 4) + 0xd4u);
}

// orig zettai 0x0028f6d8, mugen-1 0x002abc08, mugen-2 0x002911e8, eigou-1 0x002b9c50, eigou-2 0x002acc88; cluster 6475
// CEnemyUnitModel vtable slot 13: the word at +8 of the object the pointer at +0x14 points to, plus 0xd4.
gptr<void> CEnemyUnitModel_GetAddrD4(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 8) + 0xd4u);
}

// orig zettai 0x001e1650, mugen-1 0x001f9c30, mugen-2 0x001e30f8, eigou-1 0x002043c0, eigou-2 0x001fa810; cluster 3632
// 0 when bit 4 of the word at +0x48 is set and the word at +0x4c is not zero, else 1.
uint32_t Game_IsBit4ClearOrWord4CZero(gptr<void> self)
{
    if (((field<int32_t>(self, 0x48) >> 4) & 1) != 0)
    {
        if (field<int32_t>(self, 0x4c) != 0)
            return 0u;
    }
    return 1u;
}

// orig zettai 0x001e1608, mugen-1 0x001f9be8, mugen-2 0x001e30b0, eigou-1 0x00204378, eigou-2 0x001fa7c8; cluster 3629
// Bit 8 of the word at +0x48.
uint32_t Game_GetBit8OfWord48(gptr<void> self)
{
    return (field<int32_t>(self, 0x48) >> 8) & 1;
}

// orig zettai 0x001ce848, mugen-1 0x001e6350, mugen-2 0x001d02e8, eigou-1 0x001f0290, eigou-2 0x001e6f30; cluster 3277
// The word at +0x1c08 is a count of 8 byte entries from +0; 1 when the count is not positive, else 1 when the top byte of the
// last entry's second word (the word at +count*8-4) is exactly 0x80, else 0.
uint32_t Game_LastEntryHighByteIs80(gptr<void> self)
{
    const int32_t n = field<int32_t>(self, 0x1c08);
    if (n <= 0)
        return 1u;
    const uint32_t w = *gptr<uint32_t>(self.addr + (static_cast<uint32_t>(n) << 3) - 4u);
    return ((w & 0xff000000u) ^ 0x80000000u) == 0u ? 1u : 0u;
}

// orig zettai 0x0018bfc0, mugen-1 0x00199518, mugen-2 0x0018da60, eigou-1 0x0019ec78, eigou-2 0x0019a0a0; cluster 2323
// The word at +0x8c.
uint32_t Game_GetWord8C(gptr<void> self)
{
    return field<uint32_t>(self, 0x8c);
}

// orig zettai 0x001817b8, mugen-1 0x0018cd30, mugen-2 0x00183258, eigou-1 0x00192320, eigou-2 0x0018d850; cluster 2174
// The word at +0x164.
uint32_t Game_GetWord164(gptr<void> self)
{
    return field<uint32_t>(self, 0x164);
}

// orig zettai 0x0019f3e0, mugen-1 0x001ad130, mugen-2 0x001a0e80, eigou-1 0x001b2bb0, eigou-2 0x001adcb8; cluster 2534
// The word at +0x170.
uint32_t Game_GetWord170(gptr<void> self)
{
    return field<uint32_t>(self, 0x170);
}

// orig zettai 0x001a07b8, mugen-1 0x001ae460, mugen-2 0x001a2258, eigou-1 0x001b3ee0, eigou-2 0x001aefe8; cluster 2551
// The word at +0x90.
uint32_t Game_GetWord90(gptr<void> self)
{
    return field<uint32_t>(self, 0x90);
}

// orig zettai 0x00189980, mugen-1 0x00196fb0, mugen-2 0x0018b420, eigou-1 0x0019c660, eigou-2 0x00197b10; cluster 2288
// Stores 1.0f at +0x6c.
void Game_SetFloat6CToOne(gptr<void> self)
{
    field<float>(self, 0x6c) = 1.0f;
}

// orig zettai 0x00189a40, mugen-1 0x00197070, mugen-2 0x0018b4e0, eigou-1 0x0019c720, eigou-2 0x00197bd0; cluster 2291
// Stores the integer as a float (cvt.s.w) at +0x70.
void Game_SetFloat70FromInt(gptr<void> self, int32_t value)
{
    field<float>(self, 0x70) = static_cast<float>(value);
}

// orig zettai 0x00189a60, mugen-1 0x00197090, mugen-2 0x0018b500, eigou-1 0x0019c740, eigou-2 0x00197bf0; cluster 2293
// Stores the float at +0x68.
void Game_SetFloat68(gptr<void> self, float value)
{
    field<float>(self, 0x68) = value;
}

// orig zettai 0x00189a68, mugen-1 0x00197098, mugen-2 0x0018b508, eigou-1 0x0019c748, eigou-2 0x00197bf8; cluster 2294
// The float at +0x68.
float Game_GetFloat68(gptr<void> self)
{
    return field<float>(self, 0x68);
}

// orig zettai 0x001a3828, mugen-1 0x001b1270, mugen-2 0x001a52c8, eigou-1 0x001b6d38, eigou-2 0x001b1e08; cluster 2600
// Stores the word at +0x84.
void Game_SetWord84(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x84) = value;
}

// orig zettai 0x001a3830, mugen-1 0x001b1278, mugen-2 0x001a52d0, eigou-1 0x001b6d40, eigou-2 0x001b1e10; cluster 2601
// Stores two floats at +0x88 and +0x8c (the original adds 0x60 to the pointer and stores at +0x28 and +0x2c).
void Game_SetFloats88And8C(gptr<void> self, float x, float y)
{
    field<float>(self, 0x8c) = y;
    field<float>(self, 0x88) = x;
}

// orig zettai 0x001a3840, mugen-1 0x001b1288, mugen-2 0x001a52e0, eigou-1 0x001b6d50, eigou-2 0x001b1e20; cluster 2602
// Stores the word at +0x94.
void Game_SetWord94(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x94) = value;
}

// orig zettai 0x00169ad0, mugen-1 0x00174500, mugen-2 0x0016b570, eigou-1 0x001781c0, eigou-2 0x00175020; cluster 1822
// Three 56 byte entries start at +0x10 of the object; the entry number is the low byte of key (only 0..2 exist). Returns the
// entry's word at +4 when the entry's word at +0xc equals key, else 0.
uint32_t Game_FindEntryWord4ByKey(gptr<void> self, uint32_t key)
{
    const uint32_t idx = key & 0xffu;
    uint32_t result = 0u;
    if (idx < 3u)
    {
        const uint32_t entry = self.addr + (((idx << 3) - idx) << 3) + 0x10u;
        if (field<int32_t>(gptr<void>(entry), 0xc) == static_cast<int32_t>(key))
            result = field<uint32_t>(gptr<void>(entry), 4);
    }
    return result;
}

// orig zettai 0x0019f590, mugen-1 0x001ad2e0, mugen-2 0x001a1030, eigou-1 0x001b2d60, eigou-2 0x001ade68; cluster 2539
// Walks the list whose head pointer is at +0x10 (next pointer at +0 of each node) and returns 1 as soon as
// Game_FindEntryWord4ByKey (the object whose address is the global word kData_FindTablePtr, key = the node's word at +0x90,
// Game_GetWord90) finds a non-zero value; 0 when the list is empty or nothing is found. The global is read again for every node.
uint32_t Game_AnyListNodeKeyInTable(gptr<void> self)
{
    uint32_t s1 = field<uint32_t>(self, 0x10);
    if (s1 == 0u)
        return 0u;
    uint32_t s0 = ::ga2::at<uint32_t>(kData_FindTablePtr);
    for (;;)
    {
        const uint32_t key = Game_GetWord90(gptr<void>(s1));
        const uint32_t r = Game_FindEntryWord4ByKey(gptr<void>(s0), key);
        if (r != 0u)
            return 1u;
        s1 = field<uint32_t>(gptr<void>(s1), 0);
        s0 = ::ga2::at<uint32_t>(kData_FindTablePtr);
        if (s1 == 0u)
            return 0u;
    }
}

// orig zettai 0x00167d70, mugen-1 0x00172758, mugen-2 0x00169810, eigou-1 0x00176428, eigou-2 0x00173278; cluster 1797
// Copies six words from the block the word at +4 of the object the pointer at +0 points to, to dst.
void Game_Copy6WordsViaLink0(gptr<void> self, gptr<void> dst)
{
    const uint32_t v1 = field<uint32_t>(self, 0);
    const gptr<void> src(field<uint32_t>(gptr<void>(v1), 4));
    field<uint32_t>(dst, 0x0) = field<uint32_t>(src, 0x0);
    field<uint32_t>(dst, 0x4) = field<uint32_t>(src, 0x4);
    field<uint32_t>(dst, 0x8) = field<uint32_t>(src, 0x8);
    field<uint32_t>(dst, 0xc) = field<uint32_t>(src, 0xc);
    field<uint32_t>(dst, 0x10) = field<uint32_t>(src, 0x10);
    field<uint32_t>(dst, 0x14) = field<uint32_t>(src, 0x14);
}

// orig zettai 0x001bceb0, mugen-1 0x001c0180, mugen-2 0x001be950, eigou-1 0x001c73d8, eigou-2 0x001c0d18; cluster 2838
// Seeks the stream to the first word of its table: Common_SeekStream(self, Common_GetTableWord(self, 0)); returns 0.
uint32_t Game_SeekStreamToTableWord0(gptr<uint32_t> self)
{
    const uint32_t w = Common_GetTableWord(self, 0);
    Common_SeekStream(self, static_cast<int32_t>(w));
    return 0u;
}

// orig zettai 0x001ce6c0, mugen-1 0x001e61c8, mugen-2 0x001d0160, eigou-1 0x001f0108, eigou-2 0x001e6da8; cluster 3272
// Stores the float at +0x1c18 unless it is negative (a NaN is stored).
void Game_SetFloat1C18IfNotNegative(gptr<void> self, float value)
{
    if (!(value < 0.0f))
        field<float>(self, 0x1c18) = value;
}

// orig zettai 0x001e85b0, mugen-1 0x00200c90, mugen-2 0x001ea058, eigou-1 0x0020b6d0, eigou-2 0x00201890; cluster 3744
// 1 when the word at +0xc is not zero and the float at +0x18 is less than the float at +0x14, else 0.
uint32_t Game_Word0CSetAndFloat18Below14(gptr<void> self)
{
    if (field<uint32_t>(self, 0xc) == 0u)
        return 0u;
    const float f1 = field<float>(self, 0x14);
    const float f0 = field<float>(self, 0x18);
    return f0 < f1 ? 1u : 0u;
}

// orig zettai 0x001675a0, mugen-1 0x00171f38, mugen-2 0x00169040, eigou-1 0x00175c08, eigou-2 0x00172a58; cluster 1776
// Constructor of CLODModel (it stores the class's vtable, kData_CLODModelVtable = the db/classes.tsv vtable of 9CLODModel, at +0;
// the vtable's slot 1, cluster 1777, is the next function). Clears +4, +0x18 and +0x1c and sets the four floats at +8..+0x14 to -1.0.
// The original leaves a0 + 4 in v0; nothing uses it (void).
void CLODModel_CLODModel(gptr<void> self)
{
    field<uint32_t>(self, 0x4) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x1c) = 0u;
    field<uint32_t>(self, 0x0) = kData_CLODModelVtable;
    int32_t n = 3;
    uint32_t p = self.addr + 0x14u;
    do
    {
        n = n - 1;
        *gptr<float>(p) = -1.0f;
        p -= 4u;
    } while (n >= 0);
}

// orig zettai 0x00167cf8, mugen-1 0x001726e0, mugen-2 0x00169798, eigou-1 0x001763b0, eigou-2 0x00173200; cluster 1794
// Clears the words at +0 and +4.
void Game_ClearWords0And4(gptr<void> self)
{
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 4) = 0u;
}

// orig zettai 0x001ce880, mugen-1 0x001e6388, mugen-2 0x001d0320, eigou-1 0x001f02c8, eigou-2 0x001e6f68; cluster 3278
// 1 when the word at +0x1c08 is zero, else 0.
uint32_t Game_IsWord1C08Zero(gptr<void> self)
{
    return field<uint32_t>(self, 0x1c08) == 0u ? 1u : 0u;
}

// orig zettai 0x001ca3c0, mugen-1 0x001632f8, mugen-2 0x001cbe60, eigou-1 0x00165340, eigou-2 0x00163d70; cluster 1630
// Constructor of CHGObjAnime by the same evidence as group B's CAxo::CAxo (a constructor that stores the class vtable at a non-zero
// offset): it stores kData_CHGObjAnimeVtable (the db/classes.tsv vtable of 11CHGObjAnime; its slot 1 is cluster 1626, the next
// function) at +0x20; +0x1c = 1, +0x10 = -1, +4, +8, +0xc, +0x14 and +0x18 cleared.
void CHGObjAnime_CHGObjAnime(gptr<void> self)
{
    field<uint32_t>(self, 0x20) = kData_CHGObjAnimeVtable;
    field<uint32_t>(self, 0x1c) = 1u;
    field<int32_t>(self, 0x10) = -1;
    field<uint32_t>(self, 0x4) = 0u;
    field<uint32_t>(self, 0x8) = 0u;
    field<uint32_t>(self, 0xc) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
}

// orig zettai 0x0015c078, mugen-1 0x00162a30, mugen-2 0x0015db18, eigou-1 0x00164a78, eigou-2 0x001634a8; cluster 1621
// Fills a record: +0 = 1, +0x1c = 2, +4 and +8 = 0x100, +0x10 = 6 and the pointers +0xc, +0x14, +0x18 = three data objects
// (kData_InitRecordSrcA/B/C).
void Game_InitRecordWithDataPointers(gptr<void> self)
{
    field<uint32_t>(self, 0x0) = 1u;
    field<uint32_t>(self, 0x1c) = 2u;
    field<uint32_t>(self, 0x8) = 0x100u;
    field<uint32_t>(self, 0xc) = kData_InitRecordSrcA;
    field<uint32_t>(self, 0x10) = 6u;
    field<uint32_t>(self, 0x14) = kData_InitRecordSrcB;
    field<uint32_t>(self, 0x18) = kData_InitRecordSrcC;
    field<uint32_t>(self, 0x4) = 0x100u;
}

// orig zettai 0x00202f98, mugen-1 0x0021c688, mugen-2 0x00204a40, eigou-1 0x00229340, eigou-2 0x0021d6f8; cluster 4145
// Slot idx (0..7) of the 16 byte records at +0x40: when the word at +0x10 of the record is not negative, returns
// Cg_TestVisible(word at +0x48, record word at +0x18) (the original jumps to it), else 0; 0 for idx >= 8.
uint32_t Game_TestVisibleOfSlot(gptr<void> self, uint32_t idx)
{
    if (idx >= 8u)
        return 0u;
    const uint32_t rec = self.addr + (idx << 4) + 0x40u;
    if (field<int32_t>(gptr<void>(rec), 0x10) < 0)
        return 0u;
    return Cg_TestVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(gptr<void>(rec), 0x18)));
}

// orig zettai 0x001d2528, mugen-1 0x001ea758, mugen-2 0x001d3fc8, eigou-1 0x001f4748, eigou-2 0x001eb338; cluster 3333
// Once only (word at +0x58 is zero; otherwise returns that word): sets +0x58 = 1, starts the Cg object at +0x4c on the manager at +0x48
// (mode 1, time 0.0) and hides the objects at +0x50 and +0x54. Returns the result of the last Cg_SetVisible.
uint32_t Game_StartCgAndHideParts(gptr<void> self)
{
    const uint32_t v0 = field<uint32_t>(self, 0x58);
    if (v0 != 0u)
        return v0;
    field<uint32_t>(self, 0x58) = 1u;
    Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4c)), 1);
    Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x50)), 0);
    return Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x54)), 0);
}
GA2_END_DISC_NS
