// The compiler runtime's software double-precision float library (N4): the program has no FPU double, so every `double`
// of the game goes through these routines (plain EE `float` goes through the FPU). They are the routines of libgcc's
// fp-bit.c (class, sign, exponent and fraction of an "unpacked" number kept in a 32-byte structure on the caller's stack),
// built without rounding: pack_d cuts the fraction, it does not round. The structure names the evidence for the names:
//
//   +0x00 class   0 signalling NaN, 1 quiet NaN, 2 zero, 3 number, 4 infinity   (fp-bit.c: CLASS_SNAN ... CLASS_INFINITY)
//   +0x04 sign
//   +0x08 normal_exp (32 bit, signed)
//   +0x10 fraction   (64 bit; double: the implicit one at bit 60) / +0x0c (32 bit; float: implicit one at bit 30)
//
// A double travels in one integer register (u64 here); a float result of the library comes back in f0 (the FPU), a float
// argument in f12. The functions below work on host copies of the structure (`Dp`, `Sp`); the entry points that the
// recompiled program calls with guest pointers read and write the guest structure exactly as the original does (the same
// fields, nothing else), so lockstep sees the same memory.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    constexpr uint32_t kClassSNaN = 0, kClassQNaN = 1, kClassZero = 2, kClassNumber = 3, kClassInfinity = 4;
    constexpr uint64_t kFrac52 = 0x000fffffffffffffull;

    // The unpacked double (the structure of the original, as host fields).
    struct Dp
    {
        uint32_t cls;
        uint32_t sign;
        int32_t exp;
        uint64_t frac;
    };
    // The unpacked float.
    struct Sp
    {
        uint32_t cls;
        uint32_t sign;
        int32_t exp;
        uint32_t frac;
    };

    Dp loadDp(gptr<void> p)
    {
        Dp d;
        d.cls = field<uint32_t>(p, 0);
        d.sign = field<uint32_t>(p, 4);
        d.exp = field<int32_t>(p, 8);
        d.frac = field<uint64_t>(p, 0x10);
        return d;
    }
    Sp loadSp(gptr<void> p)
    {
        Sp s;
        s.cls = field<uint32_t>(p, 0);
        s.sign = field<uint32_t>(p, 4);
        s.exp = field<int32_t>(p, 8);
        s.frac = field<uint32_t>(p, 0xc);
        return s;
    }

    // pack_d: the fraction is cut (>> 8, no rounding); NaN keeps its fraction with the quiet bit set; exponent below
    // -0x3fe gives zero, above 0x3ff infinity. Only bit 0 of the sign word is used.
    uint64_t packD(const Dp &p)
    {
        uint64_t frac = p.frac;
        uint32_t e = 0;
        if (p.cls < 2)
        {
            e = 0x7ff;
            frac = frac | 0x0008000000000000ull;
        }
        else if (p.cls == kClassInfinity)
        {
            e = 0x7ff;
            frac = 0;
        }
        else if (p.cls == kClassZero)
        {
            frac = 0;
        }
        else if (frac == 0)
        {
            frac = 0;
        }
        else if (p.exp < -0x3fe)
        {
            frac = 0;
        }
        else if (p.exp < 0x400)
        {
            e = static_cast<uint32_t>(p.exp + 0x3ff);
            frac = frac >> 8;
        }
        else
        {
            e = 0x7ff;
            frac = 0;
        }
        return (frac & kFrac52) | (static_cast<uint64_t>(e & 0x7ff) << 52) | (static_cast<uint64_t>(p.sign & 1u) << 63);
    }

    // unpack_d: denormals read as zero; infinity gets exponent 0x3ff and fraction 2^60; a NaN keeps its 52 fraction
    // bits unshifted (class 1 when the quiet bit is set).
    Dp unpackD(uint64_t v)
    {
        Dp d{};
        const uint32_t e = static_cast<uint32_t>(v >> 52) & 0x7ff;
        const uint64_t f = v & kFrac52;
        d.sign = static_cast<uint32_t>(v >> 63);
        if (e == 0)
        {
            d.cls = kClassZero;
            return d;
        }
        if (e == 0x7ff)
        {
            d.exp = 0x3ff;
            if (f == 0)
            {
                d.frac = 0x1000000000000000ull;
                d.cls = kClassInfinity;
            }
            else
            {
                d.cls = (v & 0x0008000000000000ull) ? kClassQNaN : kClassSNaN;
                d.frac = f;
            }
            return d;
        }
        d.frac = (f << 8) | 0x1000000000000000ull;
        d.exp = static_cast<int32_t>(e) - 0x3ff;
        d.cls = kClassNumber;
        return d;
    }

    // pack_f: float; the fraction is cut (>> 7). The result goes to f0.
    float packF(const Sp &p)
    {
        uint32_t e = 0;
        uint32_t frac = 0;
        if (p.cls != kClassZero && p.frac != 0)
        {
            if (p.exp < -0x7e)
            {
                frac = 0;
            }
            else if (p.exp < 0x81)
            {
                e = static_cast<uint32_t>(p.exp + 0x7f);
                if (p.exp != 0x80 || static_cast<int32_t>(p.frac) >= 0)
                    frac = p.frac >> 7;
                else
                    e = 0xff;
            }
            else
            {
                e = 0xff;
            }
        }
        const uint32_t bits = (frac & 0x7fffffu) | ((e & 0xffu) << 23) | (p.sign << 31);
        return ::ga2::floatFromBits(bits);
    }

    Sp unpackF(float f)
    {
        const uint32_t u = ::ga2::bitsOfFloat(f);
        Sp s{};
        const uint32_t e = (u >> 23) & 0xffu;
        s.sign = u >> 31;
        if (e == 0)
        {
            s.cls = kClassZero;
            return s;
        }
        s.exp = static_cast<int32_t>(e) - 0x7f;
        s.cls = kClassNumber;
        s.frac = ((u & 0x7fffffu) << 7) | 0x40000000u;
        return s;
    }

    // The library's constant NaN part (read from the program's data: class, sign, fraction).
    Dp theNan() { return loadDp(gptr<void>(kData_FpNan)); }

    enum class Which
    {
        A,
        B,
        Tmp,
        ZeroCopy, // tmp is a copy of a (both zero) with the sign and-ed
        Nan
    };

    // _fpadd_parts: a + b of two unpacked numbers; says which of the four structures holds the result.
    Which addParts(const Dp &a, const Dp &b, Dp &tmp)
    {
        if (a.cls < 2)
            return Which::A;
        if (b.cls < 2)
            return Which::B;
        if (a.cls == kClassInfinity)
        {
            if (b.cls == kClassInfinity && a.sign != b.sign)
                return Which::Nan;
            return Which::A;
        }
        if (b.cls == kClassInfinity)
            return Which::B;
        if (b.cls == kClassZero)
        {
            if (a.cls != kClassZero)
                return Which::A;
            tmp = a;
            tmp.sign = a.sign & b.sign;
            return Which::ZeroCopy;
        }
        if (a.cls == kClassZero)
            return Which::B;

        uint32_t aExp = static_cast<uint32_t>(a.exp);
        uint32_t bExp = static_cast<uint32_t>(b.exp);
        uint64_t aFrac = a.frac;
        uint64_t bFrac = b.frac;
        int32_t diff = static_cast<int32_t>(aExp - bExp);
        if (diff < 0)
            diff = -diff;
        if (diff < 0x40)
        {
            bool aLess = static_cast<int32_t>(aExp) < static_cast<int32_t>(bExp);
            if (static_cast<int32_t>(bExp) < static_cast<int32_t>(aExp))
            {
                int32_t n = static_cast<int32_t>(aExp - bExp);
                do
                {
                    n = n - 1;
                    bFrac = (bFrac & 1) | (bFrac >> 1);
                } while (n != 0);
                aLess = false;
                bExp = aExp;
            }
            if (aLess)
            {
                do
                {
                    aExp = aExp + 1;
                    aFrac = (aFrac & 1) | (aFrac >> 1);
                } while (static_cast<int32_t>(aExp) < static_cast<int32_t>(bExp));
            }
        }
        else if (static_cast<int32_t>(bExp) < static_cast<int32_t>(aExp))
        {
            bFrac = 0;
        }
        else
        {
            aFrac = 0;
            aExp = bExp;
        }
        const uint32_t aSign = a.sign;
        uint64_t frac;
        if (aSign == b.sign)
        {
            frac = aFrac + bFrac;
            tmp.sign = aSign;
            tmp.exp = static_cast<int32_t>(aExp);
            tmp.frac = frac;
        }
        else
        {
            int64_t d = static_cast<int64_t>(bFrac - aFrac);
            if (aSign == 0)
                d = static_cast<int64_t>(aFrac - bFrac);
            if (d < 0)
            {
                tmp.sign = 1;
                tmp.exp = static_cast<int32_t>(aExp);
                tmp.frac = static_cast<uint64_t>(-d);
            }
            else
            {
                tmp.exp = static_cast<int32_t>(aExp);
                tmp.frac = static_cast<uint64_t>(d);
                tmp.sign = 0;
            }
            frac = tmp.frac;
            while (frac - 1 < 0x0fffffffffffffffull)
            {
                frac = frac * 2;
                tmp.exp = tmp.exp - 1;
                tmp.frac = frac;
            }
        }
        tmp.cls = kClassNumber;
        if (frac > 0x1fffffffffffffffull)
        {
            tmp.frac = (frac & 1) | (frac >> 1);
            tmp.exp = tmp.exp + 1;
        }
        return Which::Tmp;
    }

    uint64_t packWhich(Which w, const Dp &a, const Dp &b, const Dp &tmp)
    {
        switch (w)
        {
        case Which::A: return packD(a);
        case Which::B: return packD(b);
        case Which::Tmp:
        case Which::ZeroCopy: return packD(tmp);
        default: return packD(theNan());
        }
    }

    uint64_t addDouble(uint64_t x, uint64_t y, bool negateY)
    {
        const Dp a = unpackD(x);
        Dp b = unpackD(y);
        if (negateY)
            b.sign = b.sign ^ 1u;
        Dp tmp{};
        const Which w = addParts(a, b, tmp);
        return packWhich(w, a, b, tmp);
    }

    // fpcmp_parts: -1, 0, 1; 1 when either is a NaN.
    int32_t cmpParts(const Dp &a, const Dp &b)
    {
        uint32_t aSign;
        if (a.cls < 2 || b.cls < 2)
            return 1;
        if (a.cls == kClassInfinity)
        {
            if (b.cls == kClassInfinity)
                return static_cast<int32_t>(b.sign - a.sign);
            aSign = a.sign;
        }
        else
        {
            if (b.cls == kClassInfinity)
                return b.sign == 0 ? -1 : 1;
            if (a.cls == kClassZero)
            {
                if (b.cls == kClassZero)
                    return 0;
                return b.sign != 0 ? 1 : -1;
            }
            if (b.cls == kClassZero)
            {
                aSign = a.sign;
            }
            else
            {
                aSign = a.sign;
                if (aSign == b.sign)
                {
                    if (a.exp <= b.exp)
                    {
                        if (b.exp <= a.exp)
                        {
                            if (b.frac < a.frac)
                                return aSign == 0 ? 1 : -1;
                            if (b.frac <= a.frac)
                                return 0;
                        }
                        return aSign == 0 ? -1 : 1;
                    }
                }
                return aSign == 0 ? 1 : -1;
            }
        }
        return aSign == 0 ? 1 : -1;
    }
}

// ------------------------------------------------------------------------------------------------ pack / unpack

// orig zettai 0x00264398, mugen-1 0x0027ffa0, mugen-2 0x00265e48, eigou-1 0x0028cd20, eigou-2 0x00281010; cluster 5604
// pack_d: the unpacked double at p (32 bytes) as the 64-bit IEEE pattern.
uint64_t Libgcc_pack_d(gptr<void> p)
{
    return packD(loadDp(p));
}

// orig zettai 0x00264470, mugen-1 0x00280078, mugen-2 0x00265f20, eigou-1 0x0028cdf8, eigou-2 0x002810e8; cluster 5605
// unpack_d: *src (a 64-bit double in memory) into the structure at out. Writes the sign and class, and for anything but
// zero the exponent and fraction (a zero leaves them untouched).
void Libgcc_unpack_d(gptr<const uint64_t> src, gptr<void> out)
{
    const Dp d = unpackD(*src);
    field<uint32_t>(out, 4) = d.sign;
    if (d.cls == kClassZero)
    {
        field<uint32_t>(out, 0) = kClassZero;
        return;
    }
    field<int32_t>(out, 8) = d.exp;
    field<uint64_t>(out, 0x10) = d.frac;
    field<uint32_t>(out, 0) = d.cls;
}

// orig zettai 0x00264308, mugen-1 0x0027ff10, mugen-2 0x00265db8, eigou-1 0x0028cc90, eigou-2 0x00280f80; cluster 5602
// unpack_f: *src (a float in memory) into the float structure at out: sign, class; for a non-zero value also exponent and
// fraction (+0x0c). Denormals read as zero; no infinity or NaN class (the EE float has neither).
void Libgcc_unpack_f(gptr<const uint32_t> src, gptr<void> out)
{
    const Sp s = unpackF(::ga2::floatFromBits(*src));
    field<uint32_t>(out, 4) = s.sign;
    if (s.cls == kClassZero)
    {
        field<uint32_t>(out, 0) = kClassZero;
        return;
    }
    field<int32_t>(out, 8) = s.exp;
    field<uint32_t>(out, 0) = s.cls;
    field<uint32_t>(out, 0xc) = s.frac;
}

// orig zettai 0x00265208, mugen-1 0x00280e10, mugen-2 0x00266cb8, eigou-1 0x0028db90, eigou-2 0x00281e80; cluster 5614
// pack_f: the unpacked float at p as a float (in f0).
float Libgcc_pack_f(gptr<void> p)
{
    return packF(loadSp(p));
}

// orig zettai 0x00264368, mugen-1 0x0027ff70, mugen-2 0x00265e18, eigou-1 0x0028ccf0, eigou-2 0x00280fe0; cluster 5603
// pack_f of a structure built from the four arguments (class, sign, exponent, fraction).
float Libgcc_pack_f_parts(uint32_t cls, uint32_t sign, int32_t exp, uint32_t frac)
{
    return packF(Sp{cls, sign, exp, frac});
}

// orig zettai 0x00261878, mugen-1 0x0027d480, mugen-2 0x00263328, eigou-1 0x0028a200, eigou-2 0x0027e4f0; cluster 5550
// pack_d of a structure built from the four arguments (class, sign, exponent, 64-bit fraction).
uint64_t Libgcc_pack_d_parts(uint32_t cls, uint32_t sign, int32_t exp, uint64_t frac)
{
    return packD(Dp{cls, sign, exp, frac});
}

// ------------------------------------------------------------------------------------------------ conversions

// orig zettai 0x00261048, mugen-1 0x0027cbb0, mugen-2 0x00262af8, eigou-1 0x00289930, eigou-2 0x0027dc20; cluster 5541
// __extendsfdf2: float to double (the fraction moves up by 30 bits; exact).
uint64_t Libgcc_extendsfdf2(float a)
{
    const Sp s = unpackF(a);
    return packD(Dp{s.cls, s.sign, s.exp, static_cast<uint64_t>(s.frac) << 30});
}

// orig zettai 0x002618a8, mugen-1 0x0027d4b0, mugen-2 0x00263358, eigou-1 0x0028a230, eigou-2 0x0027e520; cluster 5551
// __truncdfsf2: double to float, cutting the fraction (the bits below the float's keep a sticky bit); result in f0.
float Libgcc_truncdfsf2(uint64_t a)
{
    const Dp d = unpackD(a);
    const uint64_t hi = static_cast<uint64_t>(static_cast<int64_t>(d.frac << 2) >> 32);
    uint64_t f = hi | 1;
    if ((d.frac & 0x3fffffffull) == 0)
        f = hi;
    return packF(Sp{d.cls, d.sign, d.exp, static_cast<uint32_t>(f)});
}

// orig zettai 0x002617c0, mugen-1 0x0027d328, mugen-2 0x00263270, eigou-1 0x0028a0a8, eigou-2 0x0027e398; cluster 5548
// __floatsidf: int to double. The argument is the whole register: zero (any other value with the sign taken from bit 31
// of the low word, negated as a 32-bit value; INT_MIN gives -2^31 directly).
uint64_t Libgcc_floatsidf(uint64_t a0)
{
    Dp d{};
    d.cls = kClassNumber;
    d.sign = static_cast<uint32_t>(a0) >> 31;
    if (a0 == 0)
    {
        d.cls = kClassZero;
        return packD(d);
    }
    d.exp = 0x3c;
    uint64_t frac;
    if (d.sign != 0)
    {
        if (a0 == 0xffffffff80000000ull)
            return 0xc1e0000000000000ull;
        frac = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0u - static_cast<uint32_t>(a0))));
    }
    else
    {
        frac = a0;
    }
    while (frac <= 0x0fffffffffffffffull)
    {
        frac = frac << 1;
        d.exp = d.exp - 1;
    }
    d.frac = frac;
    return packD(d);
}

// orig zettai 0x0025fa98, mugen-1 0x0027b600, mugen-2 0x00261548, eigou-1 0x00288380, eigou-2 0x0027c670; cluster 5509
// __floatdisf: signed 64-bit integer to float through the double routines (the signed high half times 2^32 plus the low
// half, corrected by 2^32 when its 32-bit value is negative); bit 11 is or-ed in as a sticky bit when the magnitude is
// 2^53 or more and the low 11 bits are not zero. Result in f0.
float Libgcc_floatdisf(uint64_t x)
{
    if (0x3ffffffffffffeull < x + 0x1fffffffffffffull && (x & 0x7ffu) != 0)
        x = x | 0x800u;
    const uint64_t k65536 = 0x40f0000000000000ull; // 2^16
    uint64_t hi = Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(x) >> 32));
    hi = Libgcc_muldf3(hi, k65536);
    hi = Libgcc_muldf3(hi, k65536);
    const int64_t lo32 = static_cast<int64_t>(static_cast<int32_t>(x & 0xffffffffull));
    uint64_t lo = Libgcc_floatsidf(static_cast<uint64_t>(lo32));
    if (lo32 < 0)
        lo = Libgcc_adddf3(lo, 0x41f0000000000000ull); // 2^32
    const uint64_t sum = Libgcc_adddf3(hi, lo);
    return Libgcc_truncdfsf2(sum);
}

// ------------------------------------------------------------------------------------------------ arithmetic

// orig zettai 0x002612e8, mugen-1 0x0027ce50, mugen-2 0x00262d98, eigou-1 0x00289bd0, eigou-2 0x0027dec0; cluster 5543
// __adddf3.
uint64_t Libgcc_adddf3(uint64_t a, uint64_t b)
{
    return addDouble(a, b, false);
}

// orig zettai 0x00261340, mugen-1 0x0027cea8, mugen-2 0x00262df0, eigou-1 0x00289c28, eigou-2 0x0027df18; cluster 5544
// __subdf3: a + (-b), the sign of the unpacked b flipped.
uint64_t Libgcc_subdf3(uint64_t a, uint64_t b)
{
    return addDouble(a, b, true);
}

// orig zettai 0x002613a8, mugen-1 0x0027cf10, mugen-2 0x00262e58, eigou-1 0x00289c90, eigou-2 0x0027df80; cluster 5545
// __muldf3: a NaN operand wins (with the sign of a != b), infinity times zero is the library's NaN, otherwise the 64 x 64 bit
// product of the fractions (four 32 x 32 products through the compiler runtime's multiply), normalised.
uint64_t Libgcc_muldf3(uint64_t x, uint64_t y)
{
    Dp a = unpackD(x);
    Dp b = unpackD(y);
    if (a.cls < 2)
    {
        a.sign = (a.sign != b.sign) ? 1u : 0u;
        return packD(a);
    }
    if (b.cls >= 2)
    {
        if (a.cls == kClassInfinity)
        {
            if (b.cls == kClassZero)
                return packD(theNan());
            a.sign = (a.sign != b.sign) ? 1u : 0u;
            return packD(a);
        }
        if (b.cls == kClassInfinity)
        {
            if (a.cls == kClassZero)
                return packD(theNan());
        }
        else
        {
            if (a.cls == kClassZero)
            {
                a.sign = (a.sign != b.sign) ? 1u : 0u;
                return packD(a);
            }
            if (b.cls != kClassZero)
            {
                // the 128-bit product of the fractions from four 32 x 32 products: high half in prod.frac, low half in low
                const uint64_t aLo = a.frac & 0xffffffffull, aHi = a.frac >> 32;
                const uint64_t bLo = b.frac & 0xffffffffull, bHi = b.frac >> 32;
                const uint64_t p0 = Libc_muldi3(bLo, aLo);
                const uint64_t p1 = Libc_muldi3(bHi, aLo);
                const uint64_t p2 = Libc_muldi3(bLo, aHi);
                const uint64_t mid = p1 + p2;
                const uint64_t p3 = Libc_muldi3(bHi, aHi);
                uint64_t low = p0 + (mid << 32);
                Dp prod{};
                prod.frac = (static_cast<uint64_t>(mid < p1) << 32) + static_cast<uint64_t>(low < p0) + (mid >> 32) + p3;
                prod.exp = a.exp + b.exp + 4;
                prod.sign = (a.sign != b.sign) ? 1u : 0u;
                while (prod.frac > 0x1fffffffffffffffull)
                {
                    const uint64_t bit = prod.frac & 1;
                    prod.frac = prod.frac >> 1;
                    prod.exp = prod.exp + 1;
                    if (bit != 0)
                        low = (low >> 1) | 0x8000000000000000ull;
                }
                while (prod.frac < 0x1000000000000000ull)
                {
                    prod.frac = prod.frac << 1;
                    prod.exp = prod.exp - 1;
                    if ((low & 0x8000000000000000ull) != 0)
                        prod.frac = prod.frac | 1;
                    low = low << 1;
                }
                prod.cls = kClassNumber;
                return packD(prod);
            }
        }
    }
    // b is a NaN, or an infinity times a number, or a number times zero: the result is b with the sign xor
    b.sign = (a.sign != b.sign) ? 1u : 0u;
    return packD(b);
}

// orig zettai 0x00261630, mugen-1 0x0027d198, mugen-2 0x002630e0, eigou-1 0x00289f18, eigou-2 0x0027e208; cluster 5546
// __divdf3: restoring division of the fractions (one quotient bit per step from bit 60 down); a NaN operand wins, x/x of
// two zeros or two infinities is the library's NaN, infinity or zero dividend keeps its class, a zero divisor gives
// infinity, an infinite divisor zero.
uint64_t Libgcc_divdf3(uint64_t x, uint64_t y)
{
    Dp a = unpackD(x);
    Dp b = unpackD(y);
    if (a.cls < 2)
        return packD(a);
    if (b.cls < 2)
        return packD(b);
    a.sign = a.sign ^ b.sign;
    if (a.cls == kClassInfinity || a.cls == kClassZero)
    {
        if (a.cls == b.cls)
            return packD(theNan());
        return packD(a);
    }
    if (b.cls == kClassInfinity)
    {
        a.frac = 0;
        a.exp = 0;
        return packD(a);
    }
    if (b.cls == kClassZero)
    {
        a.cls = kClassInfinity;
        return packD(a);
    }
    a.exp = a.exp - b.exp;
    bool lessThan = false;
    if (a.frac < b.frac)
    {
        a.exp = a.exp - 1;
        a.frac = a.frac << 1;
        lessThan = a.frac < b.frac;
    }
    uint64_t bit = 0x1000000000000000ull;
    uint64_t quotient = 0;
    uint64_t rem = a.frac;
    do
    {
        uint64_t next = rem << 1;
        if (!lessThan)
        {
            quotient = quotient | bit;
            next = (rem - b.frac) * 2;
        }
        bit = bit >> 1;
        lessThan = next < b.frac;
        rem = next;
        a.frac = quotient;
    } while (bit != 0);
    return packD(a);
}

// orig zettai 0x00261770, mugen-1 0x0027d2d8, mugen-2 0x00263220, eigou-1 0x0028a058, eigou-2 0x0027e348; cluster 5547
// __cmpdf2 family: the three-way compare of two doubles (-1, 0, 1; 1 when either is a NaN).
int32_t Libgcc_cmpdf2(uint64_t a, uint64_t b)
{
    return cmpParts(unpackD(a), unpackD(b));
}

// orig zettai 0x00264530, mugen-1 0x00280138, mugen-2 0x00265fe0, eigou-1 0x0028ceb8, eigou-2 0x002811a8; cluster 5606
// fpcmp_parts: the compare of two unpacked doubles (structures in memory).
int32_t Libgcc_fpcmp_parts(gptr<void> a, gptr<void> b)
{
    return cmpParts(loadDp(a), loadDp(b));
}

// orig zettai 0x00261088, mugen-1 0x0027cbf0, mugen-2 0x00262b38, eigou-1 0x00289970, eigou-2 0x0027dc60; cluster 5542
// _fpadd_parts: the sum of two unpacked doubles; returns the structure that holds the result: a, b, tmp (written here) or
// the library's constant NaN.
gptr<void> Libgcc_fpadd_parts(gptr<void> a, gptr<void> b, gptr<void> tmp)
{
    const Dp da = loadDp(a);
    const Dp db = loadDp(b);
    Dp t{};
    const Which w = addParts(da, db, t);
    switch (w)
    {
    case Which::A: return a;
    case Which::B: return b;
    case Which::Nan: return gptr<void>(kData_FpNan);
    case Which::ZeroCopy:
        // both zero: the structure is copied (three 8-byte words), then the sign is the and of both
        field<uint64_t>(tmp, 0) = field<uint64_t>(a, 0);
        field<uint64_t>(tmp, 8) = field<uint64_t>(a, 8);
        field<uint64_t>(tmp, 0x10) = field<uint64_t>(a, 0x10);
        field<uint32_t>(tmp, 4) = t.sign;
        return tmp;
    default: break;
    }
    field<uint32_t>(tmp, 4) = t.sign;
    field<int32_t>(tmp, 8) = t.exp;
    field<uint64_t>(tmp, 0x10) = t.frac;
    field<uint32_t>(tmp, 0) = t.cls;
    return tmp;
}
GA2_END_DISC_NS
