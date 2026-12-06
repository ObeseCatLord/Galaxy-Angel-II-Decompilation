// Larger state functions of the game proper (wave t15): the keyed text state setter, the slide state setter driven by a bit
// word, the threshold scan over the 32-byte entry table and the six-axis scale preparation of eigou-1. Names are descriptive
// (no symbols). Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
    using ::ga2::floatFromBits;
    using ::ga2::bitsOfFloat;
}

// orig zettai 0x00153d08, mugen-1 0x00157c88, mugen-2 0x00154600, eigou-1 0x00159c38, eigou-2 0x00158af8; cluster C01379
// State words of the object (base: +0xd10, +0xe4c on mugen-1, +0x10bc on eigou-1, +0xe50 on eigou-2; the text buffer follows at
// +0xe34, +0xf70, +0x11e0, +0xf74). The call is ignored when the word base+4 equals k1 and the word base+0xc equals k2 (both
// compared with the whole 64-bit argument), or when base+4 is 4 and the words base and base+8 equal them. Otherwise k1 goes to
// base+4 and k2, a3, a4, a5 to base+0xc, +0x10, +0x14, +0x18, the 0x100 byte text buffer is cleared and text copied into it
// (at most 0xfe bytes, Libc_strncpy).
void Game_SetKeyedTextState(gptr<void> self, int64_t k1, int64_t k2, uint32_t a3, uint32_t a4, uint32_t a5, gptr<const char> text)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kBase = 0xE4C, kText = 0xF70;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBase = 0x10BC, kText = 0x11E0;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kBase = 0xE50, kText = 0xF74;
#else
    constexpr uint32_t kBase = 0xD10, kText = 0xE34;
#endif
    const gptr<void> buf(self.addr + kText);
    const int32_t cur = field<int32_t>(self, kBase + 4);
    if (static_cast<int64_t>(cur) == k1)
    {
        if (static_cast<int64_t>(field<int32_t>(self, kBase + 0xC)) == k2)
            return;
    }
    if (cur == 4)
    {
        if (static_cast<int64_t>(field<int32_t>(self, kBase)) == k1)
        {
            if (static_cast<int64_t>(field<int32_t>(self, kBase + 8)) == k2)
                return;
        }
    }
    field<uint32_t>(self, kBase + 4) = static_cast<uint32_t>(k1);
    field<uint32_t>(self, kBase + 0xC) = static_cast<uint32_t>(k2);
    field<uint32_t>(self, kBase + 0x10) = a3;
    field<uint32_t>(self, kBase + 0x14) = a4;
    field<uint32_t>(self, kBase + 0x18) = a5;
    Libc_memset(buf, 0, 0x100u);
    Libc_strncpy(gptr<char>(buf.addr), text, 0xFEu);
}

// orig zettai 0x001d6848, mugen-1 0x001eed90, mugen-2 0x001d82f0, eigou-1 0x001f8e28, eigou-2 0x001ef970; cluster C03413
// Slide state from the bit word: low = bits & 0xf is stored at +0x3c (+0x40 on eigou-1) and bit 1 of the flag word at +0 is
// cleared; when (low & 3) is 0 the stored word becomes 0, bit 0 is cleared too and nothing else changes. Otherwise bit 0 of low
// sets the float at +0x34 to 1.0 (eigou-1: 0.7 when bit 25 of the word +0xc is set); bit 1 of low copies the floats +0x1c, +0x20
// to +0x2c, +0x30 and, by the selector bits & 0xf0000 (a value other than 0x10000 .. 0x40000 is replaced by 0x10000 when the
// float at +0x1c is below 320.0, else 0x20000), moves +0x2c by -64 / +64 (selectors 0x10000 / 0x20000) or +0x30 by -128 / +128
// (0x30000 / 0x40000) when bit 0 of low is set, else loads that float from the table kData_Floats4_2cd9f8 (word 0..3), then
// stores the copied floats at +0x50, +0x54 and 0 at +0x58 (+4 on eigou-1). Last: +0x40 = 2, +0x44 = 0.5 and +0x48 = 0.4 when
// (low & 3) is 3, else 6, 0.5 and 0.3 (+4 on eigou-1).
void Game_SetSlideStateFromBits(gptr<void> self, uint32_t bits)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLow = 0x40, kCopy = 0x54, kEnd = 0x44;
#else
    constexpr uint32_t kLow = 0x3C, kCopy = 0x50, kEnd = 0x40;
#endif
    const uint32_t word0 = field<uint32_t>(self, 0);
    uint32_t sel = bits & 0xF0000u;
    const uint32_t low = bits & 0xFu;
    const uint32_t t0 = low & 3u;
    const uint32_t cleared = word0 & 0xFFFFFFFDu;
    field<uint32_t>(self, kLow) = low;
    field<uint32_t>(self, 0) = cleared;
    if (t0 == 0u)
    {
        field<uint32_t>(self, kLow) = 0u;
        field<uint32_t>(self, 0) = cleared & 0xFFFFFFFEu;
        return;
    }
    const uint32_t bit0 = low & 1u;
    if (bit0 != 0u)
    {
#if GA2_DISC_IS(EIGOU_1)
        field<uint32_t>(self, 0x34) = 0x3F800000u;
        if ((field<uint32_t>(self, 0xC) & 0x02000000u) != 0u)
            field<uint32_t>(self, 0x34) = 0x3F333333u;
#else
        field<uint32_t>(self, 0x34) = 0x3F800000u;
#endif
    }
    if ((low & 2u) != 0u)
    {
        const uint32_t f2bits = field<uint32_t>(self, 0x1C);
        const uint32_t f3bits = field<uint32_t>(self, 0x20);
        const float f2 = floatFromBits(f2bits);
        field<uint32_t>(self, 0x2C) = f2bits;
        field<uint32_t>(self, 0x30) = f3bits;
        for (;;)
        {
            if (sel == 0x20000u)
            {
                if (bit0 != 0u)
                    field<float>(self, 0x2C) = field<float>(self, 0x2C) + floatFromBits(0x42800000u); // 64.0
                else
                    field<uint32_t>(self, 0x2C) = at<uint32_t>(kData_Floats4_2cd9f8 + 4u);
                break;
            }
            if (sel > 0x20000u)
            {
                if (sel == 0x30000u)
                {
                    if (bit0 != 0u)
                        field<float>(self, 0x30) = field<float>(self, 0x30) - floatFromBits(0x43000000u); // 128.0
                    else
                        field<uint32_t>(self, 0x30) = at<uint32_t>(kData_Floats4_2cd9f8 + 8u);
                    break;
                }
                if (sel == 0x40000u)
                {
                    if (bit0 != 0u)
                        field<float>(self, 0x30) = field<float>(self, 0x30) + floatFromBits(0x43000000u);
                    else
                        field<uint32_t>(self, 0x30) = at<uint32_t>(kData_Floats4_2cd9f8 + 0xCu);
                    break;
                }
            }
            else if (sel == 0x10000u)
            {
                if (bit0 != 0u)
                    field<float>(self, 0x2C) = field<float>(self, 0x2C) - floatFromBits(0x42800000u);
                else
                    field<uint32_t>(self, 0x2C) = at<uint32_t>(kData_Floats4_2cd9f8);
                break;
            }
            // any other selector: 0x10000 when the float is below 320.0, else 0x20000, and the dispatch runs again
            sel = f2 < floatFromBits(0x43A00000u) ? 0x10000u : 0x20000u;
        }
        field<uint32_t>(self, kCopy) = f2bits;
        field<uint32_t>(self, kCopy + 4) = f3bits;
        field<uint32_t>(self, kCopy + 8) = 0u;
    }
    field<uint32_t>(self, kEnd) = t0 == 3u ? 2u : 6u;
    field<uint32_t>(self, kEnd + 4) = 0x3F000000u;
    field<uint32_t>(self, kEnd + 8) = t0 == 3u ? 0x3ECCCCCCu : 0x3E999999u;
}

// orig zettai 0x00167dd0, mugen-1 0x001727b8, mugen-2 0x00169870, eigou-2 0x001732d8; cluster C06825
// The entries are 32 bytes each, from the word +0xc to the word +0x10 of the object. sel (below 6, else 0 is returned) picks a
// threshold from the table kData_Table6_2e0260 (0, 1, 1, 1, 2, 2). The scan takes the entry with the greatest byte +0xe not
// above the threshold (the first of equal ones) and stops at the first entry whose byte is above it (that index becomes the end;
// otherwise the end is the entry count); 0 when none. Else *outFirst = that index, *outEnd = the end, and for each entry from
// the index to the end: bit 3 of its flag byte +0xf is cleared, its byte +0xd is added to the sum *outSum (when not null; all
// entries); when ring is not 0 and its flag byte does not have both bits 0 and 2, Game_FindRingEntry(ring, entry word +4) is
// asked and, when it finds a record whose word +4 equals the entry's word 0, bit 3 of the flag byte is set and the entry is not
// counted; the counted entries (bits 0 and 2 both set, or no match) add their byte +0xd to the result and, with bit 1 of the flag
// byte, make the result -1. Returns that result.
int32_t Game_SelectEntryRangeByThreshold(gptr<void> self, uint64_t sel, gptr<uint32_t> outFirst, gptr<uint32_t> outEnd,
                                         gptr<int32_t> outSum, uint64_t ring)
{
    int32_t table[6];
    for (uint32_t i = 0; i < 6u; ++i)
        table[i] = at<int32_t>(kData_Table6_2e0260 + i * 4u);
    const uint32_t base = self.addr + 8u;
    const uint32_t end0 = field<uint32_t>(gptr<void>(base), 8);
    const uint32_t begin0 = field<uint32_t>(gptr<void>(base), 4);
    int32_t endIndex = static_cast<int32_t>(end0 - begin0) >> 5;
    int32_t best = -1;
    int32_t bestIndex = -1;
    if (!(sel < 6u))
        return 0;
    const int32_t threshold = table[sel];
    if (endIndex != 0)
    {
        uint32_t t1 = 0;
        for (;;)
        {
            const uint32_t offset = t1 << 5;
            const int32_t b = field<uint8_t>(gptr<void>(begin0 + offset), 0xE);
            if (!(threshold < b))
            {
                if (best < b)
                {
                    best = b;
                    bestIndex = static_cast<int32_t>(t1);
                }
            }
            const uint32_t begin1 = field<uint32_t>(gptr<void>(base), 4);
            const int32_t remaining = static_cast<int32_t>(end0 - begin1) >> 5;
            const int32_t b2 = field<uint8_t>(gptr<void>(begin1 + offset), 0xE);
            if (threshold < b2)
            {
                endIndex = static_cast<int32_t>(t1);
                break;
            }
            ++t1;
            if (!(static_cast<uint64_t>(t1) < static_cast<uint64_t>(static_cast<int64_t>(remaining))))
                break;
        }
    }
    if (bestIndex < 0)
        return 0;
    int32_t index = bestIndex;
    field<uint32_t>(outFirst, 0) = static_cast<uint32_t>(bestIndex);
    field<uint32_t>(outEnd, 0) = static_cast<uint32_t>(endIndex);
    uint32_t sum = 0;
    int32_t counted = 0;
    int32_t hasBit1 = 0;
    if (index < endIndex)
    {
        do
        {
            const uint32_t offset = static_cast<uint32_t>(index) << 5;
            uint32_t entry = field<uint32_t>(gptr<void>(base), 4) + offset;
            int32_t keep = 1;
            ++index;
            field<uint8_t>(gptr<void>(entry), 0xF) = static_cast<uint8_t>(field<uint8_t>(gptr<void>(entry), 0xF) & 0xF7u);
            entry = field<uint32_t>(gptr<void>(base), 4) + offset;
            const uint32_t flags = field<uint8_t>(gptr<void>(entry), 0xF);
            sum += field<uint8_t>(gptr<void>(entry), 0xD);
            if ((flags & 1u) != 0u && (flags & 4u) != 0u)
            {
                keep = 0;
            }
            else if (ring != 0u)
            {
                entry = field<uint32_t>(gptr<void>(base), 4) + offset;
                const uint32_t word0 = field<uint32_t>(gptr<void>(entry), 0);
                const gptr<void> found = Game_FindRingEntry(gptr<void>(static_cast<uint32_t>(ring)),
                                                           field<int32_t>(gptr<void>(entry), 4));
                if (found.addr != 0u && field<uint32_t>(found, 4) == word0)
                {
                    keep = 0;
                    entry = field<uint32_t>(gptr<void>(base), 4) + offset;
                    field<uint8_t>(gptr<void>(entry), 0xF) = static_cast<uint8_t>(field<uint8_t>(gptr<void>(entry), 0xF) | 8u);
                }
            }
            if (keep != 0)
            {
                entry = field<uint32_t>(gptr<void>(base), 4) + offset;
                if ((field<uint8_t>(gptr<void>(entry), 0xF) & 2u) != 0u)
                    hasBit1 = 1;
                counted = static_cast<int32_t>(static_cast<uint32_t>(counted) + field<uint8_t>(gptr<void>(entry), 0xD));
            }
        } while (index < endIndex);
    }
    if (outSum.addr != 0u)
        field<int32_t>(outSum, 0) = static_cast<int32_t>(sum);
    return hasBit1 != 0 ? -1 : counted;
}

// orig eigou-1 0x0014fdf8; cluster C01280
// For each of six axes i (0..5) the table entries around the object's current index k (the word +0x1ac): n = the word at
// +0x100 + 4k, x = the word at +0x118 + 4k, a = the word at +0x130 + 4k, plus (when flag is not 0, all 64 bits) the word of the
// table at +0x534 + 4 * (6x + 12 (n - 1) + i). v = the table word at +0x414 + 4 * (6x + 12 (n - 1) + i), scaled by 1 + (a - 2) * 0.1
// (axis 4: 1 - (a - 2) * 0.1) and rounded half away from zero; B[i] = v and A[i] = the rounded value (axis 4: B = C - v, A = C - the
// rounded value, C = kData_Word_2e74c0). Then Game_SetupAxisScales(word +0x96c, A, B).
void Game_SetupAxisScalesFromTables(gptr<void> self, int64_t flag)
{
    ::ga2::GuestFrame frame(0x70); // the original's frame size; A at sp + 0, B at sp + 0x20
    const gptr<int32_t> arrA = frame.ptr<int32_t>(0);
    const gptr<int32_t> arrB = frame.ptr<int32_t>(0x20);
    const uint32_t k = field<uint32_t>(self, 0x1AC) << 2;
    const uint32_t table = self.addr + 4u;
    const int32_t n = field<int32_t>(gptr<void>(self.addr + k), 0x100) - 1;
    const uint32_t t2 = (static_cast<uint32_t>(n) * 3u) << 2; // 12 * (n - 1)
    const uint32_t xAddr = self.addr + 8u + 0x110u + k;
    const uint32_t aAddr = self.addr + 0x130u + k;
    const float tenth = floatFromBits(0x3DCCCCCCu);
    const float one = floatFromBits(0x3F800000u);
    const float half = floatFromBits(0x3F000000u);
    for (uint32_t i = 0; i < 6u; ++i)
    {
        int32_t a = at<int32_t>(aAddr);
        if (flag != 0)
        {
            const uint32_t x = at<uint32_t>(xAddr);
            const uint32_t index = (((x * 3u) << 1) + t2 + i) << 2;
            a = static_cast<int32_t>(static_cast<uint32_t>(a) + at<uint32_t>(index + table + 0x530u));
        }
        const uint32_t x = at<uint32_t>(xAddr);
        const uint32_t index = (((x * 3u) << 1) + t2 + i) << 2;
        const int32_t v = at<int32_t>(index + table + 0x410u);
        if (i == 4u)
        {
            const int32_t c = at<int32_t>(kData_Word_2e74c0);
            float f1 = static_cast<float>(a - 2) * tenth;
            f1 = one - f1;
            float f0 = static_cast<float>(v) * f1;
            field<int32_t>(arrB, 0x10) = c - v;
            if (0.0f <= f0)
                f0 = f0 + half;
            else
                f0 = f0 - half;
            field<int32_t>(arrA, 0x10) = c - ::ga2::cvtWS(f0);
        }
        else
        {
            float f1 = static_cast<float>(a - 2) * tenth;
            f1 = f1 + one;
            float f0 = static_cast<float>(v) * f1;
            field<int32_t>(arrB, i * 4u) = v;
            if (0.0f <= f0)
                f0 = f0 + half;
            else
                f0 = f0 - half;
            field<int32_t>(arrA, i * 4u) = ::ga2::cvtWS(f0);
        }
    }
    Game_SetupAxisScales(gptr<void>(field<uint32_t>(self, 0x96C)), arrA, arrB);
}
GA2_END_DISC_NS
