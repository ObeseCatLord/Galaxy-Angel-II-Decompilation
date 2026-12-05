// Art-free tests of the N5 group A natives (compiled once per disc): the newlib float math (floorf, scalbnf, copysignf, the
// sin/cos/tan kernels, the argument reduction, sinf/cosf/tanf), the dtoa helpers (hi0bits, lo0bits, b2d, ulp, ratio), the
// 64-bit integer <-> double conversions, strcasecmp, the MPEG reference image bookkeeping and the small leaf functions of
// unknown owner. Math results are compared with the host's double precision math (and long double for the reduction) within
// the accuracy of the algorithm, exact values and special cases with hand-computed results; the dtoa helpers with
// independently written models; the list and record functions with hand-built guest structures. The real check against the
// original code is the lockstep harness.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_a.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kObj2 = 0x00810000u;
        constexpr uint32_t kOut = 0x00820000u;
        constexpr uint32_t kStack = 0x01c00000u;
        constexpr long double kPio2L = 1.57079632679489661923132169163975144L;

        uint32_t R32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        void W32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        uint16_t R16(uint32_t a) { return ::ga2::load<uint16_t>(a); }
        void W16(uint32_t a, uint16_t v) { ::ga2::store<uint16_t>(a, v); }
        uint8_t R8(uint32_t a) { return ::ga2::load<uint8_t>(a); }
        void W8(uint32_t a, uint8_t v) { ::ga2::store<uint8_t>(a, v); }
        uint64_t R64(uint32_t a) { return ::ga2::load<uint64_t>(a); }
        void W64(uint32_t a, uint64_t v) { ::ga2::store<uint64_t>(a, v); }
        float RF(uint32_t a) { return ::ga2::load<float>(a); }
        void WF(uint32_t a, float v) { ::ga2::store<float>(a, v); }

        uint32_t fb(float f) { return ::ga2::bitsOfFloat(f); }
        float bf(uint32_t b) { return ::ga2::floatFromBits(b); }
        uint64_t db(double d)
        {
            uint64_t u;
            std::memcpy(&u, &d, 8);
            return u;
        }
        double bd(uint64_t u)
        {
            double d;
            std::memcpy(&d, &u, 8);
            return d;
        }
        int64_t ulpDiff(uint64_t a, uint64_t b)
        {
            const int64_t x = static_cast<int64_t>(a), y = static_cast<int64_t>(b);
            return x > y ? x - y : y - x;
        }
        // |got - ref| <= rel * |ref| + abs
        bool near(double got, double ref, double rel, double absTol)
        {
            return std::fabs(got - ref) <= rel * std::fabs(ref) + absTol;
        }

        const uint32_t kTwoOverPiTab[197] = {
            0xa2, 0xf9, 0x83, 0x6e, 0x4e, 0x44, 0x15, 0x29, 0xfc, 0x27, 0x57, 0xd1, 0xf5, 0x34, 0xdd, 
            0xc0, 0xdb, 0x62, 0x95, 0x99, 0x3c, 0x43, 0x90, 0x41, 0xfe, 0x51, 0x63, 0xab, 0xde, 0xbb, 
            0xc5, 0x61, 0xb7, 0x24, 0x6e, 0x3a, 0x42, 0x4d, 0xd2, 0xe0, 0x06, 0x49, 0x2e, 0xea, 0x09, 
            0xd1, 0x92, 0x1c, 0xfe, 0x1d, 0xeb, 0x1c, 0xb1, 0x29, 0xa7, 0x3e, 0xe8, 0x82, 0x35, 0xf5, 
            0x2e, 0xbb, 0x44, 0x84, 0xe9, 0x9c, 0x70, 0x26, 0xb4, 0x5f, 0x7e, 0x41, 0x39, 0x91, 0xd6, 
            0x39, 0x83, 0x53, 0x39, 0xf4, 0x9c, 0x84, 0x5f, 0x8b, 0xbd, 0xf9, 0x28, 0x3b, 0x1f, 0xf8, 
            0x97, 0xff, 0xde, 0x05, 0x98, 0x0f, 0xef, 0x2f, 0x11, 0x8b, 0x5a, 0x0a, 0x6d, 0x1f, 0x6d, 
            0x36, 0x7e, 0xcf, 0x27, 0xcb, 0x09, 0xb7, 0x4f, 0x46, 0x3f, 0x66, 0x9e, 0x5f, 0xea, 0x2d, 
            0x75, 0x27, 0xba, 0xc7, 0xeb, 0xe5, 0xf1, 0x7b, 0x3d, 0x07, 0x39, 0xf7, 0x8a, 0x52, 0x92, 
            0xea, 0x6b, 0xfb, 0x5f, 0xb1, 0x1f, 0x8d, 0x5d, 0x08, 0x56, 0x03, 0x30, 0x46, 0xfc, 0x7b, 
            0x6b, 0xab, 0xf0, 0xcf, 0xbc, 0x20, 0x9a, 0xf4, 0x36, 0x1d, 0xa9, 0xe3, 0x91, 0x61, 0x5e, 
            0xe6, 0x1b, 0x08, 0x65, 0x99, 0x85, 0x5f, 0x14, 0xa0, 0x68, 0x40, 0x8d, 0xff, 0xd8, 0x80, 
            0x4d, 0x73, 0x27, 0x31, 0x06, 0x06, 0x15, 0x56, 0xca, 0x73, 0xa8, 0xc9, 0x60, 0xe2, 0x7b, 
            0xc0, 0x8c};
        const uint32_t kNpio2HwTab[32] = {
            0x3fc90f00u, 0x40490f00u, 0x4096cb00u, 0x40c90f00u, 0x40fb5300u, 0x4116cb00u, 0x412fed00u, 0x41490f00u, 0x41623100u, 0x417b5300u, 0x418a3a00u, 0x4196cb00u, 0x41a35c00u, 0x41afed00u, 0x41bc7e00u, 
            0x41c90f00u, 0x41d5a000u, 0x41e23100u, 0x41eec200u, 0x41fb5300u, 0x4203f200u, 0x420a3a00u, 0x42108300u, 0x4216cb00u, 0x421d1400u, 0x42235c00u, 0x4229a500u, 0x422fed00u, 0x42363600u, 0x423c7e00u, 
            0x4242c700u, 0x42490f00u};
        const uint32_t kPIo2Tab[8] = {0x3fc90000u, 0x39f00000u, 0x37d9ffffu, 0x33a20000u, 0x2e83ffffu, 0x2b4fffffu, 0x27c1ffffu, 0x22cfffffu};
        const uint32_t kTanTTab[13] = {0x3eaaaaabu, 0x3e088889u, 0x3d5d0dd1u, 0x3cb327a3u, 0x3c11371eu, 0x3b6b6916u, 0x3abede47u, 0x3a1a26c7u, 0x398137b8u, 0x38a3f445u, 0x3895c07au, 0xb79bae5eu, 0x37d95384u};

        // the math library's constant tables (newlib/fdlibm values, as the program carries them in .rodata)
        void setupTables()
        {
            const uint32_t jk[4] = {4, 7, 9, 9}; // [3] is not in the program's table (a pad word); the prec 3 test needs it
            for (uint32_t i = 0; i < 4; ++i)
                W32(kData_InitJk + 4 * i, jk[i]);
            for (uint32_t i = 0; i < 8; ++i)
                W32(kData_PIo2 + 4 * i, kPIo2Tab[i]);
            for (uint32_t i = 0; i < 32; ++i)
                W32(kData_Npio2Hw + 4 * i, kNpio2HwTab[i]);
            for (uint32_t i = 0; i < 197; ++i)
                W32(kData_TwoOverPi + 4 * i, kTwoOverPiTab[i]);
            for (uint32_t i = 0; i < 13; ++i)
                W32(kData_TanT + 4 * i, kTanTTab[i]);
        }

        // the guest stack the GuestFrame functions use
        void setupStack()
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }

        // ------------------------------------------------------------------------------------------------ small float functions

        void testCopysignFloor()
        {
            GA2T_CHECK(fb(Libc_copysignf(1.5f, -2.0f)) == fb(-1.5f));
            GA2T_CHECK(fb(Libc_copysignf(-3.0f, 2.0f)) == fb(3.0f));
            GA2T_CHECK(fb(Libc_copysignf(0.0f, -0.0f)) == 0x80000000u);
            GA2T_CHECK(fb(Libc_copysignf(-0.0f, 1.0f)) == 0u);
            GA2T_CHECK(fb(Libc_copysignf(bf(0x7fc12345u), bf(0x80000000u))) == 0xffc12345u); // payload kept, sign replaced

            // floorf against the host's floor: every case except negative denormals, which the original leaves unchanged
            const float vals[] = {0.0f, -0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.5f, -1.5f, 2.999f, -2.001f, -2.5f, 8388607.5f, -8388607.5f,
                                  8388608.0f, 1e10f, -1e10f, 1e-30f, -1e-30f, 1e-40f, 0.99999994f, -0.99999994f, 123.0f, -123.0f, 123.75f, -123.75f};
            for (float v : vals)
                GA2T_CHECK(fb(Libc_floorf(v)) == fb(std::floor(v)));
            // negative denormal: not changed (bits <= 0x7fffff are kept)
            GA2T_CHECK(fb(Libc_floorf(bf(0x80000001u))) == 0x80000001u);
            GA2T_CHECK(fb(Libc_floorf(bf(0x807fffffu))) == 0x807fffffu);
            // infinity and NaN come back unchanged
            GA2T_CHECK(fb(Libc_floorf(bf(0x7f800000u))) == 0x7f800000u);
            GA2T_CHECK(fb(Libc_floorf(bf(0xff800000u))) == 0xff800000u);
            GA2T_CHECK(fb(Libc_floorf(bf(0x7fc00001u))) == 0x7fc00001u);
            Rng rng(21);
            for (int i = 0; i < 4000; ++i)
            {
                const uint32_t b = rng.next() ^ (rng.next() << 7);
                const float v = bf(b);
                if ((b & 0x7f800000u) == 0x7f800000u)
                    continue; // inf / nan done above
                if ((b & 0x80000000u) != 0 && (b & 0x7f800000u) == 0 && (b & 0x7fffffu) != 0)
                    continue; // negative denormal done above
                GA2T_CHECK(fb(Libc_floorf(v)) == fb(std::floor(v)));
            }
        }

        void testScalbn()
        {
            GA2T_CHECK(fb(Libc_scalbnf(1.0f, 3)) == fb(8.0f));
            GA2T_CHECK(fb(Libc_scalbnf(1.5f, -2)) == fb(0.375f));
            GA2T_CHECK(fb(Libc_scalbnf(3.0f, 10)) == fb(3072.0f));
            GA2T_CHECK(fb(Libc_scalbnf(-3.0f, 10)) == fb(-3072.0f));
            GA2T_CHECK(fb(Libc_scalbnf(0.0f, 5)) == 0u);                     // zero and denormals come back unchanged
            GA2T_CHECK(fb(Libc_scalbnf(-0.0f, 5)) == 0x80000000u);
            GA2T_CHECK(fb(Libc_scalbnf(bf(0x00000100u), 9)) == 0x00000100u);
            GA2T_CHECK(fb(Libc_scalbnf(1.0f, 127)) == 0x7f000000u);          // exponent 254
            GA2T_CHECK(fb(Libc_scalbnf(1.0f, 128)) == 0x7f800000u);          // exponent 255 is patched in as it is
            GA2T_CHECK(fb(Libc_scalbnf(1.0f, -126)) == 0x00800000u);         // exponent 1: the smallest normal
            GA2T_CHECK(fb(Libc_scalbnf(1.0f, -127)) == 0u);                  // exponent 0: underflow, no denormal result
            const float big = Libc_scalbnf(1.0f, 200);                       // overflow: copysign(1e30) * 1e30
            GA2T_CHECK(big >= 3.0e38f);
            const float nbig = Libc_scalbnf(-1.0f, 200);
            GA2T_CHECK(nbig <= -3.0e38f);
            const float tiny = Libc_scalbnf(1.0f, -200);                     // underflow: copysign(1e-30) * 1e-30 = +0
            GA2T_CHECK(fb(tiny) == 0u);
            const float ntiny = Libc_scalbnf(-1.0f, -200);
            GA2T_CHECK(fb(ntiny) == 0x80000000u);
            // random: exact scaling when the exponent stays in 1..254
            Rng rng(22);
            for (int i = 0; i < 2000; ++i)
            {
                const uint32_t b = rng.next() | 0x00800000u;
                const float v = bf((b & 0x807fffffu) | ((100u + rng.below(60)) << 23));
                const int32_t n = static_cast<int32_t>(rng.below(81)) - 40;
                GA2T_CHECK(fb(Libc_scalbnf(v, n)) == fb(std::ldexp(v, n)));
            }
        }

        // ------------------------------------------------------------------------------------------------ kernels

        void testKernels()
        {
            // exact special cases
            GA2T_CHECK(fb(Libc_kernel_sinf(0.0f, 0.0f, 0)) == 0u);
            GA2T_CHECK(fb(Libc_kernel_sinf(-0.0f, 0.0f, 0)) == 0x80000000u);
            GA2T_CHECK(fb(Libc_kernel_sinf(1e-9f, 0.0f, 0)) == fb(1e-9f));
            GA2T_CHECK(fb(Libc_kernel_cosf(0.0f, 0.0f)) == fb(1.0f));
            GA2T_CHECK(fb(Libc_kernel_cosf(1e-9f, 0.0f)) == fb(1.0f));
            GA2T_CHECK(fb(Libc_kernel_tanf(1e-9f, 0.0f, 1)) == fb(1e-9f));
            GA2T_CHECK(fb(Libc_kernel_tanf(-0.0f, 0.0f, 1)) == 0x80000000u);
            GA2T_CHECK(fb(Libc_kernel_tanf(1e-9f, 0.0f, -1)) == fb(-1.0f / 1e-9f));
            GA2T_CHECK(fb(Libc_kernel_tanf(0.0f, 0.0f, -1)) == fb(3.402823466e+38f)); // 1 / |0| with the FPU's divide by zero

            const float xs[] = {1e-5f, 0.001f, 0.01f, 0.1f, 0.25f, 0.3f, 0.31f, 0.5f, 0.6f, 0.67f, 0.6744f, 0.675f, 0.7f, 0.78f, 0.785f};
            for (float x0 : xs)
            {
                for (int s = 0; s < 2; ++s)
                {
                    const float x = s ? -x0 : x0;
                    const double xd = x;
                    GA2T_CHECK(near(Libc_kernel_sinf(x, 0.0f, 0), std::sin(xd), 3e-7, 1e-30));
                    GA2T_CHECK(near(Libc_kernel_sinf(x, 0.0f, 1), std::sin(xd), 3e-7, 1e-30));
                    GA2T_CHECK(near(Libc_kernel_cosf(x, 0.0f), std::cos(xd), 3e-7, 1e-30));
                    GA2T_CHECK(near(Libc_kernel_tanf(x, 0.0f, 1), std::tan(xd), 6e-7, 1e-30));
                    GA2T_CHECK(near(Libc_kernel_tanf(x, 0.0f, -1), -1.0 / std::tan(xd), 6e-7, 1e-30));
                    // with a tail y: sin(x + y), cos(x + y), tan(x + y)
                    const float y = 2.5e-8f;
                    GA2T_CHECK(near(Libc_kernel_sinf(x, y, 1), std::sin(xd + y), 3e-7, 1e-30));
                    GA2T_CHECK(near(Libc_kernel_cosf(x, y), std::cos(xd + y), 3e-7, 1e-30));
                    GA2T_CHECK(near(Libc_kernel_tanf(x, y, 1), std::tan(xd + y), 6e-7, 1e-30));
                }
            }
            // the sin kernel's ix cut: |x| just below and above 2^-27 (0x32000000)
            GA2T_CHECK(fb(Libc_kernel_sinf(bf(0x31ffffffu), 0.0f, 0)) == 0x31ffffffu);
            GA2T_CHECK(near(Libc_kernel_sinf(bf(0x32000001u), 0.0f, 0), static_cast<double>(bf(0x32000001u)), 1e-7, 0));
        }

        // ------------------------------------------------------------------------------------------------ reduction, sinf, cosf, tanf

        // The original's reduction of a large argument (|x| above 2^7 * pi/2) has a defect (newlib's k_rem_pio2f takes the
        // rounding bit of the last chunk as iq[jz-1] >> 8 when q0 == 0, which is always 0): when the exponent offset e0 =
        // (exponent field - 134) is a positive multiple of 8 the quotient is floored instead of rounded, so the remainder
        // lies in [0, pi/2) and n is one less than the nearest multiple whenever the fraction is 0.5 or more. The native
        // reproduces it (the listing reads `sra s6, v1, 8`); the models below follow it.
        bool largeArg(float x) { return (fb(x) & 0x7fffffffu) > 0x43490f80u; }
        bool flooredReduction(float x)
        {
            if (!largeArg(x))
                return false;
            const int32_t e0 = static_cast<int32_t>((fb(x) & 0x7fffffffu) >> 23) - 134;
            return e0 > 0 && (e0 % 8) == 0;
        }
        // |x| / (pi/2) with its fraction in [0, 1)
        long double quotient(float x) { return std::fabs(static_cast<long double>(x)) / kPio2L; }
        // the inputs whose sin/cos/tan the original's defect makes inaccurate (a floored reduction with fraction >= 0.5)
        bool inaccurateOriginal(float x)
        {
            if (!flooredReduction(x))
                return false;
            const long double q = quotient(x);
            return q - floorl(q) > 0.5L - 1e-3L;
        }

        void checkRem(float x)
        {
            const bool neg = x < 0;
            const bool floored = flooredReduction(x);
            const long double q = quotient(x);
            long long nr;
            if (floored)
            {
                const long double fr = q - floorl(q);
                if (fr < 1e-4L || fr > 1.0L - 1e-4L)
                    return; // too near an integer: the float arithmetic may take the other neighbour
                nr = static_cast<long long>(floorl(q));
            }
            else
            {
                nr = llroundl(q);
                if (fabsl(q - static_cast<long double>(nr)) > 0.5L - 1e-4L)
                    return; // too near a tie: the float arithmetic may take the other neighbour
            }
            const int32_t n = Libc_ieee754_rem_pio2f(x, gptr<float>(kOut));
            const float y0 = RF(kOut);
            const float y1 = RF(kOut + 4);
            const long double rr = std::fabs(static_cast<long double>(x)) - static_cast<long double>(nr) * kPio2L;
            const double expectSum = neg ? -static_cast<double>(rr) : static_cast<double>(rr);
            const bool sumOk = std::fabs((static_cast<double>(y0) + static_cast<double>(y1)) - expectSum) <= 2e-9;
            int32_t expectN;
            if (!largeArg(x))
                expectN = static_cast<int32_t>(neg ? -nr : nr);
            else
                expectN = static_cast<int32_t>(neg ? -(nr & 7) : (nr & 7));
            if (!sumOk || n != expectN)
                std::fprintf(stderr, "rem_pio2f x=%.9g (0x%08x) n=%d expect n=%d (nr=%lld) y0=%.9g y1=%.9g expect sum=%.12g floored=%d\n",
                             static_cast<double>(x), fb(x), n, expectN, nr, static_cast<double>(y0), static_cast<double>(y1), expectSum, floored ? 1 : 0);
            GA2T_CHECK(sumOk);
            GA2T_CHECK(n == expectN);
        }

        void testReduction()
        {
            // |x| <= pi/4: y = (x, 0), n = 0, nothing else touched
            W32(kOut, 0xdeadbeefu);
            W32(kOut + 4, 0xdeadbeefu);
            GA2T_CHECK(Libc_ieee754_rem_pio2f(0.5f, gptr<float>(kOut)) == 0 && fb(RF(kOut)) == fb(0.5f) && R32(kOut + 4) == 0u);
            GA2T_CHECK(Libc_ieee754_rem_pio2f(-0.7f, gptr<float>(kOut)) == 0 && fb(RF(kOut)) == fb(-0.7f) && R32(kOut + 4) == 0u);
            GA2T_CHECK(Libc_ieee754_rem_pio2f(bf(0x3f490fd8u), gptr<float>(kOut)) == 0); // the last bit pattern that is not reduced
            // hand-checked quadrants
            GA2T_CHECK(Libc_ieee754_rem_pio2f(1.0f, gptr<float>(kOut)) == 1);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) - (1.0 - 1.5707963267948966)) < 1e-10);
            GA2T_CHECK(Libc_ieee754_rem_pio2f(-1.0f, gptr<float>(kOut)) == -1);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) - (1.5707963267948966 - 1.0)) < 1e-10);
            GA2T_CHECK(Libc_ieee754_rem_pio2f(3.0f, gptr<float>(kOut)) == 2);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) - (3.0 - 3.1415926535897931)) < 1e-9);
            // near pi/2 (the three constant branch of the n = +-1 case)
            const float nearPio2 = bf(0x3fc90fdbu);
            GA2T_CHECK(Libc_ieee754_rem_pio2f(nearPio2, gptr<float>(kOut)) == 1);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) - static_cast<double>(static_cast<long double>(nearPio2) - kPio2L)) < 1e-12);
            GA2T_CHECK(Libc_ieee754_rem_pio2f(-nearPio2, gptr<float>(kOut)) == -1);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) + static_cast<double>(static_cast<long double>(nearPio2) - kPio2L)) < 1e-12);

            const float fixed[] = {0.8f, 1.2f, 2.0f, 2.3f, 2.4f, 3.14159274f, 4.0f, 5.5f, 6.28318548f, 10.0f, 25.0f, 50.0f, 100.0f, 127.0f,
                                   200.0f, 201.0f, 201.2f, 250.0f, 300.0f, 1000.0f, 12345.678f, 1e5f, 1e6f, 1e7f, 1e9f, 3.0e8f};
            for (float x : fixed)
            {
                checkRem(x);
                checkRem(-x);
            }
            // random: medium and large magnitudes
            Rng rng(23);
            for (int i = 0; i < 600; ++i)
            {
                const double u = rng.next() / 4294967296.0;
                const double lx = std::log(0.8) + u * (std::log(1e9) - std::log(0.8));
                const float x = static_cast<float>(std::exp(lx));
                checkRem(x);
                checkRem(-x);
            }
            // a medium range value with n >= 32 (the table is not consulted) and one that hits the npio2_hw compare
            checkRem(80.0f);
            checkRem(bf(0x42490f00u)); // npio2_hw[31]
            checkRem(bf(0x4242c700u)); // npio2_hw[30]
        }

        void testKernelRem()
        {
            // 1000.0f scaled: e0 = (0x447a0000 >> 23) - 134 = 2, z = 250.0 -> chunks (250, 0, 0), nx = 1
            const uint32_t kTx = kObj;
            WF(kTx, 250.0f);
            WF(kTx + 4, 0.0f);
            WF(kTx + 8, 0.0f);
            const long double xl = 1000.0L;
            const long long nr = llroundl(xl / kPio2L); // 637
            const long double rr = xl - static_cast<long double>(nr) * kPio2L;
            const int32_t n = Libc_kernel_rem_pio2f(gptr<float>(kTx), gptr<float>(kOut), 2, 1, 2, gptr<int32_t>(kData_TwoOverPi));
            GA2T_CHECK(n == static_cast<int32_t>(nr & 7));
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) - static_cast<double>(rr)) < 1e-9);
            // prec 1 is the same code as prec 2
            W32(kOut, 0);
            W32(kOut + 4, 0);
            const int32_t n1 = Libc_kernel_rem_pio2f(gptr<float>(kTx), gptr<float>(kOut), 2, 1, 1, gptr<int32_t>(kData_TwoOverPi));
            GA2T_CHECK(n1 == n);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) - static_cast<double>(rr)) < 1e-6); // jk = 7: less terms
            // prec 0: one value, the float sum
            W32(kOut, 0);
            W32(kOut + 4, 0x12345678u);
            const int32_t n0 = Libc_kernel_rem_pio2f(gptr<float>(kTx), gptr<float>(kOut), 2, 1, 0, gptr<int32_t>(kData_TwoOverPi));
            GA2T_CHECK(n0 == n);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) - static_cast<double>(rr)) < 1e-6);
            GA2T_CHECK(R32(kOut + 4) == 0x12345678u); // y[1] untouched
            // prec 3 (three values; the program's init_jk has no entry 3, the test table gives 9)
            W32(kOut + 8, 0);
            const int32_t n3 = Libc_kernel_rem_pio2f(gptr<float>(kTx), gptr<float>(kOut), 2, 1, 3, gptr<int32_t>(kData_TwoOverPi));
            GA2T_CHECK(n3 == n);
            GA2T_CHECK(std::fabs(static_cast<double>(RF(kOut)) + RF(kOut + 4) + RF(kOut + 8) - static_cast<double>(rr)) < 1e-9);
            // a precision outside 0..3 writes nothing but still returns n & 7 (init_jk[-1] is read: the test puts 9 there)
            W32(kData_InitJk - 4, 9);
            W32(kOut, 0x11111111u);
            const int32_t nm = Libc_kernel_rem_pio2f(gptr<float>(kTx), gptr<float>(kOut), 2, 1, -1, gptr<int32_t>(kData_TwoOverPi));
            GA2T_CHECK(nm == n && R32(kOut) == 0x11111111u);
            W32(kData_InitJk - 4, 0);

            // sweep of large arguments through the exported reduction (hits the recompute and chop paths now and then)
            Rng rng(24);
            for (int i = 0; i < 400; ++i)
            {
                const double u = rng.next() / 4294967296.0;
                const float x = static_cast<float>(std::exp(std::log(201.0) + u * (std::log(1e9) - std::log(201.0))));
                checkRem(x);
            }
        }

        // sinf/cosf/tanf against the host in double. The tan tolerance grows with the slope (1 + tan^2): the reduced argument
        // is good to about 5e-9 absolute. Inputs the original's reduction defect spoils are skipped.
        void checkTrig(float x)
        {
            if (inaccurateOriginal(x))
                return;
            const double xd = x;
            const double s = std::sin(xd), c = std::cos(xd), tn = std::tan(xd);
            const float gs = Libc_sinf(x), gc = Libc_cosf(x), gt = Libc_tanf(x);
            const bool okS = near(gs, s, 4e-7, 1e-11); // absolute part: float pi/2 in the reduction near the zeros
            const bool okC = near(gc, c, 4e-7, 1e-11);
            const bool okT = std::fabs(static_cast<double>(gt) - tn) <= 1e-6 * std::fabs(tn) + 5e-9 * (1.0 + tn * tn);
            if (!okS || !okC || !okT)
                std::fprintf(stderr, "trig x=%.9g (0x%08x) sin %.9g/%.9g cos %.9g/%.9g tan %.9g/%.9g\n", xd, fb(x), static_cast<double>(gs), s,
                             static_cast<double>(gc), c, static_cast<double>(gt), tn);
            GA2T_CHECK(okS);
            GA2T_CHECK(okC);
            GA2T_CHECK(okT);
        }

        void testTrig()
        {
            GA2T_CHECK(fb(Libc_sinf(0.0f)) == 0u);
            GA2T_CHECK(fb(Libc_sinf(-0.0f)) == 0x80000000u);
            GA2T_CHECK(fb(Libc_sinf(1e-10f)) == fb(1e-10f));
            GA2T_CHECK(fb(Libc_cosf(0.0f)) == fb(1.0f));
            GA2T_CHECK(fb(Libc_cosf(1e-10f)) == fb(1.0f));
            GA2T_CHECK(fb(Libc_tanf(0.0f)) == 0u);
            GA2T_CHECK(fb(Libc_tanf(-0.0f)) == 0x80000000u);
            GA2T_CHECK(near(Libc_sinf(1.0f), std::sin(1.0), 3e-7, 0));
            GA2T_CHECK(near(Libc_cosf(1.0f), std::cos(1.0), 3e-7, 0));
            GA2T_CHECK(near(Libc_tanf(1.0f), std::tan(1.0), 6e-7, 0));

            const float fixed[] = {0.1f, 0.5f, 0.7853f, 0.78539816f, 0.8f, 1.0f, 1.5f, 1.5707963f, 1.5707964f, 2.0f, 2.356f, 2.4f, 3.0f,
                                   3.14159274f, 4.0f, 4.712389f, 5.0f, 6.0f, 6.28318548f, 10.0f, 50.0f, 100.0f, 127.0f, 200.0f, 201.0f, 250.0f,
                                   300.0f, 1000.0f, 12345.678f, 1e5f, 1e6f, 1e7f, 1e9f};
            for (float x0 : fixed)
            {
                for (int s = 0; s < 2; ++s)
                {
                    const float x = s ? -x0 : x0;
                    const double xd = x;
                    checkTrig(x);
                }
            }
            Rng rng(25);
            for (int i = 0; i < 500; ++i)
            {
                const double u = rng.next() / 4294967296.0;
                const float x = static_cast<float>((u - 0.5) * 2.0 * std::exp(rng.below(1000) / 1000.0 * std::log(2e5)));
                checkTrig(x);
            }
            // symmetries: sin odd, cos even, tan odd
            for (float x : {0.3f, 1.2f, 2.7f, 9.0f, 777.0f})
            {
                GA2T_CHECK(fb(Libc_sinf(-x)) == fb(-Libc_sinf(x)));
                GA2T_CHECK(fb(Libc_cosf(-x)) == fb(Libc_cosf(x)));
                GA2T_CHECK(fb(Libc_tanf(-x)) == fb(-Libc_tanf(x)));
            }
        }

        // ------------------------------------------------------------------------------------------------ dtoa helpers

        void testBits()
        {
            GA2T_CHECK(Libc_hi0bits(0) == 32);
            GA2T_CHECK(Libc_hi0bits(1) == 31);
            GA2T_CHECK(Libc_hi0bits(0x80000000u) == 0);
            GA2T_CHECK(Libc_hi0bits(0xffffffffu) == 0);
            GA2T_CHECK(Libc_hi0bits(0x00010000u) == 15);
            GA2T_CHECK(Libc_hi0bits(0x0000ffffu) == 16);
            GA2T_CHECK(Libc_hi0bits(0x40000000u) == 1);
            Rng rng(26);
            for (int i = 0; i < 3000; ++i)
            {
                const uint32_t v = rng.next() >> rng.below(32);
                const int32_t expect = v == 0 ? 32 : __builtin_clz(v);
                GA2T_CHECK(Libc_hi0bits(v) == expect);
            }

            struct Lo
            {
                uint32_t in, ret, out;
            };
            const Lo cases[] = {{0u, 32u, 0u},          {1u, 0u, 1u},           {2u, 1u, 1u},           {4u, 2u, 1u},        {8u, 3u, 1u},
                                {0x80000000u, 31u, 1u}, {0x00100000u, 20u, 1u}, {0x12340000u, 18u, 0x48du}, {0x13u, 0u, 0x13u},  {6u, 1u, 3u},
                                {12u, 2u, 3u},          {0x30u, 4u, 3u},        {0x10000u, 16u, 1u},    {0x100u, 8u, 1u}};
            for (const Lo &c : cases)
            {
                W32(kOut, c.in);
                const int32_t r = Libc_lo0bits(gptr<uint32_t>(kOut));
                GA2T_CHECK(static_cast<uint32_t>(r) == c.ret);
                GA2T_CHECK(R32(kOut) == c.out);
            }
            for (int i = 0; i < 3000; ++i)
            {
                const uint32_t v = (rng.next() | 1u) << rng.below(32);
                if (v == 0)
                    continue;
                W32(kOut, v);
                const int32_t r = Libc_lo0bits(gptr<uint32_t>(kOut));
                GA2T_CHECK(r == __builtin_ctz(v));
                GA2T_CHECK(R32(kOut) == (v >> __builtin_ctz(v)));
            }
        }

        // a Bigint at addr with the given words (least significant first): +0x10 word count, +0x14 the words
        void putBig(uint32_t addr, const std::vector<uint32_t> &w)
        {
            W32(addr + 0x10, static_cast<uint32_t>(w.size()));
            for (size_t i = 0; i < w.size(); ++i)
                W32(addr + 0x14 + 4 * static_cast<uint32_t>(i), w[i]);
        }

        // the model of _b2d: the top 53 bits of the number (truncated), as a double in [1, 2); e = bit length of the top word
        uint64_t modelB2d(const std::vector<uint32_t> &w, int32_t &e)
        {
            const size_t n = w.size();
            const uint32_t y = w[n - 1];
            const int32_t clz = y == 0 ? 32 : __builtin_clz(y);
            e = 32 - clz;
            const uint32_t z = n >= 2 ? w[n - 2] : 0u;
            const uint32_t y2 = n >= 3 ? w[n - 3] : 0u;
            unsigned __int128 v = (static_cast<unsigned __int128>(y) << 64) | (static_cast<unsigned __int128>(z) << 32) | y2;
            const int bitlen = (32 - clz) + 64; // y == 0 is not tested
            const unsigned __int128 m = v >> (bitlen - 53);
            return 0x3ff0000000000000ull | (static_cast<uint64_t>(m) & 0x000fffffffffffffull);
        }

        void testB2dUlpRatio()
        {
            // hand-computed
            putBig(kObj, {1u});
            W32(kOut, 0xffffffffu);
            GA2T_CHECK(Libc_b2d(gptr<void>(kObj), gptr<int32_t>(kOut)) == 0x3ff0000000000000ull && R32(kOut) == 1u);
            putBig(kObj, {3u});
            GA2T_CHECK(Libc_b2d(gptr<void>(kObj), gptr<int32_t>(kOut)) == 0x3ff8000000000000ull && R32(kOut) == 2u);
            putBig(kObj, {0xffffffffu});
            GA2T_CHECK(Libc_b2d(gptr<void>(kObj), gptr<int32_t>(kOut)) == 0x3fffffffffe00000ull && R32(kOut) == 32u);
            putBig(kObj, {0x80000000u, 1u});
            GA2T_CHECK(Libc_b2d(gptr<void>(kObj), gptr<int32_t>(kOut)) == 0x3ff8000000000000ull && R32(kOut) == 1u);
            Rng rng(27);
            for (int i = 0; i < 3000; ++i)
            {
                const size_t n = 1 + rng.below(4);
                std::vector<uint32_t> w(n);
                for (auto &x : w)
                    x = rng.next() << rng.below(20) | rng.below(2);
                w[n - 1] = (rng.next() >> rng.below(31)) | 1u; // a non-zero top word of random length
                putBig(kObj, w);
                int32_t e = 0;
                const uint64_t expect = modelB2d(w, e);
                const uint64_t got = Libc_b2d(gptr<void>(kObj), gptr<int32_t>(kOut));
                GA2T_CHECK(got == expect);
                GA2T_CHECK(static_cast<int32_t>(R32(kOut)) == e);
            }

            // ulp: 2^(E - 1075) for the exponent field E (E = 0 and 1 give the smallest denormal)
            const int exps[] = {0, 1, 2, 19, 20, 21, 30, 31, 32, 33, 51, 52, 53, 54, 100, 1023, 1500, 2046, 2047};
            for (int E : exps)
            {
                for (int s = 0; s < 2; ++s)
                {
                    const uint64_t x = (static_cast<uint64_t>(s) << 63) | (static_cast<uint64_t>(E) << 52) | 0x000a5a5a5a5a5a5aull;
                    const int ee = E < 1 ? 1 : E;
                    const uint64_t expect = db(std::ldexp(1.0, ee - 1075));
                    GA2T_CHECK(Libc_ulp(x) == expect);
                }
            }

            // ratio: hand-computed and a random sweep against the long double quotient
            putBig(kObj, {3u});
            putBig(kObj2, {2u});
            GA2T_CHECK(Libc_ratio(gptr<void>(kObj), gptr<void>(kObj2)) == db(1.5));
            putBig(kObj, {6u});
            GA2T_CHECK(Libc_ratio(gptr<void>(kObj), gptr<void>(kObj2)) == db(3.0));
            putBig(kObj, {1u});
            putBig(kObj2, {4u});
            GA2T_CHECK(Libc_ratio(gptr<void>(kObj), gptr<void>(kObj2)) == db(0.25));
            for (int i = 0; i < 1500; ++i)
            {
                const size_t na = 1 + rng.below(3), nb = 1 + rng.below(3);
                std::vector<uint32_t> a(na), b(nb);
                for (auto &x : a)
                    x = rng.next();
                for (auto &x : b)
                    x = rng.next();
                a[na - 1] = (rng.next() >> rng.below(31)) | 1u;
                b[nb - 1] = (rng.next() >> rng.below(31)) | 1u;
                putBig(kObj, a);
                putBig(kObj2, b);
                long double av = 0, bv = 0;
                for (size_t k = na; k-- > 0;)
                    av = av * 4294967296.0L + a[k];
                for (size_t k = nb; k-- > 0;)
                    bv = bv * 4294967296.0L + b[k];
                const double got = bd(Libc_ratio(gptr<void>(kObj), gptr<void>(kObj2)));
                const double expect = static_cast<double>(av / bv);
                GA2T_CHECK(std::fabs(got - expect) <= 1e-13 * std::fabs(expect));
            }
        }

        // ------------------------------------------------------------------------------------------------ compiler runtime

        void testLibgcc()
        {
            setupStack();
            // dptoul
            GA2T_CHECK(Libgcc_dptoul(db(0.0)) == 0u);
            GA2T_CHECK(Libgcc_dptoul(db(-0.0)) == 0u);
            GA2T_CHECK(Libgcc_dptoul(db(1.0)) == 1u);
            GA2T_CHECK(Libgcc_dptoul(db(2.5)) == 2u);
            GA2T_CHECK(Libgcc_dptoul(db(0.5)) == 0u);
            GA2T_CHECK(Libgcc_dptoul(db(1e9)) == 1000000000u);
            GA2T_CHECK(Libgcc_dptoul(db(4294967295.0)) == 0xffffffffu);
            GA2T_CHECK(Libgcc_dptoul(db(4294967296.0)) == 0xffffffffu); // exponent 32: saturates
            GA2T_CHECK(Libgcc_dptoul(db(-1.0)) == 0u);
            GA2T_CHECK(Libgcc_dptoul(0x7ff0000000000000ull) == 0xffffffffu); // +infinity
            GA2T_CHECK(Libgcc_dptoul(0xfff0000000000000ull) == 0u);          // -infinity (sign first)
            GA2T_CHECK(Libgcc_dptoul(0x7ff8000000000000ull) == 0u);          // NaN

            // __floatdidf: within 2 units of the host's conversion (the soft library truncates)
            GA2T_CHECK(Libgcc_floatdidf(0) == db(0.0));
            GA2T_CHECK(Libgcc_floatdidf(1) == db(1.0));
            GA2T_CHECK(Libgcc_floatdidf(static_cast<uint64_t>(-1ll)) == db(-1.0));
            GA2T_CHECK(Libgcc_floatdidf(0x8000000000000000ull) == db(-9223372036854775808.0));
            GA2T_CHECK(Libgcc_floatdidf(4294967296ull) == db(4294967296.0));
            GA2T_CHECK(Libgcc_floatdidf(static_cast<uint64_t>(-4294967296ll)) == db(-4294967296.0));
            GA2T_CHECK(Libgcc_floatdidf(123456789012345ull) == db(123456789012345.0));
            GA2T_CHECK(Libgcc_floatdidf(static_cast<uint64_t>(-123456789ll)) == db(-123456789.0));
            Rng rng(28);
            for (int i = 0; i < 1500; ++i)
            {
                const int64_t v = static_cast<int64_t>((static_cast<uint64_t>(rng.next()) << 32 | rng.next()) >> rng.below(63)) * (i & 1 ? -1 : 1);
                const uint64_t got = Libgcc_floatdidf(static_cast<uint64_t>(v));
                const uint64_t expect = db(static_cast<double>(v));
                GA2T_CHECK(((got ^ expect) >> 63) == 0 && ulpDiff(got & 0x7fffffffffffffffull, expect & 0x7fffffffffffffffull) <= 2);
            }

            // __fixunsdfdi / __fixdfdi: exact for every double the host converts exactly (the pipeline is exact)
            GA2T_CHECK(Libgcc_fixunsdfdi(db(0.0)) == 0u);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(-1.0)) == 0u);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(1.0)) == 1u);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(3.75)) == 3u);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(4294967296.0)) == 0x100000000ull);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(4294967295.5)) == 0xffffffffull);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(1.5e19)) == 15000000000000000000ull);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(9223372036854775808.0)) == 0x8000000000000000ull);
            GA2T_CHECK(Libgcc_fixunsdfdi(db(18446744073709549568.0)) == 0xfffffffffffff800ull);
            for (int i = 0; i < 1500; ++i)
            {
                const int ex = static_cast<int>(rng.below(64));
                const uint64_t m = (static_cast<uint64_t>(rng.next()) << 32 | rng.next()) & 0x000fffffffffffffull;
                const double d = bd((static_cast<uint64_t>(1023 + ex) << 52) | m);
                GA2T_CHECK(Libgcc_fixunsdfdi(db(d)) == static_cast<uint64_t>(d));
                GA2T_CHECK(Libgcc_fixdfdi(db(-d)) == (ex < 63 ? -static_cast<int64_t>(d) : static_cast<int64_t>(-static_cast<uint64_t>(d))));
                if (ex < 63)
                    GA2T_CHECK(Libgcc_fixdfdi(db(d)) == static_cast<int64_t>(d));
            }
            GA2T_CHECK(Libgcc_fixdfdi(db(-3.75)) == -3);
            GA2T_CHECK(Libgcc_fixdfdi(db(5.9)) == 5);
            GA2T_CHECK(Libgcc_fixdfdi(db(-1e10)) == -10000000000ll);
            GA2T_CHECK(Libgcc_fixdfdi(db(-9223372036854775808.0)) == INT64_MIN);
            GA2T_CHECK(Libgcc_fixdfdi(db(0.0)) == 0);
        }

        // ------------------------------------------------------------------------------------------------ strcasecmp

        uint32_t ctypeBase()
        {
            // the ctype table's entry for character 0 (the program's _ctype_ + 1), per disc, as in n5a_strcasecmp.cpp
#if GA2_DISC_IS(ZETTAI)
            return 0x004e51e9u;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x00502db9u;
#elif GA2_DISC_IS(MUGEN_2)
            return 0x004e6e89u;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x00511629u;
#else
            return 0x00504249u;
#endif
        }

        uint32_t putStr(uint32_t at, const char *s)
        {
            std::memcpy(mem(at), s, std::strlen(s) + 1);
            return at;
        }

        int32_t cmpStr(const char *a, const char *b)
        {
            putStr(kObj, a);
            putStr(kObj2, b);
            return Libc_strcasecmp(gptr<const char>(kObj), gptr<const char>(kObj2));
        }

        void testStrcasecmp()
        {
            const uint32_t base = ctypeBase();
            for (uint32_t c = 0; c < 256; ++c)
                W8(base + c, 0);
            for (uint32_t c = 'A'; c <= 'Z'; ++c)
                W8(base + c, 1); // _U
            for (uint32_t c = 'a'; c <= 'z'; ++c)
                W8(base + c, 2); // _L
            GA2T_CHECK(cmpStr("Hello", "hello") == 0);
            GA2T_CHECK(cmpStr("", "") == 0);
            GA2T_CHECK(cmpStr("a", "A") == 0);
            GA2T_CHECK(cmpStr("abc", "abd") == -1);
            GA2T_CHECK(cmpStr("ABC", "abd") == -1);
            GA2T_CHECK(cmpStr("abd", "ABC") == 1);
            GA2T_CHECK(cmpStr("abc", "ab") == 'c');
            GA2T_CHECK(cmpStr("ab", "abc") == -'c');
            GA2T_CHECK(cmpStr("", "a") == -'a');
            GA2T_CHECK(cmpStr("a", "") == 'a');
            GA2T_CHECK(cmpStr("Zebra", "apple") == 'z' - 'a');
            GA2T_CHECK(cmpStr("a1", "A2") == -1);
            GA2T_CHECK(cmpStr("MiXeD CaSe 123", "mixed case 123") == 0);
            GA2T_CHECK(cmpStr("abc", "abc ") == -' ');
            // bytes above 0x7f: no folding, unsigned difference
            GA2T_CHECK(cmpStr("\xe9", "\xc9") == 0x20);
            GA2T_CHECK(cmpStr("x\xc9", "x\xc9") == 0);
        }

        // ------------------------------------------------------------------------------------------------ MPEG reference images

        // the nine descriptors of the context: 3 current-type pairs (+0x1c8/+0x1cc, +0x1d8/+0x1dc, +0x1e8/+0x1ec)
        constexpr uint32_t kD[6] = {0x00830000u, 0x00831000u, 0x00832000u, 0x00833000u, 0x00834000u, 0x00835000u};

        void clearMpeg()
        {
            std::memset(mem(kObj), 0, 0x900);
            for (uint32_t d : kD)
                std::memset(mem(d), 0, 0x100);
            W32(kObj + 0x1c8, kD[0]);
            W32(kObj + 0x1cc, kD[1]);
            W32(kObj + 0x1d8, kD[2]);
            W32(kObj + 0x1dc, kD[3]);
            W32(kObj + 0x1e8, kD[4]);
            W32(kObj + 0x1ec, kD[5]);
            W64(kObj + 0x838, 0x1122334455667788ull);
            W64(kObj + 0x840, 0x99aabbccddeeff00ull);
            for (uint32_t o = 0x14c; o <= 0x1b0; o += 4)
                W32(kObj + o, 0x1000u + o);
        }

        void checkHeader(uint32_t d, uint32_t type, uint32_t structure)
        {
            GA2T_CHECK(R64(d + 0x18) == 0x1122334455667788ull && R64(d + 0x20) == 0x99aabbccddeeff00ull);
            GA2T_CHECK(R32(d + 0x2c) == structure && R32(d + 0x30) == type);
            GA2T_CHECK(R32(d + 0x34) == R32(kObj + 0x14c) && R32(d + 0x38) == R32(kObj + 0x198) && R32(d + 0x3c) == R32(kObj + 0x188));
            GA2T_CHECK(R32(d + 0x40) == R32(kObj + 0x194) && R32(d + 0x44) == R32(kObj + 0x19c) && R32(d + 0x48) == R32(kObj + 0x1a0));
            GA2T_CHECK(R32(d + 0x4c) == R32(kObj + 0x1a4) && R32(d + 0x50) == R32(kObj + 0x1a8) && R32(d + 0x54) == R32(kObj + 0x1ac));
            GA2T_CHECK(R32(d + 0x58) == R32(kObj + 0x1b0) && R32(d + 0x5c) == R32(kObj + 0x158) && R32(d + 0x60) == R32(kObj + 0x15c));
        }

        void testMpeg()
        {
            // structure 1, type 1, keep = 0: the descriptors swap with their partners, the pictures current are the partners'
            clearMpeg();
            W32(kObj + 0x160, 1);
            W32(kObj + 0x184, 1);
            W32(kD[0] + 0x28, 1);
            W32(kD[2] + 0x28, 1);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 0) == 1);
            GA2T_CHECK(R32(kObj + 0x1c8) == kD[1] && R32(kObj + 0x1cc) == kD[0]);
            GA2T_CHECK(R32(kObj + 0x1d8) == kD[3] && R32(kObj + 0x1dc) == kD[2]);
            GA2T_CHECK(R32(kObj + 0x1e8) == kD[5] && R32(kObj + 0x1ec) == kD[4]);
            GA2T_CHECK(R32(kObj + 0x1d0) == kD[0] && R32(kObj + 0x1e0) == kD[2] && R32(kObj + 0x1f0) == kD[4]);
            GA2T_CHECK(R32(kD[2] + 0x28) == 0); // the descriptor current for type 1 (+0x1e0) had its flag cleared
            checkHeader(kD[2], 1, 1);

            // structure 1, type 1, keep != 0: no swap
            clearMpeg();
            W32(kObj + 0x160, 1);
            W32(kObj + 0x184, 1);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 1);
            GA2T_CHECK(R32(kObj + 0x1c8) == kD[0] && R32(kObj + 0x1cc) == kD[1]);
            GA2T_CHECK(R32(kObj + 0x1d0) == kD[1] && R32(kObj + 0x1e0) == kD[3] && R32(kObj + 0x1f0) == kD[5]);
            checkHeader(kD[3], 1, 1);

            // structure 2 (type 1, keep != 0): the result needs the flags of the descriptors
            for (int variant = 0; variant < 4; ++variant)
            {
                clearMpeg();
                W32(kObj + 0x160, 2);
                W32(kObj + 0x184, 1);
                if (variant == 0)
                    W32(kD[5] + 0x28, 1); // selected descriptor (+0x1ec for type 1) ready: result 1
                if (variant == 1)
                {
                    W32(kD[2] + 0x28, 1); // +0x1d8 and +0x1e8 ready
                    W32(kD[4] + 0x28, 1);
                }
                if (variant == 2)
                    W32(kD[2] + 0x28, 1); // only +0x1d8: result 0
                const int32_t r = Mpeg_updateRefImage(gptr<void>(kObj), 1);
                GA2T_CHECK(r == (variant <= 1 ? 1 : 0));
                GA2T_CHECK(R32(kD[3] + 0x28) == 0); // type 1: the +0x1e0 descriptor (= +0x1dc) is cleared
            }
            // structure 2, type 3: result by the flag of +0x1c8
            clearMpeg();
            W32(kObj + 0x160, 2);
            W32(kObj + 0x184, 3);
            W32(kD[0] + 0x28, 1);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 1);
            GA2T_CHECK(R32(kD[1] + 0x28) == 0); // type 3 clears the +0x1d0 descriptor (= +0x1cc = kD[1])
            clearMpeg();
            W32(kObj + 0x160, 2);
            W32(kObj + 0x184, 3);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 0);
            // structure 0 with type 3: always 1
            clearMpeg();
            W32(kObj + 0x160, 0);
            W32(kObj + 0x184, 3);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 1);
            // type 2 clears the +0x1f0 descriptor (= +0x1ec = kD[5])
            clearMpeg();
            W32(kObj + 0x160, 0);
            W32(kObj + 0x184, 2);
            W32(kD[5] + 0x28, 1);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 1);
            GA2T_CHECK(R32(kD[5] + 0x28) == 0);
            checkHeader(kD[5], 2, 0);

            // frame structure 3, type 3 with the pending flags: counts at +0xb4 + +0xb8 reach 2 -> state cleared
            clearMpeg();
            W32(kObj + 0x160, 3);
            W32(kObj + 0x184, 3);
            W32(kObj + 0xb4, 1);
            W32(kObj + 0xb8, 1);
            W32(kObj + 0xfc, 5);
            W32(kObj + 0x1b8, 7);
            W32(kObj + 0x1b4, 9);
            W32(kObj + 0x1d4, kD[1]);
            W32(kObj + 0x1e4, kD[3]);
            W32(kObj + 0x1f4, kD[5]);
            W32(kD[0] + 0x28, 1);
            W32(kD[1] + 0x28, 1);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 1);
            GA2T_CHECK(R32(kObj + 0xfc) == 0 && R32(kObj + 0x1b8) == 0 && R32(kObj + 0x1b4) == 0);
            GA2T_CHECK(R32(kObj + 0x1d0) == kD[1] && R32(kObj + 0x1e0) == kD[3] && R32(kObj + 0x1f0) == kD[5]);
            GA2T_CHECK(R32(kD[1] + 0x28) == 0); // type 3: +0x1d0 descriptor cleared at the end
            checkHeader(kD[1], 3, 3);
            // structure 3, type 3, below the count, [0xfc] set and [0x1b4] clear: the three descriptors are released
            clearMpeg();
            W32(kObj + 0x160, 3);
            W32(kObj + 0x184, 3);
            W32(kObj + 0xfc, 1);
            W32(kObj + 0x1d4, kD[1]);
            W32(kObj + 0x1e4, kD[3]);
            W32(kObj + 0x1f4, kD[5]);
            W32(kD[0] + 0x28, 1);
            W32(kD[2] + 0x28, 1);
            W32(kD[4] + 0x28, 1);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 0);
            GA2T_CHECK(R32(kD[0] + 0x28) == 0 && R32(kD[2] + 0x28) == 0 && R32(kD[4] + 0x28) == 0 && R32(kObj + 0xfc) == 0);

            // a picture type outside 1..3: the "current descriptor" is address 0 (flag at 0x28, header at 0x18..0x60)
            clearMpeg();
            std::memset(mem(0x18), 0xcc, 0x60);
            W32(kObj + 0x160, 1);
            W32(kObj + 0x184, 5);
            GA2T_CHECK(Mpeg_updateRefImage(gptr<void>(kObj), 1) == 1);
            GA2T_CHECK(R32(0x28) == 0);
            GA2T_CHECK(R64(0x18) == 0x1122334455667788ull && R32(0x30) == 5u && R32(0x2c) == 1u && R32(0x60) == R32(kObj + 0x15c));
            std::memset(mem(0x18), 0, 0x60);
        }

        // ------------------------------------------------------------------------------------------------ small functions

        void testTickAndScale()
        {
            W32(kData_TickScaleInt, 100);
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(1000, 0)) == fb(1000.0f * bf(0x31e90452u)));
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(1000, 1)) == fb(1000.0f * bf(0x33e90452u)));
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(1000, 2)) == fb(1000.0f * bf(0x35e90452u)));
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(1000, 3)) == fb(1000.0f * (1.0f / 100.0f)));
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(1000, 4)) == 0u);
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(0, 0)) == 0u);
            // a count with the top bit set is halved (low bit kept) and the float doubled
            W32(kData_TickScaleInt, 1);
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(0x8000000000000000ull, 3)) == fb(9223372036854775808.0f));
            GA2T_CHECK(fb(Timer_ConvertTicksFolded(0x8000000000000000ull, 0)) == fb(9223372036854775808.0f * bf(0x31e90452u)));

            // Common_ScaleMirrored15 against the formula
            const int32_t scales[] = {0, 1, 2048, 4096, 5000, -4096, -1, 8192};
            const int32_t xs[] = {0, 1, 100, 0x1000, 0x3fff, 0x4000, 0x4001, 0x6000, 0x7ffe, 0x7fff};
            for (int32_t sc : scales)
                for (int32_t x : xs)
                {
                    const int32_t v = x >= 0x4000 ? 0x7fff - x : x;
                    int32_t r = static_cast<int32_t>((static_cast<int64_t>(v) * sc) / 4096);
                    if (x >= 0x4000)
                        r = 0x7fff - r;
                    GA2T_CHECK(Common_ScaleMirrored15(sc, x) == r);
                }
            GA2T_CHECK(Common_ScaleMirrored15(4096, 0x1000) == 0x1000);
            GA2T_CHECK(Common_ScaleMirrored15(2048, 0x6000) == 0x7000);

            // Common_StorePairScaled
            const uint32_t idx = 3;
            W32(kData_PairTab250 + 4 * idx, 0);
            Common_StorePairScaled(static_cast<int32_t>(idx), 0x1234, -5);
            GA2T_CHECK(R16(kData_PairTab190 + 2 * idx) == 0x1234 && R16(kData_PairTab1F0 + 2 * idx) == 0xfffbu);
            GA2T_CHECK(R32(kData_PairOut0) == 0x1234u && R32(kData_PairOut1) == 0xfffffffbu);
            W32(kData_PairTab250 + 4 * idx, (3u << 16) | 1u); // s0 = (3 - 1) * 2 = 4
            W16(kData_PairTab3D0 + 4, 2048);
            W16(kData_PairTab3D8 + 4, 4096);
            Common_StorePairScaled(static_cast<int32_t>(idx), 0x1000, 0x2000);
            GA2T_CHECK(R32(kData_PairOut0) == static_cast<uint32_t>(Common_ScaleMirrored15(2048, 0x1000)) && R32(kData_PairOut0) == 0x800u);
            GA2T_CHECK(R32(kData_PairOut1) == static_cast<uint32_t>(Common_ScaleMirrored15(4096, 0x2000)) && R32(kData_PairOut1) == 0x2000u);
            GA2T_CHECK(R16(kData_PairTab190 + 2 * idx) == 0x1000u && R16(kData_PairTab1F0 + 2 * idx) == 0x2000u);
            W32(kData_PairTab250 + 4 * idx, 0);
        }

        void testListsAndRecords()
        {
            // a circular list: block at kObj, sentinel node at +0x10 (next +0, prev +4 of the node), count at +0x18
            const uint32_t L = kObj;
            const uint32_t sent = L + 0x10;
            uint32_t node[5];
            for (int i = 0; i < 5; ++i)
                node[i] = kObj2 + 0x100u * static_cast<uint32_t>(i);
            for (int count : {5, 4, 1})
            {
                std::memset(mem(L), 0, 0x40);
                W32(L + 0x18, static_cast<uint32_t>(count));
                W32(sent, node[0]);
                W32(sent + 4, node[count - 1]);
                for (int i = 0; i < count; ++i)
                {
                    W32(node[i], i + 1 < count ? node[i + 1] : sent);
                    W32(node[i] + 4, i == 0 ? sent : node[i - 1]);
                }
                for (int i = 0; i < count; ++i)
                    GA2T_CHECK(Common_ListNodeAt(gptr<void>(L), static_cast<uint32_t>(i)).addr == node[i]);
                GA2T_CHECK(Common_ListNodeAt(gptr<void>(L), static_cast<uint32_t>(count)).addr == 0u);
                GA2T_CHECK(Common_ListNodeAt(gptr<void>(L), 100).addr == 0u);
            }
            // an empty list
            std::memset(mem(L), 0, 0x40);
            GA2T_CHECK(Common_ListNodeAt(gptr<void>(L), 0).addr == 0u);
            // a list whose chain is shorter than its count: the walk returns to the sentinel, 0
            W32(L + 0x18, 4);
            W32(sent, node[0]);
            W32(sent + 4, node[0]);
            W32(node[0], sent);
            W32(node[0] + 4, sent);
            GA2T_CHECK(Common_ListNodeAt(gptr<void>(L), 0).addr == node[0]);
            GA2T_CHECK(Common_ListNodeAt(gptr<void>(L), 1).addr == 0u); // front walk ends at the sentinel
            GA2T_CHECK(Common_ListNodeAt(gptr<void>(L), 3).addr == node[0]); // back walk: count - 3 - 1 = 0 steps from the tail
            // ListNextOrNull
            W32(kOut, node[2]);
            GA2T_CHECK(Common_ListNextOrNull(gptr<void>(L), gptr<gptr<void>>(kOut)).addr == node[2]);
            W32(kOut, sent);
            GA2T_CHECK(Common_ListNextOrNull(gptr<void>(L), gptr<gptr<void>>(kOut)).addr == 0u);

            // Common_GetEntryRecord
            std::memset(mem(kObj), 0, 0x100);
            std::memset(mem(kOut), 0xaa, 0x20);
            W32(kObj + 0x30, 2);
            GA2T_CHECK(Common_GetEntryRecord(gptr<void>(kObj), gptr<void>(kOut)) == 0 && R8(kOut) == 0xaa); // state 2: untouched
            W32(kObj + 0x30, 1);
            W32(kObj + 0x5c, 0xffffffffu); // negative and state != 0: 0, untouched
            GA2T_CHECK(Common_GetEntryRecord(gptr<void>(kObj), gptr<void>(kOut)) == 0 && R8(kOut) == 0xaa);
            W32(kObj + 0x30, 0); // negative and state 0: the empty record
            W16(kObj + 0x6c, 0x1111);
            W16(kObj + 0x70, 0x2222);
            GA2T_CHECK(Common_GetEntryRecord(gptr<void>(kObj), gptr<void>(kOut)) == 1);
            GA2T_CHECK(R32(kOut) == 0xffffffffu && R16(kOut + 4) == 0xffffu && R16(kOut + 6) == 0 && R32(kOut + 0xc) == 0 && R32(kOut + 0x10) == 0);
            GA2T_CHECK(R16(kOut + 8) == 0x1111u && R16(kOut + 0xa) == 0x2222u);
            W32(kObj + 0x5c, 0x00070009u); // not negative, state 0: also the empty record
            std::memset(mem(kOut), 0xaa, 0x20);
            GA2T_CHECK(Common_GetEntryRecord(gptr<void>(kObj), gptr<void>(kOut)) == 1 && R32(kOut) == 0xffffffffu);
            W32(kObj + 0x30, 1); // state 1: the real record
            W32(kObj + 4, 0x1000);
            W32(kObj + 0xc, 0x1234);
            W32(kObj + 0x1c, 0x5678);
            W32(kObj + 0x20, 0xcafe0001u);
            W32(kObj + 0x60, 0x0000bbbbu);
            GA2T_CHECK(Common_GetEntryRecord(gptr<void>(kObj), gptr<void>(kOut)) == 1);
            GA2T_CHECK(R32(kOut) == 0xcafe0001u && R16(kOut + 4) == 0x0009u && R16(kOut + 6) == 0xbbbbu);
            GA2T_CHECK(R32(kOut + 0xc) == 0x234u && R32(kOut + 0x10) == 0x4678u);
            GA2T_CHECK(R16(kOut + 8) == 0x1111u && R16(kOut + 0xa) == 0x2222u);

            // Common_OffsetInKiB
            std::memset(mem(kObj), 0, 0x20);
            W32(kObj, 0x01000000u);
            W32(kObj + 4, 0x400);
            W32(kObj + 8, 0x10);
            GA2T_CHECK(Common_OffsetInKiB(gptr<void>(kObj), 0x510u) == 0u); // (0x10 << 4) + 0x400 + 0x10
            GA2T_CHECK(Common_OffsetInKiB(gptr<void>(kObj), 0x01004000u) == 0x10u);
            GA2T_CHECK(Common_OffsetInKiB(gptr<void>(kObj), 0x01000000u) == 0u);
            GA2T_CHECK(Common_OffsetInKiB(gptr<void>(kObj), 0x01ffffffu) == 0x3fffu);
            W32(kObj + 8, 0x10000000u | 0x10u); // the shifted word wraps in 32 bits: the same end
            GA2T_CHECK(Common_OffsetInKiB(gptr<void>(kObj), 0x510u) == 0u);

            // Common_SetFields94
            std::memset(mem(kObj), 0xff, 0xa0);
            Common_SetFields94(gptr<void>(kObj), 0x11223344u, 0x55667788u);
            GA2T_CHECK(R32(kObj + 0x94) == 0x11223344u && R32(kObj + 0x98) == 0x55667788u && R32(kObj + 0x9c) == 0u && R32(kObj + 0x90) == 0xffffffffu);
        }

        void testGlobalsAndLists()
        {
            // Common_CopyWords6
            for (uint32_t i = 0; i < 6; ++i)
                W32(kData_Words6 + 4 * i, 0x11111101u * (i + 1) + 0x0000a0u * i);
            std::memset(mem(kObj), 0, 0x40);
            const uint8_t r = Common_CopyWords6(gptr<void>(kObj));
            for (uint32_t i = 0; i < 6; ++i)
                GA2T_CHECK(R32(kObj + 4 * i) == R32(kData_Words6 + 4 * i));
            GA2T_CHECK(r == (R32(kData_Words6 + 0xc) & 0xffu));
            GA2T_CHECK(R32(kObj + 0x18) == 0u);

            // Common_IncrementCounter8
            W8(kData_Counter8, 41);
            GA2T_CHECK(Common_IncrementCounter8() == 41 && R8(kData_Counter8) == 42);
            W8(kData_Counter8, 255);
            GA2T_CHECK(Common_IncrementCounter8() == 255 && R8(kData_Counter8) == 0);

            // Common_StampSerial16
            std::memset(mem(kOut), 0, 8);
            W32(kData_Serial16, 7);
            Common_StampSerial16(gptr<uint16_t>(kOut), 0xbeef);
            GA2T_CHECK(R16(kOut) == 0xbeefu && R16(kOut + 2) == 8u && R32(kData_Serial16) == 8u);
            W32(kData_Serial16, 0xfffe);
            Common_StampSerial16(gptr<uint16_t>(kOut), 1);
            GA2T_CHECK(R16(kOut + 2) == 0xffffu && R32(kData_Serial16) == 0xffffu);
            Common_StampSerial16(gptr<uint16_t>(kOut), 2);
            GA2T_CHECK(R16(kOut) == 2u && R16(kOut + 2) == 1u && R32(kData_Serial16) == 1u); // wrapped to 1

            // Common_NonNegativeMask2
            const int32_t vals[][2] = {{0, 0}, {-1, 0}, {0, -1}, {-1, -1}, {5, -7}, {-5, 7}};
            const int32_t expect[] = {3, 2, 1, 0, 1, 2};
            for (int i = 0; i < 6; ++i)
            {
                W32(kData_Flag1CC, static_cast<uint32_t>(vals[i][0]));
                W32(kData_Flag1D0, static_cast<uint32_t>(vals[i][1]));
                GA2T_CHECK(Common_NonNegativeMask2() == expect[i]);
            }

            // Common_LowerBound44: sorted keys in 0x2c byte records
            const int32_t keys[] = {1, 3, 3, 5, 7, 9};
            std::memset(mem(kObj), 0, 0x200);
            for (uint32_t i = 0; i < 6; ++i)
                W32(kObj + 0x2c * i, static_cast<uint32_t>(keys[i]));
            const uint32_t end = kObj + 6 * 0x2c;
            const int32_t probes[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -4};
            for (int32_t p : probes)
            {
                W32(kOut, static_cast<uint32_t>(p));
                uint32_t idx = 0;
                while (idx < 6 && keys[idx] < p)
                    ++idx;
                const gptr<void> got = Common_LowerBound44(gptr<void>(kObj), gptr<void>(end), gptr<int32_t>(kOut));
                GA2T_CHECK(got.addr == kObj + 0x2c * idx);
            }
            W32(kOut, 3);
            GA2T_CHECK(Common_LowerBound44(gptr<void>(kObj), gptr<void>(kObj), gptr<int32_t>(kOut)).addr == kObj); // empty range
            GA2T_CHECK(Common_LowerBound44(gptr<void>(kObj), gptr<void>(kObj + 0x2c), gptr<int32_t>(kOut)).addr == kObj + 0x2c); // 1 < 3
        }

        void testFixStrings()
        {
            // CFixString<64>: default constructor
            std::memset(mem(kObj), 0xff, 0x80);
            Common_FixString64_Init(gptr<void>(kObj));
            GA2T_CHECK(R8(kObj) == 0 && R8(kObj + 0x41) == 0 && R32(kObj + 0x44) == kData_VtblFixString64 && R8(kObj + 1) == 0xff && R8(kObj + 0x40) == 0xff);
            // copy constructor: (length + 1) bytes, the length byte, the vtable
            std::memset(mem(kObj2), 0, 0x80);
            std::memcpy(mem(kObj2), "hello\0zz", 8);
            W8(kObj2 + 0x41, 5);
            std::memset(mem(kObj), 0xee, 0x80);
            Common_FixString64_Copy(gptr<void>(kObj), gptr<void>(kObj2));
            GA2T_CHECK(std::memcmp(mem(kObj), "hello\0", 6) == 0 && R8(kObj + 6) == 0xee && R8(kObj + 0x41) == 5 && R32(kObj + 0x44) == kData_VtblFixString64);
            // length byte -1 (a signed char): zero bytes copied
            W8(kObj2 + 0x41, 0xff);
            std::memset(mem(kObj), 0xee, 0x80);
            Common_FixString64_Copy(gptr<void>(kObj), gptr<void>(kObj2));
            GA2T_CHECK(R8(kObj) == 0xee && R8(kObj + 0x41) == 0xff && R32(kObj + 0x44) == kData_VtblFixString64);

            // CFixString<30>: default constructor
            std::memset(mem(kObj), 0xff, 0x40);
            Common_FixString30_Init(gptr<void>(kObj));
            GA2T_CHECK(R8(kObj) == 0 && R16(kObj + 0x20) == 0 && R32(kObj + 0x24) == kData_VtblFixString30 && R8(kObj + 1) == 0xff && R8(kObj + 0x22) == 0xff);

            // records {word, string}: 0x2c bytes each
            const uint32_t src = kObj2;
            const uint32_t dst = kObj2 + 0x1000;
            const char *texts[3] = {"ab", "hello", "x"};
            std::memset(mem(src), 0, 0x200);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t r = src + 0x2c * i;
                W32(r, 0x1000u + i);
                std::memcpy(mem(r + 4), texts[i], std::strlen(texts[i]) + 1);
                W16(r + 0x24, static_cast<uint16_t>(std::strlen(texts[i])));
            }
            std::memset(mem(dst), 0xdd, 0x200);
            const gptr<void> endp = Common_FixString30_CopyRange(gptr<void>(src), gptr<void>(src + 3 * 0x2c), gptr<void>(dst));
            GA2T_CHECK(endp.addr == dst + 3 * 0x2c);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t d = dst + 0x2c * i;
                GA2T_CHECK(R32(d) == 0x1000u + i);
                GA2T_CHECK(std::memcmp(mem(d + 4), texts[i], std::strlen(texts[i]) + 1) == 0);
                GA2T_CHECK(R16(d + 0x24) == std::strlen(texts[i]) && R32(d + 0x28) == kData_VtblFixString30);
                GA2T_CHECK(R8(d + 4 + std::strlen(texts[i]) + 1) == 0xdd); // exactly length + 1 bytes copied
            }
            GA2T_CHECK(R8(dst + 3 * 0x2c) == 0xdd);
            // empty range: nothing written, the destination returned
            GA2T_CHECK(Common_FixString30_CopyRange(gptr<void>(src), gptr<void>(src), gptr<void>(dst)).addr == dst);
            // a null destination is skipped but still advanced
            GA2T_CHECK(Common_FixString30_CopyRange(gptr<void>(src), gptr<void>(src + 2 * 0x2c), gptr<void>(0)).addr == 2 * 0x2c);

            // FillN: the same source record copied count times
            std::memset(mem(dst), 0xdd, 0x200);
            const gptr<void> e2 = Common_FixString30_FillN(gptr<void>(dst), 3, gptr<void>(src + 0x2c));
            GA2T_CHECK(e2.addr == dst + 3 * 0x2c);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t d = dst + 0x2c * i;
                GA2T_CHECK(R32(d) == 0x1001u && std::memcmp(mem(d + 4), "hello", 6) == 0 && R16(d + 0x24) == 5u && R32(d + 0x28) == kData_VtblFixString30);
            }
            GA2T_CHECK(Common_FixString30_FillN(gptr<void>(dst), 0, gptr<void>(src)).addr == dst);
            GA2T_CHECK(Common_FixString30_FillN(gptr<void>(0), 2, gptr<void>(src)).addr == 2 * 0x2c);
        }
    } // namespace

    int runN5A()
    {
        installArena();
        setupTables();
        setupStack();
        const int before = counters().failures;
        testCopysignFloor();
        testScalbn();
        testKernels();
        testReduction();
        testKernelRem();
        testTrig();
        testBits();
        testB2dUlpRatio();
        testLibgcc();
        testStrcasecmp();
        testMpeg();
        testTickAndScale();
        testListsAndRecords();
        testGlobalsAndLists();
        testFixStrings();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
