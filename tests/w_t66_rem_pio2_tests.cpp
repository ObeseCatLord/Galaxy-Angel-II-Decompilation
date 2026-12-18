// Art-free tests of the t66 native Libc_ieee754_rem_pio2 (C05487, fdlibm e_rem_pio2.c; mugen-1, eigou-1, eigou-2). The expected
// n and y[] bits come from refRem below: a transcription of the fdlibm routine in the program's soft double operations (the
// program's libgcc arithmetic cuts the fraction instead of rounding, so every addition, subtraction and multiplication goes through
// those routines), with the departures the listing shows (a negated result is S(0.0, y), the chunking of a large argument, the
// constants read from the listing's data slots, which are seeded with distinct low bits so that a swapped slot is noticed). The
// large arm calls the checked kernel (C05495). The native runs under a runtime scope and a guest stack (Libgcc_dptoli).
#include "ga2gen.h"

#include "test_support.h"
#include "w_t36_support.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#include "ga2/data_addr_wave_t54.h"
#include "ga2/data_addr_wave_t61.h"
#include "ga2/data_addr_wave_t66.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#endif

GA2_BEGIN_DISC_NS
namespace tests
{
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    namespace
    {
        using namespace ::ga2test;

        double asDouble(uint64_t bits) { double d; std::memcpy(&d, &bits, 8); return d; }
        uint64_t asBits(double d) { uint64_t b; std::memcpy(&b, &d, 8); return b; }
        void put32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void put64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        uint64_t get64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }

        double A(double a, double b) { return asDouble(Libgcc_adddf3(asBits(a), asBits(b))); }
        double S(double a, double b) { return asDouble(Libgcc_subdf3(asBits(a), asBits(b))); }
        double M(double a, double b) { return asDouble(Libgcc_muldf3(asBits(a), asBits(b))); }

        // fdlibm constants; the slot s of the listing holds the constant with the low bits s ^ 0x5 (never a NaN)
        constexpr uint64_t kBase[15] = {0x3FF921FB54400000ull, 0x3DD0B4611A626331ull, 0x3DD0B4611A600000ull, 0x3BA3198A2E037073ull,
                                        0x3FF921FB54400000ull, 0x3DD0B4611A626331ull, 0x3DD0B4611A600000ull, 0x3BA3198A2E037073ull,
                                        0x3FE45F306DC9C883ull, 0x3FF921FB54400000ull, 0x3DD0B4611A626331ull, 0x3DD0B4611A600000ull,
                                        0x3BA3198A2E037073ull, 0x3BA3198A2E000000ull, 0x397B839A252049C1ull};
        constexpr int32_t kNpio2Hw[32] = {
            0x3FF921FB, 0x400921FB, 0x4012D97C, 0x401921FB, 0x401F6A7A, 0x4022D97C, 0x4025FDBB, 0x402921FB, 0x402C463A, 0x402F6A7A, 0x4031475C,
            0x4032D97C, 0x40346B9C, 0x4035FDBB, 0x40378FDB, 0x403921FB, 0x403AB41B, 0x403C463A, 0x403DD85A, 0x403F6A7A, 0x40407E4C, 0x404147AC,
            0x4042106C, 0x4042D97C, 0x4043A28C, 0x40446B9C, 0x404534AC, 0x4045FDBB, 0x4046C6CB, 0x40478FDB, 0x404858EB, 0x404921FB};
        constexpr int32_t kInitJk[4] = {2, 3, 4, 6};
        constexpr uint64_t kPio2[8] = {0x3FF921FB40000000ull, 0x3E74442D00000000ull, 0x3CF8469880000000ull, 0x3B78CC5160000000ull,
                                       0x39F01B8380000000ull, 0x387A252040000000ull, 0x36E3822280000000ull, 0x3569F31D00000000ull};
        constexpr int32_t kTwoOverPi[66] = {
            0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62, 0x95993C, 0x439041, 0xFE5163, 0xABDEBB, 0xC561B7,
            0x246E3A, 0x424DD2, 0xE00649, 0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129, 0xA73EE8, 0x8235F5, 0x2EBB44, 0x84E99C,
            0x7026B4, 0x5F7E41, 0x3991D6, 0x398353, 0x39F49C, 0x845F8B, 0xBDF928, 0x3B1FF8, 0x97FFDE, 0x05980F, 0xEF2F11,
            0x8B5A0A, 0x6D1F6D, 0x367ECF, 0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D, 0x7527BA, 0xC7EBE5, 0xF17B3D, 0x0739F7,
            0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08, 0x560330, 0x46FC7B, 0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3, 0x91615E,
            0xE61B08, 0x659985, 0x5F14A0, 0x68408D, 0xFFD880, 0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B};
        uint64_t slotValue(int s) { return kBase[s] ^ static_cast<uint64_t>(s ^ 5); }
        const uint32_t kSlotAddr[15] = {kData_Dbl_C05487_00, kData_Dbl_C05487_01, kData_Dbl_C05487_02, kData_Dbl_C05487_03, kData_Dbl_C05487_04,
                                        kData_Dbl_C05487_05, kData_Dbl_C05487_06, kData_Dbl_C05487_07, kData_Dbl_C05487_08, kData_Dbl_C05487_09,
                                        kData_Dbl_C05487_10, kData_Dbl_C05487_11, kData_Dbl_C05487_12, kData_Dbl_C05487_13, kData_Dbl_C05487_14};

        constexpr uint32_t kTxRef = 0x00800000u, kYRef = 0x00800100u, kY = 0x00800200u;
        constexpr uint64_t kSentinel = 0xdeadbeefcafef00dull;

        struct Hits
        {
            int tiny = 0, posA = 0, posSpecial = 0, negA = 0, negSpecial = 0, mediumPlain = 0, mediumTable = 0, mediumBig = 0, refine1 = 0, refine2 = 0,
                huge = 0, infnan = 0, hugeNeg = 0, mediumNeg = 0, zeroChunks = 0;
        };
        struct RefOut
        {
            int32_t n;
            uint64_t y0, y1;
            bool wroteY2 = false;
        };

        double C(int s) { return asDouble(slotValue(s)); }

        RefOut refRem(uint64_t xbits, Hits &h)
        {
            const double x = asDouble(xbits);
            const int32_t hx = static_cast<int32_t>(xbits >> 32);
            const int32_t ix = hx & 0x7fffffff;
            RefOut out{};
            if (ix <= 0x3fe921fb)
            {
                ++h.tiny;
                out.n = 0;
                out.y0 = xbits;
                out.y1 = 0;
                return out;
            }
            if (ix < 0x4002d97c)
            {
                double z, y0, y1;
                if (hx > 0)
                {
                    z = S(x, C(0));
                    if (ix != 0x3ff921fb)
                    {
                        ++h.posA;
                        y0 = S(z, C(1));
                        y1 = S(S(z, y0), C(1));
                    }
                    else
                    {
                        ++h.posSpecial;
                        z = S(z, C(2));
                        y0 = S(z, C(3));
                        y1 = S(S(z, y0), C(3));
                    }
                    out.n = 1;
                }
                else
                {
                    z = A(x, C(4));
                    if (ix != 0x3ff921fb)
                    {
                        ++h.negA;
                        y0 = A(z, C(5));
                        y1 = A(S(z, y0), C(5));
                    }
                    else
                    {
                        ++h.negSpecial;
                        z = A(z, C(6));
                        y0 = A(z, C(7));
                        y1 = A(S(z, y0), C(7));
                    }
                    out.n = -1;
                }
                out.y0 = asBits(y0);
                out.y1 = asBits(y1);
                return out;
            }
            if (ix <= 0x413921fb)
            {
                double t = asDouble(xbits & 0x7fffffffffffffffull);
                const int32_t n = static_cast<int32_t>(A(M(t, C(8)), 0.5));
                const double fn = static_cast<double>(n);
                double r = S(t, M(fn, C(9)));
                double w = M(fn, C(10));
                double y0;
                if (n < 32 && ix != kNpio2Hw[n - 1])
                {
                    ++h.mediumPlain;
                    y0 = S(r, w);
                }
                else
                {
                    ++h.mediumTable;
                    const int32_t j = ix >> 20;
                    y0 = S(r, w);
                    int32_t i = j - static_cast<int32_t>((asBits(y0) >> 52) & 0x7ff);
                    if (i > 16)
                    {
                        ++h.refine1;
                        t = r;
                        w = M(fn, C(11));
                        r = S(t, w);
                        w = S(M(fn, C(12)), S(S(t, r), w));
                        y0 = S(r, w);
                        i = j - static_cast<int32_t>((asBits(y0) >> 52) & 0x7ff);
                        if (i > 49)
                        {
                            ++h.refine2;
                            t = r;
                            w = M(fn, C(13));
                            r = S(t, w);
                            w = S(M(fn, C(14)), S(S(t, r), w));
                            y0 = S(r, w);
                        }
                    }
                }
                double y1 = S(S(r, y0), w);
                if (n >= 32)
                    ++h.mediumBig;
                if (hx < 0)
                {
                    ++h.mediumNeg;
                    y0 = S(0.0, y0);
                    y1 = S(0.0, y1);
                    out.n = -n;
                }
                else
                    out.n = n;
                out.y0 = asBits(y0);
                out.y1 = asBits(y1);
                return out;
            }
            if (ix >= 0x7ff00000)
            {
                ++h.infnan;
                const double v = S(x, x);
                out.n = 0;
                out.y0 = out.y1 = asBits(v);
                return out;
            }
            ++h.huge;
            const int32_t e0 = (ix >> 20) - 1046;
            double z = asDouble((static_cast<uint64_t>(static_cast<uint32_t>(ix) - (static_cast<uint32_t>(e0) << 20)) << 32) | (xbits & 0xffffffffull));
            double tx[3];
            for (int i = 0; i < 2; ++i)
            {
                tx[i] = static_cast<double>(static_cast<int32_t>(z));
                z = M(S(z, tx[i]), 16777216.0);
            }
            tx[2] = z;
            int32_t nx = 3;
            while (nx > 0 && tx[nx - 1] == 0.0)
                ++h.zeroChunks, --nx;
            for (int i = 0; i < 3; ++i)
                put64(kTxRef + 8u * static_cast<uint32_t>(i), asBits(tx[i]));
            put64(kYRef, kSentinel);
            put64(kYRef + 8u, kSentinel);
            const int32_t n = Libc_kernel_rem_pio2(::ga2::gptr<uint64_t>(kTxRef), ::ga2::gptr<uint64_t>(kYRef), e0, nx, 2,
                                                   ::ga2::gptr<int32_t>(kData_Tbl_Ipio2_C05487));
            out.y0 = get64(kYRef);
            out.y1 = get64(kYRef + 8u);
            if (hx < 0)
            {
                ++h.hugeNeg;
                out.y0 = asBits(S(0.0, asDouble(out.y0)));
                out.y1 = asBits(S(0.0, asDouble(out.y1)));
                out.n = -n;
            }
            else
                out.n = n;
            return out;
        }

        void seedData()
        {
            installArena();
            for (int s = 0; s < 15; ++s)
                put64(kSlotAddr[s], slotValue(s));
            for (uint32_t i = 0; i < 66; ++i)
                put32(kData_Tbl_Ipio2_C05487 + 4u * i, static_cast<uint32_t>(kTwoOverPi[i]));
            for (uint32_t i = 0; i < 32; ++i)
                put32(kData_Tbl_Npio2Hw_C05487 + 4u * i, static_cast<uint32_t>(kNpio2Hw[i]));
            for (int i = 0; i < 4; ++i)
                put32(kData_Tbl_InitJkDouble + 4u * static_cast<uint32_t>(i), static_cast<uint32_t>(kInitJk[i]));
            for (uint32_t i = 0; i < 8; ++i)
                put64(kData_Tbl_PIo2Double + 8u * i, kPio2[i]);
            put64(kData_Val_FloorHuge, 0x7e37e43c8800759cull);  // 1.0e300
            put64(kData_Val_ScalbnTiny, 0x01a56e1fc2f8f359ull); // 1.0e-300
            put64(kData_Val_ScalbnHuge, 0x7e37e43c8800759cull);
        }

        // the table words are read as n-1 for 1 <= n < 32: n = 0 (and the other n below 1) read the word before the table, which the
        // test does not seed with the table entry: the cases below keep |x| above 3pi/4 so n >= 1
        void runCase(uint64_t xbits, Hits &hits)
        {
            const RefOut ref = refRem(xbits, hits);
            put64(kY, kSentinel);
            put64(kY + 8u, kSentinel);
            put64(kY + 16u, kSentinel);
            const int32_t n = Libc_ieee754_rem_pio2(xbits, ::ga2::gptr<uint64_t>(kY));
            GA2T_CHECK(n == ref.n);
            GA2T_CHECK(get64(kY) == ref.y0);
            GA2T_CHECK(get64(kY + 8u) == ref.y1);
            GA2T_CHECK(get64(kY + 16u) == kSentinel);
        }
    } // namespace
#endif

    int runW66RemPio2()
    {
        const int before = ::ga2test::counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        seedData();
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        {
            R5900Context &ctx = installContext();
            ::t36test::RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            ::t36test::set(ctx, 29, 0x00f00000u);
            Hits hits;
            Rng rng(66);
            auto next64 = [&] { return (static_cast<uint64_t>(rng.next()) << 32) ^ rng.next(); };
            const long double pio2 = 1.57079632679489661923132169163975144L;
            auto run = [&](uint64_t bits) {
                runCase(bits, hits);
                runCase(bits ^ 0x8000000000000000ull, hits);
            };
            // fixed arguments
            for (double d : {0.0, 0.5, 0.785398, 0.7853981633974483, 0.8, 1.0, 1.5707963267948966, 2.0, 2.3561944901923448, 2.4, 3.0, 3.141592653589793, 10.0,
                             100.0, 1000.0, 1.0e5, 1.0e6, 1.6e6, 1.646e6, 1.65e6, 1.0e7, 1.0e10, 1.0e100, 1.0e300, 1.7976931348623157e308})
                run(asBits(d));
            run(0x7ff0000000000000ull);
            run(0x7ff8000000000001ull);
            run(0x7fefffffffffffffull);
            // random bit patterns of the ranges: below pi/4, the pi/2 pieces (ix == 0x3ff921fb), 3pi/4 neighbourhood, medium, large
            for (int round = 0; round < 800; ++round)
            {
                run((static_cast<uint64_t>(0x3fe00000u + rng.below(0x00092 * 0x100u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x3ff921fbu) << 32) | rng.next());
                run((static_cast<uint64_t>(0x3ff00000u + rng.below(0x00200000u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x40000000u + rng.below(0x00030000u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x40020000u + rng.below(0x00010000u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x40030000u + rng.below(0x01090000u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x41300000u + rng.below(0x00090000u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x41390000u + rng.below(0x0003a000u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x41390000u + rng.below(0x20000000u)) << 32) | rng.next());
                run((static_cast<uint64_t>(0x43000000u + rng.below(0x3ee00000u)) << 32) | rng.next());
            }
            // next to multiples of pi/2: the refinement arms (n < 32 with the table word equal, and n >= 32)
            for (int round = 0; round < 1200; ++round)
            {
                const uint64_t k = round < 600 ? 2u + rng.below(30u) : 30u + (next64() >> (30 + rng.below(30u)));
                const double base = static_cast<double>(static_cast<long double>(k) * pio2);
                uint64_t bits = asBits(base);
                const uint32_t step = rng.below(4u) == 0 ? rng.below(5u) : rng.below(1u << (rng.below(40u)));
                bits = rng.below(2) ? bits + step : bits - step;
                if ((bits >> 52) < 0x400u || asDouble(bits) < 3.0)
                    continue;
                run(bits);
            }
            GA2T_CHECK(hits.tiny > 0 && hits.posA > 0 && hits.posSpecial > 0 && hits.negA > 0 && hits.negSpecial > 0);
            GA2T_CHECK(hits.mediumPlain > 0 && hits.mediumTable > 0 && hits.mediumBig > 0 && hits.refine1 > 0 && hits.refine2 > 0);
            GA2T_CHECK(hits.huge > 0 && hits.infnan > 0 && hits.hugeNeg > 0 && hits.mediumNeg > 0);
        }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW66RemPio2);
} // namespace tests
GA2_END_DISC_NS
