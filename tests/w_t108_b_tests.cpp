// Art-free tests of the wave t108 natives (compiled once per disc), second group: the nesting counter sweep C01666
// (src/game/w_t108_handles.cpp) and the soft double sine kernel C05496 (src/lib/w_t108_kernel_sin.cpp; mugen-1, eigou-1, eigou-2).
// C01666: the handle table lists are built by hand (links at +0x1c, the link word of a list at +0x30 + 12 * list); the expected image is
// patched from the listing's effects. C05496: the expected bits come from refSin below, an independent transcription of fdlibm k_sin.c in
// the program's soft double operations (its additions, subtractions and multiplications cut the fraction instead of rounding).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t108.h"
#include "w_t104_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t104env;

    namespace
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCounterOff = 0x708u, kArrayOff = 0x174u, kArrayCount = 0x50u;
        constexpr bool kHas87 = false;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCounterOff = 0xD98u, kArrayOff = 0x178u, kArrayCount = 0x64u;
        constexpr bool kHas87 = true;
#else
        constexpr uint32_t kCounterOff = 0xBACu, kArrayOff = 0x178u, kArrayCount = 0x50u;
        constexpr bool kHas87 = true;
#endif
        constexpr uint64_t kSets[] = {0ull, 1ull, 0xFFFFFFFFFFFFFFFFull, 0x100000000ull, 0x80000000ull, 0xFFFFFFFF00000000ull};
        constexpr uint32_t kGuard = 0x00806800u;
        constexpr int32_t kCounters[] = {0, 1, 2, -1, 5, INT32_MIN, INT32_MAX, 0x100};
    } // namespace

    // ------------------------------------------------------------------------------------------------ C01666
    int runW108NestingSweep()
    {
        const int before = counters().failures;
        Env104 e;
        Rng rng(0x1666u);
        for (unsigned round = 0; round < 60; ++round)
        {
            const int32_t counter = kCounters[round % 8];
            e.reset();
            buildTable();
            presetHandleTable();
            // the lists 0x80 .. 0x95: members are chained by the links at +0x1c, each member has a random word +0x3c
            uint32_t next = 0;
            std::vector<uint32_t> members[0x96 - 0x80];
            for (uint32_t list = 0x80; list <= 0x95; ++list)
            {
                const unsigned length = rng.below(3);
                for (unsigned i = 0; i < length; ++i)
                {
                    const uint32_t n = node(next++);
                    std::memset(mem(n), 0x5A, 0x100);
                    w32(n + 0x3C, rng.next());
                    members[list - 0x80].push_back(n);
                }
                const auto &m = members[list - 0x80];
                for (size_t i = 0; i < m.size(); ++i)
                    w32(m[i] + 0x1C, i + 1 < m.size() ? m[i + 1] + 0x1Cu : 0u);
                w32(kHT + 0x30u + 0xCu * list, m.empty() ? 0u : m[0] + 0x1Cu);
            }
            // the pointer array: random entries, zero or an object with a random +0x160; the entry just past the array is a guard
            std::vector<uint32_t> arrayObjects;
            for (uint32_t i = 0; i <= kArrayCount; ++i)
            {
                uint32_t value = 0u;
                if (i == kArrayCount)
                {
                    value = kGuard; // one past the array: must not be flagged
                    w32(value + 0x160u, 0xBADC0DE5u);
                }
                else if (rng.below(3) != 0)
                {
                    value = node(next++ % 64u);
                    w32(value + 0x160u, 0xDEAD0000u + i);
                    arrayObjects.push_back(value);
                }
                w32(kSelf + kArrayOff + 4u * i, value);
            }
            // list members may be array objects too (the array flags go to +0x160 only, the list sweep to +0x3c)
            w32(kSelf + kCounterOff, static_cast<uint32_t>(counter));
            const auto start = image();
            for (const uint64_t flag : kSets)
            {
                restore(start);
                const int64_t set = static_cast<int64_t>(flag);
                auto expected = start;
                int32_t c = counter;
                if (set == 0)
                    c -= 1;
                if (c == 0)
                {
                    std::vector<uint32_t> lists = {0x8E, 0x90, 0x8F, 0x91, 0x93, 0x92, 0x82};
                    if (kHas87)
                        lists.push_back(0x87);
                    for (const uint32_t list : lists)
                        for (const uint32_t n : members[list - 0x80])
                        {
                            const uint32_t w = word32(start, n + 0x3C);
                            patch32(expected, n + 0x3C, set != 0 ? (w | 1u) : (w & ~1u));
                        }
                    for (uint32_t i = 0; i < kArrayCount; ++i)
                    {
                        const uint32_t object = word32(start, kSelf + kArrayOff + 4u * i);
                        if (object != 0u)
                            patch32(expected, object + 0x160u, set == 0 ? 1u : 0u);
                    }
                }
                if (set != 0)
                    c += 1;
                patch32(expected, kSelf + kCounterOff, static_cast<uint32_t>(c));
                Game_SweepFlagsByNestingCount_C01666(gptr<void>(kSelf), set);
                GA2T_CHECK(image() == expected);
            }
        }
        // the table is created on first use (nothing in a fresh table; the array is empty)
        for (const uint64_t flag : {0ull, 5ull})
        {
            e.reset();
            w32(kSelf + kCounterOff, flag == 0 ? 1u : 0u);
            const auto start = image();
            modelHandleTable();
            auto expected = image();
            patch32(expected, kSelf + kCounterOff, flag == 0 ? 0u : 1u);
            restore(start);
            Game_SweepFlagsByNestingCount_C01666(gptr<void>(kSelf), static_cast<int64_t>(flag));
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108NestingSweep);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C05496
    namespace
    {
        double asDouble(uint64_t bits) { double d; std::memcpy(&d, &bits, 8); return d; }
        uint64_t asBits(double d) { uint64_t b; std::memcpy(&b, &d, 8); return b; }
        double A(double a, double b) { return asDouble(Libgcc_adddf3(asBits(a), asBits(b))); }
        double S(double a, double b) { return asDouble(Libgcc_subdf3(asBits(a), asBits(b))); }
        double M(double a, double b) { return asDouble(Libgcc_muldf3(asBits(a), asBits(b))); }

        // fdlibm k_sin.c with the program's operations; s[0] .. s[6] are the seven doubles the listing reads (s[0] is S6 ... s[4] is S2,
        // s[5] and s[6] the two S1 slots)
        uint64_t refSin(uint64_t xBits, uint64_t yBits, int64_t iy, const double *s, int &path)
        {
            const double x = asDouble(xBits), y = asDouble(yBits);
            const int32_t ix = static_cast<int32_t>(xBits >> 32) & 0x7FFFFFFF;
            if (ix < 0x3E400000)
            {
                // |x| < 2^-27: (int)x is 0 for every such x
                path = 0;
                return xBits;
            }
            const double z = M(x, x);
            const double v = M(z, x);
            const double r = A(s[4], M(z, A(s[3], M(z, A(s[2], M(z, A(s[1], M(z, s[0]))))))));
            if (iy == 0)
            {
                path = 1;
                return asBits(A(x, M(v, A(s[5], M(z, r)))));
            }
            path = 2;
            return asBits(S(x, S(S(M(z, S(M(0.5, y), M(v, r))), y), M(v, s[6]))));
        }
        void put64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
    } // namespace

    int runW108KernelSin()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0x5496u);
        // S6, S5, S4, S3, S2 as in fdlibm k_sin.c, then two different values for the S1 slots (the listing reads them separately)
        const double s[7] = {1.58969099521155010221e-10, -2.50507602534068634195e-08, 2.75573137070700676789e-06, -1.98412698298579493134e-04,
                             8.33333333332248946124e-03, -1.66666666666666324348e-01, -1.5e-01};
        const uint32_t addrs[7] = {kData_Dbl_KernelSin0_t108, kData_Dbl_KernelSin1_t108, kData_Dbl_KernelSin2_t108, kData_Dbl_KernelSin3_t108,
                                   kData_Dbl_KernelSin4_t108, kData_Dbl_KernelSin5_t108, kData_Dbl_KernelSin6_t108};
        // the listings' lui / ld pairs (the slots are eight bytes apart)
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kFirst = (0x50u << 16) + 0x2990u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFirst = (0x51u << 16) + 0x1200u;
#else
        constexpr uint32_t kFirst = (0x50u << 16) + 0x3E20u;
#endif
        for (unsigned i = 0; i < 7; ++i)
            GA2T_CHECK(addrs[i] == kFirst + 8u * i);

        std::vector<uint64_t> xs = {0x0ull, 0x8000000000000000ull, 1ull, 0x800FFFFFFFFFFFFFull, 0x3E3FFFFFFFFFFFFFull, 0xBE3FFFFFFFFFFFFFull,
                                    0x3E40000000000000ull, 0xBE40000000000000ull, 0x3E4FFFFF00000000ull, 0x3FE921FB54442D18ull,
                                    0xBFE921FB54442D18ull, 0x3FD0000000000000ull, 0x3FF0000000000000ull, 0x7FF0000000000000ull,
                                    0x7FF8000000000001ull, 0x4000000000000000ull, 0xC024000000000000ull, 0x3F50624DD2F1A9FCull};
        for (unsigned i = 0; i < 40; ++i)
            xs.push_back((static_cast<uint64_t>(rng.next()) << 32) | rng.next());
        for (unsigned i = 0; i < 30; ++i) // the main range |x| < pi / 4 with random mantissas
            xs.push_back(((static_cast<uint64_t>(0x3F000000u + rng.below(0x00E21000u)) | (rng.below(2) ? 0x80000000u : 0u)) << 32) | rng.next());
        const uint64_t ys[] = {0x0ull, 0x3E50000000000000ull, 0xBE7234C7B1D2F00Aull, 0x3F1A36E2EB1C432Dull, 0x8000000000000000ull, 0x7FF8000000000000ull};
        const int64_t iys[] = {0, 1, -1, 0x100000000ll, INT64_MIN, 0x7FFFFFFFFFFFFFFFll, 0xFFFFFFFFll};
        int paths[3] = {0, 0, 0};
        env.reseed();
        for (unsigned i = 0; i < 7; ++i)
            put64(addrs[i], asBits(s[i]));
        for (const uint64_t x : xs)
            for (const uint64_t y : ys)
                for (const int64_t iy : iys)
                {
                    int path = 0;
                    const uint64_t want = refSin(x, y, iy, s, path);
                    ++paths[path];
                    const uint64_t got = Libc_kernel_sin(x, y, iy);
                    GA2T_CHECK(got == want);
                }
        // every branch of the reference was reached
        GA2T_CHECK(paths[0] > 0 && paths[1] > 0 && paths[2] > 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW108KernelSin);
#endif
} // namespace tests
GA2_END_DISC_NS
