// Wave t154, lib: __ieee754_powf (fdlibm e_powf.c as newlib builds it; SDK symbol database match) in the listing's single
// precision steps.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "ga2/fpu.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t bits154(float f)
    {
        uint32_t b;
        std::memcpy(&b, &f, 4);
        return b;
    }
    float real154(uint32_t b)
    {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    }
    float chop154(float f) { return real154(bits154(f) & 0xFFFFF000u); } // the low 12 bits cleared
}

// orig zettai 0x0025de98, mugen-1 0x00278520, mugen-2 0x0025f948, eigou-1 0x002852a0, eigou-2 0x00279590; cluster C05491
// powf(x, y). Differences from a libm: a zero or denormal y gives 1, the huge-exponent branch works on x - 1 (not |x| - 1),
// and overflow / underflow return the products of the huge / tiny constants.
float Libc_ieee754_powf(float x, float y)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t hx = bits154(x), hy = bits154(y);
    const int32_t ix = static_cast<int32_t>(hx & 0x7FFFFFFFu), iy = static_cast<int32_t>(hy & 0x7FFFFFFFu);
    const bool xNegative = static_cast<int32_t>(hx) < 0, yNegative = static_cast<int32_t>(hy) < 0;
    if (iy <= 0x007FFFFF)
        return 1.0f;
    int32_t yisint = 0;
    if (xNegative)
    {
        if (iy > 0x4B7FFFFF)
            yisint = 2;
        else if (iy > 0x3F7FFFFF)
        {
            const uint32_t shift = static_cast<uint32_t>(0x96 - (iy >> 23)) & 31u;
            const int32_t j = iy >> shift;
            if (static_cast<int32_t>(static_cast<uint32_t>(j) << shift) == iy)
                yisint = 2 - (j & 1);
        }
    }
    if (iy == 0x3F800000)
        return yNegative ? ::ga2::fdivS(1.0f, x) : x;
    if (hy == 0x40000000u)
        return x * x;
    if (hy == 0x3F000000u && !xNegative)
        return Libc_sqrtf(x);
    const float ax = Libc_fabsf(x);
    if (ix <= 0x007FFFFF || ix == 0x3F800000)
    {
        float z = ax;
        if (yNegative)
            z = ::ga2::fdivS(1.0f, z);
        if (xNegative)
        {
            if (((ix - 0x3F800000) | yisint) == 0)
                z = ::ga2::fdivS(z - z, z - z);
            else if (yisint == 1)
                z = -z;
        }
        return z;
    }
    const int32_t xSign = static_cast<int32_t>(hx >> 31);
    if (((xSign - 1) | yisint) == 0)
        return ::ga2::fdivS(x - x, x - x);

    float t1, t2;
    if (iy > 0x4D000000)
    {
        const float huge = ::ga2::load<float>(kData_Flt_Powf_Huge_t154);
        if (ix <= 0x3F7FFFF7)
            return yNegative ? huge : 0.0f;
        if (ix > 0x3F800007)
            return static_cast<int32_t>(hy) > 0 ? huge : 0.0f;
        const float t = x - 1.0f;
        const float w = (t * t) * (0.5f - t * (real154(0x3EAAAAAAu) - t * 0.25f));
        const float u = t * real154(0x3FB8AA00u);
        const float v = t * real154(0x36ECA56Fu) - w * real154(0x3FB8AA3Au);
        t1 = chop154(u + v);
        t2 = v - (t1 - u);
    }
    else
    {
        const int32_t j = ix & 0x007FFFFF;
        int32_t n = (ix >> 23) - 0x7F;
        uint32_t mantissa = static_cast<uint32_t>(j) | 0x3F800000u;
        uint32_t k = 0;
        if (j > 0x1CC471)
        {
            if (j > 0x5DB3D6)
            {
                n = (ix >> 23) - 0x7E;
                mantissa += 0xFF800000u;
            }
            else
                k = 1;
        }
        const float axn = real154(mantissa);
        const float bp = ::ga2::load<float>(kData_Flt_Powf_Bp_t154 + (k << 2));
        const float sum = axn + bp;
        const float u = axn - bp;
        const float v = ::ga2::fdivS(1.0f, sum);
        const float s = u * v;
        const float sh = chop154(s);
        const uint32_t high =
            0x00040000u + ((static_cast<uint32_t>(static_cast<int32_t>(mantissa) >> 1) | 0x20000000u) + (k << 21));
        const float th = real154(high);
        const float tl = axn - (th - bp);
        const float sl = v * ((u - sh * th) - sh * tl);
        const float s2 = s * s;
        float poly = s2 * real154(0x3E53F142u) + real154(0x3E6C3254u);
        poly = s2 * poly + real154(0x3E8BA304u);
        poly = s2 * poly + real154(0x3EAAAAABu);
        poly = s2 * poly + real154(0x3EDB6DB7u);
        poly = s2 * poly + real154(0x3F199999u);
        const float r = (s2 * s2) * poly + sl * (sh + s);
        const float sh2 = sh * sh;
        const float t3 = (sh2 + 3.0f) + r;
        const float th3 = chop154(t3);
        const float tl3 = r - ((th3 - 3.0f) - sh2);
        const float uu = sh * th3;
        const float vv = sl * th3 + tl3 * s;
        const float ph = chop154(uu + vv);
        const float pl = vv - (ph - uu);
        const float zh = ph * real154(0x3F763800u);
        const float dph = ::ga2::load<float>(kData_Flt_Powf_DpH_t154 + (k << 2));
        const float dpl = ::ga2::load<float>(kData_Flt_Powf_DpL_t154 + (k << 2));
        const float zl = (ph * real154(0x369DC39Fu) + pl * real154(0x3F76384Eu)) + dpl;
        const float fn = static_cast<float>(n);
        t1 = chop154(((zh + zl) + dph) + fn);
        t2 = zl - (((t1 - fn) - dph) - zh);
    }

    const float sn = ((xSign - 1) | (yisint - 1)) == 0 ? -1.0f : 1.0f;
    const float y1 = chop154(y);
    const float pl = (y - y1) * t1 + y * t2;
    const float ph = y1 * t1;
    float z = pl + ph;
    const int32_t jz = static_cast<int32_t>(bits154(z));
    const int32_t iz = jz & 0x7FFFFFFF;
    const float huge30 = real154(0x7149F2C9u), tiny30 = real154(0x0DA2425Fu);
    if (jz > 0)
    {
        if (iz > 0x43010000)
            return (sn * huge30) * huge30;
        if (iz == 0x43010000 && z - ph < pl + real154(0x3338AA3Bu))
            return (sn * huge30) * huge30;
    }
    else
    {
        if (iz > 0x42FC0000)
            return (sn * tiny30) * tiny30;
        if (iz == 0x42FC0000 && pl <= z - ph)
            return (sn * tiny30) * tiny30;
    }

    int32_t n = 0;
    float low = ph;
    if (iz > 0x3F000000)
    {
        const uint32_t whole = static_cast<uint32_t>(jz) + static_cast<uint32_t>(0x00800000 >> (((iz >> 23) - 0x7E) & 31));
        const int32_t k = static_cast<int32_t>((whole >> 23) & 0xFFu) - 0x7F;
        const float t = real154(whole & ~static_cast<uint32_t>(0x007FFFFF >> (static_cast<uint32_t>(k) & 31u)));
        low = ph - t;
        n = static_cast<int32_t>((whole & 0x007FFFFFu) | 0x00800000u) >> (static_cast<uint32_t>(0x17 - k) & 31u);
        if (jz < 0)
            n = -n;
        z = pl + low;
    }
    const float t = chop154(z);
    const float u = t * real154(0x3F317200u);
    const float v = (pl - (t - low)) * real154(0x3F317217u) + t * real154(0x35BFBE8Cu);
    z = u + v;
    const float w = v - (z - u);
    const float zz = z * z;
    float poly = zz * real154(0x3331BB4Bu) + real154(0xB5DDEA0Eu);
    poly = zz * poly + real154(0x388AB354u);
    poly = zz * poly + real154(0xBB360B60u);
    poly = zz * poly + real154(0x3E2AAAAAu);
    const float q = z - zz * poly;
    const float rr = ::ga2::fdivS(z * q, q - 2.0f) - (w + z * w);
    z = 1.0f - (rr - z);
    const uint32_t result = bits154(z) + (static_cast<uint32_t>(n) << 23);
    if ((static_cast<int32_t>(result) >> 23) <= 0)
        z = Libc_scalbnf(z, n);
    else
        z = real154(result);
    return sn * z;
}
GA2_END_DISC_NS
