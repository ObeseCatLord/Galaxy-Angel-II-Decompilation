// Art-free tests of the wave t75 small natives (compiled once per disc): C06898, C06925 (zettai / mugen-2), C03620, C01847, C01951
// (mugen-1 / eigou-1 / eigou-2) and C04158 (src/game/w_t75_small.cpp). Expected values are worked out from the instruction
// listings (dossiers), not from the sources under test; the per-disc numbers below are the listings' offsets.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t75.h"
#include "test_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CtxGuard75s
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard75s()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        [[maybe_unused]] float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        constexpr uint32_t kSelf = 0x00800000u;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06898
    int runW75InitSlotState()
    {
        CtxGuard75s guard;
        const int before = counters().failures;
        // the range base of the word +0x168 (Game_RangeBaseOfWord168): 0 -> 0, 1..5 -> 1, 10..49 -> 10, 50 -> 50, 51..56 -> 51 (0x33),
        // 60..69 -> 60, 70..79 -> 70, anything else -> -1. Clear +0x994 for 1 or 0x33; set bit 0 of +0x3c unless 10 with +0x6b8 zero.
        struct Case
        {
            uint32_t word168, word6b8;
            bool clears994, setsBit;
        };
        const Case cases[] = {
            {0u, 0u, false, true},          {1u, 0u, true, true},          {3u, 5u, true, true},          {5u, 0u, true, true},
            {6u, 0u, false, true},          {9u, 0u, false, true},         {10u, 0u, false, false},       {10u, 1u, false, true},
            {10u, 0x80000000u, false, true}, {49u, 0u, false, false},      {49u, 7u, false, true},        {50u, 0u, false, true},
            {51u, 0u, true, true},          {56u, 0u, true, true},         {57u, 0u, false, true},        {60u, 0u, false, true},
            {70u, 0u, false, true},         {79u, 0u, false, true},        {80u, 0u, false, true},        {0xFFFFFFFFu, 0u, false, true},
            {0x80000001u, 0u, false, true}, {0x100u, 0u, false, true},
        };
        for (const Case &c : cases)
        {
            installArena();
            beginCtx();
            W32(kSelf + 0x168, c.word168);
            W32(kSelf + 0x6B8, c.word6b8);
            W32(kSelf + 0x2F4, 0x11u);
            W32(kSelf + 0x1A8, 0x22u);
            W32(kSelf + 0x364, 0x33u);
            W32(kSelf + 0x1D0, 0x44u);
            W32(kSelf + 0x2F8, 0x55u);
            W32(kSelf + 0x2FC, 0x66u);
            W32(kSelf + 0x994, 0x77u);
            W32(kSelf + 0x3C, 0x80000002u);
            Game_InitSlotState_C06898(gptr<void>(kSelf));
            GA2T_CHECK(R32(kSelf + 0x2F4) == 9u && R32(kSelf + 0x1A8) == 0u && R32(kSelf + 0x364) == 0u);
            GA2T_CHECK(R32(kSelf + 0x1D0) == 0u && R32(kSelf + 0x2F8) == 0u && R32(kSelf + 0x2FC) == kSelf);
            GA2T_CHECK(R32(kSelf + 0x994) == (c.clears994 ? 0u : 0x77u));
            GA2T_CHECK(R32(kSelf + 0x3C) == (c.setsBit ? 0x80000003u : 0x80000002u));
            GA2T_CHECK(R32(kSelf + 0x168) == c.word168 && R32(kSelf + 0x6B8) == c.word6b8);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75InitSlotState);

    // ------------------------------------------------------------------------------------------------ C06925
    int runW75FilterInRange10()
    {
        CtxGuard75s guard;
        const int before = counters().failures;
        // the callee's distance filter (Game_FilterProjectedItems_C02338): the camera is the word +8 of the owner (+0x14 of the
        // object the filter works on = self + 0x650) plus 0xc0, the point is at kPoint; with the point farther than the radius all
        // `count` item words are cleared. Camera (0, 0, 0), point (4, 0, 0): distance 4.
        constexpr uint32_t kOwner = 0x00910000u, kGame = 0x00900000u, kItems = 0x00a00000u, kBounds = 0x00a02000u, kPoint = 0x00a03000u;
        auto base = [&](uint32_t word168) {
            installArena();
            beginCtx();
            W32(kSelf + 0x168, word168);
            W32(kSelf + 0x650 + 0x14, kOwner);
            W32(kOwner + 8, kGame);
            for (uint32_t i = 0; i < 4; ++i)
                W32(kItems + 4 * i, 0xAAAA0000u + i);
            WF(kPoint, 4.0f);
        };
        auto run = [&](float radius, int32_t count) {
            Game_FilterProjectedItemsInRange10_C06925(radius, gptr<void>(kSelf), gptr<uint32_t>(kItems), count, gptr<float>(kBounds),
                                                      gptr<float>(kPoint));
        };
        // range base 10 (the words 10 and 49): the callee clears count item words
        for (uint32_t w : {10u, 25u, 49u})
        {
            base(w);
            run(1.0f, 2);
            GA2T_CHECK(R32(kItems) == 0u && R32(kItems + 4) == 0u && R32(kItems + 8) == 0xAAAA0002u && R32(kItems + 12) == 0xAAAA0003u);
            base(w);
            run(3.9f, 3);
            GA2T_CHECK(R32(kItems) == 0u && R32(kItems + 4) == 0u && R32(kItems + 8) == 0u && R32(kItems + 12) == 0xAAAA0003u);
        }
        // other range bases (0, 1, 50, 51, 60, 70, none): the callee is not called
        for (uint32_t w : {0u, 1u, 5u, 9u, 50u, 51u, 60u, 70u, 80u, 0xFFFFFFFFu})
        {
            base(w);
            run(1.0f, 2);
            GA2T_CHECK(R32(kItems) == 0xAAAA0000u && R32(kItems + 4) == 0xAAAA0001u && R32(kItems + 8) == 0xAAAA0002u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75FilterInRange10);
#endif

    // ------------------------------------------------------------------------------------------------ C03620
    int runW75SelectIndexByKey()
    {
        CtxGuard75s guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 0x9C, kIdx = 0x98, kArr = 0x65A, kF0 = 0x674, kF1 = 0x668, kF2 = 0x66C, kF3 = 0x670;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kCount = 0xA0, kIdx = 0x9C, kArr = 0x65E, kF0 = 0x678, kF1 = 0x66C, kF2 = 0x670, kF3 = 0x674;
#else
        constexpr uint32_t kCount = 0xC8, kIdx = 0xC4, kArr = 0x686, kF0 = 0x6A0, kF1 = 0x694, kF2 = 0x698, kF3 = 0x69C;
#endif
        auto base = [&](int32_t count, std::initializer_list<int16_t> entries) {
            installArena();
            beginCtx();
            W32(kSelf + kCount, static_cast<uint32_t>(count));
            W32(kSelf + kIdx, 0x1234u);
            uint32_t at = kSelf + kArr;
            for (int16_t e : entries)
            {
                W16(at, static_cast<uint16_t>(e));
                at += 2;
            }
            for (uint32_t off : {kF0, kF1, kF2, kF3})
                W32(kSelf + off, 0xDEADBEEFu);
        };
        auto untouched = [&]() {
            return R32(kSelf + kIdx) == 0x1234u && R32(kSelf + kF0) == 0xDEADBEEFu && R32(kSelf + kF1) == 0xDEADBEEFu &&
                   R32(kSelf + kF2) == 0xDEADBEEFu && R32(kSelf + kF3) == 0xDEADBEEFu;
        };
        // the float ((2 i - count) * 16 + 0x99) in the three words, the word 0x3e2aaaaa in kF0
        auto found = [&](int32_t i, int32_t count) {
            const float f = static_cast<float>((2 * i - count) * 16 + 0x99);
            return R32(kSelf + kIdx) == static_cast<uint32_t>(i) && R32(kSelf + kF0) == 0x3E2AAAAAu && R32(kSelf + kF1) == bitsOf(f) &&
                   R32(kSelf + kF2) == bitsOf(f) && R32(kSelf + kF3) == bitsOf(f);
        };
        const int64_t keyHigh = 0x100000000ll;
        // the key must be below the count and equal an entry: the index of the entry
        base(5, {3, 1, 4, 0, 2});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 4);
        GA2T_CHECK(found(2, 5) && R32(kSelf + kF1) == bitsOf(137.0f)); // (4 - 5) * 16 + 153
        base(5, {3, 1, 4, 0, 2});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 3); // the first entry: (0 - 5) * 16 + 153 = 73
        GA2T_CHECK(found(0, 5) && R32(kSelf + kF1) == bitsOf(73.0f));
        base(5, {3, 1, 4, 0, 2});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 2); // the last one: (8 - 5) * 16 + 153 = 201
        GA2T_CHECK(found(4, 5) && R32(kSelf + kF1) == bitsOf(201.0f));
        base(5, {3, 1, 4, 0, 2});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 0); // (6 - 5) * 16 + 153 = 169
        GA2T_CHECK(found(3, 5) && R32(kSelf + kF1) == bitsOf(169.0f));
        // the first of equal entries: (2 - 5) * 16 + 153 = 105
        base(5, {3, 1, 1, 1, 2});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 1);
        GA2T_CHECK(found(1, 5) && R32(kSelf + kF1) == bitsOf(105.0f));
        // one entry; key 0 and a zero entry
        base(1, {0});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 0);
        GA2T_CHECK(found(0, 1) && R32(kSelf + kF1) == bitsOf(137.0f)); // (0 - 1) * 16 + 153
        // six entries: i = 5, count 6 gives (10 - 6) * 16 + 153 = 217
        base(6, {1, 2, 3, 4, 5, 0});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 0);
        GA2T_CHECK(found(5, 6) && R32(kSelf + kF1) == bitsOf(217.0f));
        // no entry equals the key: nothing is written
        base(5, {1, 1, 1, 1, 1});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 4);
        GA2T_CHECK(untouched());
        // an entry beyond the count is not looked at (the sixth halfword holds the key but count is 5)
        base(5, {1, 1, 1, 1, 1, 4});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 4);
        GA2T_CHECK(untouched());
        // a key not below the count: nothing, though an entry matches (key 5 with count 5)
        base(5, {5, 0, 0, 0, 0});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 5);
        GA2T_CHECK(untouched());
        // a negative key: nothing, though a negative entry equals it
        base(5, {-1, 0, 0, 0, 0});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), -1);
        GA2T_CHECK(untouched());
        base(5, {-0x8000, 0, 0, 0, 0});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), -0x8000);
        GA2T_CHECK(untouched());
        // the key is a 64 bit register: bit 32 set makes it large (not below the count) although its low word matches
        base(5, {3, 1, 4, 0, 2});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), keyHigh | 4);
        GA2T_CHECK(untouched());
        // and 0xffffffff in the low word is positive as a 64 bit value (not below the count), not -1
        base(5, {-1, 1, 1, 1, 1});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 0xFFFFFFFFll);
        GA2T_CHECK(untouched());
        base(5, {-1, 1, 1, 1, 1});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), static_cast<int64_t>(0x8000000000000000ull));
        GA2T_CHECK(untouched());
        // an entry holding a negative halfword is sign-extended: it never equals a non-negative key
        base(5, {-3, 1, 1, 1, 1});
        Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 0xFFFD);
        GA2T_CHECK(untouched());
        // count zero or negative: nothing
        for (int32_t c : {0, -1, static_cast<int32_t>(0x80000000u)})
        {
            base(c, {0, 1, 2, 3, 4});
            Game_SelectIndexByKey_C03620(gptr<void>(kSelf), 0);
            GA2T_CHECK(untouched());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75SelectIndexByKey);

    // ------------------------------------------------------------------------------------------------ C01847
    int runW75RandomFloatInRecord()
    {
        CtxGuard75s guard;
        const int before = counters().failures;
        constexpr uint32_t kGroups = 0x00a00000u, kRec0 = 0x00a10000u, kRec1 = 0x00a20000u, kRec2 = 0x00a30000u;
        auto base = [&](uint32_t word) {
            installArena();
            beginCtx();
            W32(kData_RecordPtr_C01847, kGroups);
            W32(kGroups + 0x04, kRec0);
            W32(kGroups + 0x14, kRec1);
            W32(kGroups + 0x24, kRec2);
            W32(kData_RandomIndex, 0xFFFFFFFFu); // the next word is state word 0
            W32(kData_RandomState, word);
        };
        auto put = [&](uint32_t rec, int32_t idx, float a, float b) {
            const uint32_t at = rec + static_cast<uint32_t>(idx) * 0x38u;
            WF(at + 0x10, a);
            WF(at + 0x14, b);
        };
        // (float)(word >> 1) / 2147483520.0f, then record float +0x10 + record float +0x14 * that
        auto expect = [&](uint32_t word, float a, float b) {
            const float r = static_cast<float>(static_cast<int32_t>(word >> 1)) / 2147483520.0f;
            return a + b * r;
        };
        struct Case
        {
            int32_t group, index;
            uint32_t rec;
            uint32_t word;
            float a, b;
        };
        const Case cases[] = {
            {0, 0, kRec0, 0x80000000u, 1.5f, 4.0f},     {0, 0, kRec0, 0x40000000u, 1.5f, 4.0f}, {1, 5, kRec1, 0x12345678u, -2.0f, 100.0f},
            {2, 3, kRec2, 0xFFFFFFFFu, 0.25f, -8.0f},   {1, 0, kRec1, 0u, 7.0f, 3.0f},          {2, 1, kRec2, 0xFFFFFFFEu, 0.0f, 1.0f},
            {0, 9, kRec0, 0xC0000000u, 10.0f, 0.5f},
        };
        for (const Case &c : cases)
        {
            base(c.word);
            put(c.rec, c.index, c.a, c.b);
            put(c.rec, c.index + 1, 9.0f, 9.0f); // neighbours with other values
            put(c.rec, c.index - 1, 5.0f, 5.0f);
            const float got = Game_RandomFloatInRecord_C01847(c.group, c.index);
            GA2T_CHECK(bitsOf(got) == bitsOf(expect(c.word, c.a, c.b)));
            GA2T_CHECK(R32(kData_RandomIndex) == 0u); // the generator advanced once
        }
        // a negative index reaches the record below the group's first one
        base(0x40000000u);
        put(kRec1, -1, 3.0f, 6.0f);
        GA2T_CHECK(bitsOf(Game_RandomFloatInRecord_C01847(1, -1)) == bitsOf(expect(0x40000000u, 3.0f, 6.0f)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75RandomFloatInRecord);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C01951
    int runW75ClampedRatio()
    {
        CtxGuard75s guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlot = 0x360, kState = 0x14, kFloat = 0x7C0;
#else
        constexpr uint32_t kSlot = 0x340, kState = 0xA, kFloat = 0x6E0;
#endif
        constexpr uint32_t kSlotObj = 0x00910000u;
        // the state word +0x170 is 7: Game_GetFloatByState16C of the slot object (its word +0x16c is kState: the float at kFloat)
        auto base = [&](uint32_t state, float value) {
            installArena();
            beginCtx();
            W32(kSelf + 0x170, state);
            W32(kSelf + kSlot, kSlotObj);
            W32(kSlotObj + 0x16C, kState);
            WF(kSlotObj + kFloat, value);
        };
        const float one = 1.0f;
        for (uint32_t state : {0u, 6u, 8u, 0x10u, 0xFFFFFFFFu})
        {
            base(state, 500.0f);
            GA2T_CHECK(bitsOf(Game_ClampedRatioOfSlot_C01951(gptr<void>(kSelf))) == bitsOf(one));
        }
        // the ratio value / 224 above 1.0 is returned, 1.0 otherwise (also when it is exactly 1.0 or negative)
        for (float v : {448.0f, 225.0f, 1000.0f, 224.5f, 1.0e9f})
        {
            base(7u, v);
            GA2T_CHECK(bitsOf(Game_ClampedRatioOfSlot_C01951(gptr<void>(kSelf))) == bitsOf(v / 224.0f));
        }
        for (float v : {224.0f, 223.0f, 100.0f, 0.0f, -500.0f, 1.0f})
        {
            base(7u, v);
            GA2T_CHECK(bitsOf(Game_ClampedRatioOfSlot_C01951(gptr<void>(kSelf))) == bitsOf(one));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75ClampedRatio);
#endif

    // ------------------------------------------------------------------------------------------------ C04158
    int runW75RmbPhaseUpdate()
    {
        CtxGuard75s guard;
        const int before = counters().failures;
        constexpr uint32_t kMgr = 0x00940000u, kObj0 = 0x00950000u, kObj1 = 0x00951000u, kObj2 = 0x00952000u, kDesc = 0x00953000u,
                           kRefObj = 0x00954000u;
        // the manager word +0x48, the objects at +0x4c + 4 * (word +0xbc): kind 4 objects with a description whose halfword +0xe is
        // 600 (duration 600 * 0.016666668 = 10.0 seconds); Cg_SetTime(t) stores t at +0x30 (limited to 0 .. duration) and sets bit 11.
        // The record of Game_UpdateSlotReferences_C04153 for the index 2 is at self + 4 + 28 * 2: its word +0x68 (self + 0xa4) names
        // kRefObj, whose bit 30 that function clears (the flag is 0 for the word +0xb8 = 0).
        auto base = [&](int32_t idx, float t, float trigger, float limit, uint32_t c0) {
            installArena();
            beginCtx();
            W32(kSelf + 0xC0, c0);
            WF(kSelf + 0xC8, t);
            WF(kSelf + 0xCC, trigger);
            WF(kSelf + 0xD0, limit);
            W32(kSelf + 0xBC, static_cast<uint32_t>(idx));
            W32(kSelf + 0x48, kMgr);
            W32(kSelf + 0x4C, kObj0);
            W32(kSelf + 0x50, kObj1);
            W32(kSelf + 0x54, kObj2);
            for (uint32_t o : {kObj0, kObj1, kObj2})
            {
                W32(o + 8, 4u);
                W32(o + 0x10, 0x00000001u);
                W32(o + 0x28, kDesc);
                W32(o + 0x30, 0xCAFEF00Du);
            }
            W16(kDesc + 0xE, 600);
            W32(kSelf + 4 + 28 * 2 + 0x68, kRefObj);
            W32(kRefObj + 0x10, 0x40000000u);
            W32(kSelf + 0xB8, 0u);
            W32(kSelf + 0xC4, 0u);
        };
        auto run = [&](float dt) { AdvMode_CRmbPhase_vfn_2(gptr<void>(kSelf), dt); };
        auto timeOf = [&](uint32_t o) { return R32(o + 0x30); };
        auto refCleared = [&]() { return R32(kRefObj + 0x10) == 0u; };
        // word +0xc0 zero: nothing (not even a 64 bit view of the word: the word is tested as a 32 bit value)
        base(2, 1.0f, 100.0f, 5.0f, 0u);
        run(0.5f);
        GA2T_CHECK(R32(kSelf + 0xC8) == bitsOf(1.0f) && timeOf(kObj2) == 0xCAFEF00Du && !refCleared());
        // the time advances (1.0 + 0.5), stays below the trigger and the limit: Cg_SetTime of the object idx
        base(2, 1.0f, 100.0f, 5.0f, 1u);
        run(0.5f);
        GA2T_CHECK(R32(kSelf + 0xC8) == bitsOf(1.5f) && timeOf(kObj2) == bitsOf(1.5f) && R32(kObj2 + 0x10) == 0x801u);
        GA2T_CHECK(timeOf(kObj0) == 0xCAFEF00Du && timeOf(kObj1) == 0xCAFEF00Du && !refCleared());
        // another index; the word is any non-zero value
        base(0, 1.0f, 100.0f, 5.0f, 0x80000000u);
        run(0.5f);
        GA2T_CHECK(timeOf(kObj0) == bitsOf(1.5f) && timeOf(kObj2) == 0xCAFEF00Du && R32(kObj0 + 0x10) == 0x801u);
        base(1, 1.0f, 100.0f, 5.0f, 0x100u);
        run(0.25f);
        GA2T_CHECK(timeOf(kObj1) == bitsOf(1.25f) && timeOf(kObj0) == 0xCAFEF00Du);
        // the sum above the limit: the limit is stored and used
        base(2, 4.75f, 100.0f, 5.0f, 1u);
        run(0.5f);
        GA2T_CHECK(R32(kSelf + 0xC8) == bitsOf(5.0f) && timeOf(kObj2) == bitsOf(5.0f));
        // the sum equal to the limit stays; a limit above the duration (10.0) is cut by Cg_SetTime only for the object
        base(2, 4.5f, 100.0f, 5.0f, 1u);
        run(0.5f);
        GA2T_CHECK(R32(kSelf + 0xC8) == bitsOf(5.0f) && timeOf(kObj2) == bitsOf(5.0f));
        base(2, 11.0f, 100.0f, 50.0f, 1u);
        run(1.0f);
        GA2T_CHECK(R32(kSelf + 0xC8) == bitsOf(12.0f) && timeOf(kObj2) == bitsOf(600.0f * fromBits(0x3C888888u)));
        // a negative step: the time goes down, no trigger
        base(2, 3.0f, 2.0f, 5.0f, 1u);
        run(-1.0f);
        GA2T_CHECK(R32(kSelf + 0xC8) == bitsOf(2.0f) && timeOf(kObj2) == bitsOf(2.0f) && !refCleared());
        // crossing the trigger +0xcc (old below it, new at or above it): Game_UpdateSlotReferences_C04153 runs first
        base(2, 1.0f, 1.2f, 5.0f, 1u);
        run(0.5f);
        GA2T_CHECK(refCleared() && timeOf(kObj2) == bitsOf(1.5f));
        base(2, 1.0f, 1.5f, 5.0f, 1u); // new == trigger: c.le.s holds
        run(0.5f);
        GA2T_CHECK(refCleared() && timeOf(kObj2) == bitsOf(1.5f));
        base(2, 1.0f, 1.6f, 5.0f, 1u); // new below the trigger
        run(0.5f);
        GA2T_CHECK(!refCleared() && timeOf(kObj2) == bitsOf(1.5f));
        base(2, 1.5f, 1.5f, 5.0f, 1u); // old == trigger: not below it
        run(0.5f);
        GA2T_CHECK(!refCleared() && timeOf(kObj2) == bitsOf(2.0f));
        base(2, 2.0f, 1.5f, 5.0f, 1u); // old above the trigger
        run(0.5f);
        GA2T_CHECK(!refCleared() && timeOf(kObj2) == bitsOf(2.5f));
        // the limit caps the new time below the trigger: no crossing; the cap equal to the trigger: crossing
        base(2, 1.0f, 3.0f, 2.0f, 1u);
        run(5.0f);
        GA2T_CHECK(!refCleared() && R32(kSelf + 0xC8) == bitsOf(2.0f));
        base(2, 1.0f, 2.0f, 2.0f, 1u);
        run(5.0f);
        GA2T_CHECK(refCleared() && R32(kSelf + 0xC8) == bitsOf(2.0f) && timeOf(kObj2) == bitsOf(2.0f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75RmbPhaseUpdate);
} // namespace tests
GA2_END_DISC_NS
