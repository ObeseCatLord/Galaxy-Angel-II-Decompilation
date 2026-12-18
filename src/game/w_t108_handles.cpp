// Wave t108, game: the enable / disable nesting counter routine C01666. It sweeps bit 0 of the word +0x3c over the RA handle table
// lists (through C01670 / C01671 and its own lists 0x82 and, on mugen-1 and both eigou discs, 0x87) and flags the objects of a
// pointer array of the object. Names are descriptive (no symbols); every number that differs between the discs is taken from that
// disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The sweep loop of the listing for one list of the table: the objects of list `list` are chained by their links at +0x1c (a link
    // points at the +0x1c of the next object); word +0x3c gets bit 0 set (set != 0, the whole register) or cleared.
    void sweepList(gptr<void> table, int32_t list, int64_t set)
    {
        gptr<void> object = Common_ObjectOfLink(table, list);
        while (object.addr != 0u)
        {
            const uint32_t word = field<uint32_t>(object, 0x3C);
            field<uint32_t>(object, 0x3C) = set != 0 ? (word | 1u) : (word & 0xFFFFFFFEu);
            const int32_t link = field<int32_t>(object, 0x1C);
            object = gptr<void>(link == 0 ? 0u : static_cast<uint32_t>(link) - 0x1Cu);
        }
    }
}

// orig zettai 0x00163cb0, mugen-1 0x0016e078, mugen-2 0x00165750, eigou-1 0x00170e98, eigou-2 0x0016eb98; cluster C01666
// descriptive name: a nesting counter (word +0x708; +0xBAC on mugen-1 and eigou-2, +0xD98 on eigou-1) is decremented when set == 0
// (the whole register a1) and, when it is then 0 (read again; a set != 0 call does not change it first), the bit 0 of the word +0x3c
// is set (set != 0) or cleared for the objects of the lists C01670 / C01671 sweep (called with the entry a0 / a1: C01670 does not read
// a0) and of the RA handle table list 0x82 (and then 0x87 on mugen-1 and both eigou discs; the table is created on first use before
// each list). Then the words of the pointer array at +0x174 (+0x178 on mugen-1 and both eigou discs; 0x50 entries, 0x64 on eigou-1)
// that are not zero get the word +0x160 set to 1 when set == 0, else 0. A set != 0 call increments the counter at the end. Returns
// nothing (v0 is scratch).
void Game_SweepFlagsByNestingCount_C01666(gptr<void> self, int64_t set)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCounter = 0x708u, kArray = 0x174u, kCount = 0x50u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCounter = 0xD98u, kArray = 0x178u, kCount = 0x64u;
#else
    constexpr uint32_t kCounter = 0xBACu, kArray = 0x178u, kCount = 0x50u;
#endif
    if (set == 0)
        field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) - 1;
    if (field<int32_t>(self, kCounter) == 0)
    {
        (void)Game_SetBit0OfWord3CInLists8E908F_C01670(static_cast<uint64_t>(self.addr), set);
        (void)Game_SetBit0OfWord3CInLists919392_C01671(static_cast<uint64_t>(self.addr), set);
        sweepList(t104::handleTable(), 0x82, set);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        sweepList(t104::handleTable(), 0x87, set);
#endif
        const uint32_t flag = set == 0 ? 1u : 0u; // sltiu a1, s, 1
        uint32_t cursor = self.addr + kArray;
        for (uint32_t i = 0; i < kCount; ++i)
        {
            const uint32_t object = at<uint32_t>(cursor);
            cursor += 4u;
            if (object != 0u)
                field<uint32_t>(gptr<void>(object), 0x160) = flag;
        }
    }
    if (set != 0)
        field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) + 1;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00185c00, mugen-2 0x001876a0; cluster C06924 (absent on the other discs)
// descriptive name: when Game_RangeBaseOfWord168(self) is 10 (xori v0, 0xA; the result is the sign extended word, compared whole),
// Game_ClearWordArray_C02355(self + 0x650, output, count) runs (a0 is the sum sign extended as addiu leaves it; the callee ignores it;
// output = a1 and count = a2, the whole register, pass through). Returns nothing (v0 is scratch).
void Game_ClearWordsIfRange10_C06924(gptr<void> self, gptr<void> output, int64_t count)
{
    if ((Game_RangeBaseOfWord168(self) ^ 0xA) == 0)
        Game_ClearWordArray_C02355(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self.addr + 0x650u))), output, count);
}
#endif

// orig zettai 0x00246d90, mugen-1 0x00260990, mugen-2 0x00248840, eigou-1 0x0026d6d0, eigou-2 0x00261a00; cluster C05099
// A frame is opened and closed (ra saved and reloaded) and the function leaves with a plain `j` to Game_C05083: a0 and a1 reach it
// unchanged, and sp and ra are the entry values. Descriptive name (the listing gives no symbol).
void Game_C05083Forward_C05099(gptr<void> self, uint64_t amount)
{
    Game_C05083(self, amount);
}
GA2_END_DISC_NS
