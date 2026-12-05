// Art-free tests of the N4 batch, group S: the soft-float library (software double), atanf, the timer tick conversions
// and the staged fade (compiled once per disc). The soft routines are checked against the host's double arithmetic: exact
// where the result is exactly representable (the library truncates, the host rounds to nearest, so general results may
// differ by one unit in the last place), by class tables for the special values, and by round trips. The real check
// against the original code is the lockstep harness.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint64_t bitsOf(double d)
        {
            uint64_t u;
            std::memcpy(&u, &d, 8);
            return u;
        }
        double dbl(uint64_t u)
        {
            double d;
            std::memcpy(&d, &u, 8);
            return d;
        }
        // distance in units in the last place between two finite doubles of the same sign
        int64_t ulpDiff(uint64_t a, uint64_t b)
        {
            const int64_t x = static_cast<int64_t>(a), y = static_cast<int64_t>(b);
            return x > y ? x - y : y - x;
        }
        constexpr uint32_t kS = 0x00800000u; // scratch in the guest arena

        void setupNan()
        {
            // the library's constant NaN part: class 0 (signalling), sign 0, fraction 0
            std::memset(mem(kData_FpNan), 0, 0x20);
        }
    }

    void testSoftDouble()
    {
        setupNan();
        Rng rng(11);
        // integers: exact
        const int32_t ints[] = {0, 1, -1, 2, 3, 100, -100, 65535, 65536, 0x7fffffff, -0x7fffffff, static_cast<int32_t>(0x80000000), 123456789, -987654321};
        for (int32_t v : ints)
        {
            GA2T_CHECK(Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(v))) == bitsOf(static_cast<double>(v)));
        }
        for (int i = 0; i < 20000; ++i)
        {
            const int32_t v = static_cast<int32_t>(rng.next());
            GA2T_CHECK(Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(v))) == bitsOf(static_cast<double>(v)));
        }
        // add / sub / mul / div of small dyadic values are exact
        for (int i = 0; i < 20000; ++i)
        {
            const double a = static_cast<int32_t>(rng.next() % 2000001) - 1000000;
            const double b = static_cast<int32_t>(rng.next() % 2001) - 1000;
            const double sa = std::ldexp(a, -static_cast<int>(rng.below(8)));
            const double sb = std::ldexp(b, -static_cast<int>(rng.below(8)));
            GA2T_CHECK(Libgcc_adddf3(bitsOf(sa), bitsOf(sb)) == bitsOf(sa + sb) || (sa + sb == 0.0 && dbl(Libgcc_adddf3(bitsOf(sa), bitsOf(sb))) == 0.0));
            GA2T_CHECK(Libgcc_subdf3(bitsOf(sa), bitsOf(sb)) == bitsOf(sa - sb) || (sa - sb == 0.0 && dbl(Libgcc_subdf3(bitsOf(sa), bitsOf(sb))) == 0.0));
            GA2T_CHECK(Libgcc_muldf3(bitsOf(sa), bitsOf(sb)) == bitsOf(sa * sb) || (sa * sb == 0.0 && dbl(Libgcc_muldf3(bitsOf(sa), bitsOf(sb))) == 0.0));
            if (sb != 0.0)
            {
                // exact quotient: (sa * sb) / sb
                const double p = sa * sb;
                GA2T_CHECK(Libgcc_divdf3(bitsOf(p), bitsOf(sb)) == bitsOf(sa) || (sa == 0.0 && dbl(Libgcc_divdf3(bitsOf(p), bitsOf(sb))) == 0.0));
            }
        }
        // general values: within one unit in the last place of the host's result (the library truncates)
        for (int i = 0; i < 40000; ++i)
        {
            const double a = std::ldexp(static_cast<double>(rng.next() | 1) / 2147483648.0 + 0.5, static_cast<int>(rng.below(60)) - 30) * ((rng.next() & 1) ? 1 : -1);
            const double b = std::ldexp(static_cast<double>(rng.next() | 1) / 2147483648.0 + 0.5, static_cast<int>(rng.below(60)) - 30) * ((rng.next() & 1) ? 1 : -1);
            const uint64_t sum = Libgcc_adddf3(bitsOf(a), bitsOf(b));
            const double s = a + b;
            GA2T_CHECK(s == 0.0 ? dbl(sum) == 0.0 : (std::signbit(dbl(sum)) == std::signbit(s) && ulpDiff(sum & 0x7fffffffffffffffull, bitsOf(std::fabs(s))) <= 2));
            const uint64_t prod = Libgcc_muldf3(bitsOf(a), bitsOf(b));
            GA2T_CHECK(std::signbit(dbl(prod)) == std::signbit(a * b) && ulpDiff(prod & 0x7fffffffffffffffull, bitsOf(std::fabs(a * b))) <= 1);
            const uint64_t quot = Libgcc_divdf3(bitsOf(a), bitsOf(b));
            GA2T_CHECK(std::signbit(dbl(quot)) == std::signbit(a / b) && ulpDiff(quot & 0x7fffffffffffffffull, bitsOf(std::fabs(a / b))) <= 1);
            const int32_t c = Libgcc_cmpdf2(bitsOf(a), bitsOf(b));
            GA2T_CHECK(c == (a < b ? -1 : (a > b ? 1 : 0)));
        }
        // specials
        const uint64_t inf = 0x7ff0000000000000ull, ninf = 0xfff0000000000000ull, qnan = 0x7ff8000000000000ull;
        const uint64_t one = bitsOf(1.0), two = bitsOf(2.0), zero = 0, nzero = 0x8000000000000000ull;
        GA2T_CHECK(Libgcc_adddf3(inf, one) == inf);
        GA2T_CHECK(Libgcc_adddf3(one, ninf) == ninf);
        GA2T_CHECK(Libgcc_adddf3(inf, inf) == inf);
        GA2T_CHECK(Libgcc_adddf3(inf, ninf) == qnan);   // the library's constant NaN, quiet
        GA2T_CHECK(Libgcc_adddf3(zero, zero) == zero);
        GA2T_CHECK(Libgcc_adddf3(nzero, nzero) == nzero);
        GA2T_CHECK(Libgcc_adddf3(zero, nzero) == zero);
        GA2T_CHECK(Libgcc_adddf3(one, zero) == one && Libgcc_adddf3(zero, two) == two);
        GA2T_CHECK(Libgcc_adddf3(qnan, one) == qnan && Libgcc_adddf3(one, qnan) == qnan);
        GA2T_CHECK(Libgcc_subdf3(one, one) == zero);
        GA2T_CHECK(Libgcc_subdf3(inf, inf) == qnan);
        GA2T_CHECK(Libgcc_muldf3(inf, two) == inf && Libgcc_muldf3(inf, bitsOf(-2.0)) == ninf);
        GA2T_CHECK(Libgcc_muldf3(inf, zero) == qnan && Libgcc_muldf3(zero, inf) == qnan);
        GA2T_CHECK(Libgcc_muldf3(zero, two) == zero && Libgcc_muldf3(bitsOf(-2.0), zero) == nzero);
        GA2T_CHECK(Libgcc_divdf3(one, zero) == inf && Libgcc_divdf3(bitsOf(-1.0), zero) == ninf);
        GA2T_CHECK(Libgcc_divdf3(zero, zero) == qnan && Libgcc_divdf3(inf, inf) == qnan);
        GA2T_CHECK(Libgcc_divdf3(one, inf) == zero && Libgcc_divdf3(inf, two) == inf && Libgcc_divdf3(zero, two) == zero);
        GA2T_CHECK(Libgcc_cmpdf2(qnan, one) == 1 && Libgcc_cmpdf2(one, qnan) == 1);
        GA2T_CHECK(Libgcc_cmpdf2(inf, ninf) == 1 && Libgcc_cmpdf2(ninf, inf) == -1 && Libgcc_cmpdf2(inf, inf) == 0);
        GA2T_CHECK(Libgcc_cmpdf2(zero, nzero) == 0 && Libgcc_cmpdf2(zero, one) == -1 && Libgcc_cmpdf2(nzero, bitsOf(-1.0)) == 1);
        // overflow and underflow of the exponent
        GA2T_CHECK(Libgcc_muldf3(bitsOf(1e300), bitsOf(1e300)) == inf);
        GA2T_CHECK(Libgcc_muldf3(bitsOf(1e-300), bitsOf(1e-300)) == zero);
        GA2T_CHECK(Libgcc_muldf3(bitsOf(-1e300), bitsOf(1e300)) == ninf);
        // the signed 64-bit conversion to float (exact below 2^24, within a float's truncation error above)
        for (uint64_t v : {0ull, 1ull, 2ull, 255ull, 65536ull, 16777215ull, 16777216ull})
            GA2T_CHECK(Libgcc_floatdisf(v) == static_cast<float>(static_cast<int64_t>(v)));
        for (int i = 0; i < 20000; ++i)
        {
            const int64_t v = static_cast<int64_t>((static_cast<uint64_t>(rng.next()) << 32 | rng.next())) >> rng.below(64);
            const float got = Libgcc_floatdisf(static_cast<uint64_t>(v));
            const double want = static_cast<double>(v);
            GA2T_CHECK(std::fabs(static_cast<double>(got) - want) <= std::fabs(want) * 1.3e-7 + 1.0);
        }
        // float <-> double
        for (int i = 0; i < 20000; ++i)
        {
            const float f = ::ga2::floatFromBits((rng.next() & 0x807fffffu) | ((rng.below(200) + 20u) << 23));
            GA2T_CHECK(Libgcc_extendsfdf2(f) == bitsOf(static_cast<double>(f)));
            GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_truncdfsf2(bitsOf(static_cast<double>(f)))) == ::ga2::bitsOfFloat(f));
        }
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_truncdfsf2(inf)) == 0x7f800000u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_truncdfsf2(zero)) == 0u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_truncdfsf2(bitsOf(1e300))) == 0x7f800000u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_truncdfsf2(bitsOf(1e-300))) == 0u);
        GA2T_CHECK(Libgcc_extendsfdf2(0.0f) == zero);
    }

    void testSoftParts()
    {
        setupNan();
        // unpack_d writes the sign and class (and for a non-zero value exponent and fraction); pack_d round trips
        const uint32_t src = kS, out = kS + 0x100;
        const double vals[] = {1.0, -1.0, 0.5, 3.141592653589793, -1e100, 1e-100, 123456.789};
        for (double v : vals)
        {
            std::memset(mem(out), 0xEE, 0x40);
            *reinterpret_cast<uint64_t *>(mem(src)) = bitsOf(v);
            Libgcc_unpack_d(gptr<const uint64_t>(src), gptr<void>(out));
            GA2T_CHECK(::ga2::load<uint32_t>(out) == 3u);
            GA2T_CHECK(::ga2::load<uint32_t>(out + 4) == (v < 0 ? 1u : 0u));
            GA2T_CHECK(::ga2::load<int32_t>(out + 8) == std::ilogb(v));
            GA2T_CHECK((::ga2::load<uint64_t>(out + 0x10) >> 60) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(out + 0xc) == 0xEEEEEEEEu); // not written
            GA2T_CHECK(Libgcc_pack_d(gptr<void>(out)) == bitsOf(v));
        }
        // zero: only sign and class are written
        std::memset(mem(out), 0xEE, 0x40);
        *reinterpret_cast<uint64_t *>(mem(src)) = 0x8000000000000000ull;
        Libgcc_unpack_d(gptr<const uint64_t>(src), gptr<void>(out));
        GA2T_CHECK(::ga2::load<uint32_t>(out) == 2u && ::ga2::load<uint32_t>(out + 4) == 1u && ::ga2::load<uint32_t>(out + 8) == 0xEEEEEEEEu &&
                   ::ga2::load<uint64_t>(out + 0x10) == 0xEEEEEEEEEEEEEEEEull);
        GA2T_CHECK(Libgcc_pack_d(gptr<void>(out)) == 0x8000000000000000ull);
        // infinity and NaN
        *reinterpret_cast<uint64_t *>(mem(src)) = 0x7ff0000000000000ull;
        Libgcc_unpack_d(gptr<const uint64_t>(src), gptr<void>(out));
        GA2T_CHECK(::ga2::load<uint32_t>(out) == 4u && ::ga2::load<int32_t>(out + 8) == 0x3ff && ::ga2::load<uint64_t>(out + 0x10) == 0x1000000000000000ull);
        *reinterpret_cast<uint64_t *>(mem(src)) = 0x7ff8000000000123ull;
        Libgcc_unpack_d(gptr<const uint64_t>(src), gptr<void>(out));
        GA2T_CHECK(::ga2::load<uint32_t>(out) == 1u && ::ga2::load<uint64_t>(out + 0x10) == 0x8000000000123ull);
        GA2T_CHECK(Libgcc_pack_d(gptr<void>(out)) == 0x7ff8000000000123ull);
        *reinterpret_cast<uint64_t *>(mem(src)) = 0x7ff0000000000123ull;
        Libgcc_unpack_d(gptr<const uint64_t>(src), gptr<void>(out));
        GA2T_CHECK(::ga2::load<uint32_t>(out) == 0u);
        GA2T_CHECK(Libgcc_pack_d(gptr<void>(out)) == 0x7ff8000000000123ull); // quieted
        // denormal reads as zero
        *reinterpret_cast<uint64_t *>(mem(src)) = 0x0000000000000001ull;
        Libgcc_unpack_d(gptr<const uint64_t>(src), gptr<void>(out));
        GA2T_CHECK(::ga2::load<uint32_t>(out) == 2u);
        // the parts form
        GA2T_CHECK(Libgcc_pack_d_parts(3, 0, 0, 0x1000000000000000ull) == bitsOf(1.0));
        GA2T_CHECK(Libgcc_pack_d_parts(3, 1, 1, 0x1000000000000000ull) == bitsOf(-2.0));
        GA2T_CHECK(Libgcc_pack_d_parts(2, 1, 5, 123) == 0x8000000000000000ull);
        GA2T_CHECK(Libgcc_pack_d_parts(3, 0, 1024, 0x1000000000000000ull) == 0x7ff0000000000000ull);
        GA2T_CHECK(Libgcc_pack_d_parts(3, 0, -1022, 0x1000000000000000ull) == 0x0010000000000000ull);
        GA2T_CHECK(Libgcc_pack_d_parts(3, 0, -1023, 0x1000000000000000ull) == 0ull);
        GA2T_CHECK(Libgcc_pack_d_parts(3, 0, 0, 0) == 0ull);
        // float structure
        *reinterpret_cast<uint32_t *>(mem(src)) = ::ga2::bitsOfFloat(-6.5f);
        std::memset(mem(out), 0xEE, 0x40);
        Libgcc_unpack_f(gptr<const uint32_t>(src), gptr<void>(out));
        GA2T_CHECK(::ga2::load<uint32_t>(out) == 3u && ::ga2::load<uint32_t>(out + 4) == 1u && ::ga2::load<int32_t>(out + 8) == 2 &&
                   ::ga2::load<uint32_t>(out + 0xc) == (((::ga2::bitsOfFloat(-6.5f) & 0x7fffffu) << 7) | 0x40000000u));
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_pack_f(gptr<void>(out))) == ::ga2::bitsOfFloat(-6.5f));
        *reinterpret_cast<uint32_t *>(mem(src)) = 0;
        std::memset(mem(out), 0xEE, 0x40);
        Libgcc_unpack_f(gptr<const uint32_t>(src), gptr<void>(out));
        GA2T_CHECK(::ga2::load<uint32_t>(out) == 2u && ::ga2::load<uint32_t>(out + 4) == 0u && ::ga2::load<int32_t>(out + 8) == static_cast<int32_t>(0xEEEEEEEE));
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_pack_f_parts(2, 1, 0, 0)) == 0x80000000u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_pack_f_parts(3, 0, 0, 0x40000000u)) == 0x3f800000u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_pack_f_parts(3, 0, 128, 0x40000000u)) == 0x7f800000u);   // exponent 128 with a fraction below 2^31: not infinity (0x7f + 128)
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_pack_f_parts(3, 0, 129, 0x40000000u)) == 0x7f800000u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_pack_f_parts(3, 0, -127, 0x40000000u)) == 0u);
        GA2T_CHECK(::ga2::bitsOfFloat(Libgcc_pack_f_parts(3, 1, 3, 0)) == 0x80000000u);
        // _fpadd_parts
        const uint32_t a = kS + 0x200, b = kS + 0x300, t = kS + 0x400;
        auto put = [&](uint32_t at, uint32_t cls, uint32_t sign, int32_t exp, uint64_t frac) {
            std::memset(mem(at), 0, 0x20);
            ::ga2::store<uint32_t>(at, cls);
            ::ga2::store<uint32_t>(at + 4, sign);
            ::ga2::store<int32_t>(at + 8, exp);
            ::ga2::store<uint64_t>(at + 0x10, frac);
        };
        put(a, 3, 0, 1, 0x1000000000000000ull); // 2.0
        put(b, 3, 0, 0, 0x1000000000000000ull); // 1.0
        gptr<void> r = Libgcc_fpadd_parts(gptr<void>(a), gptr<void>(b), gptr<void>(t));
        GA2T_CHECK(r.addr == t && Libgcc_pack_d(r) == bitsOf(3.0));
        put(b, 1, 0, 0, 0);
        r = Libgcc_fpadd_parts(gptr<void>(a), gptr<void>(b), gptr<void>(t));
        GA2T_CHECK(r.addr == b);
        put(b, 4, 0, 0, 0);
        r = Libgcc_fpadd_parts(gptr<void>(a), gptr<void>(b), gptr<void>(t));
        GA2T_CHECK(r.addr == b);
        put(a, 4, 1, 0, 0);
        r = Libgcc_fpadd_parts(gptr<void>(a), gptr<void>(b), gptr<void>(t));
        GA2T_CHECK(r.addr == kData_FpNan);
        put(a, 2, 1, 0, 0x55);
        put(b, 2, 1, 0, 0x66);
        r = Libgcc_fpadd_parts(gptr<void>(a), gptr<void>(b), gptr<void>(t));
        GA2T_CHECK(r.addr == t && ::ga2::load<uint32_t>(t) == 2u && ::ga2::load<uint32_t>(t + 4) == 1u && ::ga2::load<uint64_t>(t + 0x10) == 0x55ull);
        // fpcmp_parts
        put(a, 3, 0, 1, 0x1000000000000000ull);
        put(b, 3, 0, 0, 0x1000000000000000ull);
        GA2T_CHECK(Libgcc_fpcmp_parts(gptr<void>(a), gptr<void>(b)) == 1 && Libgcc_fpcmp_parts(gptr<void>(b), gptr<void>(a)) == -1 && Libgcc_fpcmp_parts(gptr<void>(a), gptr<void>(a)) == 0);
    }

    void testAtanf()
    {
        // the program's constants (fdlibm s_atanf.c) in the guest data
        static const float atanhi[4] = {4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f};
        static const float atanlo[4] = {5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f};
        static const float aT[11] = {3.3333334327e-01f, -2.0000000298e-01f, 1.4285714924e-01f, -1.1111110449e-01f, 9.0908870101e-02f, -7.6918758452e-02f,
                                     6.6610731184e-02f, -5.8335702866e-02f, 4.9768779427e-02f, -3.6531571299e-02f, 1.6285819933e-02f};
        std::memcpy(mem(kData_AtanTable), atanhi, 16);
        std::memcpy(mem(kData_AtanTable + 0x10), atanlo, 16);
        std::memcpy(mem(kData_AtanTable + 0x20), aT, 44);
        Rng rng(5);
        for (int i = 0; i < 100000; ++i)
        {
            float x;
            switch (i % 4)
            {
            case 0: x = (static_cast<int32_t>(rng.next() % 4000001) - 2000000) / 1000000.0f; break;
            case 1: x = (static_cast<int32_t>(rng.next() % 40001) - 20000) / 100.0f; break;
            case 2: x = ::ga2::floatFromBits(rng.next() & 0xbfffffffu); break;
            default: x = (static_cast<int32_t>(rng.next() % 2001) - 1000) * 1e-9f; break;
            }
            if (std::isnan(x) || std::isinf(x))
                continue;
            const float got = Libc_atanf(x);
            const float want = std::atan(x);
            GA2T_CHECK(std::fabs(got - want) <= 2e-7f * std::fabs(want) + 1e-37f);
        }
        GA2T_CHECK(Libc_atanf(0.0f) == 0.0f);
        GA2T_CHECK(Libc_atanf(1e30f) == atanhi[3] + atanlo[3]);
        GA2T_CHECK(Libc_atanf(-1e30f) == -atanhi[3] - atanlo[3]);
        GA2T_CHECK(std::fabs(Libc_atanf(1.0f) - 0.78539816f) < 1e-7f);
    }

    void testTimer()
    {
        ::ga2::store<int32_t>(kData_TickScaleInt, 60);
        ::ga2::store<float>(kData_TickScaleFloat, 2.5f);
        Rng rng(3);
        for (int i = 0; i < 20000; ++i)
        {
            const uint64_t t = ((static_cast<uint64_t>(rng.next()) << 32) | rng.next()) >> rng.below(64);
            const double dt = static_cast<double>(t);
            auto close = [](float got, double want) { return std::fabs(static_cast<double>(got) - want) <= std::fabs(want) * 4e-7 + 1e-30; };
            GA2T_CHECK(close(Timer_ConvertTicks(t, 0), dt * 60.0 / 147456000.0));
            GA2T_CHECK(close(Timer_ConvertTicks(t, 1), dt * (60.0 * 16.0) / 147456000.0));
            GA2T_CHECK(close(Timer_ConvertTicks(t, 2), dt * (60.0 * 256.0) / 147456000.0));
            GA2T_CHECK(close(Timer_ConvertTicks(t, 3), dt));
            GA2T_CHECK(Timer_ConvertTicks(t, 4) == 0.0f && Timer_ConvertTicks(t, 0x100000000ull) == 0.0f);
            GA2T_CHECK(close(Timer_ConvertTicksScaled(t, 0), dt * 250.0 / 147456000.0));
            GA2T_CHECK(close(Timer_ConvertTicksScaled(t, 1), dt * 250.0 * 16.0 / 147456000.0));
            GA2T_CHECK(close(Timer_ConvertTicksScaled(t, 2), dt * 250.0 * 256.0 / 147456000.0));
            GA2T_CHECK(close(Timer_ConvertTicksScaled(t, 3), dt * 250.0 / 60.0));
            GA2T_CHECK(Timer_ConvertTicksScaled(t, 7) == 0.0f);
        }
        GA2T_CHECK(Timer_ConvertTicks(0, 0) == 0.0f && Timer_ConvertTicks(147456000, 0) == 60.0f);
        GA2T_CHECK(Timer_ConvertTicks(0x8000000000000000ull, 3) == 9223372036854775808.0f);
    }

    void testFade()
    {
        const uint32_t o = kS + 0x1000;
        std::memset(mem(o), 0, 0x2000);
        auto setf = [&](uint32_t off, float v) { ::ga2::store<float>(o + off, v); };
        auto seti = [&](uint32_t off, int32_t v) { ::ga2::store<int32_t>(o + off, v); };
        auto alpha = [&](int i) { return ::ga2::load<uint32_t>(o + 8u * i + 4) >> 24; };
        // Game_StepFadeAlphas: three layers, duration 2.0
        seti(0x1c0c, 3);
        setf(0x1c10, 2.0f);
        setf(0x1000, 0.0f);
        setf(0x1004, 1.0f);
        setf(0x1008, 2.0f);
        for (int i = 0; i < 3; ++i)
            ::ga2::store<uint32_t>(o + 8u * i + 4, 0x11223344u);
        Game_StepFadeAlphas(0.5f, gptr<void>(o));
        GA2T_CHECK(alpha(0) == 32 && alpha(1) == 96 && alpha(2) == 0x11u);   // third layer is done: untouched
        GA2T_CHECK((::ga2::load<uint32_t>(o + 4) & 0xffffff) == 0x223344u);
        GA2T_CHECK(::ga2::load<float>(o + 0x1000) == 0.5f && ::ga2::load<float>(o + 0x1004) == 1.5f && ::ga2::load<float>(o + 0x1008) == 2.0f);
        Game_StepFadeAlphas(10.0f, gptr<void>(o));
        GA2T_CHECK(alpha(0) == 0x80 && alpha(1) == 0x80);
        // zero duration: every layer gets 0x80 in the low byte, progress cleared
        setf(0x1c10, 0.0f);
        setf(0x1000, 5.0f);
        Game_StepFadeAlphas(1.0f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<float>(o + 0x1000) == 0.0f && (::ga2::load<uint32_t>(o + 4) & 0xff) == 0xc4u);   // 0x80 or-ed into the old low byte 0x44
        // Game_StepFadeOut
        setf(0x1c10, 4.0f);
        setf(0x1000, 2.0f);
        setf(0x1004, 4.0f);
        setf(0x1008, 0.0f);
        setf(0x1c1c, 3.0f);
        setf(0x1c20, 3.0f);
        Game_StepFadeOut(1.5f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<float>(o + 0x1c1c) == 1.5f);
        GA2T_CHECK(alpha(0) == 32 && alpha(1) == 64 && alpha(2) == 0);   // 64*0.5, 128*0.5, 0
        Game_StepFadeOut(5.0f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<int32_t>(o + 0x1c0c) == 0 && ::ga2::load<int32_t>(o + 0x1c08) == 0);
        // Game_StepStagedFade, mode 1 and 2 and the empty case
        seti(0x1c08, 3);
        seti(0x1c04, 1);
        seti(0x1c0c, 0);
        setf(0x1c10, 2.0f);
        setf(0x1000, 1.0f);
        Game_StepStagedFade(0.0f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<int32_t>(o + 0x1c0c) == 3);
        seti(0x1c04, 2);
        setf(0x1c1c, 1.0f);
        Game_StepStagedFade(0.25f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<float>(o + 0x1c1c) == 0.75f);
        seti(0x1c08, 0);
        setf(0x1c1c, 1.0f);
        Game_StepStagedFade(0.25f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<float>(o + 0x1c1c) == 1.0f);
        // mode 0: remaining time of the current step runs out, the next step is started from the double library
        std::memset(mem(kData_DoubleConst_2e4648), 0, 8);
        ::ga2::store<uint64_t>(kData_DoubleConst_2e4648, bitsOf(0.5));
        seti(0x1c08, 3);
        seti(0x1c04, 0);
        seti(0x1c0c, 0);
        setf(0x1c14, 1.0f);
        setf(0x1c18, 8.0f);
        ::ga2::store<uint16_t>(o + 0x1800 + 2, 4);
        ::ga2::store<uint16_t>(o + 0x1800 + 4, 2);
        setf(0x1c10, 100.0f);
        for (int i = 0; i < 3; ++i)
            setf(0x1000 + 4 * i, 0.0f);
        Game_StepStagedFade(1.5f, gptr<void>(o));
        // step 0 consumed 1.0, step 1 started with 8 / (4 * 0.5) = 4 and has 1.5 - 1.0 = 0.5 taken from it
        GA2T_CHECK(::ga2::load<int32_t>(o + 0x1c0c) == 1 && ::ga2::load<float>(o + 0x1c14) == 3.5f);
        Game_StepStagedFade(3.5f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<int32_t>(o + 0x1c0c) == 2 && ::ga2::load<float>(o + 0x1c14) == 8.0f / (2 * 0.5f));
        Game_StepStagedFade(100.0f, gptr<void>(o));
        GA2T_CHECK(::ga2::load<int32_t>(o + 0x1c0c) == 3);
    }

    int runN4S()
    {
        installArena();
        const int before = counters().failures;
        testSoftDouble();
        testSoftParts();
        testAtanf();
        testTimer();
        testFade();
        return counters().failures - before;
    }
}
GA2_END_DISC_NS
