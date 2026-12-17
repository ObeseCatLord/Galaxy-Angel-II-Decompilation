// t46: the float exponential of the program's math library (newlib / fdlibm e_expf.c, SDK symbol database match
// __ieee754_expf). Present on mugen-1, eigou-1 and eigou-2 only. The float constants are written as the bit patterns the
// original loads (lui/ori + mtc1) so no decimal rounding can differ; the float operations keep the listing's order.
#include "ga2gen.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t46.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::bitsOfFloat;
    using ::ga2::floatFromBits;

    constexpr float F(uint32_t bits) { return std::bit_cast<float>(bits); }
}

// orig mugen-1 0x002782c8, eigou-1 0x00285048, eigou-2 0x00279338; cluster C05490
// expf(x) = 2^k * exp(r), as fdlibm: x above 0x42b2d4fc (as a signed bit pattern, so also +infinity and NaN) gives the
// stored overflow value, a negative x below -103.97 (|x| bits above 0x42aeac50) gives 0. Otherwise x is reduced by k ln2:
//  - |x| above 0.5 ln2 and below 1.5 ln2: k = 1 - 2 * sign, with the sign selecting the tables' ln2 high/low pair;
//  - above that: k = (int)(x * 1/ln2 + 0.5 or -0.5 by sign), reduced with the first table entries (the positive pair);
//  - |x| up to 0.5 ln2: k = 0 and x unchanged, except for |x| below 2^-28 where 1 + x is returned (the "inexact" test
//    huge + x > 1 is done as a float add).
// Then c = x - x^2 * P(x^2) with the five coefficients P1..P5; k = 0 gives 1 - ((x*c / (c - 2)) - x), otherwise
// y = 1 - ((lo - x*c / (2 - c)) - hi) and 2^k is patched into the exponent of y (k below -125 patches k + 100 and scales
// by 2^-100 instead, a constant one ulp below 0x0d800000 as in the listing).
float Libc_ieee754_expf(float x)
{
    const int32_t signedBits = static_cast<int32_t>(bitsOfFloat(x));
    const uint32_t sign = static_cast<uint32_t>(signedBits) >> 31;
    const uint32_t magnitude = static_cast<uint32_t>(signedBits) & 0x7fffffffu;
    if (0x42b2d4fc < signedBits)
        return at<float>(kData_Val_ExpfOverflow);
    if (signedBits < 0 && 0x42aeac50u < magnitude)
        return 0.0f;

    int32_t k;
    float hi = 0.0f, lo = 0.0f;
    if (0x3eb17218u < magnitude)
    {
        if (!(0x3f851591u < magnitude))
        {
            const float ln2Hi = at<float>(kData_Tbl_ExpfLn2Hi + 4u * sign);
            lo = at<float>(kData_Tbl_ExpfLn2Lo + 4u * sign);
            k = 1 - 2 * static_cast<int32_t>(sign);
            hi = x - ln2Hi;
        }
        else
        {
            float scaled = x * F(0x3fb8aa3au); // 1 / ln2
            scaled = scaled + at<float>(kData_Tbl_ExpfHalf + 4u * sign);
            k = ::ga2::cvtWS(scaled);
            const float count = static_cast<float>(k);
            const float ln2Hi = count * at<float>(kData_Tbl_ExpfLn2Hi);
            lo = count * at<float>(kData_Tbl_ExpfLn2Lo);
            hi = x - ln2Hi;
        }
        x = hi - lo;
    }
    else if (0x317fffffu < magnitude)
    {
        k = 0;
    }
    else
    {
        if (1.0f < x + F(0x7149f2c9u)) // 1.0e30f
            return x + 1.0f;
        // UNVERIFIED: unreachable (1e30 + x is above 1 for every x here); the listing would go on with the caller's a2 as k.
        k = 0;
    }

    const float t = x * x;
    float poly = t * F(0x3331bb4bu); // P5
    poly = poly + F(0xb5ddea0eu);    // P4
    poly = t * poly;
    poly = poly + F(0x388ab354u); // P3
    poly = t * poly;
    poly = poly + F(0xbb360b60u); // P2
    poly = t * poly;
    poly = poly + F(0x3e2aaaaau); // P1
    poly = t * poly;
    const float c = x - poly;
    if (k == 0)
    {
        const float quotient = ::ga2::fdivS(x * c, c - 2.0f);
        return 1.0f - (quotient - x);
    }
    const float quotient = ::ga2::fdivS(x * c, 2.0f - c);
    const float y = 1.0f - ((lo - quotient) - hi);
    if (!(k < -0x7d))
        return floatFromBits(bitsOfFloat(y) + (static_cast<uint32_t>(k) << 23));
    const float scaled = floatFromBits(bitsOfFloat(y) + (static_cast<uint32_t>(k + 0x64) << 23));
    return scaled * F(0x0d7fffffu);
}

GA2_END_DISC_NS
#endif
