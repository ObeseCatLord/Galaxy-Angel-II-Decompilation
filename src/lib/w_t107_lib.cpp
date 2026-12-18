// Wave t107, lib: _setlocale_r of the C library and the atan2f of the math library.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig zettai 0x0026ded0, mugen-1 0x00289ad8, mugen-2 0x0026f980, eigou-1 0x00296858, eigou-2 0x0028ab48; cluster C05700
// _setlocale_r (SDK symbol database; newlib's reentrant setlocale with only the "C" locale): with a locale argument other than
// the null pointer (a whole register test) it must be equal (Libc_strcmp) to the string kData_Str_LocaleC_t107 or to
// kData_Str_LocaleOther_t107, else the result is 0; the locale pointer is then stored at +0x34 and the category at +0x30 of
// the reentrancy structure. The result is the address of the "C" string (also when the locale is null, which stores nothing).
gptr<const char> Libc_SetlocaleR_C05700(gptr<void> reent, uint32_t category, uint64_t locale)
{
    if (locale != 0u)
    {
        const gptr<const char> name(static_cast<uint32_t>(locale));
        if (Libc_strcmp(name, gptr<const char>(kData_Str_LocaleC_t107)) != 0 &&
            Libc_strcmp(name, gptr<const char>(kData_Str_LocaleOther_t107)) != 0)
            return gptr<const char>(0u);
        at<uint32_t>(reent.addr + 0x34u) = static_cast<uint32_t>(locale);
        at<uint32_t>(reent.addr + 0x30u) = category;
    }
    return gptr<const char>(kData_Str_LocaleC_t107);
}

// orig zettai 0x0025dcb8, mugen-1 0x002780e8, mugen-2 0x0025f768, eigou-1 0x00284e68, eigou-2 0x00279158; cluster C05489
// __ieee754_atan2f (SDK symbol database; fdlibm e_atan2f.c without the NaN and infinity cases, which the compiled code lacks):
// atan2(y, x) with y in f12 and x in f13. m = bit 1 of hx>>30 (x negative) | sign of y selects the quadrant; the "zero" tests
// are `abs bits <= 0x7fffff` (denormals count). Constants: pi 0x40490fda, pi/2 0x3fc90fda, pi_lo 0x34222168.
float Libc_ieee754_atan2f_C05489(float y, float x)
{
    constexpr uint32_t kPi = 0x40490fdau;
    constexpr uint32_t kPiOver2 = 0x3fc90fdau;
    constexpr uint32_t kPiLo = 0x34222168u;
    const int32_t hx = static_cast<int32_t>(::ga2::bitsOfFloat(x));
    const int32_t hy = static_cast<int32_t>(::ga2::bitsOfFloat(y));
    const int32_t ix = hx & 0x7fffffff;
    const int32_t iy = hy & 0x7fffffff;
    if (hx == 0x3f800000)
        return Libc_atanf(y);
    const int32_t m = ((hx >> 30) & 2) | static_cast<int32_t>(static_cast<uint32_t>(hy) >> 31);
    if (iy <= 0x7fffff)
    {
        // y is 0 or denormal: m 0 and 1 give y itself, 2 gives pi, 3 gives -pi (m is only 0..3)
        if (m == 2)
            return ::ga2::floatFromBits(kPi);
        if (m == 3)
            return ::ga2::floatFromBits(kPi | 0x80000000u);
        return y;
    }
    if (ix <= 0x7fffff)
        return ::ga2::floatFromBits(hy < 0 ? (kPiOver2 | 0x80000000u) : kPiOver2); // x is 0 or denormal: +-pi/2
    const int32_t k = static_cast<int32_t>(static_cast<uint32_t>(iy) - static_cast<uint32_t>(ix)) >> 23;
    float z = ::ga2::floatFromBits(kPiOver2);
    if (k < 0x3d)
    {
        bool compute = true;
        if (hx < 0)
        {
            z = 0.0f;
            if (k < -0x3c)
                compute = false;
        }
        if (compute)
            z = Libc_atanf(Libc_fabsf(::ga2::fdivS(y, x)));
    }
    switch (m)
    {
    case 0:
        return z;
    case 1:
        return ::ga2::floatFromBits(::ga2::bitsOfFloat(z) ^ 0x80000000u);
    case 2:
        return ::ga2::floatFromBits(kPi) - (z - ::ga2::floatFromBits(kPiLo));
    default:
        return (z - ::ga2::floatFromBits(kPiLo)) - ::ga2::floatFromBits(kPi);
    }
}
GA2_END_DISC_NS
