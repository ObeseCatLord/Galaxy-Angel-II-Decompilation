// SDK-area functions of wave t87 (both in the libgraph / plugin skin area of the SDK, sce link-order cluster file
// plg_skin_clump_to_scream_04): _dualPrimeVector (C05290) and _copyAddRefImage (C05309). Both names are SDK symbol database matches
// (dossier lines "SDK symbol database match") and are used as they are.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The listing's rounding steps on the low 32 bits of a register (sll / addu / addiu / sra work on the low word and sign-extend;
    // the sign tests (blez) are on the whole 64-bit register).
    // `sra (v + 1), 1` for v > 0, `sra v, 1` otherwise.
    uint32_t halfUp(int64_t v)
    {
        const uint32_t low = static_cast<uint32_t>(v);
        const uint32_t adjusted = v > 0 ? low + 1u : low;
        return static_cast<uint32_t>(static_cast<int32_t>(adjusted) >> 1);
    }

    // `sra (3 * v + (v > 0 ? 1 : 0)), 1` with the product made as (v << 1) + v.
    uint32_t threeHalves(int64_t v)
    {
        const uint32_t low = static_cast<uint32_t>(v);
        uint32_t triple = (low << 1) + low;
        if (v > 0)
            triple += 1u;
        return static_cast<uint32_t>(static_cast<int32_t>(triple) >> 1);
    }

    void loadQuad(uint32_t address, uint8_t (&out)[16])
    {
        const __m128i value = ::ga2::load128(address);
        std::memcpy(out, &value, 16);
    }

    void storeQuad(uint32_t address, const uint8_t (&in)[16])
    {
        __m128i value;
        std::memcpy(&value, in, 16);
        ::ga2::store128(address, value);
    }

    uint16_t half(const uint8_t (&v)[16], unsigned lane)
    {
        uint16_t h;
        std::memcpy(&h, v + 2 * lane, 2);
        return h;
    }
}

// orig zettai 0x00253760, mugen-1 0x0026d360, mugen-2 0x00255210, eigou-1 0x0027a0e0, eigou-2 0x0026e3d0; cluster C05290
// SDK symbol _dualPrimeVector. `out` (a1) receives words from the input pair `in` (a2: x at +0, y at +4), the two extents (a3, t0:
// whole 64-bit registers, tested for > 0 as such, the arithmetic is on their low words) and the mode words of the object a0 (the
// word +0x184: 3 selects the four-word form, 1 the minus form; the word +0x188 selects between the two four-word forms). The input
// words are re-read at the points the listing reads them (out may alias in) and the mode word +0x184 is read again at the end of
// the short form. Form with the mode not 3: out[0] = up(a3) + x, out[1] = up(t0) + y + (mode == 1 ? -1 : 1). Mode 3 with +0x188 not 0:
// out = (up(a3) + x, up(t0) + y - 1, three(a3) + x, three(t0) + y + 1); mode 3 with +0x188 0: out = (three(a3) + x, three(t0) + y - 1,
// up(a3) + x, up(t0) + y + 1), where up(v) is (v + 1 >> 1) for v > 0 and v >> 1 otherwise and three(v) is (3v + (v > 0) >> 1).
void _dualPrimeVector(gptr<void> self, gptr<void> out, gptr<void> in, int64_t a3, int64_t t0)
{
    if (field<uint32_t>(self, 0x184) != 3u)
    {
        field<uint32_t>(out, 0) = halfUp(a3) + field<uint32_t>(in, 0);
        const uint32_t y = halfUp(t0) + field<uint32_t>(in, 4);
        field<uint32_t>(out, 4) = y;
        field<uint32_t>(out, 4) = field<uint32_t>(self, 0x184) != 1u ? y + 1u : y - 1u;
        return;
    }
    if (field<uint32_t>(self, 0x188) == 0u)
    {
        field<uint32_t>(out, 0) = threeHalves(a3) + field<uint32_t>(in, 0);
        field<uint32_t>(out, 4) = threeHalves(t0) + field<uint32_t>(in, 4) - 1u;
        field<uint32_t>(out, 8) = halfUp(a3) + field<uint32_t>(in, 0);
        field<uint32_t>(out, 0xC) = halfUp(t0) + field<uint32_t>(in, 4) + 1u;
    }
    else
    {
        field<uint32_t>(out, 0) = halfUp(a3) + field<uint32_t>(in, 0);
        field<uint32_t>(out, 4) = halfUp(t0) + field<uint32_t>(in, 4) - 1u;
        field<uint32_t>(out, 8) = threeHalves(a3) + field<uint32_t>(in, 0);
        field<uint32_t>(out, 0xC) = threeHalves(t0) + field<uint32_t>(in, 4) + 1u;
    }
}

// orig zettai 0x002560e8, mugen-1 0x0026fce8, mugen-2 0x00257b98, eigou-1 0x0027ca68, eigou-2 0x00270d58; cluster C05309
// SDK symbol _copyAddRefImage. Six passes over 128 byte blocks of the two sources a1 and a2: the eight halfword vectors of
// a1 are added to those of a2 (paddh, wrapping), clamped from above by the quadword limit at a per-disc address (pminh, signed),
// from below by 0 (pmaxh, signed) and packed pairwise to bytes (ppacb: the low bytes of the first-named register fill the upper
// half). Each pass writes 0x40 bytes at a0. All sixteen quadwords of a pass are read before the first one is written (lq / sq
// ignore the low four address bits), the limit is read once at the start.
// Per-disc address of the limit quadword (lui / addiu pair of the listing; no object of the data tables holds it, it is code-like).
void _copyAddRefImage(gptr<void> dst, gptr<void> refA, gptr<void> refB)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kLimit = 0x250000u + 0x6280u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kLimit = 0x270000u - 0x180u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLimit = 0x250000u + 0x7D30u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLimit = 0x280000u - 0x3400u;
#else // EIGOU_2
    constexpr uint32_t kLimit = 0x270000u + 0xEF0u;
#endif
    uint8_t limit[16];
    loadQuad(kLimit, limit);
    uint32_t out = dst.addr, first = refA.addr, second = refB.addr;
    for (unsigned pass = 0; pass < 6; ++pass)
    {
        uint8_t b[8][16], a[8][16];
        for (unsigned k = 0; k < 8; ++k)
            loadQuad(second + 0x10u * k, b[k]);
        for (unsigned k = 0; k < 8; ++k)
            loadQuad(first + 0x10u * k, a[k]);
        uint8_t packed[4][16];
        for (unsigned k = 0; k < 8; ++k)
        {
            uint8_t lowBytes[8];
            for (unsigned lane = 0; lane < 8; ++lane)
            {
                int16_t value = static_cast<int16_t>(static_cast<uint16_t>(half(b[k], lane) + half(a[k], lane)));
                const int16_t top = static_cast<int16_t>(half(limit, lane));
                if (value > top)
                    value = top;
                if (value < 0)
                    value = 0;
                lowBytes[lane] = static_cast<uint8_t>(value);
            }
            std::memcpy(packed[k / 2] + 8 * (k % 2), lowBytes, 8);
        }
        for (unsigned k = 0; k < 4; ++k)
            storeQuad(out + 0x10u * k, packed[k]);
        first += 0x80u;
        out += 0x40u;
        second += 0x80u;
    }
}
GA2_END_DISC_NS
