#pragma once
// The float operations of the EE FPU whose result is not the plain C one, as the reference runtime has them
// (ps2_runtime_macros.h). The code is compiled with -ffp-contract=off -fno-fast-math, so + - * on float are the EE's.
#include <climits>
#include <cstdint>

namespace ga2
{
    // CVT.W.S: truncates toward zero and saturates (NaN counts as the largest value of its sign).
    inline int32_t cvtWS(float a)
    {
        if (a >= 2147483648.0f)
            return INT32_MAX;
        if (a <= -2147483648.0f)
            return INT32_MIN;
        if (a != a)
            return INT32_MAX;
        return static_cast<int32_t>(a);
    }

    // DIV.S as the reference runtime has it: a zero divisor gives the largest float of the quotient's sign (the FCR31 flag
    // bits the reference also sets are not modelled; no native function reads them).
    inline float fdivS(float a, float b)
    {
        if (b == 0.0f)
            return (__builtin_signbit(a) != __builtin_signbit(b)) ? -3.402823466e+38f : 3.402823466e+38f;
        return a / b;
    }
}
