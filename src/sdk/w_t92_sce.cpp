// SDK-area functions of wave t92 in the libmpeg half-pel picture helpers (sce link-order file plg_skin_clump_to_scream_04), siblings of
// _copyRefImage / _copyAddRefImage: _rix_011 (C05312), _rix_111 (C05314) and _ri0_111 (C05315). The names are SDK symbol database matches.
// The three read their parameters from one block at a0 (dst +0, byte offset +4 (low four bits), first row count +8, second row count
// +0xc, row stride +0x10, source quadwords +0x14 / +0x18) and average neighbouring pixels of two source rows with MMI halfword
// arithmetic. The SA register (mtsab) is a funnel-shift amount made here from the listing's registers; nothing reads it afterwards.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t92.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // LQ / SQ ignore the low four bits of the address.
    __m128i loadQuad(uint32_t address)
    {
        return ::ga2::load128(address);
    }
    void storeQuad(uint32_t address, __m128i value)
    {
        ::ga2::store128(address, value);
    }

    // LD (the address is used as it is) into the low doubleword of a register.
    __m128i loadPair(uint32_t first, uint32_t second)
    {
        // Scratchpad reads must reach the runtime in the order of the two LDs.
        const auto lo = ::ga2::load<int64_t>(first);
        const auto hi = ::ga2::load<int64_t>(second);
        return PS2_PCPYLD(_mm_cvtsi64_si128(hi), _mm_cvtsi64_si128(lo));
    }

    // `mtsab rs, imm` with the SA register kept as the shift in bits: ((rs ^ imm) & 0xf) << 3 (the listings use imm 0).
    uint32_t saFromBytes(uint32_t reg)
    {
        return (reg & 0xFu) << 3;
    }

    // `pnor $x, $zero, $zero; psrlh $x, $x, 15; psllh $x, $x, 1`: two in every halfword.
    __m128i twoInEveryHalfword()
    {
        const __m128i zero = _mm_setzero_si128();
        __m128i v = PS2_PNOR(zero, zero);
        v = _mm_srli_epi16(v, 15);
        return _mm_slli_epi16(v, 1);
    }
    // The same without the shift left: one in every halfword.
    __m128i oneInEveryHalfword()
    {
        const __m128i zero = _mm_setzero_si128();
        return _mm_srli_epi16(PS2_PNOR(zero, zero), 15);
    }

    // The sums of neighbouring pixels of a row given by two source quadwords: t2 = (second:first) >> sa bytes, t7 = (first:second) >> sa;
    // the pixels widen to halfwords (low and high eight) and each is added to its right neighbour (the byte shift by one of t2, with
    // the fill byte from t7).
    void rowPairSums(__m128i first, __m128i second, uint32_t sa, __m128i &low, __m128i &high)
    {
        const __m128i zero = _mm_setzero_si128();
        __m128i t2 = PS2_QFSRV(second, first, sa);
        __m128i t7 = PS2_QFSRV(first, second, sa);
        low = PS2_PEXTLB(zero, t2);
        high = PS2_PEXTUB(zero, t2);
        t7 = PS2_QFSRV(t7, t2, 8);
        t2 = PS2_PEXTLB(zero, t7);
        t7 = PS2_PEXTUB(zero, t7);
        low = PS2_PADDH(low, t2);
        high = PS2_PADDH(high, t7);
    }
}

// orig zettai 0x00256818, mugen-1 0x00270418, mugen-2 0x002582c8, eigou-1 0x0027d198, eigou-2 0x00271488; cluster C05312
// SDK symbol _rix_011. For each of two groups of rows (counts +8 and +0xc, the second only when its count is not 0; the source
// quadwords advance by 0x80 between them and the running row sum is kept) the sums of horizontal neighbours of consecutive rows are
// added, rounded by 2, shifted right by 2 and written as two quadwords at dst; dst advances by twice the stride per row. The count
// is a signed word: a group runs at least once when entered and while the decremented count stays above 0. The listing's `addi` on
// the count would trap only for INT_MIN.
void _rix_011(gptr<void> self)
{
    uint32_t dst = field<uint32_t>(self, 0);
    uint32_t a1 = field<uint32_t>(self, 0x14);
    uint32_t a2 = field<uint32_t>(self, 0x18);
    const uint32_t stride = field<uint32_t>(self, 0x10);
    const uint32_t sa = saFromBytes(field<uint32_t>(self, 4));
    int32_t rows = field<int32_t>(self, 8);
    const __m128i bias = twoInEveryHalfword();
    int64_t t3 = -1;
    __m128i t0, t1;
    rowPairSums(loadQuad(a1), loadQuad(a2), sa, t0, t1);
    bool enter = rows != 0;
    for (;;)
    {
        if (enter)
        {
            do
            {
                a1 += stride;
                a2 += stride;
                __m128i t2, t7;
                rowPairSums(loadQuad(a1), loadQuad(a2), sa, t2, t7);
                rows = static_cast<int32_t>(static_cast<uint32_t>(rows) - 1u);
                __m128i v0 = PS2_PADDH(t0, t2);
                __m128i v1 = PS2_PADDH(t1, t7);
                t0 = t2;
                t1 = t7;
                v0 = PS2_PADDH(v0, bias);
                v1 = PS2_PADDH(v1, bias);
                v0 = _mm_srli_epi16(v0, 2);
                v1 = _mm_srli_epi16(v1, 2);
                storeQuad(dst, v0);
                storeQuad(dst + 0x10u, v1);
                dst += stride << 1;
            } while (rows > 0);
        }
        a1 += 0x80u;
        a2 += 0x80u;
        rows = field<int32_t>(self, 0xC);
        const int64_t t2 = t3 & static_cast<int64_t>(rows);
        t3 = 0;
        if (t2 == 0)
            return;
        enter = true;
    }
}

// orig zettai 0x00256ed0, mugen-1 0x00270ad0, mugen-2 0x00258980, eigou-1 0x0027d850, eigou-2 0x00271b40; cluster C05314
// SDK symbol _rix_111: _rix_011 whose result is averaged into the existing destination: after the rounded quarter sum the two old
// destination quadwords are added, then one in every halfword (the register that held the 2 is overwritten with 1 from the first
// pass on, so every later row rounds its quarter sum by 1) and the sum shifted right by 1.
void _rix_111(gptr<void> self)
{
    uint32_t dst = field<uint32_t>(self, 0);
    uint32_t a1 = field<uint32_t>(self, 0x14);
    uint32_t a2 = field<uint32_t>(self, 0x18);
    const uint32_t stride = field<uint32_t>(self, 0x10);
    const uint32_t sa = saFromBytes(field<uint32_t>(self, 4));
    int32_t rows = field<int32_t>(self, 8);
    __m128i bias = twoInEveryHalfword();
    int64_t t3 = -1;
    __m128i t0, t1;
    rowPairSums(loadQuad(a1), loadQuad(a2), sa, t0, t1);
    bool enter = rows != 0;
    for (;;)
    {
        if (enter)
        {
            do
            {
                a1 += stride;
                a2 += stride;
                __m128i t2, t7;
                rowPairSums(loadQuad(a1), loadQuad(a2), sa, t2, t7);
                rows = static_cast<int32_t>(static_cast<uint32_t>(rows) - 1u);
                __m128i v0 = PS2_PADDH(t0, t2);
                __m128i v1 = PS2_PADDH(t1, t7);
                t0 = t2;
                t1 = t7;
                v0 = PS2_PADDH(v0, bias);
                v1 = PS2_PADDH(v1, bias);
                v0 = _mm_srli_epi16(v0, 2);
                v1 = _mm_srli_epi16(v1, 2);
                t2 = loadQuad(dst);
                t7 = loadQuad(dst + 0x10u);
                v0 = PS2_PADDH(v0, t2);
                v1 = PS2_PADDH(v1, t7);
                bias = oneInEveryHalfword();
                t2 = PS2_PADDH(v0, bias);
                v0 = _mm_srli_epi16(t2, 1);
                t2 = PS2_PADDH(v1, bias);
                v1 = _mm_srli_epi16(t2, 1);
                storeQuad(dst, v0);
                storeQuad(dst + 0x10u, v1);
                dst += stride << 1;
            } while (rows > 0);
        }
        a1 += 0x80u;
        a2 += 0x80u;
        rows = field<int32_t>(self, 0xC);
        const int64_t t2 = t3 & static_cast<int64_t>(rows);
        t3 = 0;
        if (t2 == 0)
            return;
        enter = true;
    }
}

namespace
{
    // The body of _ri0_011 and _ri0_111 (the listings are the same up to the store): eight pixel wide blocks, a doubleword from each of
    // the two sources makes the quadword the funnel shift works on, the sums of two neighbours of a row are added to those of the row
    // before and rounded (+2, shifted right by 2); _ri0_111 adds the old destination quadword and rounds up positive halfwords:
    // (x + (x > 0)) >> 1 (signed compare, logical shift). Four passes: the row counts +8 then +0xc for the first block, then the same
    // with dst + 0x80, sources + 0x40 (the flags kept in the low halfword of the register the listing calls t3: bit 15 enables the second
    // row count, bit 0 the second block).
    template <bool Average>
    void ri0Blocks(gptr<void> self)
    {
        uint32_t dst = field<uint32_t>(self, 0);
        uint32_t a1 = field<uint32_t>(self, 0x14);
        uint32_t a2 = field<uint32_t>(self, 0x18);
        const uint32_t stride = field<uint32_t>(self, 0x10);
        const uint32_t sa = saFromBytes(field<uint32_t>(self, 4));
        const __m128i zero = _mm_setzero_si128();
        const __m128i bias = twoInEveryHalfword();
        uint32_t t3 = 1;
        for (;;)
        {
            int32_t rows = field<int32_t>(self, 8);
            __m128i t0 = loadPair(a1, a2);
            t0 = PS2_QFSRV(t0, t0, sa);
            __m128i t1 = PS2_PEXTLB(zero, t0);
            a1 += stride;
            t3 |= 0x8000u;
            __m128i t2 = PS2_QFSRV(zero, t0, 8);
            t0 = PS2_PEXTLB(zero, t2);
            __m128i t7 = PS2_PADDH(t1, t0);
            bool enter = rows != 0;
            for (;;)
            {
                if (enter)
                {
                    do
                    {
                        a2 += stride;
                        t0 = loadPair(a1, a2);
                        t0 = PS2_QFSRV(t0, t0, sa);
                        t1 = PS2_PEXTLB(zero, t0);
                        rows = static_cast<int32_t>(static_cast<uint32_t>(rows) - 1u);
                        a1 += stride;
                        t2 = PS2_QFSRV(zero, t0, 8);
                        t0 = PS2_PEXTLB(zero, t2);
                        t2 = PS2_PADDH(t1, t0);
                        t1 = PS2_PADDH(t2, t7);
                        t7 = t2;
                        t2 = PS2_PADDH(t1, bias);
                        if (Average)
                        {
                            t2 = _mm_srli_epi16(t2, 2);
                            t0 = loadQuad(dst);
                            t2 = PS2_PADDH(t2, t0);
                            t1 = _mm_cmpgt_epi16(t2, zero);
                            t1 = _mm_srli_epi16(t1, 15);
                            t2 = PS2_PADDH(t2, t1);
                            t2 = _mm_srli_epi16(t2, 1);
                        }
                        else
                        {
                            t2 = _mm_srli_epi16(t2, 2);
                        }
                        storeQuad(dst, t2);
                        dst += stride << 1;
                    } while (rows > 0);
                }
                // psrah $t2, $t3, 15 on the low halfword of t3 (the other halfwords of the low doubleword are 0), anded with the whole
                // register of the next row count
                const int64_t flag = (t3 & 0x8000u) != 0u ? 0xFFFF : 0;
                a1 += 0x140u;
                rows = field<int32_t>(self, 0xC);
                a2 += 0x140u;
                const bool again = (flag & static_cast<int64_t>(rows)) != 0;
                t3 &= 0x7FFFu;
                if (!again)
                    break;
                enter = true;
            }
            dst = field<uint32_t>(self, 0) + 0x80u;
            a1 = field<uint32_t>(self, 0x14) + 0x40u;
            a2 = field<uint32_t>(self, 0x18) + 0x40u;
            const uint32_t second = t3 & 1u;
            t3 &= 0xFFFEu;
            if (second == 0u)
                return;
        }
    }
}

// orig zettai 0x00256910, mugen-1 0x00270510, mugen-2 0x002583c0, eigou-1 0x0027d290, eigou-2 0x00271580; cluster C05313
// SDK symbol _ri0_011: eight pixel wide blocks, the rounded quarter sum of two rows stored as it is (no average with the old
// destination). The cluster's listing is this function (up to its jr, 0xf8 bytes); the dossier's size of 1468 bytes also covers six
// further entry points (zettai 0x256a10, 0x256ab0, 0x256b60, 0x256c40, 0x256d28, 0x256e00) that belong to no cluster row of their own.
void _ri0_011(gptr<void> self)
{
    ri0Blocks<false>(self);
}

// orig zettai 0x00256ff0, mugen-1 0x00270bf0, mugen-2 0x00258aa0, eigou-1 0x0027d970, eigou-2 0x00271c60; cluster C05315
// SDK symbol _ri0_111: the same average for blocks of eight pixels, averaged into the old destination (see ri0Blocks).
void _ri0_111(gptr<void> self)
{
    ri0Blocks<true>(self);
}

// orig zettai 0x00250758, mugen-1 0x0026a358, mugen-2 0x00252208, eigou-1 0x002770d0, eigou-2 0x0026b3c8; cluster C05278
// Looks the 40 bit value (a whole register) up in the ten 16 byte records at kData_Table_2d19c8_t92: word +0 is the match value A, word
// +8 the mask kind B. Only three kinds are looked at, all others never match: B = 0xffff000000 (the value masked with 0xffe0000000 for
// A = 0xbd20000000, with 0xfff8000000 for A = 0xbd80000000 / 0xbd88000000 / 0xbd90000000 / 0xbda0000000, else with B itself; the field
// is value >> 24 anded with 0x1f / 7 / 0), B = 0xff00000000 (masked with 0xf000000000 for A = 0xe000000000, with 0xe000000000 for
// A = 0xc000000000, else with B itself; the field is value >> 32 anded with 0xf / 0x1f / 0) and B = 0xffffffffff (the value masked with
// 0xffffff0000 equals A; the field is the low halfword). The first matching record stops the search: its index goes to *indexOut,
// then the field to *fieldOut (in that order), and the result is 1; with no match both stay and the result is 0. (The meaning of
// the records is not known: descriptive name.)
int32_t Sce_FindMaskedRecord_C05278(gptr<uint32_t> indexOut, gptr<int32_t> fieldOut, uint64_t value)
{
    constexpr uint64_t k24 = 24;
    constexpr uint64_t kMask24 = 0xFFFFull << k24, kMask8 = 0xFF00ull << k24, kMaskAll = 0xFFFFFFFFFFull;
    constexpr uint64_t kMidMask = 0xFFFFFF0000ull;
    const uint64_t shifted24 = value >> 24;
    const uint64_t shifted32 = value >> 32;
    const uint64_t low16 = value & 0xFFFFu;
    uint32_t record = kData_Table_2d19c8_t92;
    int32_t found = 0;
    for (uint32_t index = 0; index < 10u; ++index, record += 0x10u)
    {
        const uint64_t mask = at<uint64_t>(record + 8u);
        if (mask == kMask24)
        {
            const uint64_t match = at<uint64_t>(record);
            uint64_t masked = value & kMask24;
            uint64_t fieldMask = 0;
            if (match == (0xBD20ull << k24))
            {
                masked = value & (0xFFE0ull << k24);
                fieldMask = 0x1F;
            }
            else if (match == (0xBD80ull << k24) || match == (0xBD88ull << k24) || match == (0xBD90ull << k24) ||
                     match == (0xBDA0ull << k24))
            {
                masked = value & (0xFFF8ull << k24);
                fieldMask = 7;
            }
            if (masked == match)
            {
                *indexOut = index;
                found = 1;
                *fieldOut = static_cast<int32_t>(shifted24 & fieldMask);
            }
        }
        else if (mask == kMask8)
        {
            const uint64_t match = at<uint64_t>(record);
            uint64_t masked = value & kMask8;
            uint64_t fieldMask = 0;
            if (match == (0xE000ull << k24))
            {
                masked = value & (0xF000ull << k24);
                fieldMask = 0xF;
            }
            else if (match == (0xC000ull << k24))
            {
                masked = value & (0xE000ull << k24);
                fieldMask = 0x1F;
            }
            if (masked == match)
            {
                *indexOut = index;
                found = 1;
                *fieldOut = static_cast<int32_t>(shifted32 & fieldMask);
            }
        }
        else if (mask == kMaskAll)
        {
            if ((value & kMidMask) == at<uint64_t>(record))
            {
                *indexOut = index;
                found = 1;
                *fieldOut = static_cast<int32_t>(low16);
            }
        }
        if (found != 0)
            break;
    }
    return found;
}
GA2_END_DISC_NS
