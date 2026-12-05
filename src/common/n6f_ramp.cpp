// Two integer-step ramp helpers (N6, fast-path natives, group F): value = lo + (hi - lo) / ((limit) / step) * (x / step)
// with integer divisions by `step`. The originals trap (`break 0, 7`) on step == 0; those calls are declined.
#include "ga2gen.h"

#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS

namespace
{
    // MIPS `div` quotient (LO) for a nonzero divisor: INT32_MIN / -1 gives INT32_MIN (the host instruction would trap).
    inline int32_t quotient(int32_t dividend, int32_t divisor)
    {
        if (divisor == -1)
            return static_cast<int32_t>(0u - static_cast<uint32_t>(dividend));
        return dividend / divisor;
    }
} // namespace

// orig zettai 0x001238c0, mugen-1 0x00123b58, mugen-2 0x00123940, eigou-1 0x00123b58, eigou-2 0x00123b58; cluster 632
// Unsigned ramp: for x > m, lo + (float)((x - m) / step) * ((hi - lo) / (float)((0xff - m) / step)); else 0.0f (lo in
// f12, hi in f13). The float division is DIV.S (a zero divisor gives the largest float of the quotient's sign).
// Descriptive name. Decline condition: step == 0 (the divide trap at the first division; UNVERIFIED). The original has
// no writes or calls, so nothing is hoisted: the test is at entry.
float Common_RampAboveByte(int32_t x, int32_t m, int32_t step, float lo, float hi)
{
    if (step == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    const int32_t span = quotient(static_cast<int32_t>(0xffu - static_cast<uint32_t>(m)), step);
    const float f13 = ::ga2::fdivS(hi - lo, static_cast<float>(span));
    if (!(m < x))
        return 0.0f;
    const int32_t steps = quotient(static_cast<int32_t>(static_cast<uint32_t>(x) - static_cast<uint32_t>(m)), step);
    return static_cast<float>(steps) * f13 + lo;
}

// orig zettai 0x00123810, mugen-1 0x00123aa8, mugen-2 0x00123890, eigou-1 0x00123aa8, eigou-2 0x00123aa8; cluster 631
// Signed ramp around the centre 0x80: with s = x - 0x80 and the dead zone m (0x7f - m is the span): s < -m gives
// lo' + (float)((s' + m) / step) * ((hi - lo) / (float)((0x7f - m) / step)) with lo' = -lo and s' = s (-0x7f when s is
// -0x80); s > m gives lo + (float)((s - m) / step) * (the same slope); else 0.0f. lo in f12, hi in f13. Descriptive name.
// Decline condition: step == 0 (the divide trap at the first division; UNVERIFIED), tested at entry (the original has
// no writes or calls before it).
float Common_RampAroundCentre(int32_t x, int32_t m, int32_t step, float lo, float hi)
{
    if (step == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    int32_t s = static_cast<int32_t>(static_cast<uint32_t>(x) - 0x80u); // a3
    const int32_t span = quotient(static_cast<int32_t>(0x7fu - static_cast<uint32_t>(m)), step);
    const float slope = ::ga2::fdivS(hi - lo, static_cast<float>(span));
    int32_t v;
    if (s < static_cast<int32_t>(0u - static_cast<uint32_t>(m)))
    {
        if (s == -0x80)
            s = -0x7f;
        lo = -lo;
        v = static_cast<int32_t>(static_cast<uint32_t>(s) + static_cast<uint32_t>(m));
    }
    else
    {
        if (!(m < s))
            return 0.0f;
        v = static_cast<int32_t>(static_cast<uint32_t>(s) - static_cast<uint32_t>(m));
    }
    return static_cast<float>(quotient(v, step)) * slope + lo;
}

GA2_END_DISC_NS
