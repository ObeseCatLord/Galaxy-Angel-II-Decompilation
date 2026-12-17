// t54: the double precision floor and scalbn of the program's math library (newlib / fdlibm s_floor.c and s_scalbn.c; mugen-1,
// eigou-1 and eigou-2 only). Doubles travel as 64 bit integers (soft float): additions and multiplications go through the
// libgcc routines in the order of the listings, and the "inexact" probe `huge + x > 0.0` of fdlibm is kept since its calls are
// visible (the original makes them).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t54.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
    constexpr uint32_t hiWord(uint64_t x) { return static_cast<uint32_t>(x >> 32); }
    constexpr uint32_t loWord(uint64_t x) { return static_cast<uint32_t>(x); }
    constexpr uint64_t joinWords(uint32_t hi, uint32_t lo) { return (static_cast<uint64_t>(hi) << 32) | lo; }

    // `huge + x > 0.0` of fdlibm: the sum through __adddf3 and the compare against +0.0 through the compare routine.
    bool hugePlusXIsPositive(uint64_t x)
    {
        const uint64_t sum = Libgcc_adddf3(x, ::ga2::at<uint64_t>(kData_Val_FloorHuge));
        return Libgcc_cmpdf2(sum, 0u) > 0;
    }

    constexpr uint64_t kTwo54 = 0x4350000000000000ull;  // 2^54 (the listing builds it from 0x86A0 << 47)
    constexpr uint64_t kTwoM54 = 0x3c90000000000000ull; // 2^-54 (0xF240 << 46)
}

// orig mugen-1 0x0027af60, eigou-1 0x00287ce0, eigou-2 0x0027bfd0; cluster C05502
// floor(x) (SDK symbol database match: floor; fdlibm s_floor.c): the exponent j0 = ((high word >> 20) & 0x7ff) - 0x3ff
// selects the case. Below 2^20 the fraction mask is 0xfffff >> j0 on the high word (j0 < 0: |x| < 1, the result is 0 or
// -1.0), from 2^20 up to 2^52 the mask 0xffffffff >> (j0 - 20) is on the low word, from 2^52 on x is integral (the infinities
// and NaNs, j0 = 0x400, return x + x). A fractional x is changed only when `huge + x > 0.0` (hugePlusXIsPositive); a
// negative x rounds the magnitude up (carry into the high word when the low word wraps).
uint64_t Libc_floor(uint64_t x)
{
    uint32_t i0 = hiWord(x);
    uint32_t i1 = loWord(x);
    const int32_t j0 = static_cast<int32_t>((static_cast<int32_t>(i0) >> 20) & 0x7ff) - 0x3ff;
    if (j0 < 20)
    {
        if (j0 < 0)
        {
            if (hugePlusXIsPositive(x))
            {
                if (static_cast<int32_t>(i0) >= 0)
                {
                    i0 = 0u;
                    i1 = 0u;
                }
                else if (((i0 & 0x7fffffffu) | i1) != 0u)
                {
                    i0 = 0xbff00000u; // -1.0
                    i1 = 0u;
                }
            }
        }
        else
        {
            const uint32_t mask = 0x000fffffu >> j0;
            if (((i0 & mask) | i1) == 0u)
                return x;
            if (hugePlusXIsPositive(x))
            {
                if (static_cast<int32_t>(i0) < 0)
                    i0 += 0x00100000u >> j0;
                i0 &= ~mask;
                i1 = 0u;
            }
        }
    }
    else if (j0 > 51)
    {
        if (j0 == 0x400)
            return Libgcc_adddf3(x, x);
        return x;
    }
    else
    {
        const uint32_t mask = 0xffffffffu >> (j0 - 20);
        if ((i1 & mask) == 0u)
            return x;
        if (hugePlusXIsPositive(x))
        {
            if (static_cast<int32_t>(i0) < 0)
            {
                if (j0 == 20)
                    i0 += 1u;
                else
                {
                    const uint32_t sum = i1 + (1u << (52 - j0));
                    if (sum < i1)
                        i0 += 1u; // a carry
                    i1 = sum;
                }
            }
            i1 &= ~mask;
        }
    }
    return joinWords(i0, i1);
}

// orig mugen-1 0x0027b178, eigou-1 0x00287ef8, eigou-2 0x0027c1e8; cluster C05503
// scalbn(x, n) = x * 2^n (fdlibm s_scalbn.c, no SDK name; the float sibling is Libc_scalbnf): the exponent field k is patched
// in the high word. A zero returns itself, a subnormal is first scaled by 2^54 (an n below -50000 then underflows to
// tiny * x) and its exponent counted from there, the infinities and NaNs return x + x; k + n above 0x7fe overflows to
// huge * copysign(huge, x), a result below k = -53 is huge * copysign(huge, x) for n above 50000 (the sum of k and n
// wrapped) else tiny * copysign(tiny, x), and a subnormal result is the patched value times 2^-54. `n` is compared as the
// whole 64 bit register but added to k as a 32 bit one.
uint64_t Libc_scalbn_C05503(uint64_t x, int64_t n)
{
    int32_t hx = static_cast<int32_t>(hiWord(x));
    int32_t k = (hx & 0x7ff00000) >> 20;
    if (k == 0)
    {
        if ((loWord(x) | (static_cast<uint32_t>(hx) & 0x7fffffffu)) == 0u)
            return x;
        x = Libgcc_muldf3(x, kTwo54);
        hx = static_cast<int32_t>(hiWord(x));
        k = ((hx & 0x7ff00000) >> 20) - 54;
        if (n < -50000)
            return Libgcc_muldf3(x, ::ga2::at<uint64_t>(kData_Val_ScalbnTiny));
    }
    if (k == 0x7ff)
        return Libgcc_adddf3(x, x);
    k = static_cast<int32_t>(static_cast<uint32_t>(k) + static_cast<uint32_t>(n));
    if (k > 0x7fe)
    {
        const uint64_t huge = ::ga2::at<uint64_t>(kData_Val_ScalbnHuge);
        return Libgcc_muldf3(Common_C05506(huge, static_cast<int64_t>(x)), huge);
    }
    const uint32_t kept = static_cast<uint32_t>(hx) & 0x800fffffu;
    if (k > 0)
        return joinWords(kept | (static_cast<uint32_t>(k) << 20), loWord(x));
    if (k < -53)
    {
        if (n > 50000)
        {
            const uint64_t huge = ::ga2::at<uint64_t>(kData_Val_ScalbnHuge);
            return Libgcc_muldf3(Common_C05506(huge, static_cast<int64_t>(x)), huge);
        }
        const uint64_t tiny = ::ga2::at<uint64_t>(kData_Val_ScalbnTiny);
        return Libgcc_muldf3(Common_C05506(tiny, static_cast<int64_t>(x)), tiny);
    }
    k += 54;
    return Libgcc_muldf3(joinWords(kept | (static_cast<uint32_t>(k) << 20), loWord(x)), kTwoM54);
}
#endif
GA2_END_DISC_NS
