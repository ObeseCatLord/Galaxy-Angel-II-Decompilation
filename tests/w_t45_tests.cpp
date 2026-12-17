// Art-free synthetic tests for wave t45; expected values are worked out by hand from the instruction listings.
#include "ga2gen.h"
#include "w_t36_support.h"
#include "w_strtod_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/data_addr_wave_t45.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        uint32_t rd(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(a), 4);
            return v;
        }
        void wr(uint32_t a, uint32_t v) { std::memcpy(::ga2test::mem(a), &v, 4); }
        void wrs(uint32_t a, int32_t v) { wr(a, static_cast<uint32_t>(v)); }
        uint32_t fb(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void wf(uint32_t a, float f) { wr(a, fb(f)); }
        float ff(uint32_t bits)
        {
            float f;
            std::memcpy(&f, &bits, 4);
            return f;
        }
    }

    // ------------------------------------------------------------------------------------------------ small functions
    int runWT45SmallTests()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;

        // C03890: four groups of 0x58 byte records; count of group g at +4g, records from +0x10 + 0x580 g.
        {
            const uint32_t base = 0xc00000u;
            auto rec = [&](uint32_t g, uint32_t i) { return base + 0x10u + g * 0x580u + i * 0x58u; };
            auto setup = [&]() {
                std::memset(::ga2test::mem(base), 0, 0x2400);
                wr(base + 0, 2u);
                wr(base + 4, 0u);
                wr(base + 8, 3u);
                wr(base + 12, 2u);
                // group 0: keys 5 (result 50, no range), 7 (result 70, range 10..20)
                wrs(rec(0, 0) + 4, 5);
                wrs(rec(0, 0) + 8, 50);
                wrs(rec(0, 0) + 0xc, -1);
                wrs(rec(0, 0) + 0x10, -1);
                wrs(rec(0, 1) + 4, 7);
                wrs(rec(0, 1) + 8, 70);
                wrs(rec(0, 1) + 0xc, 10);
                wrs(rec(0, 1) + 0x10, 20);
                // group 1 is empty but holds a matching record that must not be seen
                wrs(rec(1, 0) + 4, 99);
                wrs(rec(1, 0) + 8, 990);
                // group 2: key 7 again (never reached), key -1 (result 11, low only), key 8 (low -1, high 5), key 9 (low 3, high -1)
                wrs(rec(2, 0) + 4, 7);
                wrs(rec(2, 0) + 8, 71);
                wrs(rec(2, 1) + 4, -1);
                wrs(rec(2, 1) + 8, 11);
                wrs(rec(2, 1) + 0xc, 0);
                wrs(rec(2, 1) + 0x10, 4);
                wrs(rec(2, 2) + 4, 8);
                wrs(rec(2, 2) + 8, 80);
                wrs(rec(2, 2) + 0xc, -1);
                wrs(rec(2, 2) + 0x10, 5);
                // group 3: key 9 (result 90, range 3..8), key 12 (result 120, low 3, high -1)
                wrs(rec(3, 0) + 4, 9);
                wrs(rec(3, 0) + 8, 90);
                wrs(rec(3, 0) + 0xc, 3);
                wrs(rec(3, 0) + 0x10, 8);
                wrs(rec(3, 1) + 4, 12);
                wrs(rec(3, 1) + 8, 120);
                wrs(rec(3, 1) + 0xc, 3);
                wrs(rec(3, 1) + 0x10, -1);
            };
            setup();
            const gptr<void> s(base);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 5, 0) == 50);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 5, -3) == 50);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, 10) == 70);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, 20) == 70);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, 15) == 70);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, 9) == -1);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, 21) == -1);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, -1) == 70); // negative value: no range check
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, 0x100000000ll + 15) == -1); // 64 bit value above high
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 7, -0x100000000ll + 15) == 70); // 64 bit negative value
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 99, 0) == -1);                  // group 1 has count 0
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, -1, 4) == 11);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, -1, 5) == -1);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 0xffffffffll, 4) == -1); // key is compared as a 64 bit register
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 0x100000000ll + 5, 0) == -1);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 8, 1000) == 80); // low negative: no range check
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 9, 2) == -1);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 9, 3) == 90);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 9, 8) == 90);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 9, 9) == -1);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 12, 2) == 120); // high negative: no range check
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 12, 1000000) == 120);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 1234, 0) == -1);
            // a negative count means no record
            wrs(base + 0, -4);
            GA2T_CHECK(Game_LookupGroupedEntry_C03890(s, 5, 0) == -1);
        }

        // C02029: the random word comes from the generator state at kData_RngState_7fd890 (Axl_NextRandomFromGlobalState):
        // with the counter word 5 the result is state word 7, shifted right by one; the counter becomes 6
        {
            ::ga2test::installArena();
            const uint32_t st = kData_RngState_7fd890;
            for (uint32_t i = 0; i < 0x210; ++i)
                wr(st + 4 * i, 0x01000000u * (i + 1) + i);
            wr(st, 5u);
            const uint32_t r0 = rd(st + 4 * 7) >> 1;
            const float e0 = static_cast<float>(static_cast<int32_t>(r0)) / ff(0x4effffffu);
            GA2T_CHECK(fb(Game_RandomFloatScaled_C02029()) == fb(e0));
            GA2T_CHECK(rd(st) == 6u);
            wr(st + 4 * 8, 0xffffffffu); // r = 0x7fffffff: (float)r = 2^31, a quotient above 1
            const float e1 = 2147483648.0f / 2147483520.0f;
            GA2T_CHECK(fb(Game_RandomFloatScaled_C02029()) == fb(e1));
            wr(st + 4 * 9, 0u);
            GA2T_CHECK(fb(Game_RandomFloatScaled_C02029()) == 0u);
            wr(st + 4 * 10, 0x00000002u); // r = 1
            GA2T_CHECK(fb(Game_RandomFloatScaled_C02029()) == fb(1.0f / 2147483520.0f));
            GA2T_CHECK(rd(st) == 9u);
        }

        // C04010: 11 pairs
        {
            ::ga2test::installArena();
            const int32_t keys[11] = {3, 4, -1, 10, 11, 12, 0, 20, 21, 22, 4};
            for (uint32_t i = 0; i < 11; ++i)
            {
                wrs(kData_Tbl_C04010 + i * 8, keys[i]);
                wrs(kData_Tbl_C04010 + i * 8 + 4, static_cast<int32_t>(100 + i));
            }
            wrs(kData_Tbl_C04010 + 11 * 8, 77); // the twelfth pair is never read
            wrs(kData_Tbl_C04010 + 11 * 8 + 4, 177);
            GA2T_CHECK(Game_MapKeyToCode_C04010(3) == 100);
            GA2T_CHECK(Game_MapKeyToCode_C04010(4) == 101); // first of two equal keys
            GA2T_CHECK(Game_MapKeyToCode_C04010(-1) == 102);
            GA2T_CHECK(Game_MapKeyToCode_C04010(0) == 106);
            GA2T_CHECK(Game_MapKeyToCode_C04010(22) == 109);
            GA2T_CHECK(Game_MapKeyToCode_C04010(77) == 14);
            GA2T_CHECK(Game_MapKeyToCode_C04010(5) == 14);
            GA2T_CHECK(Game_MapKeyToCode_C04010(0xffffffffll) == 14); // not the sign extended -1
            GA2T_CHECK(Game_MapKeyToCode_C04010(0x100000000ll + 3) == 14);
            GA2T_CHECK(Game_MapKeyToCode_C04010(-0x100000000ll + 3) == 14);
            wrs(kData_Tbl_C04010 + 10 * 8 + 4, -5);
            GA2T_CHECK(Game_MapKeyToCode_C04010(4) == 101);
            wrs(kData_Tbl_C04010 + 1 * 8, 9);
            GA2T_CHECK(Game_MapKeyToCode_C04010(4) == -5); // now only the last pair has key 4
        }

        // C01584: record copy
        {
            ::ga2test::installArena();
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t dstOff = 0x5b60u, srcOff = 0x5c84u;
#else
            const uint32_t dstOff = 0x5b20u, srcOff = 0x5c44u;
#endif
            const uint32_t self = 0xc10000u;
            auto fill = [&]() {
                std::memset(::ga2test::mem(self), 0x11, 0x7000);
                for (uint32_t n = 0; n < 6; ++n)
                    for (uint32_t b = 0; b < 0x124; ++b)
                        *::ga2test::mem(self + srcOff + n * 0x124 + b) = static_cast<uint8_t>(n * 16 + b * 7 + 3);
                std::memset(::ga2test::mem(self + dstOff), 0xee, 0x124);
            };
            // (first, second) -> n = first * 4 + second - 6: (2, 3) -> 5, (1, 2) -> 0, (2, 4) -> 6 (above 5 but below every limit)
            struct C { int32_t first, second, n; };
            const C cases[] = {{2, 3, 5}, {1, 2, 0}, {1, 3, 1}, {2, 1, 3}};
            for (const C &c : cases)
            {
                fill();
                Game_CopyRecordByLookup_C01584(gptr<void>(self), c.first, c.second);
                bool same = true;
                for (uint32_t b = 0; b < 0x124; ++b)
                    same = same && *::ga2test::mem(self + dstOff + b) == static_cast<uint8_t>(static_cast<uint32_t>(c.n) * 16 + b * 7 + 3);
                GA2T_CHECK(same);
                GA2T_CHECK(*::ga2test::mem(self + dstOff - 1) == 0x11);
            }
            // no record: first or second not positive, second 5 or more, or result past the limit
            const C none[] = {{0, 3, 0}, {-2, 3, 0}, {2, 0, 0}, {2, -1, 0}, {1, 5, 0}, {1, 9, 0}, {40, 1, 0}};
            for (const C &c : none)
            {
                fill();
                Game_CopyRecordByLookup_C01584(gptr<void>(self), c.first, c.second);
                bool untouched = true;
                for (uint32_t b = 0; b < 0x124; ++b)
                    untouched = untouched && *::ga2test::mem(self + dstOff + b) == 0xee;
                GA2T_CHECK(untouched);
            }
        }

        // C04187: integer token reader
        {
            ::ga2test::installArena();
            // Libc_strtol runs its guest body on the caller's stack and charges scheduler time: serve the
            // calls from a context with a valid sp inside a runtime
            struct RestoreCtx
            {
                R5900Context *old = ::ga2::g_env.ctx;
                ~RestoreCtx() { ::ga2::g_env.ctx = old; }
            } restoreCtx; // later suites run without a served context
            R5900Context &served = ::ga2test::installContext();
            served.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x01ff0000));
            ::t36test::RuntimeScope scope(served);
            strtodenv::seedDivisionTables();
            // the character class table (entry c + 1 for character c) and the reentrancy structure
            uint8_t *table = ::ga2test::mem(kData_CtypeTable - 1);
            for (int c = 9; c <= 13; ++c)
                table[1 + c] = 0x28;
            table[1 + ' '] = 0x88;
            for (int c = '0'; c <= '9'; ++c)
                table[1 + c] = 0x04;
            const uint32_t reent = 0x00500000u;
            wr(kData_ReentVar, reent);
            const uint32_t str = 0xc20000u, startOut = 0xc21000u, endOut = 0xc21004u, valueOut = 0xc21008u;
            auto run = [&](const std::string &s, uint32_t &ret) {
                std::memset(::ga2test::mem(str), 0, 0x100);
                std::memcpy(::ga2test::mem(str), s.c_str(), s.size() + 1);
                wr(startOut, 0xdddddddu);
                wr(endOut, 0xeeeeeeeu);
                wr(valueOut, 0x5a5a5a5au);
                wr(reent, 0u);
                ret = Game_ParseIntToken_C04187(gptr<const char>(str), gptr<uint32_t>(startOut), gptr<uint32_t>(endOut), gptr<int32_t>(valueOut)).addr;
            };
            uint32_t r;
            run("  \t 123 rest", r);
            GA2T_CHECK(r == str + 7 && rd(startOut) == str + 4 && rd(endOut) == str + 7 && rd(valueOut) == 123u);
            run("42", r);
            GA2T_CHECK(r == str + 2 && rd(startOut) == str && rd(endOut) == str + 2 && rd(valueOut) == 42u);
            run("-7;x", r);
            GA2T_CHECK(r == str + 2 && rd(startOut) == str && rd(endOut) == str + 2 && rd(valueOut) == 0xfffffff9u);
            run(" +15", r);
            GA2T_CHECK(r == str + 4 && rd(startOut) == str + 1 && rd(valueOut) == 15u);
            run("4294967297", r);
            GA2T_CHECK(r == str + 10 && rd(valueOut) == 1u); // the low 32 bits of the 64 bit number
            run("abc", r); // no digits: the start comes back, both words are cleared, the value is left alone
            GA2T_CHECK(r == str && rd(startOut) == 0u && rd(endOut) == 0u && rd(valueOut) == 0x5a5a5a5au);
            run("/ 5", r); // a single slash is an ordinary character
            GA2T_CHECK(r == str && rd(startOut) == 0u && rd(endOut) == 0u && rd(valueOut) == 0x5a5a5a5au);
            run("  x5", r);
            GA2T_CHECK(r == str + 2 && rd(startOut) == 0u && rd(endOut) == 0u);
            const char *ends[] = {"", "  ", "\r5", " \n5", ";5", "  ;5", "//5", " // 5", "\t\r", "   \t\n"};
            for (const char *e : ends)
            {
                run(e, r);
                GA2T_CHECK(r == 0u && rd(startOut) == 0u && rd(endOut) == 0u && rd(valueOut) == 0x5a5a5a5au);
            }
        }

        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT45SmallTests);

    // ------------------------------------------------------------------------------------------------ ray lookup
    int runWT45RayTests()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;
        // the three rodata doubles of Game_RayTriangleDistance_C01789: -1e-6, +1e-6, 1e-5
        ::ga2::at<uint64_t>(kData_Double_2e01d0) = 0xbeb0c6f7a0b5ed8dull;
        ::ga2::at<uint64_t>(kData_Double_2e01d8) = 0x3eb0c6f7a0b5ed8dull;
        ::ga2::at<uint64_t>(kData_Double_2e01e0) = 0x3ee4f8b588e368f0ull;
        const uint32_t self = 0xc30000u, header = 0xc30100u, recs = 0xc31000u, p = 0xc32000u, d = 0xc32100u;
        auto record = [&](uint32_t i, float ox, float oy, float oz) {
            const uint32_t r = recs + i * 0x40u;
            std::memset(::ga2test::mem(r), 0, 0x40);
            wf(r + 0x00, 1.0f);
            wf(r + 0x14, 1.0f);
            wf(r + 0x28, 1.0f);
            wf(r + 0x30, ox);
            wf(r + 0x34, oy);
            wf(r + 0x38, oz);
        };
        auto setup = [&](int32_t count) {
            wr(self, header);
            wr(header + 8, recs);
            wrs(header + 0xc, count);
            wf(p, 0.25f);
            wf(p + 4, 0.25f);
            wf(p + 8, 4.0f);
            wf(d, 0.0f);
            wf(d + 4, 0.0f);
            wf(d + 8, -1.0f);
        };
        const float miss = -1.0f;
        // record 0 misses (origin far in x), record 1 hits at 4.0, record 2 would hit at 3.0
        setup(3);
        record(0, 5.0f, 0, 0);
        record(1, 0, 0, 0);
        record(2, 0, 0, 1.0f);
        GA2T_CHECK(fb(Game_FirstRayHit_C01788(10.0f, gptr<void>(self), gptr<float>(p), gptr<float>(d))) == fb(4.0f));
        // record 1 misses too: record 2 gives 3.0
        record(1, 0, 5.0f, 0);
        GA2T_CHECK(fb(Game_FirstRayHit_C01788(10.0f, gptr<void>(self), gptr<float>(p), gptr<float>(d))) == fb(3.0f));
        // the limit is passed on: 3.0 is above a limit of 2.9
        GA2T_CHECK(fb(Game_FirstRayHit_C01788(2.9f, gptr<void>(self), gptr<float>(p), gptr<float>(d))) == fb(miss));
        // only the first two records exist
        wrs(header + 0xc, 2);
        GA2T_CHECK(fb(Game_FirstRayHit_C01788(10.0f, gptr<void>(self), gptr<float>(p), gptr<float>(d))) == fb(miss));
        // no record, a negative count
        wrs(header + 0xc, 0);
        GA2T_CHECK(fb(Game_FirstRayHit_C01788(10.0f, gptr<void>(self), gptr<float>(p), gptr<float>(d))) == fb(miss));
        wrs(header + 0xc, -3);
        GA2T_CHECK(fb(Game_FirstRayHit_C01788(10.0f, gptr<void>(self), gptr<float>(p), gptr<float>(d))) == fb(miss));
        // a hit in the last record only
        wrs(header + 0xc, 3);
        record(2, 0, 0, 0);
        GA2T_CHECK(fb(Game_FirstRayHit_C01788(10.0f, gptr<void>(self), gptr<float>(p), gptr<float>(d))) == fb(4.0f));
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT45RayTests);

    // ------------------------------------------------------------------------------------------------ slot angle
    int runWT45AngleTests()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;
#if GA2_FAMILY_IS(C)
        const uint32_t kCount = 0x194u, kIds = 0x100u, kIndex = 0x1acu, kClear = 0x1a8u, kAngle = 0x198u;
#elif GA2_FAMILY_IS(B)
        const uint32_t kCount = 0x184u, kIds = 0xf0u, kIndex = 0x19cu, kClear = 0x198u, kAngle = 0x188u;
#else
        const uint32_t kCount = 0x15cu, kIds = 0xe0u, kIndex = 0x174u, kClear = 0x170u, kAngle = 0x160u;
#endif
        const uint32_t self = 0xc40000u;
        const float twoPi = ff(0x40c90fdau);
        auto setup = [&](int32_t count) {
            std::memset(::ga2test::mem(self), 0xcc, 0x1000);
            wrs(self + kCount, count);
            for (int32_t i = 0; i < 6; ++i)
                wrs(self + kIds + 4u * static_cast<uint32_t>(i), 10 * (i + 1));
        };
        // flag != 0: the refresh function is not called, so only the listed words change
        setup(4);
        Game_SetSlotAngle_C01298(gptr<void>(self), 30, 1);
        {
            // -2 * 2pi / 4 = -pi; one add of 2pi makes it positive
            float a = (-2.0f * twoPi) / 4.0f;
            a = a + twoPi;
            GA2T_CHECK(rd(self + kIndex) == 2u && rd(self + kClear) == 0u);
            GA2T_CHECK(rd(self + kAngle) == fb(a) && rd(self + kAngle + 4) == fb(a) && rd(self + kAngle + 8) == fb(a));
            GA2T_CHECK(rd(self + kAngle + 0xc) == fb(1.0f));
            GA2T_CHECK(rd(self + kCount) == 4u && rd(self + kIds) == 10u);
        }
        // index 0: angle 0 (no wrap), the key as a sign extended id
        setup(4);
        Game_SetSlotAngle_C01298(gptr<void>(self), 10, 5);
        GA2T_CHECK(rd(self + kIndex) == 0u && rd(self + kAngle) == 0u && rd(self + kAngle + 0xc) == fb(1.0f));
        // the last id of a long table: -5 * 2pi / 6, one add
        setup(6);
        Game_SetSlotAngle_C01298(gptr<void>(self), 60, -1);
        {
            float a = (-5.0f * twoPi) / 6.0f;
            a = a + twoPi;
            GA2T_CHECK(rd(self + kIndex) == 5u && rd(self + kAngle) == fb(a));
        }
        // the count bounds the search: id 60 is the sixth word, with a count of 5 it is not found
        setup(5);
        Game_SetSlotAngle_C01298(gptr<void>(self), 60, 1);
        GA2T_CHECK(rd(self + kIndex) == 0xccccccccu && rd(self + kAngle) == 0xccccccccu);
        // count not positive
        setup(0);
        Game_SetSlotAngle_C01298(gptr<void>(self), 10, 1);
        GA2T_CHECK(rd(self + kIndex) == 0xccccccccu && rd(self + kAngle) == 0xccccccccu);
        setup(-2);
        Game_SetSlotAngle_C01298(gptr<void>(self), 10, 1);
        GA2T_CHECK(rd(self + kIndex) == 0xccccccccu);
        // 64 bit key: upper bits never match
        setup(4);
        Game_SetSlotAngle_C01298(gptr<void>(self), 0x100000000ll + 20, 1);
        GA2T_CHECK(rd(self + kIndex) == 0xccccccccu);
        wrs(self + kIds + 8, -1);
        Game_SetSlotAngle_C01298(gptr<void>(self), 0xffffffffll, 1);
        GA2T_CHECK(rd(self + kIndex) == 0xccccccccu);
        Game_SetSlotAngle_C01298(gptr<void>(self), -1, 1);
        GA2T_CHECK(rd(self + kIndex) == 2u);
        // flag zero: the family's slot refresh function runs on self afterwards. Its effect is taken from a second run of
        // the function with flag 1 followed by a direct call of the refresh function on the result.
        {
            auto &ctx = ::ga2test::installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x1f00000);
            const uint32_t snap = 0x2000u;
            std::vector<uint8_t> viaFlag, viaCall;
            for (int pass = 0; pass < 2; ++pass)
            {
                ::ga2test::installArena();
                std::memset(::ga2test::mem(self), 0, 0x1000);
                wrs(self + kCount, 4);
                for (int32_t i = 0; i < 4; ++i)
                    wrs(self + kIds + 4u * static_cast<uint32_t>(i), 10 * (i + 1));
                if (pass == 0)
                {
                    Game_SetSlotAngle_C01298(gptr<void>(self), 20, 0);
                }
                else
                {
                    Game_SetSlotAngle_C01298(gptr<void>(self), 20, 1);
#if GA2_FAMILY_IS(C)
                    Game_RefreshEntryReference_C01279(gptr<void>(self));
#elif GA2_FAMILY_IS(B)
                    Game_LoadAxisScalesForSlot_C07287(gptr<void>(self));
#else
                    Game_RefreshSlotDisplay_C06762(gptr<void>(self));
#endif
                }
                std::vector<uint8_t> &dst = pass == 0 ? viaFlag : viaCall;
                dst.assign(::ga2test::mem(0), ::ga2test::mem(0) + snap);
                dst.insert(dst.end(), ::ga2test::mem(self), ::ga2test::mem(self) + 0x1000);
            }
            GA2T_CHECK(viaFlag == viaCall);
            }
        // a count of 1 and id index 0 with a huge flag: flag is a 64 bit register (upper bits alone are non-zero)
        setup(1);
        Game_SetSlotAngle_C01298(gptr<void>(self), 10, 0x100000000ll);
        GA2T_CHECK(rd(self + kIndex) == 0u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT45AngleTests);

    // ------------------------------------------------------------------------------------------------ eigou-1
#if GA2_DISC_IS(EIGOU_1)
    int runWT45Eigou1Tests()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;
        const uint32_t game = 0xc50000u;

        // C01676: average ratio of the slots 1..6
        {
            wr(kData_GamePtr_2cca6c, game);
            auto setup = [&]() {
                std::memset(::ga2test::mem(game), 0, 0x400);
                std::memset(::ga2test::mem(0xc60000u), 0, 0x8000);
            };
            auto slot = [&](uint32_t idx, uint32_t addr, int32_t id, int32_t a, int32_t b) {
                wr(game + 0x178 + 4 * idx, addr);
                wrs(addr + 0x170, id);
                wrs(addr + 0x200, a);
                wrs(addr + 0x754, b);
            };
            setup();
            GA2T_CHECK(Game_AverageSlotRatio_C01676() == 0);
            // id 1 (100, 25): 75000; id 2 (3, 1): 66666; id 3 (b < 0), id 4 (a = 0) and id 6 (b > a) count with 0; id 5 is missing
            slot(4, 0xc60000u, 1, 100, 25);
            slot(7, 0xc61000u, 2, 3, 1);
            slot(9, 0xc62000u, 3, 50, -1);
            slot(20, 0xc63000u, 4, 0, 5);
            slot(99, 0xc64000u, 6, 10, 20);
            slot(50, 0xc65000u, 1, 10, 0); // a second id 1 later in the table: the first wins
            GA2T_CHECK(Game_AverageSlotRatio_C01676() == (75000 + 66666) / 5);
            // the 101st word of the table is not scanned
            setup();
            slot(100, 0xc66000u, 1, 4, 0);
            GA2T_CHECK(Game_AverageSlotRatio_C01676() == 0);
            // a null word before the match, a single slot: 7 / 7 * 100000
            setup();
            slot(3, 0xc60000u, 5, 7, 0);
            GA2T_CHECK(Game_AverageSlotRatio_C01676() == 100000);
            // two slots: 85714 (6/7) and 100000 -> sum 185714 / 2 = 92857
            slot(6, 0xc61000u, 6, 7, 1);
            GA2T_CHECK(Game_AverageSlotRatio_C01676() == 92857);
            // a slot whose id is 7 or 0 is never taken
            setup();
            slot(1, 0xc60000u, 7, 5, 0);
            slot(2, 0xc61000u, 0, 5, 0);
            GA2T_CHECK(Game_AverageSlotRatio_C01676() == 0);
        }

        // C02826: seek when both named slots are linked
        {
            wr(kData_GamePtr_2cca6c, game);
            const uint32_t self = 0xc70000u, inner = 0xc70100u, block = 0xc71000u, slotA = 0xc72000u, slotB = 0xc73000u;
            struct Opt
            {
                int8_t b0 = 0, b1 = 1;
                int32_t count = 3;
                uint32_t a0x3ec = 1, a0x208 = 2, a0x360 = slotB, b0x3ec = 1, b0x208 = 3;
                uint32_t tableA = slotA, tableB = slotB;
            };
            auto run = [&](const Opt &o) {
                std::memset(::ga2test::mem(game), 0, 0x800);
                std::memset(::ga2test::mem(slotA), 0, 0x800);
                std::memset(::ga2test::mem(slotB), 0, 0x800);
                wr(self, inner);
                wr(inner + 4, 0x1000u);
                wr(inner + 8, block);
                wr(inner + 0x10, 0x77u);
                *::ga2test::mem(block + 2) = static_cast<uint8_t>(o.b0);
                *::ga2test::mem(block + 3) = static_cast<uint8_t>(o.b1);
                wr(block + 4, 0x40u); // table word 0
                wrs(game + 0x5fc, o.count);
                wr(game + 0x178 + 0, o.tableA);
                wr(game + 0x178 + 4, o.tableB);
                wr(game + 0x178 + 8, slotA);
                wr(game + 0x178 + 12, slotB);
                wr(slotA + 0x3ec, o.a0x3ec);
                wr(slotA + 0x208, o.a0x208);
                wr(slotA + 0x360, o.a0x360);
                wr(slotB + 0x3ec, o.b0x3ec);
                wr(slotB + 0x208, o.b0x208);
                return Game_SeekStreamIfSlotsLinked_C02826(gptr<void>(self)) == 0u;
            };
            auto seeked = [&]() { return rd(inner + 0x10) == 0u && rd(inner + 8) == 0x1040u; };
            Opt o;
            GA2T_CHECK(run(o) && seeked());
            // slots by a negative byte: the count word names the slot instead
            o = Opt();
            o.b0 = -1;
            o.count = 2; // table[2] = slotA
            GA2T_CHECK(run(o) && seeked());
            o.count = 0; // no slot
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.b1 = -5;
            o.count = 3; // table[3] = slotB
            GA2T_CHECK(run(o) && seeked());
            o.count = -1;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.tableA = 0;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.tableB = 0;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.a0x3ec = 0;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.a0x208 = 0;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.a0x208 = 0xffffffffu;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.b0x3ec = 0;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.b0x208 = 0;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.b0x208 = 0x80000000u;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.a0x360 = slotA;
            GA2T_CHECK(run(o) && !seeked());
            o = Opt();
            o.a0x360 = 0;
            GA2T_CHECK(run(o) && !seeked());
            // same slot twice: slot A links to itself
            o = Opt();
            o.b1 = 0;
            o.a0x360 = slotA;
            GA2T_CHECK(run(o) && seeked());
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT45Eigou1Tests);
#endif

    // ------------------------------------------------------------------------------------------------ mugen-1, eigou-1, eigou-2
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runWT45LinkTests()
    {
        ::ga2test::installArena();
        auto &ctx = ::ga2test::installContext();
        const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t kKindOff = 0x354u, kLinkOff = 0x360u, kByteOff = 0x5fcu, kManagerOff = 0x500u, kModeOff = 0x4f0u;
#else
        const uint32_t kKindOff = 0x334u, kLinkOff = 0x340u, kByteOff = 0x554u, kManagerOff = 0x460u, kModeOff = 0x450u;
#endif

        // C02726: link distance
        {
            const uint32_t self = 0xc80000u, obj = 0xc81000u, link = 0xc82000u;
            auto setup = [&](uint32_t kind, uint32_t linkPtr, float dx, float dy, float dz) {
                std::memset(::ga2test::mem(self), 0xcc, 0x400);
                std::memset(::ga2test::mem(obj), 0, 0x800);
                std::memset(::ga2test::mem(link), 0, 0x800);
                wr(kData_GlobalObjPtr_C02726, obj);
                wr(obj + kKindOff, kind);
                wr(obj + kLinkOff, linkPtr);
                wf(obj + 0x190, 1.0f);
                wf(obj + 0x194, 2.0f);
                wf(obj + 0x198, 3.0f);
                wf(link + 0x190, 1.0f + dx);
                wf(link + 0x194, 2.0f + dy);
                wf(link + 0x198, 3.0f + dz);
                // the table of two pairs
                wr(kData_Tbl_C02726 + 0, 0x11111111u);
                wr(kData_Tbl_C02726 + 4, 0x22222222u);
                wr(kData_Tbl_C02726 + 8, 0x33333333u);
                wr(kData_Tbl_C02726 + 12, 0x44444444u);
                // the generator: index 9, the next word is state[10]; r = word >> 1
                wr(kData_RandomIndex, 9u);
            };
            // distance 5: the pair is picked by bit 0 of the random value
            setup(2, link, 3.0f, 4.0f, 0.0f);
            wr(kData_RandomState + 4 * 10, 4u); // r = 2: bit 0 clear
            GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 1u);
            GA2T_CHECK(rd(self + 0x190) == 3u && rd(self + 0x198) == 0x11111111u && rd(self + 0x1a0) == 0x22222222u);
            GA2T_CHECK(rd(self + 0x194) == 0xccccccccu && rd(self + 0x19c) == 0xccccccccu);
            GA2T_CHECK(rd(kData_RandomIndex) == 10u);
            GA2T_CHECK(fb(ctx.vu0_q) == fb(5.0f) && static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[25])) == fb(5.0f));
            GA2T_CHECK(fb(::ga2::vu0::lane<::ga2::vu0::x>(ctx.vu0_vf[4])) == fb(25.0f));
            setup(3, link, 3.0f, 4.0f, 0.0f);
            wr(kData_RandomState + 4 * 10, 6u); // r = 3: bit 0 set
            GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 1u);
            GA2T_CHECK(rd(self + 0x190) == 3u && rd(self + 0x198) == 0x33333333u && rd(self + 0x1a0) == 0x44444444u);
            // an arbitrary vector: sum in the listing's order, then the square root
            setup(2, link, 1.5f, -2.0f, 0.5f);
            wr(kData_RandomState + 4 * 10, 4u);
            GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 1u);
            {
                const float dx = (1.0f + 1.5f) - 1.0f, dy = (2.0f + -2.0f) - 2.0f, dz = (3.0f + 0.5f) - 3.0f; // link - object
                float x = dx * dx;
                x = x + dy * dy;
                x = x + dz * dz;
                GA2T_CHECK(fb(ctx.vu0_q) == fb(std::sqrt(x)));
            }
            // exactly 2500: still accepted; just above: refused (no random drawn, state word set to 3)
            setup(2, link, 0.0f, 0.0f, 2500.0f);
            wf(obj + 0x198, 0.0f);
            wf(link + 0x198, 2500.0f);
            wr(kData_RandomState + 4 * 10, 4u);
            GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 1u);
            wf(link + 0x198, ff(0x451c4001u)); // the next float above 2500
            GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 0u);
            GA2T_CHECK(rd(self + 0x190) == 3u && rd(kData_RandomIndex) == 10u);
            // no entry object, a wrong kind, no link: -1 and 0
            setup(2, link, 3.0f, 4.0f, 0.0f);
            wr(kData_GlobalObjPtr_C02726, 0u);
            GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 0u && rd(self + 0x190) == 0xffffffffu);
            GA2T_CHECK(rd(self + 0x198) == 0xccccccccu && rd(kData_RandomIndex) == 9u);
            const uint32_t badKinds[] = {0u, 1u, 4u, 0x102u, 0x103u, 0xffffffffu};
            for (uint32_t k : badKinds)
            {
                setup(k, link, 3.0f, 4.0f, 0.0f);
                GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 0u && rd(self + 0x190) == 0xffffffffu);
                GA2T_CHECK(rd(kData_RandomIndex) == 9u && rd(self + 0x198) == 0xccccccccu);
            }
            setup(3, 0u, 3.0f, 4.0f, 0.0f);
            GA2T_CHECK(Game_PickRandomOffsetNearLink_C02726(gptr<void>(self)) == 0u && rd(self + 0x190) == 0xffffffffu);
            GA2T_CHECK(rd(kData_RandomIndex) == 9u);
        }

        // C02806: stream table to the output record
        {
            const uint32_t self = 0xc90000u, inner = 0xc90100u, block = 0xc91000u, game = 0xc92000u, out = 0xc93000u, mid = 0xc93100u,
                           record = 0xc94000u;
            auto setup = [&](int8_t index, uint32_t flagWord) {
                std::memset(::ga2test::mem(record), 0xcc, 0x400);
                wr(self, inner);
                wr(inner + 8, block);
                *::ga2test::mem(block + 2) = static_cast<uint8_t>(index);
                for (uint32_t i = 0; i < 6; ++i)
                    wf(block + 4 + 4 * i, 1.5f + static_cast<float>(i));
                wr(block + 4 + 24, flagWord);
                wr(kData_GamePtr_2cca6c, game);
                *::ga2test::mem(game + kByteOff) = 0xf6; // -10
                wr(kData_OutputGlobalPtr_2b6640, out);
                wr(out + 0xc, mid);
                wr(mid + 0x10, record);
            };
            setup(5, 1u);
            GA2T_CHECK(Game_StoreStreamTriples_C02806(gptr<void>(self)) == 0u);
            GA2T_CHECK(rd(record + 0x160) == 5u && rd(record + 0x1a0) == 1u && rd(record + 0x1a4) == 0u);
            GA2T_CHECK(rd(record + 0x180) == fb(1.5f) && rd(record + 0x184) == fb(2.5f) && rd(record + 0x188) == fb(3.5f));
            GA2T_CHECK(rd(record + 0x190) == fb(4.5f) && rd(record + 0x194) == fb(5.5f) && rd(record + 0x198) == fb(6.5f));
            GA2T_CHECK(rd(record + 0x164) == 0xccccccccu && rd(record + 0x18c) == 0xccccccccu);
            // a negative index byte takes the game object's byte
            setup(-1, 0x80000000u);
            Game_StoreStreamTriples_C02806(gptr<void>(self));
            GA2T_CHECK(rd(record + 0x160) == 0xfffffff6u && rd(record + 0x1a0) == 0x80000000u && rd(record + 0x180) == fb(1.5f));
            // flag word zero: only +0x1a0 and +0x1a4 are written
            setup(0, 0u);
            Game_StoreStreamTriples_C02806(gptr<void>(self));
            GA2T_CHECK(rd(record + 0x160) == 0xccccccccu && rd(record + 0x180) == 0xccccccccu && rd(record + 0x198) == 0xccccccccu);
            GA2T_CHECK(rd(record + 0x1a0) == 0u && rd(record + 0x1a4) == 0u);
            // index byte 127 and zero are ordinary values
            setup(127, 7u);
            Game_StoreStreamTriples_C02806(gptr<void>(self));
            GA2T_CHECK(rd(record + 0x160) == 127u);
        }

        // C02736: Cg list step
        {
            const uint32_t self = 0xca0000u, list = self + 0x60, table = 0xca1000u, obj = 0xca2000u, desc = 0xca3000u, gameObj = 0xca4000u,
                           mgr = 0xca5000u;
            auto setup = [&](int32_t mode, float time) {
                std::memset(::ga2test::mem(self), 0, 0x200);
                std::memset(::ga2test::mem(obj), 0, 0x100);
                std::memset(::ga2test::mem(gameObj), 0, 0x1000);
                wr(list + 4, table);   // begin
                wr(list + 8, table);   // end: the hide call has no entry to touch
                wr(list + 0x10, 2u);   // index
                wr(list + 0x1c, 3u);
                wf(list + 0x24, time);
                wr(table + 8, obj); // table[2]
                wr(obj + 8, 4u);    // kind 4
                wr(obj + 0x28, desc);
                *reinterpret_cast<uint16_t *>(::ga2test::mem(desc + 0xe)) = 60; // 60 / 60 seconds
                wr(kData_GamePtr_2cca6c, gameObj);
                wr(gameObj + kManagerOff, mgr);
                wrs(gameObj + kModeOff, mode);
            };
            const float dur = 60.0f * ff(0x3c888888u);
            // mode 0: Cg_SetTime with the stored time, then the time is cleared and the list hidden (bit 0 of +0x1c)
            setup(0, 0.5f);
            Game_StepCgListByMode_C02736(gptr<void>(self), 0.125f);
            GA2T_CHECK(rd(obj + 0x30) == fb(0.5f) && (rd(obj + 0x10) & 0x800u) != 0u);
            GA2T_CHECK(rd(list + 0x24) == 0u && rd(list + 0x1c) == 2u);
            // a time above the duration is limited by Cg_SetTime
            setup(1, 5.0f);
            Game_StepCgListByMode_C02736(gptr<void>(self), 0.125f);
            GA2T_CHECK(rd(obj + 0x30) == fb(dur));
            GA2T_CHECK(rd(list + 0x24) == fb(5.0f) && rd(list + 0x1c) == 2u);
            setup(2, 0.0625f);
            Game_StepCgListByMode_C02736(gptr<void>(self), 0.125f);
            GA2T_CHECK(rd(obj + 0x30) == fb(0.0625f) && rd(list + 0x24) == fb(0.0625f) && rd(list + 0x1c) == 2u);
            // mode 3: the time grows by dt and is limited to 0.25
            setup(3, 0.1f);
            Game_StepCgListByMode_C02736(gptr<void>(self), 0.0625f);
            GA2T_CHECK(rd(obj + 0x30) == fb(0.1f));
            GA2T_CHECK(rd(list + 0x24) == fb(0.1f + 0.0625f) && rd(list + 0x1c) == 2u);
            setup(3, 0.2f);
            Game_StepCgListByMode_C02736(gptr<void>(self), 0.3f);
            GA2T_CHECK(rd(list + 0x24) == fb(0.25f) && rd(list + 0x1c) == 2u);
            setup(3, 0.125f);
            Game_StepCgListByMode_C02736(gptr<void>(self), 0.125f); // exactly 0.25
            GA2T_CHECK(rd(list + 0x24) == fb(0.25f));
            setup(3, 0.2f);
            Game_StepCgListByMode_C02736(gptr<void>(self), -0.5f); // negative sum is kept
            GA2T_CHECK(rd(list + 0x24) == fb(0.2f + -0.5f));
            // other modes: Cg_SetTime only
            const int32_t others[] = {4, 5, 100, -1, static_cast<int32_t>(0x80000000u)};
            for (int32_t m : others)
            {
                setup(m, 0.5f);
                Game_StepCgListByMode_C02736(gptr<void>(self), 0.125f);
                GA2T_CHECK(rd(obj + 0x30) == fb(0.5f) && rd(list + 0x24) == fb(0.5f) && rd(list + 0x1c) == 3u);
            }
            // a null object in the slot: Cg_SetTime does nothing, the mode is still served
            setup(0, 0.5f);
            wr(table + 8, 0u);
            Game_StepCgListByMode_C02736(gptr<void>(self), 0.125f);
            GA2T_CHECK(rd(list + 0x24) == 0u && rd(list + 0x1c) == 2u);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT45LinkTests);
#endif
} // namespace tests
GA2_END_DISC_NS
