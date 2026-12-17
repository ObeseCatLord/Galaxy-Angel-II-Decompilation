// Art-free tests of the wave t56 natives, part 1 (compiled once per disc): the slot percentage reducers (C02814, C07306), the
// mugen-1 / eigou-2 relink (C07311), the VU0 flag setter (C03080) and the zettai / mugen-2 span test and blend (C06756, C06816).
// Expected values are worked out from the instruction listings (dossiers), not from the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t56.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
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
        // restores the machine context the suites that ran before this one left installed (a leftover context makes later suites'
        // natives spin without a runtime)
        struct CtxGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        [[maybe_unused]] float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u, kHolder = 0x00900000u;
        constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kSlotC = 0x00912000u;

        // self -> inner -> block: the bytes 0 and 1 (Common_GetIndexedByte2 and the eigou-1 copy) are at block + 2 and + 3
        void seedStream(int8_t b0, int8_t b1)
        {
            W32(kSelf, kInner);
            W32(kInner + 8, kBlock);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W8(kBlock + 3, static_cast<uint8_t>(b1));
            W32(kData_GameHolder_t56, kHolder);
        }
    }

#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02814 / C07306
    int runW56Reduce()
    {
        CtxGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdxWord = 0x5FC, kAlive = 0x3EC, kCap = 0x208;
        auto run = [&]() { return Game_ReduceSlotWordByPercent_C02814(gptr<void>(kSelf)); };
#else
        constexpr uint32_t kIdxWord = 0x554, kAlive = 0x3BC, kCap = 0x204;
        auto run = [&]() { return Game_ReduceSlotWordByPercent_C07306(gptr<void>(kSelf)); };
#endif
        // slots 2 (A), 3 and 4 of the table at holder + 0x178; the holder word kIdxWord is 4 (slot C)
        auto base = [&](int8_t b0, int8_t b1, int32_t a, int32_t cap) {
            installArena();
            beginCtx();
            seedStream(b0, b1);
            W32(kHolder + kIdxWord, 4u);
            W32(kHolder + 0x178 + 4 * 2, kSlotA);
            W32(kHolder + 0x178 + 4 * 3, kSlotB);
            W32(kHolder + 0x178 + 4 * 4, kSlotC);
            for (uint32_t s : {kSlotA, kSlotB, kSlotC})
            {
                W32(s + kAlive, 1u);
                W32(s + kCap, static_cast<uint32_t>(cap));
                W32(s + 0x200, static_cast<uint32_t>(a));
            }
        };
        // the listing: product = low 32 bits of a * pct (mult), quotient = signed div by 100 (div1), reduced = a - quotient (subu),
        // negative -> 0 (slti/movn), cap = min(cap, reduced) (slt/movz)
        auto expectReduced = [](int32_t a, int32_t pct) {
            const int64_t wide = static_cast<int64_t>(a) * pct;
            const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(wide & 0xFFFFFFFF));
            const int32_t q = product / 100;
            const int32_t r = static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(q));
            return r < 0 ? 0 : r;
        };
        const int32_t avals[] = {1000, 1, 0, -50, 99, 0x7FFFFFFF, static_cast<int32_t>(0x80000000u), 123456789, -1, 100};
        const int8_t pcts[] = {0, 10, 50, 100, 33, -10, 127, -128, 1, 99, -1};
        const int32_t caps[] = {1, 500, 5000, 0x7FFFFFFF};
        for (int32_t a : avals)
            for (int8_t pct : pcts)
                for (int32_t cap : caps)
                {
                    base(2, pct, a, cap);
                    GA2T_CHECK(run() == 0u);
                    const int32_t red = expectReduced(a, pct);
                    GA2T_CHECK(R32(kSlotA + 0x200) == static_cast<uint32_t>(red));
                    GA2T_CHECK(R32(kSlotA + kCap) == static_cast<uint32_t>(cap < red ? cap : red));
                    // the other slots are untouched
                    GA2T_CHECK(R32(kSlotB + 0x200) == static_cast<uint32_t>(a) && R32(kSlotC + 0x200) == static_cast<uint32_t>(a));
                    GA2T_CHECK(R32(kSlotB + kCap) == static_cast<uint32_t>(cap) && R32(kSlotC + kCap) == static_cast<uint32_t>(cap));
                }
        // byte 0 negative: the slot of the holder word (4 = slot C), when that word is positive
        base(-1, 50, 1000, 5000);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x200) == 500u && R32(kSlotC + kCap) == 500u && R32(kSlotA + 0x200) == 1000u);
        base(-1, 50, 1000, 5000);
        W32(kHolder + kIdxWord, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x200) == 1000u && R32(kSlotA + 0x200) == 1000u && R32(kSlotC + kCap) == 5000u);
        base(-1, 50, 1000, 5000);
        W32(kHolder + kIdxWord, 0xFFFFFFFDu);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x200) == 1000u && R32(kSlotC + kCap) == 5000u);
        base(-128, 50, 1000, 5000);
        W32(kHolder + kIdxWord, 3u);
        GA2T_CHECK(run() == 0u && R32(kSlotB + 0x200) == 500u && R32(kSlotC + 0x200) == 1000u);
        // slot missing / words that stop it
        base(2, 50, 1000, 5000);
        W32(kHolder + 0x178 + 4 * 2, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x200) == 1000u && R32(kSlotB + 0x200) == 1000u && R32(kSlotC + 0x200) == 1000u);
        base(2, 50, 1000, 5000);
        W32(kSlotA + kAlive, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x200) == 1000u && R32(kSlotA + kCap) == 5000u);
        base(2, 50, 1000, 5000);
        W32(kSlotA + kAlive, 0x80000000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x200) == 500u);
        base(2, 50, 1000, 0);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x200) == 1000u && R32(kSlotA + kCap) == 0u);
        base(2, 50, 1000, -7);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x200) == 1000u && R32(kSlotA + kCap) == 0xFFFFFFF9u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56Reduce);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C07311
    int runW56Relink()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // slot table at holder + 0x178: slot 2 = A, slot 3 = B, slot 4 = C (the holder's current entry: word +0x554 = 4)
        auto base = [&]() {
            installArena();
            beginCtx();
            seedStream(2, 3);
            W32(kHolder + 0x554, 4u);
            W32(kHolder + 0x178 + 4 * 2, kSlotA);
            W32(kHolder + 0x178 + 4 * 3, kSlotB);
            W32(kHolder + 0x178 + 4 * 4, kSlotC);
            for (uint32_t a : {kSlotA, kSlotB, kSlotC})
            {
                W32(a + 0x3BC, 1u);
                W32(a + 0x204, 1u);
                W32(a + 0x378, 0x77u);
                W32(a + 0x33C, 0x66u);
                W32(a + 0x234, 0x55u);
                W32(a + 0x168, 5u);
            }
        };
        // Game_SetSelectionLink_C07299(A, 2, B) sets +0x234 = 0, +0x33c = 2 (the flag) and, as +0x168 differs from the holder's
        // +0x554, +0x340 = B
        auto linked = [&](uint32_t a, uint32_t b) {
            return R32(a + 0x378) == 0u && R32(a + 0x33C) == 2u && R32(a + 0x234) == 0u && R32(a + 0x340) == b;
        };
        auto untouched = [&](uint32_t a) { return R32(a + 0x378) == 0x77u && R32(a + 0x33C) == 0x66u && R32(a + 0x234) == 0x55u; };
        auto run = [&]() { return Game_RelinkSlotToSelected_C07311(gptr<void>(kSelf)); };
        base();
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB) && untouched(kSlotB) && untouched(kSlotC));
        // byte 1 zero is a valid slot index, slot 0 here
        base(); seedStream(2, 0); W32(kHolder + 0x178, kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // byte 1 negative: nothing
        base(); seedStream(2, -1);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        // slot A missing / its words
        base(); W32(kHolder + 0x178 + 4 * 2, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotB) && untouched(kSlotC));
        base(); W32(kSlotA + 0x3BC, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotA + 0x204, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotA + 0x204, 0xFFFFFFFFu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotA + 0x204, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // the holder's entry (Game_GetEntryWord340: the table word of +0x554 when its words +0x3bc and +0xc74 are set, its word
        // +0x340) is A: nothing; another one or none: the link is made
        base(); W32(kSlotC + 0xC74, 1u); W32(kSlotC + 0x340, kSlotA);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kSlotC + 0xC74, 0u); W32(kSlotC + 0x340, kSlotA);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        base(); W32(kSlotC + 0xC74, 1u); W32(kSlotC + 0x340, kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // A already links B: nothing
        base(); W32(kSlotA + 0x340, kSlotB);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        // slot B missing: A's word +0x340 is 0 = B, nothing; with a non-zero word the link is made to 0
        base(); W32(kHolder + 0x178 + 4 * 3, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(); W32(kHolder + 0x178 + 4 * 3, 0u); W32(kSlotA + 0x340, 0x1111u);
        GA2T_CHECK(run() == 0u && linked(kSlotA, 0u));
        // byte 0 negative: the slot of the holder word +0x554 (4: slot C is A here), when that is positive
        base(); seedStream(-1, 3);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x378) == 0u && R32(kSlotC + 0x33C) == 2u && R32(kSlotC + 0x340) == kSlotB && untouched(kSlotA));
        base(); seedStream(-1, 3); W32(kHolder + 0x554, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotC));
        base(); seedStream(-1, 3); W32(kHolder + 0x554, 0xFFFFFFFDu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotC));
        // holder word 3: A = B = slot 3 (kSlotB here); A links nothing (+0x340 = 0 != B): linked to itself
        base(); seedStream(-1, 3); W32(kHolder + 0x554, 3u);
        GA2T_CHECK(run() == 0u && linked(kSlotB, kSlotB) && untouched(kSlotA) && untouched(kSlotC));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56Relink);
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C03080
    int runW56VuFlag()
    {
        CtxGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kAlive = 0x3EC, kHealth = 0x208;
#else
        constexpr uint32_t kAlive = 0x3BC, kHealth = 0x204;
#endif
        constexpr uint32_t kS = 0x00800000u, kWatched = 0x00810000u, kOwner = 0x00811000u, kRadius = 0x00812000u, kVec = 0x00820000u;
        struct Case
        {
            float vec[4], posA[4], posB[4];
            float radius34, f24;
            uint32_t watched94;
        };
        // the clean state: vector length 5 against distance 4, twice (30 / 3) = 20 against 10
        const Case clean = {{3, 4, 0, 9}, {1, 2, 3, 4}, {1, 2, 7, 8}, 30.0f, 10.0f, 0u};
        auto setup = [&](const Case &k, bool watchedObj, bool ownerObj, uint32_t alive, uint32_t health) {
            installArena();
            R5900Context &c = installContext();
            for (unsigned n : {4u, 5u})
                c.vu0_vf[n] = _mm_set_ps(1.5f, 2.5f, 3.5f, 4.5f);
            c.vu0_q = 77.0f;
            c.r[25] = _mm_set_epi32(0x1234, 0x5678, 0x9ABC, 0xDEF0);
            for (int i = 0; i < 4; ++i)
            {
                WF(kVec + 4 * i, k.vec[i]);
                WF(kS + 4 * i, k.posA[i]);
                WF(kS + 0x10 + 4 * i, k.posB[i]);
            }
            W32(kS + 0x34, watchedObj ? kWatched : 0u);
            W32(kWatched + 0x94, k.watched94);
            W32(kS + 0x2C, ownerObj ? kOwner : 0u);
            W32(kOwner + kAlive, alive);
            W32(kOwner + kHealth, health);
            W32(kS + 0x30, kRadius);
            WF(kRadius + 0x34, k.radius34);
            WF(kS + 0x24, k.f24);
            W32(kS + 0x54, 0u);
        };
        auto run = [&]() { Game_SetFlag54IfOutOfReach_C03080(gptr<void>(kS), gptr<void>(kVec)); return R32(kS + 0x54); };
        // the clean state leaves the flag alone; the watched object without word +0x94 or without existing does too
        setup(clean, false, true, 1, 1);
        GA2T_CHECK(run() == 0u);
        setup(clean, true, true, 1, 1);
        GA2T_CHECK(run() == 0u);
        Case c1 = clean;
        c1.watched94 = 1u;
        setup(c1, true, true, 1, 1);
        GA2T_CHECK(run() == 1u);
        setup(c1, false, true, 1, 1); // no watched object: its word is not read
        GA2T_CHECK(run() == 0u);
        c1.watched94 = 0x80000000u;
        setup(c1, true, true, 1, 1);
        GA2T_CHECK(run() == 1u);
        // the owner: missing, alive word 0, health word not above 0
        setup(clean, false, false, 1, 1);
        GA2T_CHECK(run() == 1u);
        setup(clean, false, true, 0, 1);
        GA2T_CHECK(run() == 1u);
        setup(clean, false, true, 0x80000000u, 1);
        GA2T_CHECK(run() == 0u);
        setup(clean, false, true, 1, 0);
        GA2T_CHECK(run() == 1u);
        setup(clean, false, true, 1, 0xFFFFFFFFu);
        GA2T_CHECK(run() == 1u);
        setup(clean, false, true, 1, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u);
        // the distance against the length of the vector: strictly below sets the flag
        for (float zb : {8.0f, 7.0f, 6.0f, 5.5f, 4.0f, 3.0f, 0.0f})
        {
            Case k = clean;
            k.posB[2] = 3.0f + zb; // distance zb along z (posA.z = 3)
            setup(k, false, true, 1, 1);
            const float dz = k.posB[2] - 3.0f;
            const float dist = std::sqrt(dz * dz);
            const float len = std::sqrt(3.0f * 3.0f + 4.0f * 4.0f + 0.0f);
            GA2T_CHECK(run() == (len < dist ? 1u : 0u));
        }
        {
            Case k = clean;
            k.posB[2] = 3.0f + 5.0f; // exactly equal: not below
            setup(k, false, true, 1, 1);
            GA2T_CHECK(run() == 0u);
            // a vector with a negative component and the w lane ignored
            k.vec[0] = -3.0f; k.vec[3] = 1000.0f;
            setup(k, false, true, 1, 1);
            GA2T_CHECK(run() == 0u);
        }
        // the radius test: twice (f34 / 3.0) below the float +0x24 sets the flag
        for (float f34 : {30.0f, 3.0f, 0.0f, -3.0f, 1.0f, 15.0f})
            for (float f24 : {20.0f, 19.0f, 21.0f, 0.0f, -1.0f, 2.0f, 10.0f, 0.5f, 100.0f})
            {
                Case k = clean;
                k.radius34 = f34;
                k.f24 = f24;
                setup(k, false, true, 1, 1);
                float h = f34 / fromBits(0x40400000u);
                h = h + h;
                GA2T_CHECK(run() == (h < f24 ? 1u : 0u));
            }
        // the machine state after the call: vf4 = the vector at +0x10, vf5 = the squared differences (x summed, w of the first
        // vector), Q = the second root, $t9 the first root
        {
            Case k = {{1, 2, 2, 5}, {0.5f, 1.5f, -2.0f, 6.0f}, {2.5f, -1.5f, 4.0f, 7.0f}, 30.0f, 10.0f, 0u};
            setup(k, false, true, 1, 1);
            Game_SetFlag54IfOutOfReach_C03080(gptr<void>(kS), gptr<void>(kVec));
            auto &ctx = *::ga2::g_env.ctx;
            const float dx = 2.5f - 0.5f, dy = -1.5f - 1.5f, dz = 4.0f - -2.0f;
            const float sx = dx * dx, sy = dy * dy, sz = dz * dz;
            const float sum = (sx + sy) + sz;
            const float q2 = std::sqrt(sum);
            const float lensq = (1.0f * 1.0f + 2.0f * 2.0f) + 2.0f * 2.0f;
            const float q1 = std::sqrt(lensq);
            float l4[4], l5[4];
            _mm_storeu_ps(l4, ctx.vu0_vf[4]);
            _mm_storeu_ps(l5, ctx.vu0_vf[5]);
            GA2T_CHECK(l4[0] == 2.5f && l4[1] == -1.5f && l4[2] == 4.0f && l4[3] == 7.0f);
            GA2T_CHECK(bitsOf(l5[0]) == bitsOf(sum) && l5[1] == sy && l5[2] == sz && l5[3] == 6.0f);
            GA2T_CHECK(bitsOf(ctx.vu0_q) == bitsOf(q2));
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[25])) == bitsOf(q1));
            GA2T_CHECK(q1 == 3.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56VuFlag);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06756
    int runW56Span()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00820000u;
        auto obj = [](uint32_t k) { return 0x00830000u + 0x1000u * k; };
        const float base = 10.0f;
        // word k of the table names the object k whose halfword +0x56 is the width 7 * (k + 1) (65535 for k = 9)
        auto setup = [&](uint32_t w0, uint32_t w8, uint32_t wC) {
            installArena();
            W32(kData_TblPtr_C06756, kTable);
            for (uint32_t k = 0; k < 10; ++k)
            {
                W32(kTable + 4 * k, obj(k));
                W16(obj(k) + 0x56, k == 9 ? 0xFFFFu : static_cast<uint16_t>(7u * (k + 1)));
            }
            W32(kSelf + 0, w0);
            W32(kSelf + 8, w8);
            W32(kSelf + 0xC, wC);
            WF(kSelf + 0x5C, base);
        };
        struct Form
        {
            uint32_t w0, w8, wC;
            uint32_t entry;
        };
        // +0 non-zero: word 2; else +8 and +0xc both zero: word 1; else word 0
        const Form forms[] = {{0, 0, 0, 1},          {5, 0, 0, 2},          {0xFFFFFFFFu, 0, 0, 2}, {0, 1, 0, 0}, {0, 0, 1, 0},
                              {0, 2, 3, 0},          {7, 9, 9, 2},          {0, 0x80000000u, 0, 0}, {0, 0, 0xFFFFFFFFu, 0}};
        for (const Form &f : forms)
        {
            const float width = static_cast<float>(7u * (f.entry + 1u));
            const float end = base + width;
            const float aValues[] = {end - 1.0f, end, end + 1.0f, end - 0.5f, 0.0f, 100000.0f};
            const float bValues[] = {base + 1.0f, base, base - 1.0f, base + 0.25f, 1000000.0f, -5.0f};
            for (const float a : aValues)
                for (const float b : bValues)
                {
                    setup(f.w0, f.w8, f.wC);
                    const int32_t expected = (a < end && base < b) ? 1 : 0;
                    GA2T_CHECK(Game_IsSpanInRange_C06756(gptr<void>(kSelf), a, b) == expected);
                }
        }
        // entry 9 has the width 65535 (the largest halfword): 10 + 65535 is exact in single precision
        setup(0, 0, 0);
        W32(kTable + 4, obj(9));
        GA2T_CHECK(Game_IsSpanInRange_C06756(gptr<void>(kSelf), 65544.0f, 11.0f) == 1);
        GA2T_CHECK(Game_IsSpanInRange_C06756(gptr<void>(kSelf), 65545.0f, 11.0f) == 0);
        GA2T_CHECK(Game_IsSpanInRange_C06756(gptr<void>(kSelf), 65546.0f, 11.0f) == 0);
        // the float word is read as stored: a negative base
        WF(kSelf + 0x5C, -3.5f);
        GA2T_CHECK(Game_IsSpanInRange_C06756(gptr<void>(kSelf), 65531.0f, -3.0f) == 1);
        GA2T_CHECK(Game_IsSpanInRange_C06756(gptr<void>(kSelf), 65531.5f, -3.0f) == 0);
        GA2T_CHECK(Game_IsSpanInRange_C06756(gptr<void>(kSelf), 65531.0f, -3.5f) == 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56Span);

    // ------------------------------------------------------------------------------------------------ C06816
    int runW56Blend()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kOther = 0x00840000u, kRec = 0x00850000u;
        const uint32_t kOne = 0x3F800000u;
        // holder: mode word +0x448, selected word +0x544 (also the table index of the record of Game_GetSlotResult: the table at
        // +0x174), the record's words +0x364 (check), +0x2fc (peer), +0xaac (result), the peer's word +0x364
        auto base = [&](uint32_t mode, uint32_t word168, uint32_t selected, float blend) {
            installArena();
            beginCtx();
            W32(kData_GameHolder_t56, kHolder);
            W32(kHolder + 0x448, mode);
            W32(kHolder + 0x544, selected);
            W32(kHolder + 0x174 + 4 * 3, kRec);
            W32(kHolder + 0x5FC, 0u);
            W32(kOther + 0x168, word168);
            WF(kSelf + 0x5F4, blend);
        };
        auto run = [&]() { return bitsOf(Game_BlendOfSlotMode_C06816(gptr<void>(kSelf), gptr<void>(kOther))); };
        const float blends[] = {0.25f, 0.0f, -0.0f, 2.0f, 0.999999940395f, 1.00000011921f};
        for (float blend : blends)
        {
            const uint32_t bb = bitsOf(blend);
            // the blend float is 1.0: returned without a store (the holder's mode word is not looked at)
            base(7, 3, 3, fromBits(kOne));
            GA2T_CHECK(run() == kOne && R32(kSelf + 0x5F4) == kOne);
            // mode other than 2 and 5: the blend becomes 1.0 and is returned
            for (uint32_t mode : {0u, 1u, 3u, 4u, 6u, 0xFFFFFFFFu, 0x80000002u})
            {
                base(mode, 3, 3, blend);
                GA2T_CHECK(run() == kOne && R32(kSelf + 0x5F4) == kOne);
            }
            // mode 2 and 5: by Game_RangeBaseOfWord168(other); the blend stays in place
            for (uint32_t mode : {2u, 5u})
            {
                // 0 and values outside the ranges: the blend
                for (uint32_t w : {0u, 6u, 9u, 50u, 51u, 60u, 70u, 0x1000u, 0xFFFFFFFFu})
                {
                    base(mode, w, w, blend);
                    GA2T_CHECK(run() == bb && R32(kSelf + 0x5F4) == bb);
                }
                // range 1 (1..5): 1.0 when the word equals the holder's +0x544, else the blend
                for (uint32_t w : {1u, 3u, 5u})
                {
                    base(mode, w, w, blend);
                    GA2T_CHECK(run() == kOne && R32(kSelf + 0x5F4) == bb);
                    base(mode, w, w + 1u, blend);
                    GA2T_CHECK(run() == bb);
                    base(mode, w, 0u, blend);
                    GA2T_CHECK(run() == bb);
                }
                // range 10 (10..49): by Game_GetSlotResult(other): the record of the table word +0x544 names other as its peer
                for (uint32_t w : {10u, 25u, 49u})
                {
                    base(mode, w, 3u, blend);
                    GA2T_CHECK(run() == bb); // check word of the record is 0
                    W32(kRec + 0x364, 1u);
                    W32(kRec + 0x2FC, kOther);
                    W32(kOther + 0x364, 1u);
                    W32(kRec + 0xAAC, 5u);
                    GA2T_CHECK(run() == kOne && R32(kSelf + 0x5F4) == bb);
                    W32(kRec + 0xAAC, 0u);
                    GA2T_CHECK(run() == bb);
                    W32(kRec + 0xAAC, 0x80000000u);
                    GA2T_CHECK(run() == kOne);
                    W32(kOther + 0x364, 0u);
                    GA2T_CHECK(run() == bb);
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56Blend);
#endif
} // namespace tests
GA2_END_DISC_NS
