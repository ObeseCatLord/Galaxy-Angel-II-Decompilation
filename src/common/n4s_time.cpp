// Timer tick conversions (N4): two functions that turn a 64-bit tick count into a float number of seconds-like units.
// 147456000 is the EE bus clock in Hz; the factors 16 and 256 are the EE timer's prescaler divisors, so the `mode`
// argument is, by inference from those constants (nothing in the program names it), the timer's clock-source field:
// 0 bus clock, 1 bus clock / 16, 2 bus clock / 256, 3 the raw count. The unsigned 64-bit count is converted to float
// with the compiler runtime's signed 64-bit conversion (a count with the top bit set is halved first, the lowest bit kept,
// and the result doubled: the unsigned conversion the compiler builds from the signed one).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::floatFromBits;

    // the original converts a count of 2^63 or more as (x & 1 | x >> 1) and doubles the float
    float countToFloat(uint64_t ticks)
    {
        if (static_cast<int64_t>(ticks) < 0)
        {
            const float h = Libgcc_floatdisf((ticks & 1) | (ticks >> 1));
            return h + h;
        }
        return Libgcc_floatdisf(ticks);
    }
    constexpr uint32_t kBusClock = 0x4d0ca000u; // 147456000.0f
    // lwc1 + cvt.s.w of the integer word
    float tickScaleInt() { return static_cast<float>(at<int32_t>(kData_TickScaleInt)); }
}

// orig zettai 0x002233b8, mugen-1 0x0023ce10, mugen-2 0x00224e68, eigou-1 0x00249b10, eigou-2 0x0023de80; cluster 4562
// Converts a tick count to float units: mode 0 ticks * (scale / 147456000), mode 1 ticks * ((scale * 16) / 147456000),
// mode 2 ticks * ((scale * 256) / 147456000), mode 3 ticks; any other mode 0.0. scale is the int word at
// kData_TickScaleInt converted to float.
float Timer_ConvertTicks(uint64_t ticks, uint64_t mode)
{
    if (mode == 1)
    {
        const float f = countToFloat(ticks);
        return f * (((tickScaleInt() * floatFromBits(0x41800000u))) / floatFromBits(kBusClock));
    }
    if (mode == 0)
    {
        const float f = countToFloat(ticks);
        return f * (tickScaleInt() / floatFromBits(kBusClock));
    }
    if (mode == 2)
    {
        const float f = countToFloat(ticks);
        return f * ((tickScaleInt() * floatFromBits(0x43800000u)) / floatFromBits(kBusClock));
    }
    if (mode == 3)
        return countToFloat(ticks);
    return 0.0f;
}

// orig zettai 0x00223218, mugen-1 0x0023cc70, mugen-2 0x00224cc8, eigou-1 0x00249970, eigou-2 0x0023dce0; cluster 4561
// The same conversion scaled by 100 and by the float word at kData_TickScaleFloat: mode 0 ticks * ((w * 100) / 147456000),
// mode 1 ticks * (((w * 100) * 16) / 147456000), mode 2 ticks * (((w * 100) * 256) / 147456000), mode 3
// ticks * ((w * 100) / scale-int-as-float); any other mode 0.0.
float Timer_ConvertTicksScaled(uint64_t ticks, uint64_t mode)
{
    const float k100 = floatFromBits(0x42c80000u);
    if (mode == 1)
    {
        const float f = countToFloat(ticks);
        const float w = at<float>(kData_TickScaleFloat);
        return f * (((w * k100) * floatFromBits(0x41800000u)) / floatFromBits(kBusClock));
    }
    if (mode == 0)
    {
        const float f = countToFloat(ticks);
        const float w = at<float>(kData_TickScaleFloat);
        return f * ((w * k100) / floatFromBits(kBusClock));
    }
    if (mode == 2)
    {
        const float f = countToFloat(ticks);
        const float w = at<float>(kData_TickScaleFloat);
        return f * (((w * k100) * floatFromBits(0x43800000u)) / floatFromBits(kBusClock));
    }
    if (mode == 3)
    {
        const float f = countToFloat(ticks);
        const float w = at<float>(kData_TickScaleFloat);
        return f * ::ga2::fdivS(w * k100, tickScaleInt());
    }
    return 0.0f;
}
GA2_END_DISC_NS
