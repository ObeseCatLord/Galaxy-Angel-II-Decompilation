// Small functions of the game proper (wave t68): the release of two pool nodes (C01158), the 8 entry record packer C04130, the
// recursive release of a two-way tree (C04114), the reference replacement of the four members (C01521), the vector scan C02048
// and the entry count lookup C01812. Names are descriptive (no symbols); every number that differs between the discs is taken
// from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register; the callees below take the whole register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x001464c0, mugen-1 0x00149238, mugen-2 0x00146d28, eigou-1 0x0014a2d0, eigou-2 0x00149da8; cluster C01158
// Releases the pool nodes whose pointers are the words +0 and +4 of self (Common_ReleasePoolNode_C00195, the second word read
// after the first release); nothing is tested or cleared.
void Game_ReleaseTwoPoolNodes_C01158(gptr<void> self)
{
    uint32_t cursor = self.addr;
    for (int32_t remaining = 1; remaining >= 0; --remaining, cursor += 4u)
        Common_ReleasePoolNode_C00195(widen(field<uint32_t>(gptr<void>(cursor), 0)));
}

// orig zettai 0x00202668, mugen-1 0x0021bd58, mugen-2 0x00204110, eigou-1 0x00228a10, eigou-2 0x0021cdc8; cluster C04130
// Packs the entries 0 .. 7 of self into 8 byte records at out + 4 and stores their count in the word out + 0. Entry i has a word
// at self + 0x50 + 0x10 i (skipped when negative) and flags at self + 0x4c + 0x10 i (skipped with bit 2 set; bit 0 gives the record
// value (low half of the word) << 1, else bit 1 gives it << 1 | 1, else the entry is skipped). A record is the halfwords i, the
// value, and the halfwords at self + 0x54 + 0x10 i and + 0x56 + 0x10 i. The original leaves v0 = 0 (the loop's last sltiu).
uint32_t Game_PackEntryRecords_C04130(gptr<void> self, gptr<void> out)
{
    uint32_t flagsBase = self.addr + 0x40u;
    uint32_t record = out.addr + 4u;
    uint32_t count = 0;
    uint32_t wordCursor = self.addr + 0x50u;
    for (uint32_t i = 0; i < 8u; ++i, flagsBase += 0x10u, wordCursor += 0x10u)
    {
        const gptr<void> word(wordCursor);
        if (field<int32_t>(word, 0) < 0)
            continue;
        const uint32_t flags = field<uint32_t>(gptr<void>(flagsBase), 0xC);
        if ((flags & 4u) != 0u)
            continue;
        uint32_t value;
        if ((flags & 1u) != 0u)
        {
            value = static_cast<uint32_t>(field<uint16_t>(word, 0)) << 1;
        }
        else if ((flags & 2u) != 0u)
        {
            value = (static_cast<uint32_t>(field<uint16_t>(word, 0)) << 1) | 1u;
        }
        else
        {
            continue;
        }
        ++count;
        field<uint16_t>(gptr<void>(record), 0) = static_cast<uint16_t>(i);
        field<uint16_t>(gptr<void>(record), 2) = static_cast<uint16_t>(value);
        field<uint16_t>(gptr<void>(record), 4) = field<uint16_t>(gptr<void>(flagsBase), 0x14);
        field<uint16_t>(gptr<void>(record), 6) = field<uint16_t>(gptr<void>(flagsBase), 0x16);
        record += 8u;
    }
    field<uint32_t>(out, 0) = count;
    return 0u;
}

// orig zettai 0x002019a8, mugen-1 0x0021b090, mugen-2 0x00203450, eigou-1 0x00227d48, eigou-2 0x0021c100; cluster C04114
// Releases the tree under node (a whole 64-bit register; zero does nothing): when the word +0 of the node is 2 or 3 the subtrees
// named by its words +4 and +8 are released first (recursive calls with the same self), then the node itself goes back to the
// default heap with C00060. self is only passed on. The original's v0 is that of C00060 (or untouched for a zero node): void.
void Game_ReleaseTreeNode_C04114(gptr<void> self, uint64_t node)
{
    if (node == 0u)
        return;
    const gptr<void> n(static_cast<uint32_t>(node));
    const uint32_t kind = field<uint32_t>(n, 0);
    if (static_cast<uint32_t>(kind - 2u) < 2u)
    {
        Game_ReleaseTreeNode_C04114(self, widen(field<uint32_t>(n, 4)));
        Game_ReleaseTreeNode_C04114(self, widen(field<uint32_t>(n, 8)));
    }
    (void)C00060(n);
}

// orig zettai 0x001586e8, mugen-1 0x0015eb38, mugen-2 0x0015a180, eigou-1 0x00160b98, eigou-2 0x0015f568; cluster C01521
// mode (a whole register) below 4 and its bit set in the mask word +0x70: stores mode at +0x74 and, for each of the four
// reference words at +0x54 + 4 i that is non-zero, Common_ReplaceReference_C00617(word +0x48, reference, word +0x68 when the
// word +0x74 equals i else word +0x64). Returns what the original leaves in v0: 0, or the bit 1 << mode when the mask bit is clear.
uint32_t Game_ReplaceReferencesByModeBit_C01521(gptr<void> self, uint64_t mode)
{
    if (!(mode < 4u))
        return 0u;
    const uint32_t bit = 1u << (static_cast<uint32_t>(mode) & 31u);
    if ((field<uint32_t>(self, 0x70) & bit) == 0u)
        return bit;
    field<uint32_t>(self, 0x74) = static_cast<uint32_t>(mode);
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t reference = field<uint32_t>(self, 0x54u + 4u * i);
        if (reference == 0u)
            continue;
        const bool current = field<int32_t>(self, 0x74) == static_cast<int32_t>(i);
        const uint64_t a0 = widen(field<uint32_t>(self, 0x48));
        const uint64_t value = widen(field<uint32_t>(self, current ? 0x68u : 0x64u));
        Common_ReplaceReference_C00617(a0, widen(reference), value);
    }
    return 0u;
}

// orig zettai 0x00179ac0, mugen-1 0x001847b8, mugen-2 0x0017b560, eigou-1 0x001886d8, eigou-2 0x001852d8; cluster C02048
// The vector at self + 0x9b0 (+0xaa0 mugen-1 and eigou-2, +0xba0 eigou-1) holds words from +4 (begin) to +8 (end): 1 when it is
// empty or when no non-zero element satisfies Game_IsWord48InRange_C02032, else 0 (the first element that does ends the scan).
// The element count (end - begin) >> 2 is compared as a signed 32-bit value to zero and as an unsigned 64-bit one in the loop.
uint32_t Game_NoElementWord48InRange_C02048(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kVector = 0x9B0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVector = 0xBA0u;
#else
    constexpr uint32_t kVector = 0xAA0u;
#endif
    const gptr<void> vec(self.addr + kVector);
    const auto count = [&]() {
        const uint32_t diff = field<uint32_t>(vec, 8) - field<uint32_t>(vec, 4);
        return static_cast<int32_t>(diff) >> 2;
    };
    if (count() == 0)
        return 1u;
    uint64_t index = 0;
    do
    {
        const uint32_t begin = field<uint32_t>(vec, 4);
        const uint32_t element = field<uint32_t>(gptr<void>(begin + (static_cast<uint32_t>(index) << 2)), 0);
        ++index;
        if (element != 0u && Game_IsWord48InRange_C02032(gptr<void>(element)) != 0u)
            return 0u;
    } while (index < static_cast<uint64_t>(static_cast<int64_t>(count())));
    return 1u;
}

// orig zettai 0x001692d8, mugen-1 0x00173cc0, mugen-2 0x0016ad78, eigou-1 0x00177958, eigou-2 0x001747e0; cluster C01812
// Game_FindKeyIndexSorted(self, key) picks the 0x14 byte record of the vector at the word +4 of self (negative: 0 is returned); the
// word +8 and +0xc of the record give begin and end of an array of 0x18 byte entries, their count being (end - begin) >> 3 times
// 0xaaaaaaab (low 32 bits, the exact division by 3). With 0 <= index < count (index is a whole signed register) the result is
// the count of Game_CountSelectedRangeEntries_C06827 (Game_CountUnskippedPostEffectEntries_C01801 on eigou-1) on the entry
// begin + 0x18 index with the selection register passed through and the ring self + 0xbc; else 0.
int32_t Game_CountEntriesOfKeyedRecord_C01812(gptr<void> self, int32_t key, uint64_t selection, int64_t index)
{
    const int32_t position = Game_FindKeyIndexSorted(self, key);
    if (position < 0)
        return 0;
    const uint32_t recordOffset = static_cast<uint32_t>(position) * 20u;
    const gptr<void> record(field<uint32_t>(self, 4) + recordOffset + 4u);
    const uint32_t begin = field<uint32_t>(record, 4);
    const uint32_t end = field<uint32_t>(record, 8);
    const int32_t span = static_cast<int32_t>(end - begin) >> 3;
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(span) * 0xAAAAAAABu);
    if (index < 0)
        return 0;
    if (!(index < static_cast<int64_t>(count)))
        return 0;
    const uint32_t entryOffset = static_cast<uint32_t>(index) * 3u << 3;
    const gptr<void> entry(begin + entryOffset);
    const uint64_t ring = widen(self.addr + 0xBCu);
#if GA2_DISC_IS(EIGOU_1)
    return Game_CountUnskippedPostEffectEntries_C01801(entry, selection, ring);
#else
    return Game_CountSelectedRangeEntries_C06827(entry, selection, ring);
#endif
}
GA2_END_DISC_NS
