// t115: art-free tests of the jalr slice, part C: the delayed-release list (C00019, with the real heap for the release path)
// and the timed ramp (C02633). Stub handlers stand in for the indirect-call targets (tests/w_t115_support.h).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t115.h"
#include "ga2/fpu.h"
#include "w_t115_support.h"
#include "w_t57_env.h"

#include <algorithm>
#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        // C00019: the default heap object (lui / addiu), the sub-heap word (lui / lw offset) and the file string (lui / addiu)
        constexpr uint32_t kHeapObj[5] = {0x2b0000u + 0x6420u, 0x2d0000u + 0x2920u, 0x2b0000u + 0x7f20u, 0x2e0000u + 0x9a0u, 0x2d0000u + 0x39a0u};
        constexpr uint32_t kSubWord[5] = {0x2b0000u + 0x6380u, 0x2d0000u + 0x2880u, 0x2b0000u + 0x7e80u, 0x2e0000u + 0x900u, 0x2d0000u + 0x3900u};
        constexpr uint32_t kFileStr[5] = {0x2d0000u + 0x7438u, 0x2f0000u + 0x3c48u, 0x2e0000u - 0x7040u, 0x300000u + 0x1ec8u, 0x2f0000u + 0x4d48u};

        constexpr uint32_t S = 0x00900000u, F = 0x00918000u;
        constexpr uint32_t rec(unsigned i) { return 0x00910000u + 0x40u * i; }

        void setRec(unsigned i, uint32_t owner, uint32_t callback, uint32_t payload, uint32_t countdown, uint32_t next)
        {
            put32(rec(i), owner);
            put32(rec(i) + 4u, callback);
            put32(rec(i) + 8u, payload);
            put32(rec(i) + 0xcu, countdown);
            put32(rec(i) + 0x10u, next);
        }
        // the pending list R0..R(n-1) (next links), S's three words and the one free record F
        void setObject(unsigned n, uint32_t pending)
        {
            put32(S + 8u, F);
            put32(S + 0xcu, n == 0 ? 0u : rec(0));
            put32(S + 0x10u, pending);
            put32(F + 0x10u, 0u);
            put32(F, 0xf0f0f0f0u);
        }
        bool frameOk(const Seen &s)
        {
            // sd s0..s7 at 0..0x38, fp at 0x40, ra at 0x48
            const unsigned regs[9] = {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u};
            for (unsigned i = 0; i < 9u; ++i)
                if (s.frame[i] != pattern(regs[i]))
                    return false;
            return s.sp == kStack - 0x50u - kCalloutGap && s.frame[9] == kReturn;
        }
        bool cleared(unsigned i, uint32_t next)
        {
            return get32(rec(i)) == 0u && get32(rec(i) + 8u) == 0u && get32(rec(i) + 0xcu) == 0u && get32(rec(i) + 0x10u) == next;
        }
    }

    // C00019 without a heap release: callbacks, countdowns, list surgery.
    int runW115DelayedRecords()
    {
        const int before = counters().failures;
        GA2T_CHECK(kData_Heap_C00019 == kHeapObj[GA2_DISC] && kData_Word_C00019 == kSubWord[GA2_DISC] && kData_File_C00019 == kFileStr[GA2_DISC]);
        for (bool guest : {true, false})
        {
            // 1: countdowns reduced by count (a whole register: the high word is only used for the sign test)
            for (int64_t count : {int64_t{3}, int64_t{0x100000003ll}})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                setObject(5, 5u);
                setRec(0, 0x1u, 0u, 0x555u, 10u, rec(1));
                setRec(1, 0x92222222u, stubAddress(0), 0x91111111u, 2u, rec(2));
                setRec(2, 0x2u, 0u, 0u, 3u, rec(3));
                setRec(3, S, stubAddress(1), 0x1234u, 1u, rec(4));
                setRec(4, 0x3u, 0u, 0x777u, 7u, 0u);
                const uint64_t got = invoke<&Common_ExpireDelayedRecords_C00019>(env, guest, kAddr_Common_ExpireDelayedRecords_C00019, gptr<void>(S), count);
                GA2T_CHECK(got == 3u);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 2u);
                if (seen.size() == 2u)
                {
                    GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == sx(0x91111111u) && seen[0].a1 == sx(0x92222222u));
                    GA2T_CHECK(seen[1].stub == 1u && seen[1].a0 == 0x1234u && seen[1].a1 == S);
                    GA2T_CHECK(frameOk(seen[0]) && frameOk(seen[1]));
                }
                GA2T_CHECK(get32(S + 0x10u) == 2u && get32(S + 0xcu) == rec(0) && get32(S + 8u) == rec(3));
                GA2T_CHECK(get32(rec(0) + 0xcu) == 7u && get32(rec(0) + 0x10u) == rec(4) && get32(rec(4) + 0xcu) == 4u && get32(rec(4) + 0x10u) == 0u);
                GA2T_CHECK(get32(rec(0)) == 1u && get32(rec(0) + 8u) == 0x555u && get32(rec(4)) == 3u && get32(rec(4) + 8u) == 0x777u);
                GA2T_CHECK(cleared(3, rec(2)) && cleared(2, rec(1)) && cleared(1, F) && get32(F + 0x10u) == 0u);
                GA2T_CHECK(get32(rec(1) + 4u) == stubAddress(0) && get32(rec(3) + 4u) == stubAddress(1)); // the callback word stays
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
            // 2: a count of 0 or less (the whole register's sign) expires every record; the head moves with each one
            for (int64_t count : {int64_t{0}, int64_t{-7}, static_cast<int64_t>(0x8000000000000003ull)})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                setObject(3, 3u);
                setRec(0, 0, 0u, 0u, 5u, rec(1));
                setRec(1, 0, 0u, 0u, 6u, rec(2));
                setRec(2, 0, 0u, 0u, 0x7fffffffu, 0u);
                const uint64_t got = invoke<&Common_ExpireDelayedRecords_C00019>(env, guest, kAddr_Common_ExpireDelayedRecords_C00019, gptr<void>(S), count);
                GA2T_CHECK(got == 3u && stubs().seen.empty());
                GA2T_CHECK(get32(S + 0x10u) == 0u && get32(S + 0xcu) == 0u && get32(S + 8u) == rec(2));
                GA2T_CHECK(cleared(0, F) && cleared(1, rec(0)) && cleared(2, rec(1)));
                GA2T_CHECK(env.preserved());
            }
            // 3: the callback changes the record's next link: the unlink uses the new value, the walk goes on with the old one
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                setObject(5, 5u);
                setRec(0, 1u, 0u, 0x555u, 10u, rec(1));
                setRec(1, 2u, stubAddress(0), 0x666u, 2u, rec(2));
                setRec(2, 3u, 0u, 0u, 3u, rec(3));
                setRec(3, 4u, stubAddress(1), 0x777u, 1u, rec(4));
                setRec(4, 5u, 0u, 0x888u, 7u, 0u);
                stubs().effect = [](unsigned stub, R5900Context *) {
                    if (stub == 0u)
                        put32(rec(1) + 0x10u, rec(4));
                };
                const uint64_t got = invoke<&Common_ExpireDelayedRecords_C00019>(env, guest, kAddr_Common_ExpireDelayedRecords_C00019, gptr<void>(S), int64_t{3});
                GA2T_CHECK(got == 3u && stubs().seen.size() == 2u);
                GA2T_CHECK(get32(S + 0x10u) == 2u && get32(S + 0xcu) == rec(0) && get32(rec(0) + 0x10u) == rec(4));
                GA2T_CHECK(get32(S + 8u) == rec(3) && cleared(3, rec(2)) && cleared(2, rec(1)) && cleared(1, F));
                GA2T_CHECK(get32(rec(4) + 0xcu) == 4u && get32(rec(0) + 0xcu) == 7u);
                GA2T_CHECK(env.preserved());
            }
            // 4: nothing pending: nothing is touched and 0 is returned (the frame stores still happen)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                setObject(0, 7u);
                const uint64_t got = invoke<&Common_ExpireDelayedRecords_C00019>(env, guest, kAddr_Common_ExpireDelayedRecords_C00019, gptr<void>(S), int64_t{9});
                GA2T_CHECK(got == 0u && get32(S + 0x10u) == 7u && get32(S + 8u) == F && get32(S + 0xcu) == 0u);
                GA2T_CHECK(get64(kStack - 0x50u) == pattern(16u) && get64(kStack - 0x50u + 0x38u) == pattern(23u) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115DelayedRecords);

    namespace
    {
        using namespace t57env;
        constexpr uint32_t kHeapB = 0x00900000u + 0x200000u, kBlockB = kHeapB + 0x10000u, kSizeB = 0x8000u;
        constexpr uint32_t kSub = kHeapB + 0x40000u, kBlockSub = kSub + 0x10000u;

        std::vector<uint8_t> worldImage()
        {
            std::vector<uint8_t> image = heapImage57();
            const auto add = [&](uint32_t from, uint32_t bytes) { image.insert(image.end(), mem(from), mem(from) + bytes); };
            add(kHeapB - 0x100u, 0x300u);
            add(kBlockB, kSizeB + 0x40u);
            add(kSub - 0x100u, 0x300u);
            add(kBlockSub, kSizeB + 0x40u);
            return image;
        }
        struct Blocks
        {
            uint32_t a, b, c, d;
        };
        // The default heap, a sub-heap (the word at kData_Word_C00019) and a second heap, with one block each.
        Blocks buildWorld(Env57 &env)
        {
            env.reseed();
            seedHeap(kHeapB, kBlockB, kSizeB);
            seedHeap(kSub, kBlockSub, kSizeB);
            put32(kData_Word_C00019, kSub);
            Blocks blocks{};
            blocks.a = allocate57(0x80u).addr;
            blocks.b = C00022(gptr<void>(kSub), 0x80u, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            put32(blocks.b - 8u, get32(blocks.b - 8u) | 0x2000000u); // bit 25: made from the sub-heap
            blocks.c = C00022(gptr<void>(kHeapB), 0x80u, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            blocks.d = allocate57(0x80u).addr;
            return blocks;
        }
    }

    // C00019 releasing blocks through C00014: the default heap, the sub-heap (owner = default heap, bit 25 on the block, sub-heap
    // word set), another heap, and a default-heap block without bit 25 while the sub-heap word is set.
    int runW115DelayedRelease()
    {
        const int before = counters().failures;
        Env57 env;
        const Blocks b = buildWorld(env);
        const std::vector<uint8_t> start = worldImage();
        put32(S + 8u, F);
        put32(S + 0x10u, 5u);
        put32(S + 0xcu, rec(0));
        put32(F + 0x10u, 0u);
        const uint32_t def = kHeapObj[GA2_DISC];
        setRec(0, def, 0u, b.a, 1u, rec(1));
        setRec(1, def, 0u, b.b, 2u, rec(2));
        setRec(2, kHeapB, 0u, b.c, 2u, rec(3));
        setRec(3, def, 0u, 0x00a00000u, 9u, rec(4)); // kept
        setRec(4, def, 0u, b.d, 2u, 0u);
        const int32_t got = Common_ExpireDelayedRecords_C00019(gptr<void>(S), 2);
        GA2T_CHECK(got == 4);
        GA2T_CHECK(get32(S + 0x10u) == 1u && get32(S + 0xcu) == rec(3) && get32(rec(3) + 0x10u) == 0u && get32(rec(3) + 0xcu) == 7u);
        GA2T_CHECK(get32(S + 8u) == rec(4) && cleared(4, rec(2)) && cleared(2, rec(1)) && cleared(1, rec(0)) && cleared(0, F));
        GA2T_CHECK(get32(rec(3) + 8u) == 0x00a00000u && get32(rec(3)) == def);
        const std::vector<uint8_t> end = worldImage();
        GA2T_CHECK(end != start);
        // the oracle: C00014 on a fresh identical world, once per expired record in list order (owner, or the sub-heap word)
        const Blocks b2 = buildWorld(env);
        GA2T_CHECK(b2.a == b.a && b2.b == b.b && b2.c == b.c && b2.d == b.d && worldImage() == start);
        (void)C00014(gptr<void>(def), gptr<void>(b2.a), kFileStr[GA2_DISC], 0xdc6u);
        (void)C00014(gptr<void>(kSub), gptr<void>(b2.b), kFileStr[GA2_DISC], 0xdc6u);
        (void)C00014(gptr<void>(kHeapB), gptr<void>(b2.c), kFileStr[GA2_DISC], 0xdc6u);
        (void)C00014(gptr<void>(def), gptr<void>(b2.d), kFileStr[GA2_DISC], 0xdc6u);
        GA2T_CHECK(worldImage() == end);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115DelayedRelease);

    namespace
    {
        // C02633: the game object pointer (lui / lw offset), the record index word, the sub-object pointer in the record
        // (the lw ...($s2) offset) and the table the record lookup reads (Game_GetTableWord174: +0x174, +0x178 on eigou-1;
        // Game_GetTableWord178 on mugen-1 and eigou-2: +0x178)
        constexpr uint32_t kGamePtr[5] = {0x2d0000u - 0x3594u, 0x2f0000u - 0x7044u, 0x2d0000u - 0x1a74u, 0x2f0000u + 0x7070u, 0x2f0000u - 0x5f94u};
        constexpr uint32_t kIndexWord[5] = {0x544u, 0x554u, 0x544u, 0x5fcu, 0x554u};
        constexpr uint32_t kSubOffset[5] = {0x624u, 0x684u, 0x624u, 0x764u, 0x684u};
        constexpr uint32_t kTableBase[5] = {0x174u, 0x178u, 0x174u, 0x178u, 0x178u};

        float lerp(float a, float b, float t)
        {
            const float scaled = b * t;
            const float inverse = 1.0f - t;
            const float head = a * inverse;
            return head + scaled;
        }
    }

    // C02633: the clock at +0x158 clamps to its limit, t = clock / limit, three blends, one through the pointer of a vtable slot.
    int runW115TimedRamp()
    {
        const int before = counters().failures;
        constexpr uint32_t GAME = 0x00900000u, REC = 0x00901000u, REC2 = 0x00901400u, SUBO = 0x00902000u, SUB2 = 0x00902400u,
                           VT = 0x00903000u, VT2 = 0x00903400u, PTR = 0x00904000u, SELF = 0x00910000u;
        struct Case
        {
            float clock, limit, x, step;
            uint64_t flag;
        };
        const Case cases[] = {
            {0.25f, 1.0f, 3.0f, 0.5f, 0u},         {0.25f, 1.0f, 3.0f, 0.5f, 1u},
            {0.25f, 1.0f, 3.0f, 0.5f, 0x100000000ull}, {3.0f, 2.0f, 5.0f, 0.1f, 0u},
            {-1.0f, 2.0f, 1.5f, 0.75f, 1u},       {1.0f, 4.0f, 0.0f, 1.0e-3f, 0u},
            {0.5f, 0.5f, 2.0f, 1.0f, 1u},          {0.0f, 0.0f, 2.0f, 1.0f, 0u},
            {1.0f, 0.0f, 2.0f, 1.0f, 1u},          {1.0f, -2.0f, 2.0f, 1.0f, 0u},
            {1.0f, 3.0f, 2.0f, 1.0f, 0x8000000000000000ull},
        };
        const uint32_t idx = 5u, adjust = 0x18u;
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const uint32_t table = kTableBase[GA2_DISC], decoy = table == 0x174u ? 0x178u : 0x174u;
                put32(kGamePtr[GA2_DISC], GAME);
                put32(GAME + kIndexWord[GA2_DISC], idx);
                put32(GAME + table + 4u * idx, REC);
                put32(GAME + decoy + 4u * idx, REC2);
                put32(REC + kSubOffset[GA2_DISC], SUBO);
                put32(REC2 + kSubOffset[GA2_DISC], SUB2);
                vtableSlot(SUBO, VT, 0x68u, -static_cast<int16_t>(adjust), stubAddress(0));
                vtableSlot(SUB2, VT2, 0x68u, 0, stubAddress(1)); // reached only through the wrong table
                stubs().results[0] = {0x5500000000000000ull | PTR};
                stubs().results[1] = {PTR};
                put32(SELF + 0x158u, floatBitsOf(c.clock));
                put32(SELF + 0x15cu, floatBitsOf(c.limit));
                put32(SELF + 0x160u, floatBitsOf(c.x));
                put32(SELF + 0x164u, 0x11111111u);
                put32(SELF + 0x168u, 0x22222222u);
                put32(PTR, 0x33333333u);
                put32(PTR + 4u, 0x44444444u);
                (void)invoke<&Game_StepTimedRamp_C02633>(env, guest, kAddr_Game_StepTimedRamp_C02633, c.step, gptr<void>(SELF), c.flag);
                // the model of the listing
                const float clamped = c.limit < c.clock ? c.limit : c.clock;
                const float t = c.limit == 0.0f ? ((std::signbit(clamped) != std::signbit(c.limit)) ? -3.402823466e+38f : 3.402823466e+38f)
                                                : clamped / c.limit;
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u && seen[0].stub == 0u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(SUBO - adjust));
                    GA2T_CHECK(seen[0].sp == kStack - 0x40u - kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == pattern(17u) && seen[0].frame[2] == pattern(18u));
                    GA2T_CHECK(seen[0].frame[3] == kReturn);
                    GA2T_CHECK(static_cast<uint32_t>(seen[0].frame[4]) == 0x3f000000u + 20u && static_cast<uint32_t>(seen[0].frame[5]) == 0x3f000000u + 21u &&
                               static_cast<uint32_t>(seen[0].frame[6]) == 0x3f000000u + 22u); // swc1 f20, f21, f22 at 0x20, 0x28, 0x30
                    GA2T_CHECK(seen[0].f20 == 0u && seen[0].f21 == floatBitsOf(t) && seen[0].f22 == floatBitsOf(c.step));
                }
                if (c.limit != 0.0f)
                {
                    const bool flag = c.flag != 0u;
                    const float expect164 = flag ? lerp(0.0f, c.x, t) : lerp(c.x, 0.0f, t);
                    const float expect168 = flag ? lerp(10.0f, 0.0f, t) : lerp(0.0f, 10.0f, t);
                    const float expectPtr = flag ? lerp(1.0f, 0.0f, t) : lerp(0.0f, 1.0f, t);
                    GA2T_CHECK(get32(SELF + 0x164u) == floatBitsOf(expect164));
                    GA2T_CHECK(get32(SELF + 0x168u) == floatBitsOf(expect168));
                    GA2T_CHECK(get32(PTR) == floatBitsOf(expectPtr));
                }
                else
                {
                    GA2T_CHECK(get32(SELF + 0x164u) != 0x11111111u && get32(SELF + 0x168u) != 0x22222222u && get32(PTR) != 0x33333333u);
                }
                const float finalClock = clamped < c.limit ? clamped + c.step : clamped;
                GA2T_CHECK(get32(SELF + 0x158u) == floatBitsOf(finalClock));
                GA2T_CHECK(get32(SELF + 0x15cu) == floatBitsOf(c.limit) && get32(SELF + 0x160u) == floatBitsOf(c.x));
                GA2T_CHECK(get32(PTR + 4u) == 0x44444444u);
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW115TimedRamp);
}
GA2_END_DISC_NS
