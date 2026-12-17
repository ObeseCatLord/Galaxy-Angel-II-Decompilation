// Art-free tests of the wave t58 natives (compiled once per disc): the slot routines (C02809, C02815, C02816, C07307, C07308) and the
// small routines (C01171, C01928, C03053, C03558, C06754, C07021, C07022). Expected values are worked out from the instruction
// listings (dossiers), not from the sources under test; where a callee does heavy work (reference replacement, the large object
// reset, sin / cos / rotation) the callee's documented effect or the callee itself is part of the model.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t58.h"
#include "ga2/ee.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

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
        [[maybe_unused]] uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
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

        // self -> inner -> block: the bytes 0 and 1 (Common_GetIndexedByte2 and the eigou-1 copy) are at block + 2 and + 3, the table
        // floats 0 and 1 at block + 4 and + 8
        void seedStream(int8_t b0, int8_t b1)
        {
            W32(kSelf, kInner);
            W32(kInner + 8, kBlock);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W8(kBlock + 3, static_cast<uint8_t>(b1));
            W32(kData_GameHolder_t58, kHolder);
        }
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdxWord = 0x5FC, kAlive = 0x3EC, kHealth = 0x208;
#else
        constexpr uint32_t kIdxWord = 0x554, kAlive = 0x3BC, kHealth = 0x204;
#endif
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02809
    int runW58Ramp()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // slots 2 (A) and 3 (B) of the table at holder + 0x178; slot words +0x1c0 (current) and +0x1c4 / +0x1c8 (set)
        auto base = [&](int8_t b0, float target, float duration, uint32_t alive, uint32_t health) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            WF(kBlock + 4, target);
            WF(kBlock + 8, duration);
            W32(kHolder + 0x178 + 4 * 2, kSlotA);
            W32(kHolder + 0x178 + 4 * 3, kSlotB);
            // a negative byte indexes the table backwards, with no holder-word fallback
            W32(kHolder + 0x178 - 4, kSlotC);
            W32(kHolder + kIdxWord, 3u);
            for (uint32_t s : {kSlotA, kSlotB, kSlotC})
            {
                W32(s + kAlive, alive);
                W32(s + kHealth, health);
                WF(s + 0x1C0, 2.0f);
                W32(s + 0x1C4, 0x11111111u);
                W32(s + 0x1C8, 0x22222222u);
            }
        };
        auto untouched = [&](uint32_t s) {
            return R32(s + 0x1C0) == bitsOf(2.0f) && R32(s + 0x1C4) == 0x11111111u && R32(s + 0x1C8) == 0x22222222u;
        };
        auto run = [&]() { return Game_StartSlotRamp_C02809(gptr<void>(kSelf)); };
        const float targets[] = {10.0f, -4.5f, 2.0f, 0.0f, 1e20f};
        const float durations[] = {0.5f, 3.0f, 1e-3f, 100.0f};
        for (float target : targets)
            for (float duration : durations)
            {
                base(2, target, duration, 1u, 1u);
                GA2T_CHECK(run() == 0u);
                // the listing: *0x1c4 = target, *0x1c8 = (target - *0x1c0) / duration in single precision
                const float diff = target - 2.0f;
                const float quotient = diff / duration;
                GA2T_CHECK(R32(kSlotA + 0x1C0) == bitsOf(2.0f));
                GA2T_CHECK(R32(kSlotA + 0x1C4) == bitsOf(target));
                GA2T_CHECK(R32(kSlotA + 0x1C8) == bitsOf(quotient));
                GA2T_CHECK(untouched(kSlotB) && untouched(kSlotC));
            }
        // a duration that is not positive: the rate is cleared and both floats take the target
        for (float duration : {0.0f, -0.0f, -1.0f, -1e-30f})
        {
            base(3, 7.25f, duration, 1u, 1u);
            GA2T_CHECK(run() == 0u);
            GA2T_CHECK(R32(kSlotB + 0x1C0) == bitsOf(7.25f) && R32(kSlotB + 0x1C4) == bitsOf(7.25f) && R32(kSlotB + 0x1C8) == 0u);
            GA2T_CHECK(untouched(kSlotA) && untouched(kSlotC));
        }
        // a negative byte 0 is the table index itself (here -1: the word before the table), not the holder word fallback
        base(-1, 5.0f, 2.0f, 1u, 1u);
        GA2T_CHECK(run() == 0u);
        GA2T_CHECK(R32(kSlotC + 0x1C4) == bitsOf(5.0f) && R32(kSlotC + 0x1C8) == bitsOf((5.0f - 2.0f) / 2.0f));
        GA2T_CHECK(untouched(kSlotA) && untouched(kSlotB));
        // no slot, the alive word zero, the health word zero or negative: nothing changes
        base(2, 5.0f, 2.0f, 1u, 1u);
        W32(kHolder + 0x178 + 4 * 2, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        base(2, 5.0f, 2.0f, 0u, 1u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 5.0f, 2.0f, 1u, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 5.0f, 2.0f, 1u, 0xFFFFFFFFu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 5.0f, 2.0f, 1u, 0x80000000u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        // the alive word is only tested for zero
        base(2, 5.0f, 2.0f, 0x80000000u, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x1C4) == bitsOf(5.0f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW58Ramp);
#endif

    // ------------------------------------------------------------------------------------------------ the percentage reducers
    namespace
    {
        struct ReduceCase
        {
            uint32_t (*fn)(gptr<void>);
            uint32_t wordOff, capOff;
        };
        int checkReduce(const ReduceCase &rc)
        {
            const int before = counters().failures;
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
                    W32(s + kHealth, 1u);
                    W32(s + rc.capOff, static_cast<uint32_t>(cap));
                    W32(s + rc.wordOff, static_cast<uint32_t>(a));
                }
            };
            auto run = [&]() { return rc.fn(gptr<void>(kSelf)); };
            // the listing: product = low 32 bits of a * pct (mult), quotient = signed div by 100 (div1), reduced = a - quotient
            // (subu), negative -> 0 (slti / movn), cap = min(cap, reduced) (slt / movz)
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
                        GA2T_CHECK(R32(kSlotA + rc.wordOff) == static_cast<uint32_t>(red));
                        GA2T_CHECK(R32(kSlotA + rc.capOff) == static_cast<uint32_t>(cap < red ? cap : red));
                        // the other slots are untouched, and so is the word of the other pair
                        GA2T_CHECK(R32(kSlotB + rc.wordOff) == static_cast<uint32_t>(a) && R32(kSlotC + rc.wordOff) == static_cast<uint32_t>(a));
                        GA2T_CHECK(R32(kSlotB + rc.capOff) == static_cast<uint32_t>(cap) && R32(kSlotC + rc.capOff) == static_cast<uint32_t>(cap));
                    }
            // byte 0 negative: the slot of the holder word (4 = slot C), when that word is positive
            base(-1, 50, 1000, 5000);
            GA2T_CHECK(run() == 0u && R32(kSlotC + rc.wordOff) == 500u && R32(kSlotC + rc.capOff) == 500u && R32(kSlotA + rc.wordOff) == 1000u);
            base(-1, 50, 1000, 5000);
            W32(kHolder + kIdxWord, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotC + rc.wordOff) == 1000u && R32(kSlotA + rc.wordOff) == 1000u && R32(kSlotC + rc.capOff) == 5000u);
            base(-1, 50, 1000, 5000);
            W32(kHolder + kIdxWord, 0xFFFFFFFDu);
            GA2T_CHECK(run() == 0u && R32(kSlotC + rc.wordOff) == 1000u && R32(kSlotC + rc.capOff) == 5000u);
            base(-128, 50, 1000, 5000);
            W32(kHolder + kIdxWord, 3u);
            GA2T_CHECK(run() == 0u && R32(kSlotB + rc.wordOff) == 500u && R32(kSlotC + rc.wordOff) == 1000u);
            // slot missing / words that stop it
            base(2, 50, 1000, 5000);
            W32(kHolder + 0x178 + 4 * 2, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + rc.wordOff) == 1000u && R32(kSlotB + rc.wordOff) == 1000u && R32(kSlotC + rc.wordOff) == 1000u);
            base(2, 50, 1000, 5000);
            W32(kSlotA + kAlive, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + rc.wordOff) == 1000u && R32(kSlotA + rc.capOff) == 5000u);
            base(2, 50, 1000, 5000);
            W32(kSlotA + kAlive, 0x80000000u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + rc.wordOff) == 500u);
            base(2, 50, 1000, 5000);
            W32(kSlotA + kHealth, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + rc.wordOff) == 1000u && R32(kSlotA + rc.capOff) == 5000u);
            base(2, 50, 1000, 5000);
            W32(kSlotA + kHealth, 0xFFFFFFFFu);
            GA2T_CHECK(run() == 0u && R32(kSlotA + rc.wordOff) == 1000u);
            base(2, 50, 1000, 0);
            GA2T_CHECK(run() == 0u && R32(kSlotA + rc.wordOff) == 500u && R32(kSlotA + rc.capOff) == 0u);
            base(2, 50, 1000, -7);
            GA2T_CHECK(run() == 0u && R32(kSlotA + rc.wordOff) == 500u && R32(kSlotA + rc.capOff) == 0xFFFFFFF9u);
            return counters().failures - before;
        }
    }

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02815, C02816
    int runW58ReduceEigou()
    {
        CtxGuard guard;
        int failures = 0;
        failures += checkReduce({&Game_ReduceSlotWordByPercent_C02815, 0x218, 0x21C});
        failures += checkReduce({&Game_ReduceSlotWordByPercent_C02816, 0x224, 0x228});
        return failures;
    }
    GA2T_REGISTER(runW58ReduceEigou);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C07307, C07308
    int runW58ReduceMugen()
    {
        CtxGuard guard;
        int failures = 0;
        failures += checkReduce({&Game_ReduceSlotWordByPercent_C07307, 0x20C, 0x210});
        failures += checkReduce({&Game_ReduceSlotWordByPercent_C07308, 0x218, 0x21C});
        return failures;
    }
    GA2T_REGISTER(runW58ReduceMugen);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C01171
    int runW58WordByMode()
    {
        CtxGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kWord = 0x94, kSource = 0x1F8;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWord = 0x7C, kSource = 0x258;
#else
        constexpr uint32_t kWord = 0x44, kSource = 0x1F8;
#endif
        constexpr uint32_t kOther = 0x00810000u;
        auto setup = [&]() {
            installArena();
            beginCtx();
            W32(kSelf + kWord, 0xA5A5A5A5u);
            W32(kOther + kSource, 0x80001234u);
        };
        auto run = [&](int64_t mode) { return Game_SetWordByMode_C01171(gptr<void>(kSelf), gptr<void>(kOther), mode); };
        // mode 0: the word of the other object is stored and returned
        setup();
        GA2T_CHECK(run(0) == 0x80001234u && R32(kSelf + kWord) == 0x80001234u);
        // mode 1: -1 is stored and returned
        setup();
        GA2T_CHECK(run(1) == 0xFFFFFFFFu && R32(kSelf + kWord) == 0xFFFFFFFFu);
        // every other value (a whole 64-bit register, so the upper word counts): nothing is stored, 1 is returned
        const int64_t others[] = {2, 3, -1, -2, 0x7FFFFFFF, static_cast<int64_t>(0xFFFFFFFFll), 0x100000000ll, 0x100000001ll,
                                  -0x100000000ll, -0x100000001ll, INT64_MAX, INT64_MIN, 0x80000000ll};
        for (int64_t mode : others)
        {
            setup();
            GA2T_CHECK(run(mode) == 1u);
            GA2T_CHECK(R32(kSelf + kWord) == 0xA5A5A5A5u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW58WordByMode);
#endif

    // ------------------------------------------------------------------------------------------------ C03053
    int runW58Bezier()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kP[4] = {0x00800000u, 0x00800100u, 0x00800200u, 0x00800300u};
        constexpr uint32_t kOut = 0x00800400u;
        const float vecs[4][4] = {{1.0f, 2.0f, -3.0f, 4.0f}, {0.5f, -0.25f, 8.0f, -1.0f}, {-7.0f, 3.5f, 0.0f, 2.0f}, {10.0f, 20.0f, 30.0f, 40.0f}};
        const float ts[] = {0.0f, 1.0f, 0.5f, 0.25f, 0.7f, -0.3f, 1.5f, 123.456f};
        for (float t : ts)
        {
            installArena();
            R5900Context &c = installContext();
            c.vu0_vf[4] = _mm_set_ps(1.0f, 2.0f, 3.0f, 4.0f);
            c.vu0_vf[5] = _mm_set_ps(5.0f, 6.0f, 7.0f, 8.0f);
            c.r[25] = _mm_set_epi32(0x1234, 0x5678, 0x9ABC, 0xDEF0);
            for (int v = 0; v < 4; ++v)
                for (int k = 0; k < 4; ++k)
                    WF(kP[v] + 4 * k, vecs[v][k]);
            std::memset(mem(kOut), 0xCC, 0x20);
            Game_CubicBezierPoint_C03053(gptr<void>(0x12345678u), gptr<void>(kP[0]), gptr<void>(kP[1]), gptr<void>(kP[2]),
                                         gptr<void>(kP[3]), gptr<void>(kOut), t);
            // the weights in the listing's order of single precision products
            const float u = 1.0f - t;
            const float w0 = (u * u) * u;
            const float u3 = u * 3.0f;
            const float w1 = (u3 * u) * t;
            const float w2 = (u3 * t) * t;
            const float w3 = (t * t) * t;
            const float w[4] = {w0, w1, w2, w3};
            float prod[4][4];
            for (int v = 0; v < 4; ++v)
                for (int k = 0; k < 4; ++k)
                    prod[v][k] = vecs[v][k] * w[v];
            float sum[4];
            for (int k = 0; k < 4; ++k)
            {
                float s = prod[0][k] + prod[1][k];
                s = s + prod[2][k];
                s = s + prod[3][k];
                sum[k] = s;
                GA2T_CHECK(R32(kOut + 4 * k) == bitsOf(s));
            }
            // nothing else of the output block and the control vectors were written
            GA2T_CHECK(*mem(kOut + 0x10) == 0xCC && *mem(kOut + 0x1F) == 0xCC);
            for (int v = 0; v < 4; ++v)
                for (int k = 0; k < 4; ++k)
                    GA2T_CHECK(R32(kP[v] + 4 * k) == bitsOf(vecs[v][k]));
            // vf4 = the sum, vf5 = the last scaled vector, vf0 / Q untouched
            float vf4[4], vf5[4];
            std::memcpy(vf4, &c.vu0_vf[4], 16);
            std::memcpy(vf5, &c.vu0_vf[5], 16);
            for (int k = 0; k < 4; ++k)
            {
                GA2T_CHECK(bitsOf(vf4[k]) == bitsOf(sum[k]));
                GA2T_CHECK(bitsOf(vf5[k]) == bitsOf(prod[3][k]));
            }
            GA2T_CHECK(c.vu0_q == 1.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW58Bezier);

    // ------------------------------------------------------------------------------------------------ C03558
    int runW58PackStrings()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kOut = 0x00840000u;
        constexpr uint32_t kObjs = 0x00860000u; // object i at kObjs + 0x2000 i (the word +0x1c08 decides)
        struct Slot
        {
            bool active;
            std::string text;
            uint8_t flag;
        };
        auto run = [&](const Slot (&slots)[4]) {
            installArena();
            beginCtx();
            std::memset(mem(kOut), 0xCC, 0x800);
            W32(kOut, 0x77777777u);
            for (uint32_t i = 0; i < 4; ++i)
            {
                const uint32_t slot = kSelf + 0x70 + 0xA0 * i;
                const uint32_t obj = kObjs + 0x2000u * i;
                W32(slot - 0x20, obj);
                W32(obj + 0x1C08, slots[i].active ? 0x10000u + i : 0u);
                std::memcpy(mem(slot), slots[i].text.c_str(), slots[i].text.size() + 1);
                W8(slot - 8, slots[i].flag);
                W32(slot - 4, 0xA0000000u + i);
                W32(slot - 0x1C, 0xB0000000u + i);
                W32(slot - 0x18, 0xC0000000u + i);
            }
            const uint32_t r = Game_PackStringSlotRecords_C03558(gptr<void>(kSelf), gptr<void>(kOut));
            GA2T_CHECK(r == 0u);
        };
        auto check = [&](const Slot (&slots)[4]) {
            run(slots);
            // the expected image of the output block
            std::vector<uint8_t> expect(0x800, 0xCC);
            auto put32 = [&](uint32_t o, uint32_t v) { std::memcpy(&expect[o], &v, 4); };
            uint32_t pos = 4, n = 0;
            for (uint32_t i = 0; i < 4; ++i)
            {
                if (!slots[i].active)
                    continue;
                ++n;
                const uint16_t size = static_cast<uint16_t>(slots[i].text.size() + 1);
                expect[pos] = static_cast<uint8_t>(i);
                expect[pos + 1] = slots[i].flag;
                std::memcpy(&expect[pos + 2], &size, 2);
                put32(pos + 4, 0xA0000000u + i);
                put32(pos + 8, 0xB0000000u + i);
                put32(pos + 0xC, 0xC0000000u + i);
                std::memcpy(&expect[pos + 0x10], slots[i].text.c_str(), size);
                pos += (static_cast<uint32_t>(size) + 0x13u) & ~3u;
            }
            put32(0, n != 0 ? n : 0x77777777u);
            bool same = true;
            for (uint32_t b = 0; b < 0x800; ++b)
                same = same && *mem(kOut + b) == expect[b];
            GA2T_CHECK(same);
        };
        const std::string longText(0x7E, 'q'); // the string area of a slot is 0x80 bytes: the next slot's words follow
        const Slot allActive[4] = {{true, "abc", 1}, {true, "", 2}, {true, "0123456789abcdef", 0xFF}, {true, "x", 0x80}};
        check(allActive);
        const Slot none[4] = {{false, "abc", 1}, {false, "", 2}, {false, "z", 3}, {false, "y", 4}};
        check(none);
        const Slot mixed[4] = {{false, "skip", 9}, {true, "second slot", 5}, {false, "skip", 9}, {true, "fourth", 7}};
        check(mixed);
        const Slot first[4] = {{true, "only", 4}, {false, "", 0}, {false, "", 0}, {false, "", 0}};
        check(first);
        const Slot last[4] = {{false, "", 0}, {false, "", 0}, {false, "", 0}, {true, longText, 0x11}};
        check(last);
        const Slot lengths[4] = {{true, std::string(3, 'a'), 1}, {true, std::string(4, 'b'), 2}, {true, std::string(5, 'c'), 3}, {true, longText, 4}};
        check(lengths);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW58PackStrings);

#if !GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C06754
    namespace
    {
        constexpr uint32_t kRegion = 0x00800000u, kRegionSize = 0x00100000u, kObjs = 0x00840000u, kVals = 0x00860000u;
        uint32_t objAt(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t valAt(uint32_t k) { return kVals + 0x100u * k; }
        // the documented effect of Common_ReplaceReference_C00617: when the object's word +8 is zero, +0x28 takes the value and the
        // value's counter word +0x18 is raised
        void replModel(uint32_t o, uint32_t v)
        {
            if (o == 0 || R32(o + 8) != 0)
                return;
            W32(o + 0x28, v);
            if (v != 0)
                W32(v + 0x18, R32(v + 0x18) + 1u);
        }
        std::vector<uint8_t> snapRegion() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
    }

    int runW58FourRefs()
    {
        CtxGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kValues = 0x3C, kTable = 0x38, kIndex = 0x78, kPick = 0x88;
#else
        constexpr uint32_t kValues = 0x40, kTable = 0x3C, kIndex = 0x7C, kPick = 0x8C;
#endif
        struct Case
        {
            uint32_t flag8;
            uint32_t pick;
            uint32_t index[4];
            bool held[4]; // the target object already has a reference (word +8 non-zero): no effect
        };
        auto go = [&](const Case &k) {
            installArena();
            beginCtx();
            // the table words (+kTable + 4j) and the value words (+kValues + 0x10 i) overlap in the original's object: the value of
            // target i is also table word 4i + 1, so the table is seeded first and the values over it
            for (uint32_t j = 0; j < 20; ++j)
                W32(kSelf + kTable + 4 * j, valAt(8 + j));
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(kSelf + 0x20 + 4 * i, objAt(i));
                if (k.held[i])
                    W32(objAt(i) + 8, 1u);
                W32(kSelf + kValues + 0x10 * i, valAt(i));
                W32(kSelf + kIndex + 4 * i, k.index[i]);
            }
            for (uint32_t m = 0; m < 40; ++m)
                W32(valAt(m) + 0x18, 5u + m);
            W32(kSelf + 4, 0x1234u);
            W32(kSelf + 8, k.flag8);
            W32(kSelf + kPick, k.pick);
            const auto start = snapRegion();
            // the model: the value of target i, read from the seeded words
            for (uint32_t i = 0; i < 4; ++i)
            {
                const uint32_t v = (k.flag8 != 0 && k.pick == i) ? R32(kSelf + kValues + 0x10 * i)
                                                                 : R32(kSelf + kTable + 4 * (4 * i + k.index[i]));
                replModel(objAt(i), v);
            }
            const auto expected = snapRegion();
            std::memcpy(mem(kRegion), start.data(), start.size());
            const uint32_t r = Game_ReplaceFourReferences_C06754(gptr<void>(kSelf));
            GA2T_CHECK(r == 0u);
            GA2T_CHECK(snapRegion() == expected);
            // something was replaced unless every target was held
            bool any = false;
            for (uint32_t i = 0; i < 4; ++i)
                any = any || !k.held[i];
            GA2T_CHECK((expected != start) == any);
        };
        // the word +8 zero: the table value of every target; the pick word does not matter
        go({0, 0, {0, 1, 2, 3}, {false, false, false, false}});
        go({0, 2, {3, 2, 1, 0}, {false, false, false, false}});
        // the word +8 set: the picked target takes its own value, the others the table value
        for (uint32_t pick = 0; pick < 6; ++pick)
            go({1, pick, {1, 0, 3, 2}, {false, false, false, false}});
        go({0x80000000u, 3, {2, 2, 0, 0}, {false, false, false, false}});
        go({1, 0xFFFFFFFFu, {0, 0, 0, 0}, {false, false, false, false}});
        // held targets are skipped
        go({1, 1, {1, 2, 3, 0}, {true, false, true, false}});
        go({0, 0, {0, 1, 2, 3}, {true, true, true, true}});
        return counters().failures - before;
    }
    GA2T_REGISTER(runW58FourRefs);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C07021, C07022
    int runW58CgLists()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kRows = 0x00820000u, kCgs = 0x00830000u;
        const uint32_t lists[6] = {0x60, 0x84, 0xAC, 0xD0, 0xF4, 0x118};
        auto setup = [&](uint32_t enabled, uint32_t index, uint32_t kind) {
            installArena();
            beginCtx();
            W32(kData_GameHolder_t58, kHolder);
            W32(kHolder + 0x5F8, enabled);
            W32(kHolder + 0x458, 0x00880000u);
            for (uint32_t l : lists)
                W32(kSelf + l + 0x1C, 0xFFFFFFFFu); // empty lists (+4 == +8): only the visible bit is cleared
            W32(kSelf + 0x88, kRows);
            W32(kSelf + 0x94, index);
            W32(kSelf + 0xA8, 0x55555555u);
            W32(kSelf + 0x140, 0x66666666u);
            W32(kSelf + 0x144, 0x77777777u);
            for (uint32_t k = 0; k < 4; ++k)
            {
                const uint32_t cg = kCgs + 0x100u * k;
                W32(kRows + 4 * k, cg);
                W32(cg + 8, kind);   // the kind word: 4 = an object with parts
                W32(cg + 0x10, 0x40u);
                W32(cg + 0x28, kCgs + 0x1000u + 0x100u * k); // description
                W16(kCgs + 0x1000u + 0x100u * k + 0xE, 0x78u);
                W32(cg + 0x30, 0x12340000u + k);
            }
        };
        for (uint32_t which = 0; which < 2; ++which)
        {
            auto run = [&]() {
                return which == 0 ? Game_ResetCgListsAndTime_C07021(gptr<void>(kSelf)) : Game_ResetCgListsAndTime_C07022(gptr<void>(kSelf));
            };
            // enabled: the lists are hidden, the two floats stored, the time of the object at row +0x94 set to 0 (Cg_SetTime of
            // the float +0xa8 = 0.0), which returns 1
            for (uint32_t index = 0; index < 4; ++index)
            {
                setup(1, index, 4);
                GA2T_CHECK(run() == 1u);
                for (uint32_t l : lists)
                    GA2T_CHECK(R32(kSelf + l + 0x1C) == 0xFFFFFFFEu);
                GA2T_CHECK(R32(kSelf + 0x140) == 0x43900000u && R32(kSelf + 0x144) == 0x43500000u && R32(kSelf + 0xA8) == 0u);
                for (uint32_t k = 0; k < 4; ++k)
                {
                    const uint32_t cg = kCgs + 0x100u * k;
                    if (k == index)
                        GA2T_CHECK(R32(cg + 0x30) == 0u && R32(cg + 0x10) == 0x840u);
                    else
                        GA2T_CHECK(R32(cg + 0x30) == 0x12340000u + k && R32(cg + 0x10) == 0x40u);
                }
            }
            // an object that is not of kind 4: Cg_SetTime returns 0 and changes nothing, the stores before it are made
            setup(1, 2, 3);
            GA2T_CHECK(run() == 0u);
            GA2T_CHECK(R32(kSelf + 0x140) == 0x43900000u && R32(kCgs + 0x200 + 0x30) == 0x12340002u && R32(kCgs + 0x200 + 0x10) == 0x40u);
            // a null object
            setup(1, 1, 4);
            W32(kRows + 4, 0u);
            GA2T_CHECK(run() == 0u && R32(kSelf + 0x144) == 0x43500000u);
            // the holder word +0x5f8 zero: the lists are hidden and nothing else happens, 0 is returned
            setup(0, 1, 4);
            GA2T_CHECK(run() == 0u);
            for (uint32_t l : lists)
                GA2T_CHECK(R32(kSelf + l + 0x1C) == 0xFFFFFFFEu);
            GA2T_CHECK(R32(kSelf + 0x140) == 0x66666666u && R32(kSelf + 0x144) == 0x77777777u && R32(kSelf + 0xA8) == 0x55555555u);
            GA2T_CHECK(R32(kCgs + 0x100 + 0x30) == 0x12340001u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW58CgLists);
#endif

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C01928
    int runW58LargeObjectAxis()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kAxis = 0x00810000u, kFrom = 0x00400000u, kTo = 0x00E00000u;
        auto snap = [&]() { return std::vector<uint8_t>(mem(kFrom), mem(kTo)); };
        auto put = [&](const std::vector<uint8_t> &s) { std::memcpy(mem(kFrom), s.data(), s.size()); };
        const uint32_t st = kData_RngState_7fd890;
        struct Case
        {
            uint32_t sentinel; // the program's float
            uint32_t axis[4];
            float angle;
            uint32_t stateWord; // the generator's word 7 (counter 5): the random value is this >> 1
        };
        auto go = [&](const Case &k) {
            installArena();
            beginCtx();
            for (uint32_t i = 0; i < 0x210; ++i)
                W32(st + 4 * i, 0x01000000u * (i + 1) + i);
            W32(st, 5u);
            W32(st + 4 * 7, k.stateWord);
            W32(kData_Float_C01928, k.sentinel);
            for (int i = 0; i < 4; ++i)
                W32(kAxis + 4 * i, k.axis[i]);
            W32(kSelf + 0x190, 0xDEAD0001u);
            W32(kSelf + 0x1A4, 0xDEAD0002u);
            W32(kSelf + 0x3EC, 0u);
            W32(kSelf + 0x350, 0u);
            // the object's matrix at +0x870 and everything the reset touches start as a pattern
            for (uint32_t o = 0; o < 0xC0; o += 4) // (the model list at +0x790 stays empty)
                W32(kSelf + 0x870 + o, 0x3F000000u + o);
            const auto start = snap();
            const bool equal = fromBits(k.axis[0]) == fromBits(k.sentinel);
            // the model from the listing, its callees used as documented
            float angle = k.angle;
            if (equal)
            {
                const int32_t r = static_cast<int32_t>(k.stateWord >> 1);
                const float f1 = static_cast<float>(r) / fromBits(0x4EFFFFFFu) * fromBits(0x40490FDAu);
                angle = (f1 + f1) - fromBits(0x40490FDAu);
                W32(st, 6u); // the generator's counter
            }
            else
                for (int i = 0; i < 4; ++i)
                    W32(kSelf + 0x190 + 4 * i, k.axis[i]);
            Game_ResetLargeObject_C01917(gptr<void>(kSelf));
            W32(kSelf + 0x1A4, 0u);
            WF(kSelf + 0x1A0, Libc_sinf(angle));
            WF(kSelf + 0x1A8, Libc_cosf(angle));
            sceVu0RotMatrixY(gptr<float>(kSelf + 0x870), gptr<float>(kSelf + 0x870), angle);
            W32(kSelf + 0x3EC, 1u);
            W32(kSelf + 0x350, 1u);
            const auto expected = snap();
            put(start);
            const uint32_t r = Game_InitLargeObjectAxisAngle_C01928(gptr<void>(kSelf), gptr<void>(kAxis), k.angle);
            GA2T_CHECK(r == 1u);
            GA2T_CHECK(snap() == expected);
            GA2T_CHECK(R32(kSelf + 0x3EC) == 1u && R32(kSelf + 0x350) == 1u && R32(kSelf + 0x1A4) == 0u);
            if (!equal)
                for (int i = 0; i < 4; ++i)
                    GA2T_CHECK(R32(kSelf + 0x190 + 4 * i) == k.axis[i]);
            else
                GA2T_CHECK(R32(st) == 6u);
        };
        // the axis differs from the program's float: copied, the given angle is used
        go({0xBF800000u, {0x3F800000u, 0x40000000u, 0x40400000u, 0x40800000u}, 0.0f, 0u});
        go({0xBF800000u, {0x3F800000u, 0x40000000u, 0x40400000u, 0x40800000u}, 1.0f, 0u});
        go({0xBF800000u, {0x00000000u, 0x40000000u, 0x40400000u, 0x40800000u}, -2.5f, 0u});
        go({0x00000000u, {0x3F800000u, 0xAAAAAAAAu, 0x55555555u, 0x12345678u}, 100.0f, 0u});
        // equal first floats (also +0 against -0): the angle is random, the axis is not copied
        go({0xBF800000u, {0xBF800000u, 0x40000000u, 0x40400000u, 0x40800000u}, 3.0f, 0x00000000u});
        go({0xBF800000u, {0xBF800000u, 0x40000000u, 0x40400000u, 0x40800000u}, 3.0f, 0x00000002u});
        go({0xBF800000u, {0xBF800000u, 0x40000000u, 0x40400000u, 0x40800000u}, 3.0f, 0xFFFFFFFFu});
        go({0x3F800000u, {0x3F800000u, 0x0u, 0x0u, 0x0u}, 0.0f, 0x2468ACF0u});
        go({0x00000000u, {0x80000000u, 0x40000000u, 0x40400000u, 0x40800000u}, 0.0f, 0x13579BDFu});
        return counters().failures - before;
    }
    GA2T_REGISTER(runW58LargeObjectAxis);
#endif
} // namespace tests
GA2_END_DISC_NS
