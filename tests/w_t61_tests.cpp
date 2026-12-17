// Art-free tests of the t61 native Libc_kernel_rem_pio2 (C05495, fdlibm k_rem_pio2.c; mugen-1, eigou-1, eigou-2).
// The expected y[] bits and returned n & 7 come from refKernel below: an independent transcription of the fdlibm algorithm in
// the program's soft double operations (plus std::floor, std::scalbn, int casts), with the one departure the listing shows (a negated
// result is `S(0.0, fw)`, __subdf3 of a zero, which keeps +0.0 where `-fw` would give -0.0). The native runs through the
// program's soft-float routines (a runtime scope and a guest stack serve Libgcc_dptoli). The reference counts the branches
// it takes; the checks require every reachable branch to be taken by the generated cases.
#include "ga2gen.h"

#include "test_support.h"
#include "w_t36_support.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
#include "ga2/data_addr_wave_t54.h"
#include "ga2/data_addr_wave_t61.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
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

        // init_jk[prec] of the program (prec 0..3) and the words around it that prec -1 and prec 4 read.
        // The word before the table (prec -1) and the word 0x100 bytes after it (prec 64) are seeded for the "nothing is written"
        // arms; the word right after the table is the first PIo2 double (prec 4 is not usable).
        constexpr int32_t kInitJk[4] = {2, 3, 4, 6};
        constexpr int32_t kPrecBefore = -1, kPrecBeyond = 64;
        constexpr int32_t kJkBefore = 1, kJkBeyond = 3;
        int32_t initJkOf(int prec) { return prec == kPrecBefore ? kJkBefore : prec == kPrecBeyond ? kJkBeyond : kInitJk[prec]; }
        int precSlot(int prec) { return prec == kPrecBefore ? 0 : prec == kPrecBeyond ? 5 : prec + 1; }
        // PIo2[0..7] of fdlibm (pi/2 in 24 bit pieces)
        constexpr uint64_t kPio2[8] = {0x3FF921FB40000000ull, 0x3E74442D00000000ull, 0x3CF8469880000000ull, 0x3B78CC5160000000ull,
                                       0x39F01B8380000000ull, 0x387A252040000000ull, 0x36E3822280000000ull, 0x3569F31D00000000ull};
        // 2/pi in 24 bit chunks (66 of them, the table the callers pass)
        constexpr int32_t kTwoOverPi[66] = {
            0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62, 0x95993C, 0x439041, 0xFE5163, 0xABDEBB, 0xC561B7,
            0x246E3A, 0x424DD2, 0xE00649, 0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129, 0xA73EE8, 0x8235F5, 0x2EBB44, 0x84E99C,
            0x7026B4, 0x5F7E41, 0x3991D6, 0x398353, 0x39F49C, 0x845F8B, 0xBDF928, 0x3B1FF8, 0x97FFDE, 0x05980F, 0xEF2F11,
            0x8B5A0A, 0x6D1F6D, 0x367ECF, 0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D, 0x7527BA, 0xC7EBE5, 0xF17B3D, 0x0739F7,
            0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08, 0x560330, 0x46FC7B, 0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3, 0x91615E,
            0xE61B08, 0x659985, 0x5F14A0, 0x68408D, 0xFFD880, 0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B};

        constexpr uint32_t kX = 0x00800000u;      // x[] in guest memory
        constexpr uint32_t kY = 0x00800100u;      // y[] (5 slots: the three results and two guards)
        constexpr uint32_t kIpio2 = 0x00801000u;  // the table passed as ipio2
        constexpr uint64_t kSentinel = 0xdeadbeefcafef00dull;

        struct Hits
        {
            int recompute = 0, zeroChop = 0, splitZ = 0, belowIq = 0;
            int q0Pos[3] = {0, 0, 0}; // q0 == 1, q0 == 2, q0 > 2 (never)
            int q0Zero = 0, q0Neg = 0;
            int ih0 = 0, ih1 = 0, ih2 = 0, ihCarry = 0, ih2Carry = 0, ihMask1 = 0, ihMask2 = 0;
            int prec[6] = {0, 0, 0, 0, 0, 0}; // prec -1, 0, 1, 2, 3, 64
            int maxIndex = 0;                 // the largest array index used (the original's arrays have 20 entries)
            int negated = 0, jvClamp = 0, tableZero = 0;
        };

        struct RefOut
        {
            int32_t n = 0;
            int written = 0; // y[0 .. written-1] are set
            double y[3] = {0, 0, 0};
        };

        // The program's libgcc double arithmetic cuts the fraction instead of rounding (softfloat.cpp), so the reference does
        // its additions, subtractions and multiplications through those routines; conversions, floor and scalbn are exact.
        double A(double a, double b) { return asDouble(Libgcc_adddf3(asBits(a), asBits(b))); }
        double S(double a, double b) { return asDouble(Libgcc_subdf3(asBits(a), asBits(b))); }
        double M(double a, double b) { return asDouble(Libgcc_muldf3(asBits(a), asBits(b))); }

        // fdlibm k_rem_pio2.c, __kernel_rem_pio2, with those operations.
        RefOut refKernel(const double *x, int e0, int nx, int prec, const int32_t *ipio2, Hits &h)
        {
            RefOut out;
            int32_t iqStore[64];
            for (int32_t &v : iqStore)
                v = 1;
            int32_t *iq = iqStore + 8; // below iq[0]: the original reads its dead stack; the tests must not get there
            for (int i = 0; i < 40; ++i)
                iq[i] = 0;
            double f[40] = {}, fq[40] = {}, q[40] = {};
            double z, fw;
            int jz, jx, jv, jp, jk, carry, n, i, j, k, m, q0, ih;

            h.prec[precSlot(prec)]++;
            jk = initJkOf(prec);
            jp = jk;
            jx = nx - 1;
            jv = (e0 - 3) / 24;
            if (jv < 0)
            {
                jv = 0;
                h.jvClamp++;
            }
            q0 = e0 - 24 * (jv + 1);

            j = jv - jx;
            m = jx + jk;
            for (i = 0; i <= m; i++, j++)
                f[i] = (j < 0) ? 0.0 : static_cast<double>(ipio2[j]);

            for (i = 0; i <= jk; i++)
            {
                for (j = 0, fw = 0.0; j <= jx; j++)
                    fw = A(fw, M(x[j], f[jx + i - j]));
                q[i] = fw;
            }

            jz = jk;
        recompute:
            if (jx + jz + 1 > h.maxIndex)
                h.maxIndex = jx + jz + 1;
            for (i = 0, j = jz, z = q[jz]; j > 0; i++, j--)
            {
                fw = static_cast<double>(static_cast<int32_t>(M(5.9604644775390625e-08, z))); // twon24
                iq[i] = static_cast<int32_t>(S(z, M(16777216.0, fw)));
                z = A(q[j - 1], fw);
            }

            z = std::scalbn(z, q0);
            z = S(z, M(8.0, std::floor(M(z, 0.125))));
            n = static_cast<int32_t>(z);
            z = S(z, static_cast<double>(n));
            ih = 0;
            if (q0 > 0)
            {
                i = (iq[jz - 1] >> (24 - q0));
                n += i;
                iq[jz - 1] -= i << (24 - q0);
                ih = iq[jz - 1] >> (23 - q0);
                h.q0Pos[q0 - 1]++;
            }
            else if (q0 == 0)
            {
                ih = iq[jz - 1] >> 23;
                h.q0Zero++;
            }
            else
            {
                if (z >= 0.5)
                    ih = 2;
                h.q0Neg++;
            }

            if (ih > 0)
            {
                n += 1;
                carry = 0;
                for (i = 0; i < jz; i++)
                {
                    j = iq[i];
                    if (carry == 0)
                    {
                        if (j != 0)
                        {
                            carry = 1;
                            iq[i] = 0x1000000 - j;
                        }
                    }
                    else
                        iq[i] = 0xffffff - j;
                }
                if (carry)
                    h.ihCarry++;
                if (q0 > 0)
                {
                    switch (q0)
                    {
                    case 1:
                        iq[jz - 1] &= 0x7fffff;
                        h.ihMask1++;
                        break;
                    case 2:
                        iq[jz - 1] &= 0x3fffff;
                        h.ihMask2++;
                        break;
                    }
                }
                if (ih == 2)
                {
                    z = S(1.0, z);
                    if (carry != 0)
                    {
                        z = S(z, std::scalbn(1.0, q0));
                        h.ih2Carry++;
                    }
                }
            }
            (ih == 0 ? h.ih0 : ih == 1 ? h.ih1 : h.ih2)++;

            if (z == 0.0)
            {
                j = 0;
                for (i = jz - 1; i >= jk; i--)
                    j |= iq[i];
                if (j == 0)
                {
                    for (k = 1;; k++)
                    {
                        if (jk - k < 0)
                            h.belowIq++;
                        if (iq[jk - k] != 0)
                            break;
                    }
                    for (i = jz + 1; i <= jz + k; i++)
                    {
                        f[jx + i] = static_cast<double>(ipio2[jv + i]);
                        for (j = 0, fw = 0.0; j <= jx; j++)
                            fw = A(fw, M(x[j], f[jx + i - j]));
                        q[i] = fw;
                    }
                    jz += k;
                    h.recompute++;
                    goto recompute;
                }
            }

            if (z == 0.0)
            {
                jz -= 1;
                q0 -= 24;
                while (iq[jz] == 0)
                {
                    jz--;
                    q0 -= 24;
                }
                h.zeroChop++;
            }
            else
            {
                z = std::scalbn(z, -q0);
                if (z >= 16777216.0)
                {
                    fw = static_cast<double>(static_cast<int32_t>(M(5.9604644775390625e-08, z)));
                    iq[jz] = static_cast<int32_t>(S(z, M(16777216.0, fw)));
                    jz += 1;
                    q0 += 24;
                    iq[jz] = static_cast<int32_t>(fw);
                    h.splitZ++;
                }
                else
                    iq[jz] = static_cast<int32_t>(z);
            }

            fw = std::scalbn(1.0, q0);
            for (i = jz; i >= 0; i--)
            {
                q[i] = M(fw, static_cast<double>(iq[i]));
                fw = M(fw, 5.9604644775390625e-08);
            }

            for (i = jz; i >= 0; i--)
            {
                for (fw = 0.0, k = 0; k <= jp && k <= jz - i; k++)
                    fw = A(fw, M(asDouble(kPio2[k]), q[i + k]));
                fq[jz - i] = fw;
            }

            switch (prec)
            {
            case 0:
                fw = 0.0;
                for (i = jz; i >= 0; i--)
                    fw = A(fw, fq[i]);
                out.y[0] = (ih == 0) ? fw : S(0.0, fw);
                out.written = 1;
                if (ih != 0)
                    h.negated++;
                break;
            case 1:
            case 2:
                fw = 0.0;
                for (i = jz; i >= 0; i--)
                    fw = A(fw, fq[i]);
                out.y[0] = (ih == 0) ? fw : S(0.0, fw);
                fw = S(fq[0], fw);
                for (i = 1; i <= jz; i++)
                    fw = A(fw, fq[i]);
                out.y[1] = (ih == 0) ? fw : S(0.0, fw);
                out.written = 2;
                if (ih != 0)
                    h.negated++;
                break;
            case 3:
                for (i = jz; i > 0; i--)
                {
                    fw = A(fq[i - 1], fq[i]);
                    fq[i] = A(fq[i], S(fq[i - 1], fw));
                    fq[i - 1] = fw;
                }
                for (i = jz; i > 1; i--)
                {
                    fw = A(fq[i - 1], fq[i]);
                    fq[i] = A(fq[i], S(fq[i - 1], fw));
                    fq[i - 1] = fw;
                }
                for (fw = 0.0, i = jz; i >= 2; i--)
                    fw = A(fw, fq[i]);
                if (ih == 0)
                {
                    out.y[0] = fq[0];
                    out.y[1] = fq[1];
                    out.y[2] = fw;
                }
                else
                {
                    out.y[0] = S(0.0, fq[0]);
                    out.y[1] = S(0.0, fq[1]);
                    out.y[2] = S(0.0, fw);
                    h.negated++;
                }
                out.written = 3;
                break;
            default:
                break; // prec -1 and prec 4 (and beyond): nothing is written
            }
            out.n = n & 7;
            return out;
        }

        struct Case
        {
            double x[4];
            int e0, nx, prec;
            int32_t table[96];
        };

        void seedData()
        {
            installArena();
            for (int i = 0; i < 4; ++i)
                put32(kData_Tbl_InitJkDouble + 4u * static_cast<uint32_t>(i), static_cast<uint32_t>(kInitJk[i]));
            put32(kData_Tbl_InitJkDouble - 4u, static_cast<uint32_t>(kJkBefore));
            put32(kData_Tbl_InitJkDouble + 4u * static_cast<uint32_t>(kPrecBeyond), static_cast<uint32_t>(kJkBeyond));
            for (uint32_t i = 0; i < 8; ++i)
                put64(kData_Tbl_PIo2Double + 8u * i, kPio2[i]);
            put64(kData_Val_FloorHuge, 0x7e37e43c8800759cull);  // 1.0e300
            put64(kData_Val_ScalbnTiny, 0x01a56e1fc2f8f359ull); // 1.0e-300
            put64(kData_Val_ScalbnHuge, 0x7e37e43c8800759cull);
        }

        // Runs the native on c and compares with the reference; returns false on a mismatch (reported once).
        bool runCase(const Case &c, Hits &hits, int index)
        {
            const RefOut ref = refKernel(c.x, c.e0, c.nx, c.prec, c.table, hits);
            for (int i = 0; i < 4; ++i)
                put64(kX + 8u * static_cast<uint32_t>(i), asBits(c.x[i]));
            for (int i = 0; i < 5; ++i)
                put64(kY + 8u * static_cast<uint32_t>(i), kSentinel);
            for (int i = 0; i < 96; ++i)
                put32(kIpio2 + 4u * static_cast<uint32_t>(i), static_cast<uint32_t>(c.table[i]));
            const int32_t n = Libc_kernel_rem_pio2(::ga2::gptr<uint64_t>(kX), ::ga2::gptr<uint64_t>(kY), c.e0, c.nx, c.prec,
                                                   ::ga2::gptr<int32_t>(kIpio2));
            bool ok = (n == ref.n);
            for (int i = 0; i < 5; ++i)
            {
                const uint64_t expected = i < ref.written ? asBits(ref.y[i]) : kSentinel;
                ok = ok && get64(kY + 8u * static_cast<uint32_t>(i)) == expected;
            }
            if (!ok)
                std::printf("t61 case %d: e0 %d nx %d prec %d: n %d vs %d, y0 %016llx vs %016llx, y1 %016llx vs %016llx\n", index, c.e0,
                            c.nx, c.prec, n, ref.n, static_cast<unsigned long long>(get64(kY)),
                            static_cast<unsigned long long>(asBits(ref.y[0])), static_cast<unsigned long long>(get64(kY + 8u)),
                            static_cast<unsigned long long>(asBits(ref.y[1])));
            GA2T_CHECK(ok);
            return ok;
        }

        // The chunks of a large double as __ieee754_rem_pio2 cuts them: e0 = biased exponent - 1046, x scaled to 24 bits per chunk.
        void chunksOf(double ax, Case &c)
        {
            const int biased = static_cast<int>((asBits(ax) >> 52) & 0x7ff);
            c.e0 = biased - 1046;
            double z = std::scalbn(ax, -c.e0);
            for (int i = 0; i < 2; ++i)
            {
                c.x[i] = static_cast<double>(static_cast<int32_t>(z));
                z = (z - c.x[i]) * 16777216.0;
            }
            c.x[2] = z;
            c.x[3] = 0.0;
            c.nx = 3;
            while (c.nx > 1 && c.x[c.nx - 1] == 0.0)
                c.nx--;
        }

        // -1, 0, 1, 2, 3, 64
        int precOfRound(int r) { const int slot = r % 6; return slot == 0 ? kPrecBefore : slot == 5 ? kPrecBeyond : slot - 1; }

        void standardTable(Case &c)
        {
            for (int i = 0; i < 96; ++i)
                c.table[i] = i < 66 ? kTwoOverPi[i] : 0;
        }
    }
#endif

    int runWT61RemPio2Tests()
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
            Rng rng(61);
            int index = 0;
            auto next64 = [&] { return (static_cast<uint64_t>(rng.next()) << 32) ^ rng.next(); };

            // (1) large doubles cut into chunks like __ieee754_rem_pio2, every precision, the program's table
            for (int round = 0; round < 1400; ++round)
            {
                Case c;
                const uint32_t biased = 0x3ffu + 8u + rng.below(1000u);
                const uint64_t mant = next64() & 0xfffffffffffffull;
                chunksOf(asDouble((static_cast<uint64_t>(biased) << 52) | mant), c);
                standardTable(c);
                c.prec = precOfRound(round);
                runCase(c, hits, index++);
            }

            // (2) arguments next to multiples of pi/2: the remainder is tiny or next to 1 (the ih > 0 paths)
            {
                const long double pio2 = 1.57079632679489661923132169163975144L;
                for (int round = 0; round < 1200; ++round)
                {
                    Case c;
                    const uint64_t k = (next64() >> (12 + rng.below(40u))) + 100u;
                    chunksOf(static_cast<double>(static_cast<long double>(k) * pio2), c);
                    standardTable(c);
                    c.prec = 1 + static_cast<int>(round % 3 == 0 ? 2 : round % 2); // 1, 2, 3
                    runCase(c, hits, index++);
                }
            }

            // (3) arbitrary chunks, exponents from far below the table to its end, 1..4 chunks, prec -1 .. 4
            for (int round = 0; round < 2500; ++round)
            {
                Case c;
                standardTable(c);
                c.nx = 1 + static_cast<int>(rng.below(4u));
                for (int i = 0; i < 4; ++i)
                    c.x[i] = i < c.nx ? static_cast<double>(rng.next() & 0xffffffu) : 0.0;
                if (c.x[0] == 0.0)
                    c.x[0] = 1.0;
                c.e0 = static_cast<int>(rng.below(1040u)) - 30;
                c.prec = precOfRound(static_cast<int>(rng.below(6u)));
                runCase(c, hits, index++);
            }

            // (4) sparse tables (zero runs) and small chunks: the cancellation paths (recompute, chopping the zero terms)
            for (int round = 0; round < 6000; ++round)
            {
                Case c;
                for (int i = 0; i < 96; ++i)
                {
                    const uint32_t r = rng.below(100u);
                    c.table[i] = r < 70u ? 0 : (r < 90u ? static_cast<int32_t>(1u << rng.below(24u)) : static_cast<int32_t>(rng.next() & 0xffffffu));
                }
                c.nx = 1 + static_cast<int>(rng.below(3u));
                for (int i = 0; i < 4; ++i)
                    c.x[i] = i < c.nx ? static_cast<double>(rng.below(4u) == 0 ? 0u : (1u << rng.below(24u))) : 0.0;
                if (c.x[0] == 0.0)
                    c.x[0] = 1.0;
                c.e0 = static_cast<int>(rng.below(120u)) - 20;
                c.prec = static_cast<int>(rng.below(4u));
                // keep to cases that do not read below iq[0] (the original reads its dead stack there)
                Hits probe;
                (void)refKernel(c.x, c.e0, c.nx, c.prec, c.table, probe);
                if (probe.belowIq != 0 || probe.maxIndex > 19)
                    continue;
                runCase(c, hits, index++);
            }

            // coverage of the reference by the generated cases
            GA2T_CHECK(hits.recompute > 0);
            GA2T_CHECK(hits.zeroChop > 0);
            GA2T_CHECK(hits.splitZ > 0);
            GA2T_CHECK(hits.q0Pos[0] > 0 && hits.q0Pos[1] > 0);
            GA2T_CHECK(hits.q0Zero > 0 && hits.q0Neg > 0);
            GA2T_CHECK(hits.ih0 > 0 && hits.ih1 > 0 && hits.ih2 > 0);
            GA2T_CHECK(hits.ihCarry > 0 && hits.ih2Carry > 0);
            GA2T_CHECK(hits.ihMask1 > 0 && hits.ihMask2 > 0);
            for (int p = 0; p < 6; ++p)
                GA2T_CHECK(hits.prec[p] > 0);
            GA2T_CHECK(hits.negated > 0 && hits.jvClamp > 0 && hits.belowIq == 0 && hits.maxIndex <= 19);
            std::printf("t61: %d cases; recompute %d zeroChop %d splitZ %d ih(0/1/2) %d/%d/%d carry %d/%d masks %d/%d q0(1,2,0,neg) %d/%d/%d/%d negated %d\n",
                        index, hits.recompute, hits.zeroChop, hits.splitZ, hits.ih0, hits.ih1, hits.ih2, hits.ihCarry, hits.ih2Carry,
                        hits.ihMask1, hits.ihMask2, hits.q0Pos[0], hits.q0Pos[1], hits.q0Zero, hits.q0Neg, hits.negated);
        }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
#endif
        return ::ga2test::counters().failures - before;
    }

    GA2T_REGISTER(runWT61RemPio2Tests);
}
GA2_END_DISC_NS
