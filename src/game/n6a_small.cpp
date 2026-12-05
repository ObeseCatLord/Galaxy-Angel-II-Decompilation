// Small game-layer functions (N6, group A): accessors, text entry set-up, table searches. Names are descriptive (no
// symbols) unless a vtable slot of a class with RTTI names them (db/vtables.tsv).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x001d1fb0, mugen-1 0x001ea138, mugen-2 0x001d3a50, eigou-1 0x001f40f0, eigou-2 0x001ead18; cluster 3320
// Bit 2 of the word at +0.
uint32_t Game_GetBit2(gptr<void> obj)
{
    return static_cast<uint32_t>(field<int32_t>(obj, 0) >> 2) & 1u;
}

// orig zettai 0x001cbfa0, mugen-1 0x001e3aa8, mugen-2 0x001cda40, eigou-1 0x001ed9e8, eigou-2 0x001e4688; cluster 3233
// The address obj + 0x14.
gptr<void> Game_AddressOf14(gptr<void> obj)
{
    return gptr<void>(obj.addr + 0x14u);
}

// orig zettai 0x001e16c0, mugen-1 0x001f9ca0, mugen-2 0x001e3168, eigou-1 0x00204448, eigou-2 0x001fa880; cluster 3637
// The address obj + 0x6c.
gptr<void> Game_AddressOf6C(gptr<void> obj)
{
    return gptr<void>(obj.addr + 0x6cu);
}

// orig zettai 0x001e8000, mugen-1 0x002006e0, mugen-2 0x001e9aa8, eigou-1 0x0020b088, eigou-2 0x002012e0; cluster 3726
// The address obj + 0xb0.
gptr<void> Game_AddressOfB0(gptr<void> obj)
{
    return gptr<void>(obj.addr + 0xb0u);
}

// orig zettai 0x0027e4a0, mugen-1 0x0029a000, mugen-2 0x0027ff60, eigou-1 0x002a6d80, eigou-2 0x0029b080; cluster 6096
// CTaskBase::vfn_3 (RTTI vtable slot 3, db/vtables.tsv): does nothing.
void CTaskBase_vfn_3(gptr<void> self)
{
}

// orig zettai 0x0028f708, mugen-1 0x002abc38, mugen-2 0x00291218, eigou-1 0x002b9c80, eigou-2 0x002accb8; cluster 6478
// CEnemyUnitModel::vfn_16 (RTTI vtable slot 16): the address 0xdc bytes into the object the word at +0x14 names at +8.
gptr<void> CEnemyUnitModel_vfn_16(gptr<void> self)
{
    const uint32_t inner = field<uint32_t>(self, 0x14);
    return gptr<void>(at<uint32_t>(inner + 8u) + 0xdcu);
}

// orig zettai 0x0028f718, mugen-1 0x002abc48, mugen-2 0x00291228, eigou-1 0x002b9c90, eigou-2 0x002accc8; cluster 6479
// CEnemyUnitModel::vfn_17 (RTTI vtable slot 17): as vfn_16 with 0xf8.
gptr<void> CEnemyUnitModel_vfn_17(gptr<void> self)
{
    const uint32_t inner = field<uint32_t>(self, 0x14);
    return gptr<void>(at<uint32_t>(inner + 8u) + 0xf8u);
}

// orig zettai 0x001cbfa8, mugen-1 0x001e3ab0, mugen-2 0x001cda48, eigou-1 0x001ed9f0, eigou-2 0x001e4690; cluster 3234
// The address of the idx-th record of 0x38 bytes from +0x14, 0 when idx is not below 5.
gptr<void> Game_AddressOfRecord38(gptr<void> obj, uint32_t idx)
{
    if (idx < 5u)
        return gptr<void>(obj.addr + idx * 0x38u + 0x14u);
    return gptr<void>(0u);
}

// orig zettai 0x00167c78, mugen-1 0x00172660, mugen-2 0x00169718, eigou-1 0x00176330, eigou-2 0x00173180; cluster 1792
// Clears the words +0xc, +0, +4, +8.
void Game_ClearWords4(gptr<void> obj)
{
    field<uint32_t>(obj, 0xc) = 0u;
    field<uint32_t>(obj, 0) = 0u;
    field<uint32_t>(obj, 4) = 0u;
    field<uint32_t>(obj, 8) = 0u;
}

// orig zettai 0x001a0750, mugen-1 0x001ae410, mugen-2 0x001a21f0, eigou-1 0x001b3e90, eigou-2 0x001aef98; cluster 2549
// Sets the words +0x6c = 6 and +0x7c = 1.
void Game_InitFields6C7C(gptr<void> obj)
{
    field<uint32_t>(obj, 0x6c) = 6u;
    field<uint32_t>(obj, 0x7c) = 1u;
}

// orig zettai 0x0015a6e0, mugen-1 0x00161098, mugen-2 0x0015c180, eigou-1 0x001630e0, eigou-2 0x00161b10; cluster 1609
// Bit `bit` of the bit set whose words start at +0x100 (no range check).
int32_t Game_TestBit100(gptr<void> obj, int32_t bit)
{
    int32_t index = bit;
    if (bit < 0)
        index = bit + 0x1f;
    const uint32_t word = at<uint32_t>(obj.addr + 0x100u + (static_cast<uint32_t>(index >> 5) << 2));
    return (word & (1u << (static_cast<uint32_t>(bit) & 31u))) != 0u ? 1 : 0;
}

// orig zettai 0x00169c58, mugen-1 0x00174688, mugen-2 0x0016b6f8, eigou-1 0x00178348, eigou-2 0x001751a8; cluster 1827
// Searches a ring of 16 eight-byte records at +0 backwards from the index at +0x84 (a negative index restarts at 15) for
// the first whose first word is `key`; stores that index at +0x84 and returns the record, or 0 after 16 tries.
gptr<void> Game_FindRingEntry(gptr<void> obj, int32_t key)
{
    int32_t index = field<int32_t>(obj, 0x84);
    int32_t tries = 0;
    for (;;)
    {
        if (index < 0)
            index = 0xf;
        const uint32_t record = obj.addr + (static_cast<uint32_t>(index) << 3);
        if (at<int32_t>(record) == key)
        {
            field<int32_t>(obj, 0x84) = index;
            return gptr<void>(record);
        }
        ++tries;
        if (!(tries < 0x10))
            return gptr<void>(0u);
        --index;
    }
}

// orig zettai 0x00168e20, mugen-1 0x00173808, mugen-2 0x0016a8c0, eigou-1 0x001775a0, eigou-2 0x00174328; cluster 1809
// Binary search of a vector (begin +4, end +8) of 0x14 byte records sorted by their first (signed) word for `key`:
// the index of the record, or -1. The count is (end - begin) / 4 * 0xcccccccd (division by 5 by its inverse).
int32_t Game_FindKeyIndexSorted(gptr<void> vec, int32_t key)
{
    const uint32_t begin = field<uint32_t>(vec, 4);
    const int32_t end = field<int32_t>(vec, 8);
    int32_t count = static_cast<int32_t>(static_cast<uint32_t>((end - static_cast<int32_t>(begin)) >> 2) * 0xcccccccdu);
    int32_t base = 0;
    if (count <= 0)
        return -1;
    int32_t half = (count + static_cast<int32_t>(static_cast<uint32_t>(count) >> 31)) >> 1;
    int32_t index = half;
    for (;;)
    {
        const int32_t found = at<int32_t>(begin + static_cast<uint32_t>(index) * 0x14u);
        if (found == key)
            return index;
        if (found < key)
        {
            base = index + 1;
            count = (count - half) - 1;
        }
        else
        {
            count = half;
        }
        if (count <= 0)
            return -1;
        half = (count + static_cast<int32_t>(static_cast<uint32_t>(count) >> 31)) >> 1;
        index = base + half;
    }
}

// orig zettai 0x001ce7e8, mugen-1 0x001e62f0, mugen-2 0x001d0288, eigou-1 0x001f0230, eigou-2 0x001e6ed0; cluster 3276
// Text entries: the count at +0x1c08 is copied to +0x1c0c and each of the entries (8 bytes from +0, flags word at +4:
// bits 24-30 kept, bit 31 set) gets the float at +0x1c10 as its word in the array at +0x1000.
void Game_ResetTextEntries(gptr<void> obj)
{
    const int32_t count = field<int32_t>(obj, 0x1c08);
    field<int32_t>(obj, 0x1c0c) = count;
    if (count <= 0)
        return;
    uint32_t words = obj.addr + 0x1000u;
    uint32_t entry = obj.addr;
    int32_t i = 0;
    do
    {
        const uint32_t flags = at<uint32_t>(entry + 4u);
        ++i;
        const uint32_t scale = field<uint32_t>(obj, 0x1c10);
        at<uint32_t>(words) = scale;
        at<uint32_t>(entry + 4u) = (flags & 0x00ffffffu) | 0x80000000u;
        entry += 8u;
        words += 4u;
    } while (i < field<int32_t>(obj, 0x1c08));
}

// orig zettai 0x001ce6f0, mugen-1 0x001e61f8, mugen-2 0x001d0190, eigou-1 0x001f0138, eigou-2 0x001e6dd8; cluster 3273
// Parses the text `src` into glyph entries (Game_ParseTextToGlyphEntries, at most 0x200, attr and color as given, the
// speeds at +0x1800), clears as many words of the array at +0x1000 as there are entries, sets the fields at +0x1c00
// (t1), +0x1c04 (t0), +0x1c08 (the count), +0x1c0c (0), +0x1c14 (0.0), +0x1c1c and +0x1c20 (the float at +0x1c14), and when
// the float at +0x1c18 is not above it calls Game_ResetTextEntries.
void Game_SetupTextEntries(gptr<void> obj, gptr<const uint8_t> src, uint32_t attr, uint32_t color, uint32_t t0, uint32_t t1)
{
    const int32_t count = Game_ParseTextToGlyphEntries(obj, src, 0x200, attr, color, gptr<uint16_t>(obj.addr + 0x1800u));
    if (count <= 0)
    {
        field<uint32_t>(obj, 0x1c14) = 0u;
    }
    else
    {
        uint32_t p = obj.addr + 0x1000u;
        int32_t n = count;
        do
        {
            --n;
            at<uint32_t>(p) = 0u;
            p += 4u;
        } while (n != 0);
        field<uint32_t>(obj, 0x1c14) = 0u;
    }
    const float f1 = field<float>(obj, 0x1c18);
    const float f0 = field<float>(obj, 0x1c14);
    field<uint32_t>(obj, 0x1c00) = t1;
    field<uint32_t>(obj, 0x1c04) = t0;
    field<int32_t>(obj, 0x1c08) = count;
    field<uint32_t>(obj, 0x1c0c) = 0u;
    field<float>(obj, 0x1c20) = f0;
    field<float>(obj, 0x1c1c) = f0;
    if (f1 <= f0)
        Game_ResetTextEntries(obj);
}

// orig zettai 0x001ceb70, mugen-1 0x001e6678, mugen-2 0x001d0610, eigou-1 0x001f05c8, eigou-2 0x001e7258; cluster 3284
// Parses `src` with Game_ParseTextToGlyphEntries (at most 0x200 entries, attr 0x12, color 0x80000000, no speeds) into a
// 0x1000 byte local buffer that is discarded; returns the entry count.
int32_t Game_ParseTextToScratch(gptr<const uint8_t> src)
{
    ::ga2::GuestFrame frame(0x1010); // the original's frame size; the buffer is at sp + 0
    return Game_ParseTextToGlyphEntries(frame.ptr<void>(0), src, 0x200, 0x12u, 0x80000000u, gptr<uint16_t>(0u));
}

// orig zettai 0x001caf80, mugen-1 0x001e2a88, mugen-2 0x001cca20, eigou-1 0x001ec9c8, eigou-2 0x001e3668; cluster 3215
// Constructs the eight fixed strings (0x28 bytes each, Common_FixString30_Init) from +0 and clears the words +0x144,
// +0x148, +0x14c and +0x154, +0x158, +0x15c.
void Game_InitFixStrings8(gptr<void> obj)
{
    for (uint32_t i = 0; i < 8u; ++i)
        Common_FixString30_Init(gptr<void>(obj.addr + i * 0x28u));
    field<uint32_t>(obj, 0x14c) = 0u;
    field<uint32_t>(obj, 0x144) = 0u;
    field<uint32_t>(obj, 0x148) = 0u;
    field<uint32_t>(obj, 0x15c) = 0u;
    field<uint32_t>(obj, 0x154) = 0u;
    field<uint32_t>(obj, 0x158) = 0u;
}

// orig zettai 0x001d5ee0, mugen-1 0x001ee120, mugen-2 0x001d7988, eigou-1 0x001f81d0, eigou-2 0x001eed00; cluster 3401
// Size in bytes (rounded to 16 after 0x13) of the non-null words among the two at +0x94, +0x98, 8 bytes each; 0 for none.
uint32_t Game_AlignedSizeOfNonNullPair(gptr<void> obj)
{
    uint32_t p = obj.addr + 0x94u;
    int32_t n = 0;
    uint32_t i = 0;
    do
    {
        const uint32_t w = at<uint32_t>(p);
        p += 4u;
        ++i;
        if (w != 0u)
            ++n;
    } while (i < 2u);
    if (n == 0)
        return 0u;
    return (static_cast<uint32_t>(n * 8 + 0x13) >> 4) << 4;
}

// orig zettai 0x001dcd98, mugen-1 0x001f5438, mugen-2 0x001de840, eigou-1 0x001ff7b0, eigou-2 0x001f6018; cluster 3553
// Counts the 16 records of 0x18 bytes from +0xa8 whose flags word has bit 0 set and bit 2 clear; the size (rounded to 16
// after 0x13) of that many 12 byte entries; 0 for none.
uint32_t Game_AlignedSizeOfActiveEntries(gptr<void> obj)
{
    uint32_t p = obj.addr + 0xa8u;
    int32_t n = 0;
    int32_t k = 0xf;
    for (;;)
    {
        const uint32_t flags = at<uint32_t>(p);
        p += 0x18u;
        if ((flags & 1u) != 0u && (flags & 4u) == 0u)
            ++n;
        --k;
        if (k < 0)
            break;
    }
    if (n == 0)
        return 0u;
    return (static_cast<uint32_t>(n * 12 + 0x13) >> 4) << 4;
}

// orig zettai 0x001d22a8, mugen-1 0x001ea4d8, mugen-2 0x001d3d48, eigou-1 0x001f44c8, eigou-2 0x001eb0b8; cluster 3328
// When the word at +0x58 is set: clears it and, with the manager at +0x48 and the objects at +0x4c, +0x50, +0x54: for a
// non-zero `flag` hides all three (Cg_SetVisible 0); for 0 shows the first, sets its time to its duration, starts it with
// mode 2 and time 0.0, and hides the other two. Returns the last Cg_SetVisible's result (0 when the word was clear).
// UNVERIFIED: the Cg paths have no unit test (they need the Cg manager); the lockstep harness compares them.
uint32_t Game_HideCgObjects(gptr<void> obj, uint32_t flag)
{
    if (field<uint32_t>(obj, 0x58) == 0u)
        return 0u;
    field<uint32_t>(obj, 0x58) = 0u;
    if (flag != 0u)
    {
        Cg_SetVisible(gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x4c)), 0);
        Cg_SetVisible(gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x50)), 0);
        return Cg_SetVisible(gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x54)), 0);
    }
    Cg_SetVisible(gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x4c)), 1);
    const float duration = Cg_GetDuration(gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x4c)));
    Cg_SetTime(duration, gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x4c)));
    Cg_Start(0.0f, gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x4c)), 2);
    Cg_SetVisible(gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x50)), 0);
    return Cg_SetVisible(gptr<void>(field<uint32_t>(obj, 0x48)), gptr<void>(field<uint32_t>(obj, 0x54)), 0);
}

// orig zettai 0x00221788, mugen-1 0x0023b1e0, mugen-2 0x00223238, eigou-1 0x00247ee0, eigou-2 0x0023c250; cluster 4529
// With `list` as the sentinel of a circular list whose current entry is the word at +0x20: unless that is the sentinel
// itself, clears bit 0 of the halfword at +8 of the entry, makes the entry's word +0x1c the new current one and, when that
// is the sentinel, clears the word at +0x24 of the sentinel.
void Common_ClearActiveEntry(gptr<void> list)
{
    const uint32_t entry = field<uint32_t>(list, 0x20);
    if (entry == list.addr)
        return;
    const uint32_t next = at<uint32_t>(entry + 0x1cu);
    at<uint16_t>(entry + 8u) = static_cast<uint16_t>(at<uint16_t>(entry + 8u) & 0xfffeu);
    field<uint32_t>(list, 0x20) = next;
    if (next == list.addr)
        at<uint32_t>(next + 0x24u) = 0u;
}

// orig zettai 0x001cc610, mugen-1 0x001e4118, mugen-2 0x001ce0b0, eigou-1 0x001ee058, eigou-2 0x001e4cf8; cluster 3249
// For each of the two list owners whose pointers are the words at +0 and +4: Common_AllListedNodesStateOne (group b's
// C00739) with `key`; returns 0 at the first that gives 0, else 1.
uint32_t Game_AllListedNodesStateOnePair(gptr<void> obj, int32_t key)
{
    uint32_t p = obj.addr;
    int32_t i = 0;
    do
    {
        const uint32_t owner = at<uint32_t>(p);
        p += 4u;
        const uint32_t r = Common_AllListedNodesStateOne(gptr<void>(owner), key);
        ++i;
        if (r == 0u)
            return 0u;
    } while (i < 2);
    return 1u;
}
GA2_END_DISC_NS
