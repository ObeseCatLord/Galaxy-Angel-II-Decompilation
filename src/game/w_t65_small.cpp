// Small routines of the game proper (wave t65): the destructor and the storage release of a pointer-range object (C01626,
// C01627), the entry search of a list of tables (C03191), the mask to index setter (C03321), the record / segment lookup (C03906),
// the quotient / remainder word setter (C03923), the two-ramp step (C04192) and the colour blend start (C02886). Names are
// descriptive (no symbols, except CHGObjAnime from the RTTI name Ghidra shows); every number that differs between the discs is
// taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t65.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001ca180, mugen-1 0x001630b8, mugen-2 0x001cbc20, eigou-1 0x00165100, eigou-2 0x00163b30; cluster C01626
// CHGObjAnime::vfn_1 (RTTI name of Ghidra), the deleting destructor: stores the class table at +0x20, empties the range [+4, +8)
// (Libc_memmove(begin, end, 0), then +8 moves down by the former length), returns the block at +4 to the default heap when it is
// non-null (C00024 with the file common/repalloc.h, line 0x86). Bit 0 of flags: C00060(self) and its result; otherwise 0 (the
// andi of the flag test).
uint64_t CHGObjAnime_vfn_1(gptr<void> self, uint32_t flags)
{
    field<uint32_t>(self, 0x20) = kData_Vtbl_CHGObjAnime;
    const uint32_t begin = field<uint32_t>(self, 4);
    const uint32_t end = field<uint32_t>(self, 8);
    const uint32_t length = end - begin; // subu in the delay slot of the call
    (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
    field<uint32_t>(self, 8) = field<uint32_t>(self, 8) - length;
    const uint32_t block = field<uint32_t>(self, 4);
    if (block != 0u)
        (void)C00024(gptr<void>(kData_Heap_t65), gptr<void>(block), kData_Str_Repalloc_t65, 0x86u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001ca230, mugen-1 0x00163168, mugen-2 0x001cbcd0, eigou-1 0x001651b0, eigou-2 0x00163be0; cluster C01627
// The same range object without the destructor part: when the range [+4, +8) holds at least one word (length >> 2 non-zero) it is
// emptied as in C01626. Then, unless bit 1 of the word +0x1c is set already (the result is then 2, the andi), the block at +4 is
// returned to the default heap when non-null, and bit 1 is set in the word +0x1c (read again after the release); the result is
// that word.
uint32_t Game_ReleaseRangeStorage_C01627(gptr<void> self)
{
    const uint32_t begin = field<uint32_t>(self, 4);
    const uint32_t end = field<uint32_t>(self, 8);
    const int32_t length = static_cast<int32_t>(end - begin);
    if ((length >> 2) != 0)
    {
        (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
        field<uint32_t>(self, 8) = field<uint32_t>(self, 8) - static_cast<uint32_t>(length);
    }
    uint32_t flags = field<uint32_t>(self, 0x1C);
    if ((flags & 2u) != 0u)
        return flags & 2u;
    const uint32_t block = field<uint32_t>(self, 4);
    if (block != 0u)
    {
        (void)C00024(gptr<void>(kData_Heap_t65), gptr<void>(block), kData_Str_Repalloc_t65, 0x86u);
        flags = field<uint32_t>(self, 0x1C);
    }
    flags |= 2u;
    field<uint32_t>(self, 0x1C) = flags;
    return flags;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x001e0d30, eigou-1 0x001eac58, eigou-2 0x001e1910; cluster C03191
// self holds a selector word at +0x1688 (n), a table of counts at +8 + 4n + 0x1670, lists of word indices at +8 + 0x9c n + 0x1400
// and 0x20 byte entries from +8 (word +0x70 of the entry (0x27 n + index) is compared). The holder's record (holder word +0x524,
// +0x5c4 on eigou-1) has the word +0x28 searched for: the first i below the count whose list word names an entry with that word
// +0x70 is the match. A match at or beyond the word +0x16a4 and below that word + 7 gives i, any other match gives the word
// +0x16a4; so does no match.
int32_t Game_FindMatchingEntryIndex_C03191(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRecord = 0x5C4u;
#else
    constexpr uint32_t kRecord = 0x524u;
#endif
    const uint32_t n = field<uint32_t>(self, 0x1688);
    const uint32_t entries = self.addr + 8u;
    const uint32_t scaled = n << 2;
    const int32_t count = field<int32_t>(gptr<void>(scaled + entries), 0x1670);
    int32_t i = 0;
    if (count > 0)
    {
        const uint32_t n39 = ((scaled + n) << 3) - n; // 0x27 n
        const gptr<void> holder(at<uint32_t>(kData_Holder_t65));
        const uint32_t record = field<uint32_t>(holder, kRecord);
        const uint32_t wanted = field<uint32_t>(gptr<void>(record), 0x28);
        uint32_t list = (n39 << 2) + entries + 0x1400u;
        for (;;)
        {
            const uint32_t index = field<uint32_t>(gptr<void>(list), 0);
            list += 4u;
            const uint32_t entry = ((n39 + index) << 5) + entries;
            if (wanted == field<uint32_t>(gptr<void>(entry), 0x70))
            {
                const int32_t base = field<int32_t>(self, 0x16A4);
                if (i < base)
                    return base;
                if (i < static_cast<int32_t>(static_cast<uint32_t>(base) + 7u))
                    return i;
                return base;
            }
            ++i;
            if (!(i < count))
                break;
        }
    }
    return field<int32_t>(self, 0x16A4);
}

// orig mugen-1 0x001ea148, eigou-1 0x001f4100, eigou-2 0x001ead28; cluster C03321
// Sets bit 3 of the word at +0 of self, then stores into the word +0xac the position of the lowest of the mask bits
// 0x80000 .. 0x1000000 (bit 19 gives 0, bit 24 gives 5) that is set in mask; none: +0xac stays.
void Game_SetFlagAndPickIndexByMask_C03321(gptr<void> self, uint32_t mask)
{
    field<uint32_t>(self, 0) = field<uint32_t>(self, 0) | 8u;
    for (uint32_t k = 0; k < 6; ++k)
    {
        if ((mask & (0x80000u << k)) != 0u)
        {
            field<uint32_t>(self, 0xAC) = k;
            return;
        }
    }
}
#endif

// orig zettai 0x001f33f0, mugen-1 0x0020c818, mugen-2 0x001f4ea8, eigou-1 0x00218e40, eigou-2 0x0020d578; cluster C03906
// Record lookup: index is a whole register (negative: 0). The 0x60 byte records run from the word +0x1614 to the word +0x1618 of
// self; the count is the byte length >> 5 times 0xaaaaaaab (low word, sign-extended: a record count) and index is tested against
// it as an unsigned 64-bit value. The quadword at +0x10 of the record goes to out (lq / sq). Then the first of four pairs of
// words (+0x1624 + 8k, k < 4) that is not below index gives out word +0x10 = k and the result 1; none gives 0 (out word +0x10 stays).
uint32_t Game_GetRecordQuadAndSegment_C03906(gptr<void> self, int64_t index, gptr<void> out)
{
    if (index < 0)
        return 0u;
    const uint32_t first = field<uint32_t>(self, 0x1614);
    const uint32_t last = field<uint32_t>(self, 0x1618);
    const uint32_t product = static_cast<uint32_t>(static_cast<int32_t>(last - first) >> 5) * 0xAAAAAAABu;
    const uint64_t count = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(product)));
    if (!(static_cast<uint64_t>(index) < count))
        return 0u;
    const uint32_t scaled = static_cast<uint32_t>(index);
    const uint32_t record = first + (((scaled << 1) + scaled) << 5);
    ::ga2::store128(out.addr, ::ga2::load128(record + 0x10u));
    for (uint32_t k = 0; k < 4; ++k)
    {
        const int64_t word = field<int32_t>(self, 0x1624u + 8u * k);
        if (!(word < index))
        {
            field<uint32_t>(out, 0x10) = k;
            return 1u;
        }
    }
    return 0u;
}

// orig zettai 0x001f51d8, mugen-1 0x0020e618, mugen-2 0x001f6c90, eigou-1 0x0021ac40, eigou-2 0x0020f378; cluster C03923
// self holds a count at +0 and that many object pointers from +4. With q and r the signed quotient and remainder of value / 100,
// Game_SetWord_C03697 is called for each pointer k (count read again after each call) with r when k == q - 1 and -1 otherwise.
void Game_SetWordsByQuotient_C03923(gptr<void> self, int32_t value)
{
    const int32_t quotient = value / 100;
    const int32_t remainder = value % 100;
    const int32_t special = quotient - 1;
    int32_t k = 0;
    if (field<int32_t>(self, 0) > 0)
    {
        do
        {
            const uint32_t object = field<uint32_t>(self, 4u + 4u * static_cast<uint32_t>(k));
            const uint32_t word = (special == k) ? static_cast<uint32_t>(remainder) : 0xFFFFFFFFu;
            ++k;
            Game_SetWord_C03697(gptr<void>(object), word);
        } while (k < field<int32_t>(self, 0));
    }
}

// orig zettai 0x002057e8, mugen-1 0x0021ef18, mugen-2 0x00207290, eigou-1 0x0022bbd0, eigou-2 0x0021ff88; cluster C04192
// Advances two ramps of self by dt (the float argument, f12). Ramp i (i = 0, 1; 0x20 bytes apart) is live when its word
// +0x10 + 0x20 i is not negative; its float +0x14 + 0x20 i, while below the limit +0x18 + 0x20 i, gains dt (stored) and is then
// stored again capped at the limit. The float +0x40 is stepped the same way against +0x44 on every live ramp (the original
// repeats it inside the loop). Finally, when the word +0x10 is not negative and the floats +0x14 and +0x18 are equal, it is set to -1.
void Game_AdvanceTwoRamps_C04192(gptr<void> self, float dt)
{
    for (uint32_t i = 0; i < 2; ++i)
    {
        const uint32_t base = 0x20u * i;
        if (field<int32_t>(self, 0x10u + base) < 0)
            continue;
        {
            const float limit = field<float>(self, 0x18u + base);
            const float current = field<float>(self, 0x14u + base);
            if (current < limit)
            {
                const float stepped = current + dt;
                field<float>(self, 0x14u + base) = stepped;
                field<float>(self, 0x14u + base) = (limit < stepped) ? limit : stepped;
            }
        }
        {
            const float limit = field<float>(self, 0x44);
            const float current = field<float>(self, 0x40);
            if (current < limit)
            {
                const float stepped = current + dt;
                field<float>(self, 0x40) = stepped;
                field<float>(self, 0x40) = (limit < stepped) ? limit : stepped;
            }
        }
    }
    if (field<int32_t>(self, 0x10) >= 0 && field<float>(self, 0x14) == field<float>(self, 0x18))
        field<int32_t>(self, 0x10) = -1;
}

// orig zettai 0x001be008, mugen-1 0x001c11b8, mugen-2 0x001bfaa8, eigou-1 0x001c8430, eigou-2 0x001c1d50; cluster C02886
// Builds a colour word from the halfwords Common_GetHalfOfWord0Obj(self, 0 / 2 / 1) (low bytes at bit 16, 0 and 8) plus 0x80000000,
// and starts a blend on the object the global word kData_Blend_C02886 holds: Common_SetBlend(object, 2, colour, 1, the float
// Common_GetTableFloat(self, 1)). The float is read after the colour bytes. Returns 0.
uint32_t Game_StartBlendFromColorBytes_C02886(gptr<void> self)
{
    const uint32_t red = static_cast<uint8_t>(Common_GetHalfOfWord0Obj(self, 0));
    const uint32_t blue = static_cast<uint8_t>(Common_GetHalfOfWord0Obj(self, 2));
    const uint32_t green = static_cast<uint8_t>(Common_GetHalfOfWord0Obj(self, 1));
    const uint32_t colour = (red << 16) + blue + (green << 8) + 0x80000000u;
    const float t = Common_GetTableFloat(gptr<uint32_t>(self.addr), 1);
    Common_SetBlend(gptr<void>(at<uint32_t>(kData_Blend_C02886)), 2, colour, 1u, t);
    return 0u;
}
GA2_END_DISC_NS
