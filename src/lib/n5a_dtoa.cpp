// The big-number helpers of newlib's dtoa (mprec.c) in the program's C library (N5, group a): hi0bits, lo0bits, b2d, ulp
// and ratio. A Bigint is the block the existing natives Libc_Bfree / Libc_mcmp already use: the word count at +0x10 and
// the 32-bit words from +0x14, least significant word first. A double travels in one integer register (u64); the words of
// a double are word0 = the high 32 bits (sign, exponent, top of the fraction) and word1 = the low 32 bits.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // _b2d on a host exponent out-parameter (the same code serves the guest-pointer entry point and _ratio, which keeps
    // its two exponents in its own stack frame).
    uint64_t b2d(gptr<void> a, int32_t &e)
    {
        const uint32_t xa0 = a.addr + 0x14u;                                    // &a->_x[0]
        uint32_t xa = xa0 + (field<uint32_t>(a, 0x10) << 2);                    // &a->_x[a->_wds]
        xa = xa - 4u;
        const uint32_t y = ::ga2::load<uint32_t>(xa); // the most significant word (lw: sign extended in the original, only the low 32 bits count)
        const int32_t k = Libc_hi0bits(y);
        e = 32 - k;
        uint32_t word0;
        uint32_t word1;
        if (k < 11)
        {
            // the leading word has at least 21 bits: the fraction is y and the word below it
            word0 = (y >> ((11 - k) & 31)) | 0x3ff00000u;
            const uint32_t w = (xa0 < xa) ? ::ga2::load<uint32_t>(xa - 4u) : 0u;
            word1 = (y << ((k + 21) & 31)) | (w >> ((11 - k) & 31));
        }
        else
        {
            uint32_t z = 0;
            if (xa0 < xa)
            {
                xa = xa - 4u;
                z = ::ga2::load<uint32_t>(xa);
            }
            const uint32_t kk = static_cast<uint32_t>(k - 11);
            if (kk == 0)
            {
                word0 = y | 0x3ff00000u;
                word1 = z;
            }
            else
            {
                word0 = (y << (kk & 31)) | (z >> ((0u - kk) & 31)) | 0x3ff00000u;
                const uint32_t y2 = (xa0 < xa) ? ::ga2::load<uint32_t>(xa - 4u) : 0u;
                word1 = (z << (kk & 31)) | (y2 >> ((0u - kk) & 31));
            }
        }
        return (static_cast<uint64_t>(word0) << 32) | word1;
    }
}

// orig zettai 0x0026e440, mugen-1 0x0028a048, mugen-2 0x0026fef0, eigou-1 0x00296dc8, eigou-2 0x0028b0b8; cluster 5711
// hi0bits (SDK symbol database match: _hi0bits): number of leading zero bits of x (32 for 0), by binary steps of 16, 8, 4, 2 and 1.
int32_t Libc_hi0bits(uint32_t x)
{
    int32_t k = 0;
    if ((x & 0xffff0000u) == 0)
    {
        k = 16;
        x = x << 16;
    }
    if ((x & 0xff000000u) == 0)
    {
        k = k + 8;
        x = x << 8;
    }
    if ((x & 0xf0000000u) == 0)
    {
        k = k + 4;
        x = x << 4;
    }
    if ((x & 0xc0000000u) == 0)
    {
        k = k + 2;
        x = x << 2;
    }
    if (static_cast<int32_t>(x) >= 0)
    {
        k = k + 1;
        if ((x & 0x40000000u) == 0)
            return 32;
    }
    return k;
}

// orig zettai 0x0026e4c0, mugen-1 0x0028a0c8, mugen-2 0x0026ff70, eigou-1 0x00296e48, eigou-2 0x0028b138; cluster 5712
// lo0bits (SDK symbol database match: _lo0bits): number of trailing zero bits of *y; the word is shifted right by that
// count and stored back (not stored when the word is 0, which returns 32, or when bit 0 is set, which returns 0).
int32_t Libc_lo0bits(gptr<uint32_t> y)
{
    uint32_t x = *y;
    if ((x & 7u) != 0)
    {
        if ((x & 1u) != 0)
            return 0;
        if ((x & 2u) == 0)
        {
            *y = x >> 2;
            return 2;
        }
        *y = x >> 1;
        return 1;
    }
    int32_t k = 0;
    if ((x & 0xffffu) == 0)
    {
        k = 16;
        x = x >> 16;
    }
    if ((x & 0xffu) == 0)
    {
        k = k + 8;
        x = x >> 8;
    }
    if ((x & 0xfu) == 0)
    {
        k = k + 4;
        x = x >> 4;
    }
    if ((x & 3u) == 0)
    {
        k = k + 2;
        x = x >> 2;
    }
    if ((x & 1u) == 0)
    {
        x = x >> 1;
        k = k + 1;
        if (x == 0)
            return 32;
    }
    *y = x;
    return k;
}

// orig zettai 0x0026ece8, mugen-1 0x0028a8f0, mugen-2 0x00270798, eigou-1 0x00297670, eigou-2 0x0028b960; cluster 5721
// b2d (SDK symbol database match: _b2d): the double in [1, 2) whose fraction is the leading bits of the Bigint a; *e gets
// the bit length of the top word (32 - hi0bits of it). Words below the Bigint's first word read as 0.
uint64_t Libc_b2d(gptr<void> a, gptr<int32_t> e)
{
    int32_t ee;
    const uint64_t d = b2d(a, ee);
    *e = ee;
    return d;
}

// orig zettai 0x0026ec18, mugen-1 0x0028a820, mugen-2 0x002706c8, eigou-1 0x002975a0, eigou-2 0x0028b890; cluster 5720
// ulp (SDK symbol database match: _ulp): the unit in the last place of the double x as a double: exponent field of x
// minus 52 as a normal number, else a denormal (a single bit in word0 below 20 steps, else in word1; at least 1).
uint64_t Libc_ulp(uint64_t x)
{
    const uint32_t hi = static_cast<uint32_t>(x >> 32);
    const int32_t L = static_cast<int32_t>((hi & 0x7ff00000u) + 0xfcc00000u);
    if (L > 0)
        return static_cast<uint64_t>(static_cast<uint32_t>(L)) << 32;
    const int32_t s = (0 - L) >> 20; // sra by 20
    if (s < 0x14)
        return static_cast<uint64_t>(static_cast<uint32_t>(0x80000 >> (s & 31))) << 32;
    const int32_t t = s - 0x14;
    uint32_t w1;
    if (t < 0x1f)
        w1 = 1u << ((~static_cast<uint32_t>(t)) & 31);
    else
        w1 = 1u;
    return static_cast<uint64_t>(w1);
}

// orig zettai 0x0026f008, mugen-1 0x0028ac10, mugen-2 0x00270ab8, eigou-1 0x00297990, eigou-2 0x0028bc80; cluster 5723
// ratio (SDK symbol database match: _ratio): the double a / b of two Bigints, computed as b2d(a) / b2d(b) with the
// exponent difference (bits and word counts) added to the exponent word of the numerator, or taken off the denominator's.
uint64_t Libc_ratio(gptr<void> a, gptr<void> b)
{
    int32_t ka;
    int32_t kb;
    uint64_t da = b2d(a, ka);
    uint64_t db = b2d(b, kb);
    const int32_t wa = field<int32_t>(a, 0x10);
    const int32_t wb = field<int32_t>(b, 0x10);
    const int32_t k = (ka - kb) + ((wa - wb) << 5);
    const uint32_t scale = static_cast<uint32_t>(k) << 20;
    if (k > 0)
    {
        const uint32_t w0 = static_cast<uint32_t>(da >> 32) + scale;
        da = (da & 0xffffffffull) | (static_cast<uint64_t>(w0) << 32);
    }
    else
    {
        const uint32_t w0 = static_cast<uint32_t>(db >> 32) - scale;
        db = (db & 0xffffffffull) | (static_cast<uint64_t>(w0) << 32);
    }
    return Libgcc_divdf3(da, db);
}
GA2_END_DISC_NS
