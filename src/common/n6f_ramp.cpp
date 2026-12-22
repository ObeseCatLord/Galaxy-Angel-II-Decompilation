// Two integer-step ramp helpers (N6, group F): value = lo + (hi - lo) / ((limit) / step) * (x / step) with integer
// divisions by `step`. A zero step raises the divide trap at each division the original reaches and goes on with the
// quotient the divide unit leaves in LO (1 for a negative dividend, else -1).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x001238c0, mugen-1 0x00123b58, mugen-2 0x00123940, eigou-1 0x00123b58, eigou-2 0x00123b58; cluster 632
// Unsigned ramp: for x > m, lo + (float)((x - m) / step) * ((hi - lo) / (float)((0xff - m) / step)); else 0.0f (lo in
// f12, hi in f13). The float division is DIV.S (a zero divisor gives the largest float of the quotient's sign).
// Descriptive name. There are no writes or calls; a zero step traps at both divisions (the second only when m < x).
float Common_RampAboveByte(int32_t x, int32_t m, int32_t step, float lo, float hi)
{
    const int32_t span = trap::divLo(static_cast<int32_t>(0xffu - static_cast<uint32_t>(m)), step);
    if (step == 0)
        trap::breakAt(kAddr_Common_RampAboveByte + 0x1cu, kAddr_Common_RampAboveByte + 0x18u);
    const float f13 = ::ga2::fdivS(hi - lo, static_cast<float>(span));
    if (!(m < x))
        return 0.0f;
    const int32_t steps = trap::divLo(static_cast<int32_t>(static_cast<uint32_t>(x) - static_cast<uint32_t>(m)), step);
    if (step == 0)
        trap::breakAt(kAddr_Common_RampAboveByte + 0x48u, kAddr_Common_RampAboveByte + 0x44u);
    return static_cast<float>(steps) * f13 + lo;
}

// orig zettai 0x00123810, mugen-1 0x00123aa8, mugen-2 0x00123890, eigou-1 0x00123aa8, eigou-2 0x00123aa8; cluster 631
// Signed ramp around the centre 0x80: with s = x - 0x80 and the dead zone m (0x7f - m is the span): s < -m gives
// lo' + (float)((s' + m) / step) * ((hi - lo) / (float)((0x7f - m) / step)) with lo' = -lo and s' = s (-0x7f when s is
// -0x80); s > m gives lo + (float)((s - m) / step) * (the same slope); else 0.0f. lo in f12, hi in f13. Descriptive name.
// A zero step traps at the first division and again in the arm that divides.
float Common_RampAroundCentre(int32_t x, int32_t m, int32_t step, float lo, float hi)
{
    int32_t s = static_cast<int32_t>(static_cast<uint32_t>(x) - 0x80u); // a3
    const int32_t span = trap::divLo(static_cast<int32_t>(0x7fu - static_cast<uint32_t>(m)), step);
    if (step == 0)
        trap::breakAt(kAddr_Common_RampAroundCentre + 0x24u, kAddr_Common_RampAroundCentre + 0x20u);
    const float slope = ::ga2::fdivS(hi - lo, static_cast<float>(span));
    int32_t v;
    uint32_t breakAt;
    if (s < static_cast<int32_t>(0u - static_cast<uint32_t>(m)))
    {
        breakAt = 0x54u;
        if (s == -0x80)
            s = -0x7f;
        lo = -lo;
        v = static_cast<int32_t>(static_cast<uint32_t>(s) + static_cast<uint32_t>(m));
    }
    else
    {
        if (!(m < s))
            return 0.0f;
        breakAt = 0x74u;
        v = static_cast<int32_t>(static_cast<uint32_t>(s) - static_cast<uint32_t>(m));
    }
    if (step == 0)
        trap::breakAt(kAddr_Common_RampAroundCentre + breakAt, kAddr_Common_RampAroundCentre + breakAt - 4u);
    return static_cast<float>(trap::divLo(v, step)) * slope + lo;
}

GA2_END_DISC_NS
