// Art-free synthetic tests for wave t42 (small game routines, Cg-driven updates, VU0 blends). Expected values are worked out from
// the instruction listings, not from the natives.
#include "w_t40_env.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t12.h"
#include "ga2/data_addr_wave_t42.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t40;

    namespace
    {
        void wrf(uint32_t addr, float v) { wr(addr, fbits(v)); }
        float rdf(uint32_t addr) { return bitsf(rd(addr)); }
        float lane(__m128 v, int i)
        {
            float f[4];
            std::memcpy(f, &v, 16);
            return f[i];
        }
    } // namespace

    int runWT42SmallTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;

        // C01373: returns 1 and records the JR at the entry
        f.enter(kAddr_Game_ReturnOne_C01373);
        GA2T_CHECK(Game_ReturnOne_C01373() == 1 && f.ctx->branch_pc == kAddr_Game_ReturnOne_C01373 && !f.ctx->in_delay_slot);
        f.enter(0u);
        GA2T_CHECK(Game_ReturnOne_C01373() == 1);

        // C03898: record index * 20 + 0x40
        {
            const uint32_t base = 0xc00000u;
            f.enter(kAddr_Game_StoreFiveFloats_C03898);
            Game_StoreFiveFloats_C03898(gptr<void>(base), 3, 1.5f, -2.0f, 3.25f, 0.0f, 100.0f);
            const uint32_t rec = base + 60u + 0x40u;
            GA2T_CHECK(fbits(rdf(rec)) == fbits(1.5f) && fbits(rdf(rec + 4)) == fbits(-2.0f));
            GA2T_CHECK(fbits(rdf(rec + 8)) == fbits(3.25f) && rd(rec + 0xc) == 0u && fbits(rdf(rec + 0x10)) == fbits(100.0f));
            GA2T_CHECK(f.ctx->branch_pc == kAddr_Game_StoreFiveFloats_C03898 + 0x34u);
            f.enter(0u);
            Game_StoreFiveFloats_C03898(gptr<void>(base + 0x1000u), -1, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f);
            GA2T_CHECK(fbits(rdf(base + 0x1000u - 20u + 0x40u)) == fbits(7.0f) && fbits(rdf(base + 0x1000u + 0x40u - 20u + 0x10u)) == fbits(11.0f));
        }

#if GA2_DISC_IS(EIGOU_1)
        // C01339: the first listed flag bit is taken
        {
            const uint32_t s = 0xc01000u;
            const struct
            {
                uint32_t mask;
                int32_t code;
            } list[] = {{0x40, 0x27},     {0x4000, 0x2a},   {0x8000, 0x2b},     {0x10000, 0x2c},    {0x20000, 0x2d},
                        {0x40000, 0x2e},  {0x80000, 0x2f},  {0x400000, 0x32},   {0x800000, 0x33},   {0x1000000, 0x34},
                        {0x2000000, 0x35}, {0x4000000, 0x36}};
            for (const auto &e : list)
            {
                wr(s, 0u);
                wr(s + 4, e.mask | 0x1u | 0x2000u);
                f.enter(kAddr_Game_TakeFlagCode_C01339);
                GA2T_CHECK(Game_TakeFlagCode_C01339(gptr<void>(s)) == e.code && rd(s + 4) == (0x1u | 0x2000u));
                GA2T_CHECK(f.ctx->branch_pc == kAddr_Game_TakeFlagCode_C01339 + 0x178u);
            }
            wr(s + 4, 0x4000000u | 0x40u | 0x4000u); // priority: lowest listed first
            GA2T_CHECK(Game_TakeFlagCode_C01339(gptr<void>(s)) == 0x27 && rd(s + 4) == (0x4000000u | 0x4000u));
            GA2T_CHECK(Game_TakeFlagCode_C01339(gptr<void>(s)) == 0x2a && rd(s + 4) == 0x4000000u);
            wr(s + 4, 0x1u | 0x2000u | 0x100000u | 0x20u); // no listed bit
            f.enter(kAddr_Game_TakeFlagCode_C01339);
            GA2T_CHECK(Game_TakeFlagCode_C01339(gptr<void>(s)) == -1 && rd(s + 4) == (0x1u | 0x2000u | 0x100000u | 0x20u));
            GA2T_CHECK(f.ctx->branch_pc == kAddr_Game_TakeFlagCode_C01339 + 0x180u);
            wr(s, 1u);
            wr(s + 4, 0x40u); // busy word: nothing taken
            GA2T_CHECK(Game_TakeFlagCode_C01339(gptr<void>(s)) == -1 && rd(s + 4) == 0x40u);
        }
#endif

        // C04096: the first entry whose string differs
        {
            const uint32_t s = 0xc02000u, entries = 0xc02100u;
            put(0xc02200u, "abc");
            put(0xc02210u, "abc");
            put(0xc02220u, "xyz");
            put(0xc02230u, "abc");
            wr(entries + 0, 11u);
            wr(entries + 4, 0xc02200u);
            wr(entries + 8, 22u);
            wr(entries + 12, 0xc02210u);
            wr(entries + 16, 33u);
            wr(entries + 20, 0xc02220u);
            wr(entries + 24, 44u);
            wr(entries + 28, 0xc02230u);
            wr(s + 4, entries);
            wr(s + 8, entries + 32);
            GA2T_CHECK(Game_FindFirstMismatchingEntry_C04096(gptr<void>(s), gptr<const char>(0xc02230u)) == 33);
            put(0xc02300u, "abd");
            GA2T_CHECK(Game_FindFirstMismatchingEntry_C04096(gptr<void>(s), gptr<const char>(0xc02300u)) == 11);
            wr(s + 8, entries + 16); // only the two equal entries
            GA2T_CHECK(Game_FindFirstMismatchingEntry_C04096(gptr<void>(s), gptr<const char>(0xc02230u)) == -1);
            wr(s + 8, entries); // empty
            GA2T_CHECK(Game_FindFirstMismatchingEntry_C04096(gptr<void>(s), gptr<const char>(0xc02230u)) == -1);
        }

        // C03772: LCG state = state * 0x5851f42d4c957f2d + 1; value = (state >> 32) & 0x7fffffff
        {
            const uint32_t s = 0xc03000u, range = 0xc03100u, out = 0xc03200u;
            auto next = [](uint64_t st) { return st * 0x5851f42d4c957f2dull + 1ull; };
            auto value = [](uint64_t st) { return static_cast<int32_t>((st >> 32) & 0x7fffffffu); };
            const uint64_t seed = 0x0123456789abcdefull;
            auto run = [&](int64_t mode, int32_t hi, int32_t lo) {
                wr(s + 0xa8, static_cast<uint32_t>(seed));
                wr(s + 0xac, static_cast<uint32_t>(seed >> 32));
                wr(range, static_cast<uint32_t>(lo)); // word +0: second bound
                wr(range + 4, static_cast<uint32_t>(hi));
                wr(out, 0xdeadu);
                return Game_NextRandomInRange_C03772(gptr<void>(s), 0x500000001ull, 0x600000002ull, mode, gptr<int32_t>(range), gptr<int32_t>(out));
            };
            auto state = [&]() { return (static_cast<uint64_t>(rd(s + 0xac)) << 32) | rd(s + 0xa8); };
            const uint64_t st1 = next(seed);
            GA2T_CHECK(run(0, 5, 9) == 0 && static_cast<int32_t>(rd(out)) == value(st1) && state() == st1);
            GA2T_CHECK(run(0x100000002ll, 5, 9) == 0 && static_cast<int32_t>(rd(out)) == value(st1) && state() == st1); // whole register
            GA2T_CHECK(run(2, 9, 5) == 0 && static_cast<int32_t>(rd(out)) == value(st1) % 5 + 5 && state() == st1);
            GA2T_CHECK(run(2, 5, 9) == 0 && static_cast<int32_t>(rd(out)) == value(st1) % 5 + 5 && state() == st1); // either order
            GA2T_CHECK(run(2, -7, 3) == 0 && static_cast<int32_t>(rd(out)) == value(st1) % 4 && state() == st1); // negative end counts as 0
            GA2T_CHECK(run(2, -7, -3) == 0 && rd(out) == 0u && state() == seed); // both 0: equal, no draw
            GA2T_CHECK(run(2, 12, 12) == 0 && rd(out) == 12u && state() == seed);
            GA2T_CHECK(run(2, 0x7fffffff, 0) == 0 && static_cast<int32_t>(rd(out)) == value(st1) && state() == st1); // full range
            GA2T_CHECK(run(2, 0, 0x7fffffff) == 0 && static_cast<int32_t>(rd(out)) == value(st1));
            GA2T_CHECK(run(2, 0x7fffffff, 1) == 0 && static_cast<int32_t>(rd(out)) == static_cast<int32_t>(static_cast<uint32_t>(value(st1) % 0x7fffffff) + 1u));
        }

        // C03854: vector reset, clamps and the first set bit
        {
            const uint32_t s = 0xc04000u;
            const uint32_t globalWord = kData_Word_C03854Source;
            wr(globalWord, 0x13572468u);
            wr(s + 0x7c, 0x0000000cu); // bits 2 and 3: first set is 2
            wr(s + 0x60, 77u);
            for (uint32_t i = 0; i < 0x20u; i += 4)
                wr(s + 0x50 + i, 0x11111111u);
            GA2T_CHECK(Game_ResetVecAndFindBit_C03854(gptr<void>(s)) == 0x13572468u);
            GA2T_CHECK(rd(s + 0x60) == 2u && rd(s + 0x88) == 0x13572468u);
            // vf0 = (0, 0, 0, 1) is stored first, so x = z = 0 stay; the word at vector + 0x10 is the word +0x60, so y = 20 * -2
            GA2T_CHECK(rd(s + 0x50) == 0u && fbits(rdf(s + 0x54)) == fbits(-40.0f) && rd(s + 0x58) == 0u && rdf(s + 0x5c) == 1.0f);
            wr(s + 0x7c, 0u); // no bit: the word +0x60 stays cleared
            wr(s + 0x60, 77u);
            Game_ResetVecAndFindBit_C03854(gptr<void>(s));
            GA2T_CHECK(rd(s + 0x60) == 0u && fbits(rdf(s + 0x54)) == fbits(0.0f));
            wr(s + 0x7c, 0x8u);
            Game_ResetVecAndFindBit_C03854(gptr<void>(s));
            GA2T_CHECK(rd(s + 0x60) == 3u && fbits(rdf(s + 0x54)) == fbits(-60.0f));
            wr(s + 0x7c, 0x1u);
            Game_ResetVecAndFindBit_C03854(gptr<void>(s));
            GA2T_CHECK(rd(s + 0x60) == 0u);
            wr(s + 0x7c, 0x80000000u); // bit 31 is outside 0..3
            Game_ResetVecAndFindBit_C03854(gptr<void>(s));
            GA2T_CHECK(rd(s + 0x60) == 0u);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // C06892
        {
            const uint32_t s = 0xc05000u;
            auto clear = [&]() {
                for (uint32_t o = 0x1b0; o < 0x240; o += 4)
                    wr(s + o, 0u);
                wr(s + 0x970, 0u);
                wr(s + 0x168, 0u);
                wr(s + 0x338, 0u);
                wrf(s + 0x204, 1.25f);
                wrf(s + 0x208, 2.5f);
                wrf(s + 0x210, 3.5f);
                wrf(s + 0x218, 4.5f);
                wrf(s + 0x228, 22.5f);
                wrf(s + 0x22c, 7.0f);
                wr(s + 0x214, 0x99u);
                wr(s + 0x21c, 0x98u);
                wr(s + 0x1c0, 0x77u);
            };
            auto check = [&](float v208, float v214, float v21c) {
                return fbits(rdf(s + 0x208)) == fbits(v208) && fbits(rdf(s + 0x20c)) == fbits(v208) && fbits(rdf(s + 0x214)) == fbits(v214) &&
                       fbits(rdf(s + 0x21c)) == fbits(v21c) && rd(s + 0x1c0) == 0u;
            };
            // range base != 1 (word +0x168 = 0)
            clear();
            Game_SelectSwingTargets_C06892(gptr<void>(s), 0.016f);
            GA2T_CHECK(check(1.25f, 3.5f, 4.5f));
            clear();
            wr(s + 0x168, 20u); // range base 10: the first form too
            Game_SelectSwingTargets_C06892(gptr<void>(s), 0.016f);
            GA2T_CHECK(check(1.25f, 3.5f, 4.5f));
            // range base 1 (word +0x168 in 1..5) by the word +0x970
            struct Case
            {
                int32_t mode;
                uint32_t word168;
                uint32_t word338;
                float v208, v214, v21c;
            };
            const Case cases[] = {
                {1, 1, 0, 2.5f, 22.5f, 7.0f},  {3, 1, 5, 2.5f, 22.5f, 7.0f},   {0, 1, 0, 2.5f, 3.5f, 4.5f},    {2, 3, 0, 2.5f, 22.5f, 7.0f},
                {2, 3, 1, 2.5f, 22.5f, 7.0f},  {2, 2, 0, 2.5f, 22.5f, 7.0f},   {2, 2, 1, 2.5f, 22.5f / 10.0f, 7.0f / 10.0f},
                {2, 4, 0, 2.5f, 22.5f, 7.0f},  {2, 4, 1, 2.5f * 10.0f, 22.5f, 7.0f},
                {-1, 1, 0, 2.5f, bitsf(0x99u), bitsf(0x98u)}, {4, 1, 0, 2.5f, bitsf(0x99u), bitsf(0x98u)},
                {9, 1, 1, 2.5f, bitsf(0x99u), bitsf(0x98u)},
            };
            for (const Case &c : cases)
            {
                clear();
                wr(s + 0x970, static_cast<uint32_t>(c.mode));
                wr(s + 0x168, c.word168);
                wr(s + 0x338, c.word338);
                Game_SelectSwingTargets_C06892(gptr<void>(s), 0.016f);
                GA2T_CHECK(check(c.v208, c.v214, c.v21c));
            }
        }
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT42SmallTests);

    int runWT42VecTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;
        const uint32_t kStackBase = GEnv::kStack;
        (void)kStackBase;

#if GA2_DISC_IS(EIGOU_1)
        // C01134
        {
            const uint32_t s = 0xc10000u, A = 0xc11000u, B = 0xc11100u, C = 0xc11200u, D = 0xc11300u, desc = 0xc11400u;
            auto setup = [&](uint32_t frame44, uint32_t start4c, uint32_t end48, uint32_t w50, uint32_t flagsA) {
                for (uint32_t o = 0; o < 0x60; o += 4)
                    wr(s + o, 0u);
                wr(s + 4, 0x1234u);
                wr(s + 0x18, A);
                wr(s + 0x1c, B);
                wr(s + 0x3c, C);
                wr(s + 0x40, D);
                wr(s + 0x44, frame44);
                wr(s + 0x4c, start4c);
                wr(s + 0x48, end48);
                wr(s + 0x50, w50);
                wr(desc + 0x14, 0u);
                for (uint32_t obj : {A, B})
                {
                    wr(obj + 8, 4u);
                    wr(obj + 0x28, desc);
                    wr(obj + 0x10, 0u);
                    wr(obj + 0x38, 0x5555u);
                    wr(obj + 0x3c, 0x6666u);
                }
                wr(A + 0x10, flagsA);
                wr(B + 0x10, 0u);
                wr(C + 8, 0u);
                wr(D + 8, 0u);
                wr(C + 0x10, 0u);
                wr(D + 0x10, 0u);
            };
            // -1: a visible A is hidden (bit 29 and bits 0..2 cleared)
            setup(0xffffffffu, 2u, 12u, 20u, 0x20000007u | 0x100u);
            GA2T_CHECK(Game_UpdateCgFadeState_C01134(gptr<void>(s)) == 1u);
            GA2T_CHECK(rd(A + 0x10) == 0x100u && rd(A + 0x38) == 0x5555u);
            // tail: B pair (0, 40 * (12 - 2)), bit 11 set; C visible (+0x4c > 0); D visible when 2 < 20 - 7
            GA2T_CHECK(rdf(B + 0x38) == 0.0f && rdf(B + 0x3c) == 400.0f && rd(B + 0x10) == 0x800u);
            GA2T_CHECK(rd(C + 0x10) == 0x20000000u && rd(D + 0x10) == 0x20000000u);
            setup(0xffffffffu, 0u, 3u, 7u, 0u); // hidden A stays; C hidden (0 > 0 false); D: 0 < 0 false
            Game_UpdateCgFadeState_C01134(gptr<void>(s));
            GA2T_CHECK(rd(A + 0x10) == 0u && rd(C + 0x10) == 0u && rd(D + 0x10) == 0u && rdf(B + 0x3c) == 120.0f);
            // hidden A, 3 frames in: pair (0, 120) and started (mode 1)
            setup(10u, 7u, 9u, 30u, 0u);
            GA2T_CHECK(Game_UpdateCgFadeState_C01134(gptr<void>(s)) == 1u);
            GA2T_CHECK(rdf(A + 0x38) == 0.0f && rdf(A + 0x3c) == 120.0f);
            GA2T_CHECK(rd(A + 0x10) == 0x20000f01u);
            GA2T_CHECK(rdf(B + 0x3c) == 80.0f && rd(C + 0x10) == 0x20000000u && rd(D + 0x10) == 0x20000000u);
            // hidden A, 13 frames in (not < 7): nothing for A
            setup(20u, 7u, 9u, 30u, 0u);
            Game_UpdateCgFadeState_C01134(gptr<void>(s));
            GA2T_CHECK(rd(A + 0x10) == 0u && rd(A + 0x38) == 0x5555u);
            // visible A, 3 frames in: only the pair (bit 11 set)
            setup(10u, 7u, 9u, 30u, 0x20000000u);
            Game_UpdateCgFadeState_C01134(gptr<void>(s));
            GA2T_CHECK(rdf(A + 0x3c) == 120.0f && rd(A + 0x10) == 0x20000800u);
            // visible A, 9 frames in: hidden
            setup(16u, 7u, 9u, 30u, 0x20000000u | 0x3u);
            Game_UpdateCgFadeState_C01134(gptr<void>(s));
            GA2T_CHECK(rd(A + 0x10) == 0u && rd(A + 0x38) == 0x5555u);
            // D shown by +0x4c < +0x50 - 7 (signed): 7 < 14 - 7 is false, 6 < 14 - 7 true
            setup(0xffffffffu, 7u, 9u, 14u, 0u);
            Game_UpdateCgFadeState_C01134(gptr<void>(s));
            GA2T_CHECK(rd(D + 0x10) == 0u && rd(C + 0x10) == 0x20000000u);
            setup(0xffffffffu, 6u, 9u, 14u, 0u);
            Game_UpdateCgFadeState_C01134(gptr<void>(s));
            GA2T_CHECK(rd(D + 0x10) == 0x20000000u);
        }
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        // C07287
        {
            const uint32_t s = 0xc20000u, obj = 0xc21000u, quad = 0xc22000u;
            for (uint32_t o = 0; o < 0x1000; o += 4)
                wr(s + o, 0u);
            for (uint32_t o = 0; o < 0x100; o += 4)
                wr(obj + o, 0u);
            for (uint32_t i = 0; i < 6; ++i)
            {
                wr(kData_RangeLow_2fa998 + 4 * i, 0u);
                wr(kData_RangeHigh_2fa9b0 + 4 * i, 80u); // scale 80 / 80 = 1
            }
            wr(s + 0x19c, 1u);       // slot k = 1
            wr(s + 0xf0 + 4, 3u);    // n = 2
            wr(s + 0x108 + 4, 1u);   // m = 1
            wr(s + 0x120 + 4, 4u);   // j = 4
            wr(s + 0x58, 0u);        // null object for the reference replace
            wr(s + 0xe68, obj);
            wr(s + 0xe6c, quad);
            const uint32_t n = 2, m = 1, j = 4;
            const uint32_t srcA = s + 144 * m + 288 * n + 0x490 + 24 * j;
            const uint32_t srcB = s + 144 * m + 288 * n + 0x4c0;
            for (uint32_t i = 0; i < 6; ++i)
            {
                wr(srcA + 4 * i, 100u + i);
                wr(srcB + 4 * i, 200u + i);
            }
            wr(s + 0x78 + 4 * n, 0x4242u);
            for (uint32_t i = 0; i < 4; ++i)
                wr(s + 0x90 + 16 * n + 4 * i, 0xaa00u + i);
            for (uint32_t i = 0; i < 16; ++i)
                wr(quad + 4 * i, 0x77u);
            f.enter(0u);
            Game_LoadAxisScalesForSlot_C07287(gptr<void>(s));
            for (uint32_t i = 0; i < 6; ++i)
            {
                GA2T_CHECK(fbits(rdf(obj + 0xc + 8 * i + 0x34)) == fbits(static_cast<float>(100u + i)));
                GA2T_CHECK(fbits(rdf(obj + 0xc + 8 * i + 0x30)) == fbits(static_cast<float>(200u + i)));
            }
            GA2T_CHECK(rd(obj + 0x9c) == 0u);
            GA2T_CHECK(rd(quad + 4) == 0x4242u && rd(quad + 0x20) == 0xaa00u && rd(quad + 0x2c) == 0xaa03u && rd(quad + 0x30) == 0x77u);
            wr(s + 0x78 + 4 * n, 0u); // no entry: the target object is left alone
            wr(quad + 4, 0x31u);
            Game_LoadAxisScalesForSlot_C07287(gptr<void>(s));
            GA2T_CHECK(rd(quad + 4) == 0x31u && rd(quad + 0x20) == 0xaa00u);
        }
#endif

        // C02035: row (word +0x4c modulo 5) plus random offsets
        {
            const uint32_t s = 0xc30000u, table = kData_Table_RandomRows_C02035;
            const uint32_t rngState = kData_RngState_7fd890;
            const uint32_t scaleAddr = kData_Float_RandomScale_C02035;
            for (uint32_t i = 0; i < 20; ++i)
                wrf(table + 4 * i, 1.0f + static_cast<float>(i) * 0.5f);
            wrf(scaleAddr, 4.0f);
            wr(s + 0x4c, 13u); // 13 % 5 = 3
            const uint32_t words[4] = {0x40000000u, 0x7ffffffeu, 0x00000010u, 0x20000000u};
            for (uint32_t i = 0; i < 0x300; i += 4)
                wr(rngState + i, 0u);
            wr(rngState, 0u);
            for (uint32_t i = 0; i < 4; ++i)
                wr(rngState + 4 * (2 + i), words[i]);
            const uint32_t ret = Game_RandomizeFloatRow_C02035(gptr<void>(s));
            const float div = bitsf(0x4effffffu);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const float r = static_cast<float>(static_cast<int32_t>(words[i] >> 1));
                float v = 1.0f + static_cast<float>(12 + i) * 0.5f;
                v = v + (r / div) * 4.0f;
                v = v - 4.0f * 0.5f;
                GA2T_CHECK(fbits(rdf(s + 0xd0 + 4 * i)) == fbits(v));
            }
            const float last = static_cast<float>(static_cast<int32_t>(words[3] >> 1)) / div + 0.5f;
            GA2T_CHECK(fbits(rdf(s + 0xf4)) == fbits(last) && ret == (words[3] >> 1));
            wr(s + 0x4c, 0x100000005ull & 0xffffffffu); // low word 5: modulo 5 = 0
            wr(rngState, 0u);
            Game_RandomizeFloatRow_C02035(gptr<void>(s));
            const float r0 = static_cast<float>(static_cast<int32_t>(words[0] >> 1));
            GA2T_CHECK(fbits(rdf(s + 0xd0)) == fbits((1.0f + (r0 / div) * 4.0f) - 4.0f * 0.5f));
        }

        // C02748: blend by t
        {
            const uint32_t s = 0xc40000u, manager = 0xc41000u, object = 0xc42000u;
            const uint32_t managerPtr = kData_Ptr_Manager_C02748;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const uint32_t indexOff = 0x544u, vecOff = 0x180u, floatA = 0xae0u;
#elif GA2_DISC_IS(EIGOU_1)
            const uint32_t indexOff = 0x5fcu, vecOff = 0x190u, floatA = 0xdb0u;
#else
            const uint32_t indexOff = 0x554u, vecOff = 0x190u, floatA = 0xcb0u;
#endif
            const uint32_t tableOff = (GA2_DISC == 0 || GA2_DISC == 2) ? 0x174u : 0x178u;
            const float setWordValue = 1.0f;
            (void)setWordValue;
            auto run = [&](float t) {
                for (uint32_t o = 0; o < 0x200; o += 4)
                    wr(s + o, 0u);
                for (uint32_t o = 0; o < 0x1000; o += 4)
                    wr(object + o, 0u);
                wr(managerPtr, manager);
                wr(manager + indexOff, 2u);
                wr(manager + tableOff + 8, object);
                wrf(object + floatA, 3.0f);
                wrf(object + floatA + 4, 5.0f);
                const float vecObj[4] = {10.0f, 20.0f, 30.0f, 40.0f};
                for (int i = 0; i < 4; ++i)
                    wrf(object + vecOff + 4 * i, vecObj[i]);
                wrf(s + 0x1b0, 6.0f);
                wrf(s + 0x1b4, 9.0f);
                wrf(s + 0x1b8, t);
                const float p[4] = {1.0f, 2.0f, 4.0f, 8.0f}, r[4] = {100.0f, 200.0f, 300.0f, 400.0f};
                for (int i = 0; i < 4; ++i)
                {
                    wrf(s + 0x190 + 4 * i, p[i]);
                    wrf(s + 0x180 + 4 * i, r[i]);
                }
                f.enter(0u);
                const uint64_t upper25 = f.upper(25u);
                Game_BlendCgPositions_C02748(gptr<void>(s));
                const float omt = 1.0f - t;
                GA2T_CHECK(fbits(rdf(s + 0x150)) == fbits(omt * 3.0f + t * 0.0f));
                GA2T_CHECK(fbits(rdf(s + 0x154)) == fbits(omt * 5.0f + t * 0.0f));
                GA2T_CHECK(fbits(rdf(s + 0x15c)) == fbits(omt * 6.0f + t * 9.0f));
                // +0x1a0: (p - 0) * t added to the zero vector (x, y, z; w stays 0; +0x1a4 was overwritten by the vector store)
                for (int i = 0; i < 3; ++i)
                    GA2T_CHECK(fbits(rdf(s + 0x1a0 + 4 * i)) == fbits(0.0f + (p[i] - 0.0f) * t));
                GA2T_CHECK(rd(s + 0x1ac) == 0u);
                // +0x160: r + ((p + v) - r) * t
                for (int i = 0; i < 3; ++i)
                    GA2T_CHECK(fbits(rdf(s + 0x160 + 4 * i)) == fbits(r[i] + ((p[i] + vecObj[i]) - r[i]) * t));
                GA2T_CHECK(fbits(rdf(s + 0x16c)) == fbits(r[3]));
                GA2T_CHECK(lane(f.ctx->vu0_vf[4], 0) == rdf(s + 0x160) && lane(f.ctx->vu0_vf[6], 0) == t);
                GA2T_CHECK(f.reg(25u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(fbits(t)))) && f.upper(25u) == upper25);
            };
            run(0.25f);
            GA2T_CHECK(rd(manager + 0x44c) == 0u && rd(manager + 0x454) == 0u && rd(manager + 0x4f4) == 0u); // t < 1: no call
            run(1.0f);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(rd(manager + 0x454) == 1u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(rd(manager + 0x4f4) == 1u);
#else
            GA2T_CHECK(rd(manager + 0x44c) == 1u);
#endif
            run(1.5f);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT42VecTests);
} // namespace tests
GA2_END_DISC_NS
