// Art-free tests of the t54 double precision math natives Libc_floor (C05502) and Libc_scalbn_C05503 (mugen-1, eigou-1, eigou-2).
// Expected values come from the host's IEEE double functions (std::floor, std::scalbn: independent of the listing's integer
// bit manipulation) where the original's result is the correctly rounded one, and from the formulas of the listing where it is
// not (the wrapped sum of the exponent and n, the whole-register compares of n).
#include "ga2gen.h"

#include "test_support.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#include "ga2/data_addr_wave_t54.h"

#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#endif

GA2_BEGIN_DISC_NS
namespace tests
{
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    namespace
    {
        using namespace ::ga2test;
        constexpr uint64_t kPlusHuge = 0x7e37e43c8800759cull;  // 1.0e300
        constexpr uint64_t kMinusHuge = 0xfe37e43c8800759cull; // -1.0e300
        constexpr uint64_t kTiny = 0x01a56e1fc2f8f359ull;      // 1.0e-300

        double asDouble(uint64_t bits) { double d; std::memcpy(&d, &bits, 8); return d; }
        uint64_t asBits(double d) { uint64_t b; std::memcpy(&b, &d, 8); return b; }
        void put64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }

        struct Rng
        {
            uint64_t s = 0x9e3779b97f4a7c15ull;
            uint64_t next()
            {
                s ^= s << 13;
                s ^= s >> 7;
                s ^= s << 17;
                return s;
            }
        };

        // Inputs: every exponent field around the interesting ones, both signs, assorted mantissas (random, integral, only the
        // low word, a low word of all ones for the carry of the negative round up).
        std::vector<uint64_t> inputs()
        {
            std::vector<uint64_t> v;
            Rng rng;
            std::vector<uint32_t> exps = {0, 1, 2, 0x7fe, 0x7ff};
            for (uint32_t e = 0x3ff - 60u; e <= 0x3ff + 60u; ++e)
                exps.push_back(e);
            for (uint32_t e : exps)
                for (uint64_t sign : {0ull, 1ull})
                {
                    const uint64_t base = (sign << 63) | (static_cast<uint64_t>(e) << 52);
                    const uint64_t mantissas[] = {0ull, 1ull, 0x000fffffffffffffull, 0x0008000000000000ull, 0x00000000ffffffffull,
                                                  0x000fffff00000000ull, rng.next() & 0xfffffffffffffull, rng.next() & 0xfffffffffffffull,
                                                  (rng.next() & 0xfffffull) << 32, rng.next() & 0xffffffffull, 0x00000000fffffff0ull | (rng.next() & 0xfffff00000000ull)};
                    for (uint64_t m : mantissas)
                        v.push_back(base | m);
                }
            return v;
        }
    }
#endif

    int runWT54LibmTests()
    {
        const int before = ::ga2test::counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        installArena();
        // floor: with huge > 0 a fractional x is rounded down (std::floor), with huge < 0 `huge + x > 0.0` fails and every x comes
        // back unchanged; the infinities come back as x + x and a NaN stays a NaN.
        for (uint64_t huge : {kPlusHuge, kMinusHuge})
        {
            put64(kData_Val_FloorHuge, huge);
            for (uint64_t x : inputs())
            {
                const uint64_t got = Libc_floor(x);
                const double d = asDouble(x);
                if (std::isnan(d))
                {
                    GA2T_CHECK(std::isnan(asDouble(got)));
                    continue;
                }
                const uint64_t expected = (huge == kPlusHuge) ? asBits(std::floor(d)) : x;
                GA2T_CHECK(got == expected);
            }
        }
        // scalbn: x * 2^n with the original's exponent handling. n of the whole 64 bit register: -50000 and 50000 are the limits
        // (strict) for the large exponent steps; the exponent is added in 32 bits.
        put64(kData_Val_ScalbnHuge, kPlusHuge);
        put64(kData_Val_ScalbnTiny, kTiny);
        const int64_t counts[] = {0, 1, -1, 2, 53, 54, 55, -52, -53, -54, -55, 1023, 1024, -1022, -1074, -1075, -1076, 2046, 2047, -2046,
                                  2100, -2100, 50000, 50001, -50000, -50001, 1000000, -1000000, INT32_MAX, INT32_MIN, 70000, -70000};
        for (uint64_t x : inputs())
            for (int64_t n : counts)
            {
                const uint64_t got = Libc_scalbn_C05503(x, n);
                const double d = asDouble(x);
                if (std::isnan(d))
                {
                    GA2T_CHECK(std::isnan(asDouble(got)));
                    continue;
                }
                // The program's soft double reads a denormal as zero, cuts instead of rounding and flushes denormal results to a
                // signed zero; for a normal x the exponent patch is exact, so the result is std::scalbn's when that is normal,
                // an infinity when that is one, and a signed zero when it is zero or denormal.
                const uint64_t sign = x & 0x8000000000000000ull;
                const uint32_t field = static_cast<uint32_t>(x >> 52) & 0x7ffu;
                if (field == 0u)
                {
                    if ((x & 0x000fffffffffffffull) == 0u)
                        GA2T_CHECK(got == x); // +-0
                    continue; // denormal x: the hand-made cases below
                }
                // the new exponent field decides: in 1..0x7fe the exponent is patched (std::scalbn's exact result), above it the
                // result is an infinity, otherwise (below 1: denormal results flush, and a rounding up to the smallest normal
                // number as std::scalbn does is not done by the cut soft double) a signed zero
                const int64_t newField = static_cast<int64_t>(field) + n;
                const uint64_t expected = field == 0x7ffu ? x /* an infinity is x + x */
                                          : newField > 0x7fe ? (sign | 0x7ff0000000000000ull)
                                          : newField >= 1  ? asBits(std::scalbn(d, static_cast<int>(n)))
                                                           : sign;
                if (got != expected)
                    std::fprintf(stderr, "scalbn x=%016llx n=%lld got=%016llx expected=%016llx\n", (unsigned long long)x, (long long)n, (unsigned long long)got, (unsigned long long)expected);
                GA2T_CHECK(got == expected);
            }
        // n beyond 32 bits: the exponent takes the low word, the limits compare the whole register.
        {
            // normal x (exponent field 0x3ff), n = 2^32 + 3: the sum is 0x3ff + 3, the result is x * 8
            const uint64_t x = asBits(1.5);
            GA2T_CHECK(Libc_scalbn_C05503(x, (1ll << 32) + 3) == asBits(12.0));
            GA2T_CHECK(Libc_scalbn_C05503(x, -(1ll << 32) + 3) == asBits(12.0));
            // the exponent sum is 1023 - 2000 (below -53): n = 0xfffff830 as a 64 bit register is above 50000, so the overflow arm
            GA2T_CHECK(Libc_scalbn_C05503(asBits(1.0), 0x00000000fffff830ll) == 0x7ff0000000000000ull);
            GA2T_CHECK(Libc_scalbn_C05503(asBits(-1.0), 0x00000000fffff830ll) == 0xfff0000000000000ull);
            // the same low word with the sign-extended n = -2000: the underflow arm, a signed zero
            GA2T_CHECK(Libc_scalbn_C05503(asBits(1.0), -2000) == 0ull);
            GA2T_CHECK(Libc_scalbn_C05503(asBits(-1.0), -2000) == 0x8000000000000000ull);
            // a subnormal x with a 64 bit n far below -50000 (low word 3): tiny * (x * 2^54), a signed zero
            GA2T_CHECK(Libc_scalbn_C05503(1ull, static_cast<int64_t>(0xffffffff00000003ull)) == 0ull);
            GA2T_CHECK(Libc_scalbn_C05503(0x8000000000000001ull, static_cast<int64_t>(0xffffffff00000003ull)) == 0x8000000000000000ull);
            // a denormal x is zero to the soft multiply (x * 2^54 is +-0, exponent field 0, so k = -54): n = 3 gives k = -51, the
            // subnormal arm, whose product with 2^-54 flushes to zero; n = 100 gives k = 46, a normal result patched into the
            // zero: field 46 (or with the sign)
            GA2T_CHECK(Libc_scalbn_C05503(1ull, 3) == 0ull);
            GA2T_CHECK(Libc_scalbn_C05503(1ull, 100) == 0x02e0000000000000ull);
            GA2T_CHECK(Libc_scalbn_C05503(0x8000000000000001ull, 100) == 0x82e0000000000000ull);
            // zero stays itself whatever n is (also a negative zero)
            GA2T_CHECK(Libc_scalbn_C05503(0ull, -70000) == 0ull && Libc_scalbn_C05503(0x8000000000000000ull, 70000) == 0x8000000000000000ull);
        }
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT54LibmTests);
}
GA2_END_DISC_NS
