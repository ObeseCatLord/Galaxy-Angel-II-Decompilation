// t153, lib: the single-precision arc cosine of the math library.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kOne = 0x3f800000u;
    constexpr uint32_t kPi = 0x40490fdau;
    constexpr uint32_t kPio2Hi = 0x3fc90fdau;
    constexpr uint32_t kPio2Lo = 0x33a22168u;

    float f(uint32_t bits) { return ::ga2::floatFromBits(bits); }

    // R(z) = p(z) / q(z) of fdlibm, evaluated in the listing's order; the quotient is taken by the caller.
    float numerator(float z)
    {
        float p = z * f(0x3811ef08u) + f(0x3a4f7f04u);
        p = z * p + f(0xbd241146u);
        p = z * p + f(0x3e4e0aa8u);
        p = z * p + f(0xbea6b08fu);
        p = z * p + f(0x3e2aaaaau);
        return z * p;
    }
    float denominator(float z)
    {
        float q = z * f(0x3d9dc62du) + f(0xbf303360u);
        q = z * q + f(0x4001572cu);
        q = z * q + f(0xc019d138u);
        return z * q + f(kOne);
    }
}

// orig zettai 0x0025d890, mugen-1 0x00277cc0, mugen-2 0x0025f340, eigou-1 0x00284a40, eigou-2 0x00278d30; cluster C05488
// __ieee754_acosf (SDK symbol database; fdlibm e_acosf.c): |x| == 1 gives 0 (x positive) or pi; |x| > 1 gives
// (x - x) / (x - x); |x| < 0.5 gives pi/2 for |x| <= 0x23000000, else the series; otherwise the half-angle forms through
// Libc_sqrtf. Constants are the listing's words.
float Libc_ieee754_acosf_C05488(float x)
{
    const int32_t hx = static_cast<int32_t>(::ga2::bitsOfFloat(x));
    const int32_t ix = hx & 0x7fffffff;
    if (ix == 0x3f800000)
        return hx > 0 ? 0.0f : f(kPi);
    if (ix > 0x3f800000)
        return ::ga2::fdivS(x - x, x - x);
    if (ix <= 0x3effffff)
    {
        if (ix <= 0x23000000)
            return f(kPio2Hi);
        const float z = x * x;
        const float r = ::ga2::fdivS(numerator(z), denominator(z));
        return f(kPio2Hi) - (x - (f(kPio2Lo) - x * r));
    }
    if (hx < 0)
    {
        const float z = (x + f(kOne)) * 0.5f;
        const float q = denominator(z);
        const float p = numerator(z);
        const float s = Libc_sqrtf(z);
        const float r = ::ga2::fdivS(p, q);
        const float w = r * s - f(kPio2Lo);
        const float sum = s + w;
        return f(kPi) - (sum + sum);
    }
    const float z = (f(kOne) - x) * 0.5f;
    const float s = Libc_sqrtf(z);
    const float df = f(::ga2::bitsOfFloat(s) & 0xfffff000u);
    const float c = ::ga2::fdivS(z - df * df, s + df);
    const float r = ::ga2::fdivS(numerator(z), denominator(z));
    const float w = r * s + c;
    const float sum = df + w;
    return sum + sum;
}
GA2_END_DISC_NS
