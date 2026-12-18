// t66: the double precision argument reducer of the program's math library (newlib / fdlibm e_rem_pio2.c, __ieee754_rem_pio2;
// mugen-1, eigou-1 and eigou-2 only). Doubles travel as 64 bit integers (soft float): every operation goes through the libgcc
// routines in the order of the listing. The constants are the doubles at the listing's data addresses (the original has a
// separate copy for the positive and the negative argument arm, so they are read from their own addresses).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t66.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    constexpr uint64_t kTwo24 = 0x4170000000000000ull; // 2^24 (0x82E0 << 47)
    constexpr uint64_t kHalf = 0x3fe0000000000000ull;  // 0.5 (0xFF80 << 46)

    uint64_t dbl(uint32_t address) { return at<uint64_t>(address); }
    // (double)v: the argument register holds the sign-extended word
    uint64_t toDouble(int32_t v) { return Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(v))); }
    // the biased exponent field of a double (dsrl32 20; andi 0x7ff)
    int32_t exponentOf(uint64_t bits) { return static_cast<int32_t>((bits >> 52) & 0x7ffu); }
}

// orig mugen-1 0x00277708, eigou-1 0x00284488, eigou-2 0x00278778; cluster C05487
// __ieee754_rem_pio2 (SDK symbol database match: __ieee754_rem_pio2; fdlibm e_rem_pio2.c): reduces the double x (bits in a0)
// modulo pi/2 into y[0] + y[1] and returns the quadrant n (negated for a negative x). With the high word hx and ix = hx & 0x7fffffff:
// |x| <= pi/4 (ix <= 0x3fe921fb): y = {x, 0}, 0. |x| <= 3pi/4 (ix <= 0x4002d97b): one or two pi/2 steps, n = +-1 (the pieces
// differ for ix == 0x3ff921fb). |x| < 2^20 pi/2 (ix <= 0x413921fb): n = (int)(|x| * invpio2 + 0.5), r = |x| - fn * pio2_1 and the
// refinements while the cancelled exponent difference exceeds 16 and then 49 (the table npio2_hw[n-1] decides for n < 32 whether
// the first step is exact). Larger finite x: the exponent e0 = (ix >> 20) - 0x416 scales x into three 24 bit chunks (the
// original's own tx[3], at sp + 0), the trailing zero chunks are dropped (nx) and C05495 (__kernel_rem_pio2, precision 2) does the
// rest; infinities and NaNs give x - x in both y words and 0. A negative x negates y with S(0.0, y) (a subtraction from a zero:
// +0.0 stays +0.0). The exponent scan of tx reads below the frame when all three chunks are zero (UNVERIFIED: no argument does).
int32_t Libc_ieee754_rem_pio2(uint64_t x, gptr<uint64_t> y)
{
    // The original's frame (0x70 bytes, tx at sp + 0): Libgcc_dptoli and C05495 build their frames below the live sp.
    ::ga2::GuestFrame frame(0x70u);
    const int32_t hx = static_cast<int32_t>(x >> 32); // dsra32: the high word, sign extended
    const uint32_t ix = static_cast<uint32_t>(hx) & 0x7fffffffu;
    if (!(0x3fe921fbu < ix))
    {
        y[0] = x;
        y[1] = 0u;
        return 0;
    }
    if (!(0x4002d97bu < ix))
    {
        if (hx > 0)
        {
            uint64_t z = Libgcc_subdf3(x, dbl(kData_Dbl_C05487_00));
            uint64_t tail;
            if (ix == 0x3ff921fbu)
            {
                z = Libgcc_subdf3(z, dbl(kData_Dbl_C05487_02));
                tail = dbl(kData_Dbl_C05487_03);
            }
            else
                tail = dbl(kData_Dbl_C05487_01);
            const uint64_t y0 = Libgcc_subdf3(z, tail);
            y[0] = y0;
            const uint64_t d = Libgcc_subdf3(z, y0);
            y[1] = Libgcc_subdf3(d, tail);
            return 1;
        }
        uint64_t z = Libgcc_adddf3(x, dbl(kData_Dbl_C05487_04));
        uint64_t tail;
        if (ix == 0x3ff921fbu)
        {
            z = Libgcc_adddf3(z, dbl(kData_Dbl_C05487_06));
            tail = dbl(kData_Dbl_C05487_07);
        }
        else
            tail = dbl(kData_Dbl_C05487_05);
        const uint64_t y0 = Libgcc_adddf3(z, tail);
        y[0] = y0;
        const uint64_t d = Libgcc_subdf3(z, y0);
        y[1] = Libgcc_adddf3(d, tail);
        return -1;
    }
    const int32_t e = static_cast<int32_t>(ix >> 20);
    if (0x413921fbu < ix)
    {
        if (0x7fefffffu < ix)
        {
            // x - x (a0 and a1 both still hold x)
            const uint64_t v = Libgcc_subdf3(x, x);
            y[0] = v;
            y[1] = v;
            return 0;
        }
        const int32_t e0 = e - 0x416;
        // the low word of x and the high word ix - (e0 << 20): x scaled by 2^-e0, positive
        const uint32_t low = static_cast<uint32_t>(x);
        const uint32_t high = ix - (static_cast<uint32_t>(e0) << 20);
        uint64_t z = static_cast<uint64_t>(low) | (static_cast<uint64_t>(high) << 32);
        const uint32_t tx = frame.addr();
        for (int32_t i = 0; i < 2; ++i)
        {
            const uint64_t piece = toDouble(Libgcc_dptoli(z));
            at<uint64_t>(tx + 8u * static_cast<uint32_t>(i)) = piece;
            z = Libgcc_muldf3(Libgcc_subdf3(z, piece), kTwo24);
        }
        at<uint64_t>(tx + 0x10u) = z;
        int32_t nx = 3;
        uint32_t scan = tx + 0x10u;
        for (;;)
        {
            const uint64_t chunk = at<uint64_t>(scan);
            scan -= 8u;
            if (Libgcc_cmpdf2(chunk, 0u) != 0)
                break;
            --nx;
        }
        const int32_t n = Libc_kernel_rem_pio2(gptr<uint64_t>(tx), y, e0, nx, 2, gptr<int32_t>(kData_Tbl_Ipio2_C05487));
        if (hx >= 0)
            return n;
        const uint64_t y0 = y[0];
        const uint64_t negated0 = Libgcc_subdf3(0u, y0);
        const uint64_t y1 = y[1];
        y[0] = negated0;
        y[1] = Libgcc_subdf3(0u, y1);
        return static_cast<int32_t>(0u - static_cast<uint32_t>(n));
    }
    // 3pi/4 < |x| < 2^20 pi/2
    const uint64_t t = Common_C05501(x);
    const uint64_t scaled = Libgcc_muldf3(t, dbl(kData_Dbl_C05487_08));
    const int32_t n = Libgcc_dptoli(Libgcc_adddf3(scaled, kHalf));
    const uint64_t fn = toDouble(n);
    uint64_t r = Libgcc_subdf3(t, Libgcc_muldf3(fn, dbl(kData_Dbl_C05487_09)));
    uint64_t w = Libgcc_muldf3(fn, dbl(kData_Dbl_C05487_10));
    bool refine = true;
    if (n < 0x20 && static_cast<int32_t>(ix) != at<int32_t>(kData_Tbl_Npio2Hw_C05487 + (static_cast<uint32_t>(n) << 2) - 4u))
        refine = false;
    if (refine)
    {
        const int32_t j = e; // sra s7, s0, 20
        uint64_t y0 = Libgcc_subdf3(r, w);
        y[0] = y0;
        const int32_t i1 = j - exponentOf(y0);
        if (!(i1 < 0x11))
        {
            uint64_t t1 = r;
            w = Libgcc_muldf3(fn, dbl(kData_Dbl_C05487_11));
            r = Libgcc_subdf3(t1, w);
            const uint64_t wt = Libgcc_muldf3(fn, dbl(kData_Dbl_C05487_12));
            w = Libgcc_subdf3(wt, Libgcc_subdf3(Libgcc_subdf3(t1, r), w));
            y0 = Libgcc_subdf3(r, w);
            y[0] = y0;
            const int32_t i2 = j - exponentOf(y0);
            if (!(i2 < 0x32))
            {
                t1 = r;
                w = Libgcc_muldf3(fn, dbl(kData_Dbl_C05487_13));
                r = Libgcc_subdf3(t1, w);
                const uint64_t wt2 = Libgcc_muldf3(fn, dbl(kData_Dbl_C05487_14));
                w = Libgcc_subdf3(wt2, Libgcc_subdf3(Libgcc_subdf3(t1, r), w));
                y[0] = Libgcc_subdf3(r, w);
            }
        }
    }
    else
        y[0] = Libgcc_subdf3(r, w);
    const uint64_t y0 = y[0];
    const uint64_t y1 = Libgcc_subdf3(Libgcc_subdf3(r, y0), w);
    y[1] = y1;
    if (hx >= 0)
        return n;
    const uint64_t negated0 = Libgcc_subdf3(0u, y0);
    y[0] = negated0;
    y[1] = Libgcc_subdf3(0u, y1);
    return static_cast<int32_t>(0u - static_cast<uint32_t>(n));
}
#endif
GA2_END_DISC_NS
