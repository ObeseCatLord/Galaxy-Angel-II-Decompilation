// The small float routines and the three kernels of the program's math library (N5, group a): newlib's s_floor.c,
// s_scalbn.c, s_copysign.c (float versions) and k_sin.c, k_cos.c, k_tan.c (fdlibm float kernels). The float constants
// are written as the bit patterns the original loads (lui/ori + mtc1), so no decimal rounding can differ; the order of
// the float operations is the listing's.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_a.h"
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

    constexpr float kHuge = F(0x7149f2c9u);  // 1.0e30f
    constexpr float kTiny = F(0x0da2425fu);  // 1.0e-30f

    // T[i] of the tan kernel (table in .rodata, 13 floats)
    float tanT(uint32_t i) { return at<float>(kData_TanT + 4u * i); }
}

// orig zettai 0x0025f9e0, mugen-1 0x0027b548, mugen-2 0x00261490, eigou-1 0x002882c8, eigou-2 0x0027c5b8; cluster 5507
// copysignf(x, y): the magnitude of x with the sign of y (bit operation, goes through memory in the original).
float Libc_copysignf(float x, float y)
{
    const uint32_t xb = bitsOfFloat(x);
    const uint32_t yb = bitsOfFloat(y);
    return floatFromBits((xb & 0x7fffffffu) | (yb & 0x80000000u));
}

// orig zettai 0x0025f840, mugen-1 0x0027b360, mugen-2 0x002612f0, eigou-1 0x002880e0, eigou-2 0x0027c3d0; cluster 5504
// floorf (SDK symbol database match: floorf): newlib s_floor.c on the bit pattern. |x| of 2^23 and more (and NaN, which
// has exponent 0x80) is returned unchanged; below 1 the result is +0, -1 or (for a negative number whose bits are at most
// 0x7fffff, i.e. -0 and denormals) x itself; otherwise the fraction bits are masked off (negative: after adding the
// rounding bit). The "inexact" tests `huge + x > 0` are done with the float add as the original does.
float Libc_floorf(float x)
{
    int32_t i0 = static_cast<int32_t>(bitsOfFloat(x));
    const int32_t ix = i0 & 0x7fffffff;
    const int32_t j0 = (ix >> 23) - 0x7f;
    if (j0 >= 0x17)
        return x;
    if (j0 < 0)
    {
        if (0.0f < x + kHuge)
        {
            if (i0 >= 0)
                i0 = 0;
            else if (static_cast<uint32_t>(ix) > 0x7fffffu)
                i0 = static_cast<int32_t>(0xbf800000u);
        }
    }
    else
    {
        const int32_t mask = 0x7fffff >> j0;
        if ((i0 & mask) == 0)
            return x;
        if (0.0f < x + kHuge)
        {
            if (i0 < 0)
                i0 = static_cast<int32_t>(static_cast<uint32_t>(i0) + static_cast<uint32_t>(0x800000 >> j0));
            i0 &= ~mask;
        }
    }
    return floatFromBits(static_cast<uint32_t>(i0));
}

// orig zettai 0x0025f918, mugen-1 0x0027b438, mugen-2 0x002613c8, eigou-1 0x002881b8, eigou-2 0x0027c4a8; cluster 5505
// scalbnf-like (no SDK name; the shape is newlib s_scalbn.c without its subnormal handling): x * 2^n by adding n to the
// exponent field. A zero/denormal x (bits <= 0x7fffff) is returned unchanged; k = exponent + n in 1..255 is patched into
// the exponent; k >= 256 or (k <= 0 and n > 50000) overflows to copysignf(1e30, x) * 1e30, k <= 0 otherwise underflows
// to copysignf(1e-30, x) * 1e-30. (Infinity/NaN with n = 0 take the k = 255 patch path and come back unchanged.)
float Libc_scalbnf(float x, int32_t n)
{
    const uint32_t xbits = bitsOfFloat(x);
    const int32_t mag = static_cast<int32_t>(xbits & 0x7fffffffu);
    const int32_t k = (mag >> 23) + n;
    if (!(0x7fffff < mag))
        return x;
    float scale;
    if (k < 0x100)
    {
        if (k > 0)
            return floatFromBits((xbits & 0x807fffffu) | (static_cast<uint32_t>(k) << 23));
        scale = (0xc350 < n) ? kHuge : kTiny;
    }
    else
        scale = kHuge;
    return Libc_copysignf(scale, x) * scale;
}

// orig zettai 0x0025eaf8, mugen-1 0x0027a1e0, mugen-2 0x002605a8, eigou-1 0x00286f60, eigou-2 0x0027b250; cluster 5497
// __kernel_cosf (SDK symbol database match: __kernel_cosf): fdlibm cosine kernel on [-pi/4, pi/4], x + y the argument
// (y the tail). |x| below 2^-27 with (int)x == 0 gives 1; |x| < 0.3 uses 1 - (z/2 - (z*r - x*y)); beyond that qx
// (x/4 as an exponent patch, or 0.28125 above 0.78125) is split off.
float Libc_kernel_cosf(float x, float y)
{
    const int32_t ix = static_cast<int32_t>(bitsOfFloat(x) & 0x7fffffffu);
    const int32_t asInt = ::ga2::cvtWS(x);
    const bool above = 0x3e999999 < ix; // |x| >= 0.3
    if (!(0x31ffffff < ix))
    {
        if (asInt == 0)
            return 1.0f;
    }
    const float z = x * x;
    float t = z * F(0xad47d74eu); // C6
    t = t + F(0x310f74f5u);       // C5
    t = z * t;
    t = t + F(0xb493f27bu);       // C4
    t = z * t;
    t = t + F(0x37d00d00u);       // C3
    t = z * t;
    t = t + F(0xbab60b60u);       // C2
    t = z * t;
    t = t + F(0x3d2aaaaau);       // C1
    float r = z * t;
    if (!above)
    {
        float zr = z * r;
        const float half = 0.5f;
        const float xy = x * y;
        const float hz = z * half;
        zr = zr - xy;
        const float d = hz - zr;
        return 1.0f - d;
    }
    float qx;
    if (0x3f480000 < ix)
        qx = F(0x3e900000u); // 0.28125
    else
        qx = floatFromBits(static_cast<uint32_t>(ix) - 0x01000000u); // x/4
    const float zr = z * r;
    const float xy = x * y;
    const float hz0 = z * 0.5f;
    const float a = 1.0f - qx;
    const float inner = zr - xy;
    const float hz = hz0 - qx;
    return a - (hz - inner);
}

// orig zettai 0x0025f4b0, mugen-1 0x0027ab98, mugen-2 0x00260f60, eigou-1 0x00287918, eigou-2 0x0027bc08; cluster 5499
// __kernel_sinf (SDK symbol database match: __kernel_sinf): fdlibm sine kernel; iy == 0: y is ignored. |x| below 2^-27
// with (int)x == 0 returns x.
float Libc_kernel_sinf(float x, float y, int32_t iy)
{
    const int32_t ix = static_cast<int32_t>(bitsOfFloat(x) & 0x7fffffffu);
    const int32_t asInt = ::ga2::cvtWS(x);
    if (!(0x31ffffff < ix))
    {
        if (asInt == 0)
            return x;
    }
    const float z = x * x;
    const float v = z * x;
    float t = z * F(0x2f2ec9d2u); // S6
    t = t + F(0xb2d72f34u);       // S5
    t = z * t;
    t = t + F(0x3638ef1au);       // S4
    t = z * t;
    t = t + F(0xb9500d01u);       // S3
    t = z * t;
    const float r = t + F(0x3c088889u); // + S2
    if (iy == 0)
    {
        float u = z * r;
        u = u + F(0xbe2aaaaau); // S1
        u = v * u;
        return x + u;
    }
    const float vr = v * r;
    const float yh = y * 0.5f;
    const float vs1 = v * F(0xbe2aaaaau);
    float u = yh - vr;
    u = z * u;
    u = u - y;
    u = u - vs1;
    return x - u;
}

// orig zettai 0x0025f5b8, mugen-1 0x0027aca0, mugen-2 0x00261068, eigou-1 0x00287a20, eigou-2 0x0027bd10; cluster 5500
// __kernel_tanf (SDK symbol database match: __kernel_tanf): fdlibm tangent kernel on [-pi/4, pi/4]; iy = 1 gives tan,
// iy = -1 gives -1/tan. T[0..12] are the 13 polynomial coefficients in .rodata. |x| below 2^-28 with (int)x == 0: x
// (iy == 1), 1/|x| (x == 0, iy == -1) or -1/x (this program's version has no careful division there). |x| >= 0.6744
// is reduced with pi/4 first. Divisions are the FPU's (a zero divisor gives the largest float).
float Libc_kernel_tanf(float x, float y, int32_t iy)
{
    const int32_t hx = static_cast<int32_t>(bitsOfFloat(x));
    const int32_t ix = hx & 0x7fffffff;
    if (!(0x317fffff < ix))
    {
        if (::ga2::cvtWS(x) == 0)
        {
            if ((ix | (iy + 1)) == 0)
                return ::ga2::fdivS(1.0f, Libc_fabsf(x));
            if (iy == 1)
                return x;
            return ::ga2::fdivS(-1.0f, x);
        }
    }
    const bool big = 0x3f2ca13f < ix; // |x| >= 0.6744
    float z;
    if (!big)
        z = x * x;
    else
    {
        if (hx < 0)
        {
            x = -x;
            y = -y;
        }
        const float zz = F(0x3f490fdau) - x; // pi/4 - x
        const float w0 = F(0x33222167u) - y; // pi/4 tail - y
        y = 0.0f;
        x = zz + w0;
        z = x * x;
    }
    const float w = z * z;
    const float s = z * x;
    const float w12 = w * tanT(12);
    const float w11 = w * tanT(11);
    float e = tanT(10) + w12; // even chain: T10 + w*T12, T8 + w*(..), ...
    float o = tanT(9) + w11;  // odd chain: T9 + w*T11, T7 + w*(..), ...
    const float t0s = tanT(0) * s;
    e = w * e;
    o = w * o;
    e = tanT(8) + e;
    o = tanT(7) + o;
    e = w * e;
    o = w * o;
    e = tanT(6) + e;
    o = tanT(5) + o;
    e = w * e;
    o = w * o;
    e = tanT(4) + e;
    o = tanT(3) + o;
    e = w * e;
    o = w * o;
    e = tanT(2) + e;
    o = tanT(1) + o;
    const float v = z * e;
    float r = o + v;
    r = s * r;
    r = r + y;
    r = z * r;
    r = y + r;
    r = r + t0s;
    const float wsum = x + r;
    if (big)
    {
        const float fiy = static_cast<float>(iy);
        const int32_t sgn = 1 - ((hx >> 30) & 2);
        float q = wsum * wsum;
        const float den = wsum + fiy;
        const float fsgn = static_cast<float>(sgn);
        q = ::ga2::fdivS(q, den);
        q = q - r;
        q = x - q;
        q = q + q;
        q = fiy - q;
        return fsgn * q;
    }
    if (iy == 1)
        return wsum;
    const float zc = floatFromBits(bitsOfFloat(wsum) & 0xfffff000u);
    const float d = zc - x;
    const float a = ::ga2::fdivS(-1.0f, wsum);
    const float vv = r - d;
    const float tc = floatFromBits(bitsOfFloat(a) & 0xfffff000u);
    const float tz = tc * zc;
    const float tv = tc * vv;
    const float sc = tz + 1.0f;
    const float inner = sc + tv;
    const float out = a * inner;
    return tc + out;
}
GA2_END_DISC_NS
