// Wave t142, lib: the SDK's printfloat (SDK symbol database match for C05840): formats the double in a3 through the emit callback.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t142.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

// orig zettai 0x2710f8, mugen-1 0x28ccf8, mugen-2 0x272bb8, eigou-1 0x299a78, eigou-2 0x28dd78; cluster C05840
// printfloat (SDK symbol match). emit = a0 (function pointer, called through ga2::call as jalr s5 with (context, counter, ch)),
// context = a1, counter = a2 (pointer to the remaining-room word), value = a3 (the double's bits). With a zero counter word it
// returns 0. A negative value is negated (0.0 - x with Libgcc_subdf3) and a '-' (0x2d) is emitted, the counter word decremented.
// The value is then brought into the range of the data doubles by repeated Libgcc_muldf3 / divdf3 by 10.0 (tracking the decimal
// exponent s2), the scaled fraction goes through Libgcc_fixunsdfdi and Libc_RoundDiagnosticFraction_C05839 into the first
// _sceSnprintf_pf call (format at block + 0, t0 = the rounded fraction) and the exponent into the second (format block + 8 for
// exponent >= 0, block + 0x10 for negative, t0 = exponent). Returns the sum of the two snprintf results (plus 1 for the sign)
// in 32 bits. The unused argument registers t1..t3 of the _sceSnprintf_pf calls are passed as 0 (the formats read one value only).
int32_t Libc_PrintFloat_C05840(uint64_t emit, uint64_t context, uint64_t counter, uint64_t value)
{
    const uint32_t kBlock = kData_PrintFloatBlock_C05840_t142;
    constexpr uint64_t kTen = 0x4024000000000000ull, kOne = 0x3FF0000000000000ull; // 10.0, 1.0 (ori / dsll32 immediates)
    int32_t s4 = 0, s2 = 0;
    uint64_t s0 = value;
    if (at<int32_t>(static_cast<uint32_t>(counter)) == 0)
        return 0;
    if (Libgcc_cmpdf2(s0, 0u) < 0)
    {
        s0 = Libgcc_subdf3(0u, s0);
        s4 = 1;
        ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(static_cast<uint32_t>(emit), context, counter, 0x2Du);
        at<int32_t>(static_cast<uint32_t>(counter)) = at<int32_t>(static_cast<uint32_t>(counter)) - 1;
    }
    if (Libgcc_cmpdf2(s0, at<uint64_t>(kBlock + 0x18u)) < 0)
    {
        while (Libgcc_cmpdf2(s0, at<uint64_t>(kBlock + 0x20u)) < 0)
        {
            s0 = Libgcc_muldf3(s0, kTen);
            s2 -= 1;
        }
    }
    else if (Libgcc_cmpdf2(s0, kOne) >= 0)
    {
        while (Libgcc_cmpdf2(s0, kOne) >= 0)
        {
            s0 = Libgcc_divdf3(s0, kTen);
            s2 += 1;
        }
    }
    const uint64_t scaled = Libgcc_muldf3(s0, at<uint64_t>(kBlock + 0x28u));
    const uint64_t fraction = Libc_RoundDiagnosticFraction_C05839(Libgcc_fixunsdfdi(scaled));
    s4 = static_cast<int32_t>(static_cast<uint32_t>(s4) +
                              static_cast<uint32_t>(_sceSnprintf_pf(emit, context, counter, kBlock, fraction, 0u, 0u, 0u)));
    const uint64_t format = s2 < 0 ? kBlock + 0x10u : kBlock + 0x8u;
    s4 = static_cast<int32_t>(static_cast<uint32_t>(s4) +
                              static_cast<uint32_t>(_sceSnprintf_pf(emit, context, counter, format,
                                                                    static_cast<uint64_t>(static_cast<int64_t>(s2)), 0u, 0u, 0u)));
    return s4;
}
GA2_END_DISC_NS
