// atanf of the program's math library (N4): newlib's s_atanf.c (fdlibm), which the program carries with its float
// constants in .rodata. The structure and the order of the float operations are the original's (the compiler interleaved
// the two polynomial chains; each chain is evaluated innermost term first, as below).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    // atanhi[i] at +4*i, atanlo[i] at +0x10+4*i, the coefficients aT[0..10] at +0x20+4*i
    float hi(int32_t i) { return at<float>(kData_AtanTable + 4u * static_cast<uint32_t>(i)); }
    float lo(int32_t i) { return at<float>(kData_AtanTable + 0x10u + 4u * static_cast<uint32_t>(i)); }
    float aT(int32_t i) { return at<float>(kData_AtanTable + 0x20u + 4u * static_cast<uint32_t>(i)); }
}

// orig zettai 0x0025d2c8, mugen-1 0x00277128, mugen-2 0x0025ed78, eigou-1 0x00283ea8, eigou-2 0x00278198; cluster 5477
// atanf(x): reduces |x| to one of five ranges (id -1: |x| < 7/16 directly, 0..3: around 0.5, 1, 1.5 and beyond), evaluates the
// odd/even polynomial and adds the table constants; |x| of 2^34 and more (and NaN) gives +-(atanhi[3] + atanlo[3]).
float Libc_atanf(float x)
{
    const int32_t hx = static_cast<int32_t>(::ga2::bitsOfFloat(x));
    const int32_t ix = hx & 0x7fffffff;
    int32_t id;
    float fx = x;
    if (ix > 0x507fffff)
    {
        if (hx > 0)
            return hi(3) + lo(3);
        return (-hi(3)) - lo(3);
    }
    if (ix < 0x3ee00000)
    {
        id = -1;
        if (ix < 0x31000000)
        {
            if (1.0f < x + ::ga2::floatFromBits(0x7149f2c9u)) // 1e30 (the original loads the constant as 0x7149f2c9)
                return x;
        }
    }
    else
    {
        fx = Libc_fabsf(x);
        if (ix < 0x3f980000)
        {
            if (ix < 0x3f300000)
            {
                id = 0;
                fx = ((fx + fx) - 1.0f) / (fx + 2.0f);
            }
            else
            {
                id = 1;
                fx = (fx - 1.0f) / (fx + 1.0f);
            }
        }
        else if (ix < 0x401c0000)
        {
            id = 2;
            fx = (fx - 1.5f) / (fx * 1.5f + 1.0f);
        }
        else
        {
            id = 3;
            fx = -1.0f / fx;
        }
    }
    const float z = fx * fx;
    const float w = z * z;
    // even terms: z * (aT0 + w * (aT2 + w * (aT4 + w * (aT6 + w * (aT8 + w * aT10)))))
    const float s1 = z * (aT(0) + w * (aT(2) + w * (aT(4) + w * (aT(6) + w * (aT(8) + w * aT(10))))));
    // odd terms: w * (aT1 + w * (aT3 + w * (aT5 + w * (aT7 + w * aT9))))
    const float s2 = w * (aT(1) + w * (aT(3) + w * (aT(5) + w * (aT(7) + w * aT(9)))));
    if (id < 0)
        return fx - fx * (s1 + s2);
    float r = hi(id) - ((fx * (s1 + s2) - lo(id)) - fx);
    if (hx < 0)
        r = -r;
    return r;
}
GA2_END_DISC_NS
