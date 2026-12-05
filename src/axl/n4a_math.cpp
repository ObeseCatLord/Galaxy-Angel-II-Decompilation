// Math library helper (N4, group A): the float square root (an integer digit-by-digit algorithm).
#include "ga2gen.h"

#include "ga2/bits.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace
{
    // DIV.S as the EE has it (the reference runtime's ps2_fpu_div_s): a zero divisor gives the largest float with the
    // quotient's sign; the FCR31 flags the reference also sets are not modelled.
    inline float divS(float a, float b)
    {
        if (b == 0.0f)
            return std::signbit(a) != std::signbit(b) ? -3.402823466e+38f : 3.402823466e+38f;
        return a / b;
    }
}

// orig zettai 0x0025ea28, mugen-1 0x002790b0, mugen-2 0x002604d8, eigou-1 0x00285e30, eigou-2 0x0027a120; cluster 5493
// (Behaves as sqrtf; the neighbouring clusters C05479 / C05480 are libm's fabsf and modff.)
// Square root of a float. Zero and denormals (magnitude bits <= 0x7fffff) return the argument itself; a negative
// argument (sign bit set) returns x - x divided by itself (0 / 0 on the EE: the largest float; NaN for infinities);
// a positive value is handled in integers: the exponent is halved and the mantissa square root is built bit by bit,
// rounding to nearest at the end.
float Libc_sqrtf(float x)
{
    const int32_t bits = static_cast<int32_t>(::ga2::bitsOfFloat(x));
    if (!(0x7fffffu < (static_cast<uint32_t>(bits) & 0x7fffffffu)))
        return x;
    if (bits < 0)
    {
        // UNVERIFIED: the game may never take square roots of negative numbers
        const float d = x - x;
        return divS(d, d);
    }
    int32_t a3 = (bits >> 23) - 0x7f;
    const int32_t v1 = bits & 0x7fffff;
    const int32_t a0low = a3 & 1;
    int32_t a1 = v1 | 0x800000;
    int32_t t0 = 0;
    a1 = a1 << (a0low & 31);
    int32_t a0 = 0x1000000;
    a3 = a3 >> 1;
    a1 = a1 << 1;
    int32_t a2 = 0;
    do
    {
        const int32_t t = t0 + a0;
        if (a1 < t)
        {
            a0 = static_cast<int32_t>(static_cast<uint32_t>(a0) >> 1);
        }
        else
        {
            a1 = a1 - t;
            t0 = t + a0;
            a2 = a2 + a0;
            a0 = static_cast<int32_t>(static_cast<uint32_t>(a0) >> 1);
        }
        a1 = a1 << 1;
    } while (a0 != 0);
    const int32_t odd = a2 & 1;
    if (a1 != 0)
        a2 = a2 + odd;
    const int32_t v0 = a2 >> 1;
    const int32_t shifted = static_cast<int32_t>(static_cast<uint32_t>(a3) << 23);
    const int32_t result = (0x3f000000 + v0) + shifted;
    return ::ga2::floatFromBits(static_cast<uint32_t>(result));
}
GA2_END_DISC_NS
