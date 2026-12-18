// Art-free tests of the wave t71 small natives (compiled once per disc): the element loops C03220, the projected item gate C06923,
// the stream seek C07144, the Cg list stepper C07186, the slot gap timer C07206, the config window handler C01063, the reference
// replacer C01066, the record initialiser C01208, the Cg time/bit stepper C01369, the row copy C02033, the state slot update
// C02731 and the mode result C03608 (src/game/w_t71_small.cpp). Expected values are worked out from the instruction listings
// (dossiers), not from the sources under test; the per-disc offsets below are the listings'. The callees run for real: the Cg
// setters (kind at +8, flags at +0x10 with bit 30 for Cg_SetBit30, time float at +0x30 for Cg_SetTime of a kind 4 object whose
// description halfword at +0xe is the duration in 1/60 s, floats +0x60 / +0x64 for Cg_SetFloats60), Common_ReplaceReference_C00617
// (+0x28 of the object takes the value, the value's word +0x18 is incremented), the slot flag test (slot n = id & 0xff at
// manager + 0xa0 + 0x48 n, flags +8, id +0x10), the word getters and the stream seek.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t42.h"
#include "ga2/data_addr_wave_t71.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CtxGuard71
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard71()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        uint32_t fb(float f) { uint32_t v; std::memcpy(&v, &f, 4); return v; }
        float bf(uint32_t v) { float f; std::memcpy(&f, &v, 4); return f; }
        // The context of the call being served (a valid guest sp); the arena is cleared by beginCtx only (32 MB: not per case).
        void ctxOnly()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        void beginCtx()
        {
            installArena();
            ctxOnly();
        }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kSelf = 0x00800000u;
    }

    // ------------------------------------------------------------------------------------------------ C03220
    int runW71SkipVectorElementLoops()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        // The count of a vector with begin/end words b, e is the low 32 bits of ((e - b) >> 2) * 0xba2e8ba3 (signed shift); the
        // result is that count of the second vector (+0x150) when it is not positive, else 0. The first vector (+0x140) has no say.
        auto expected = [](uint32_t b, uint32_t e) {
            const int32_t span = static_cast<int32_t>(e - b) >> 2;
            const uint32_t product = static_cast<uint32_t>(static_cast<uint64_t>(static_cast<uint32_t>(span)) * 0xBA2E8BA3ull);
            const int32_t count = static_cast<int32_t>(product);
            return count > 0 ? 0 : count;
        };
        Rng rng(71);
        std::vector<std::pair<uint32_t, uint32_t>> pairs = {
            {0x1000u, 0x1000u}, {0x1000u, 0x1000u + 0x2Cu}, {0x1000u, 0x1000u + 0x2Cu * 5u}, {0x1000u + 0x2Cu, 0x1000u},
            {0x1000u + 0x2Cu * 7u, 0x1000u}, {0x1000u, 0x1010u}, {0x1010u, 0x1000u}, {0x1000u, 0x1003u}, {0x1000u, 0x1004u},
            {0u, 0x80000000u}, {0x80000000u, 0u}, {0u, 0xFFFFFFFCu}, {0xFFFFFFFCu, 4u}, {0u, 0x7FFFFFFCu}};
        for (int i = 0; i < 40; ++i)
            pairs.push_back({rng.next(), rng.next()});
        for (const auto &p : pairs)
        {
            beginCtx();
            std::memset(mem(kSelf), 0x6B, 0x200);
            W32(kSelf + 0x144, rng.next()); // first vector: arbitrary, large counts must cost nothing
            W32(kSelf + 0x148, rng.next());
            W32(kSelf + 0x154, p.first);
            W32(kSelf + 0x158, p.second);
            const auto start = snap(kSelf, 0x200);
            GA2T_CHECK(Game_SkipVectorElementLoops_C03220(gptr<void>(kSelf)) == expected(p.first, p.second));
            GA2T_CHECK(snap(kSelf, 0x200) == start);
        }
        // the vector at +0x140 / +0x150 is at fixed places: a count in the first one must not leak into the result
        beginCtx();
        W32(kSelf + 0x144, 0u);
        W32(kSelf + 0x148, 0u);
        W32(kSelf + 0x154, 0x1000u);
        W32(kSelf + 0x158, 0x1000u - 0x2Cu);
        GA2T_CHECK(Game_SkipVectorElementLoops_C03220(gptr<void>(kSelf)) == -1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71SkipVectorElementLoops);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06923
    int runW71CollectProjectedItemsIfRange10()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        // The fixture of tests/w_luna_C02338_tests.cpp (two facing items A and B, the scene at self + 0x650 here): with cap 2 and
        // radius 4 both are collected (B first: screen (322, 240), world x 2.0; then A: screen x 321, world x 1.0).
        constexpr uint32_t kGame = 0x00900000u, kOwner = 0x00910000u, kCandidates = 0x00a01000u, kBounds = 0x00a02000u,
                           kPoint = 0x00a03000u, kModelA = 0x00a10000u, kModelB = 0x00a11000u, kItemA = 0x00a20000u,
                           kItemB = 0x00a21000u, kScreen = 0x00b00000u, kWorld = 0x00b00100u, kScene = kSelf + 0x650u;
        auto WF = [](uint32_t a, float v) { W32(a, fb(v)); };
        auto identity = [&](uint32_t a) {
            for (unsigned i = 0; i < 4; ++i)
                WF(a + 0x14u * i, 1.0f);
        };
        auto item = [&](uint32_t obj, uint32_t model, float x) {
            W32(obj + 8, model);
            W32(obj + 0x8c, 1);
            identity(model + 0x90);
            WF(obj + 0xd0, x);
            WF(obj + 0xdc, 1.0f);
        };
        auto setup = [&](uint32_t range) {
            installArena();
            installContext().r[29] = _mm_cvtsi32_si128(0x01fc0000);
            W32(kData_GamePtr_2cca6c, kGame);
            W32(kSelf + 0x168, range);
            W32(kScene + 0x14, kOwner);
            W32(kOwner + 8, kGame);
            W32(kScene + 8, kCandidates);
            W32(kScene + 0xc, kCandidates + 8);
            W32(kCandidates, kItemA);
            W32(kCandidates + 4, kItemB);
            WF(kGame + 0x90, 1.0f);
            WF(kPoint, 4.0f);
            WF(kPoint + 12, 1.0f);
            item(kItemA, kModelA, 1.0f);
            item(kItemB, kModelB, 2.0f);
            const uint32_t projection = Game_FieldAddr4C0(gptr<void>(kGame)).addr;
            identity(projection);
            WF(projection + 0x30, 2048.0f);
            WF(projection + 0x34, 2048.0f);
            WF(kBounds, 321.0f);
            WF(kBounds + 4, 240.0f);
            WF(kBounds + 8, 322.0f);
            WF(kBounds + 12, 240.0f);
            W32(kScreen, 0x13579bdfu);
            W32(kScreen + 4, 0x2468ace0u);
            W32(kWorld, 0xdeadbeefu);
        };
        auto run = [&](int32_t cap, float radius) {
            return Game_CollectProjectedItemsIfRange10_C06923(radius, gptr<void>(kSelf), gptr<float>(kScreen), gptr<float>(kScreen + 0x80),
                                                             cap, gptr<float>(kBounds), gptr<float>(kPoint));
        };
        // the range base 10 covers the word +0x168 = 10 .. 49: the call is forwarded and its count returned
        for (uint32_t range : {10u, 11u, 25u, 49u})
        {
            setup(range);
            GA2T_CHECK(run(2, 4.0f) == 2);
            GA2T_CHECK(bf(R32(kScreen)) == 322.0f && bf(R32(kScreen + 4)) == 240.0f && bf(R32(kScreen + 8)) == 321.0f);
            GA2T_CHECK(bf(R32(kScreen + 0x80)) == 2.0f && bf(R32(kScreen + 0x90)) == 1.0f);
        }
        // the cap, the radius, the bounds and the point are the caller's: cap 1 stops after B, a small radius collects nothing
        setup(10u);
        GA2T_CHECK(run(1, 4.0f) == 1);
        GA2T_CHECK(bf(R32(kScreen)) == 322.0f && R32(kScreen + 8) == 0u);
        setup(10u);
        GA2T_CHECK(run(2, 3.0f) == 0);
        GA2T_CHECK(R32(kScreen) == 0x13579bdfu && R32(kScreen + 0x80) == 0u);
        // any other range base gives 0 and nothing is collected
        for (uint32_t range : {0u, 1u, 3u, 5u, 9u, 50u, 51u, 55u, 60u, 70u, 79u, 80u, 0xFFFFFFFFu, 0x8000000Au})
        {
            setup(range);
            GA2T_CHECK(run(2, 4.0f) == 0);
            GA2T_CHECK(R32(kScreen) == 0x13579bdfu && R32(kScreen + 4) == 0x2468ace0u && R32(kWorld) == 0xdeadbeefu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71CollectProjectedItemsIfRange10);

    namespace
    {
        constexpr uint32_t kHolder71 = 0x00900000u, kInner = 0x00801000u, kBlock = 0x00802000u, kBase = 0x00700000u;
        constexpr uint32_t kTable0 = 0x1234u, kSlotA = 0x00910000u, kSlotB = 0x00911000u;
        constexpr uint32_t kTab = 0x174; // Game_GetTableWord174 on these discs
        uint32_t tabAddr(int32_t idx) { return kHolder71 + kTab + 4u * static_cast<uint32_t>(idx); }
    }

    // ------------------------------------------------------------------------------------------------ C07144
    int runW71SeekIfSlotWord5ECIsByte0()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        // self -> inner -> block: the script byte 0 (Common_GetIndexedByte2) is at block + 2, the table word 0 at block + 4;
        // the seek moves inner +8 to base + table word 0 and clears +0x10. The holder state is the word +0x448, the slot index the
        // word +0x544 (a signed word), the slot table at +0x174.
        auto setup = [&](int8_t byte, uint32_t state, int32_t index, uint32_t slotWord5EC) {
            beginCtx();
            W32(kData_Holder_t71, kHolder71);
            W32(kSelf, kInner);
            W32(kInner + 4, kBase);
            W32(kInner + 8, kBlock);
            W32(kInner + 0x10, 0x55u);
            W8(kBlock + 2, static_cast<uint8_t>(byte));
            W32(kBlock + 4, kTable0);
            W32(kHolder71 + 0x448, state);
            W32(kHolder71 + 0x544, static_cast<uint32_t>(index));
            W32(tabAddr(0), kSlotB);
            W32(tabAddr(index + 1), kSlotB);
            W32(tabAddr(index - 1), kSlotB);
            W32(tabAddr(index), kSlotA);
            W32(kSlotA + 0x364, 1u);
            W32(kSlotA + 0x5EC, slotWord5EC);
            W32(kSlotB + 0x364, 1u);
            W32(kSlotB + 0x5EC, static_cast<uint32_t>(static_cast<int32_t>(byte)) + 1u);
        };
        auto seeked = [&]() { return R32(kInner + 8) == kBase + kTable0 && R32(kInner + 0x10) == 0u; };
        auto notSeeked = [&]() { return R32(kInner + 8) == kBlock && R32(kInner + 0x10) == 0x55u; };
        auto run = [&]() { return Game_SeekStreamIfSlotWord5ECIsByte0_C07144(gptr<void>(kSelf)); };
        for (int8_t b : {int8_t(0), int8_t(1), int8_t(127), int8_t(-1), int8_t(-128)})
            for (int32_t idx : {0, 3, 9, -1})
            {
                setup(b, 2u, idx, static_cast<uint32_t>(static_cast<int32_t>(b)));
                GA2T_CHECK(run() == 0u && seeked());
            }
        // the byte is signed: 0x80 (as a word) does not equal the byte -128, and neither does a word one off
        setup(-128, 2u, 3, 0x80u);
        GA2T_CHECK(run() == 0u && notSeeked());
        setup(5, 2u, 3, 6u);
        GA2T_CHECK(run() == 0u && notSeeked());
        setup(5, 2u, 3, 0x100000005u & 0xFFFFFFFFu);
        GA2T_CHECK(run() == 0u && seeked());
        // only the state 2 passes
        for (uint32_t state : {0u, 1u, 3u, 4u, 10u, 0x80000002u, 0xFFFFFFFFu, 0x20u})
        {
            setup(5, state, 3, 5u);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        // no slot, or a slot without the word +0x364
        setup(5, 2u, 3, 5u);
        W32(tabAddr(3), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        setup(5, 2u, 3, 5u);
        W32(kSlotA + 0x364, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        setup(5, 2u, 3, 5u);
        W32(kSlotA + 0x364, 0x80000000u);
        GA2T_CHECK(run() == 0u && seeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71SeekIfSlotWord5ECIsByte0);

    // ------------------------------------------------------------------------------------------------ C07186
    int runW71SetCgListFloats60()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        constexpr uint32_t kList = 0x00810000u, kObj = 0x00820000u;
        auto obj = [](uint32_t i) { return kObj + 0x100u * i; };
        // entries: kind 0, 1, 2 take the floats (+0x60 a, +0x64 b), kind 3 and a null entry take nothing
        auto setup = [&](uint32_t n) {
            beginCtx();
            W32(kData_Holder_t71, kHolder71);
            W32(kHolder71 + 0x458, 0x00930000u);
            std::memset(mem(kSelf), 0x31, 0x100);
            W32(kSelf + 4, kList);
            W32(kSelf + 8, kList + 4u * n);
            for (uint32_t i = 0; i < 8; ++i)
            {
                std::memset(mem(obj(i)), 0, 0x100);
                W32(kList + 4u * i, i == 4 ? 0u : obj(i));
                W32(obj(i) + 8, i == 3 ? 3u : (i % 3u));
                W32(obj(i) + 0x60, 0x11111111u);
                W32(obj(i) + 0x64, 0x22222222u);
            }
        };
        auto check = [&](uint32_t n, float a, float b) {
            for (uint32_t i = 0; i < 8; ++i)
            {
                const bool taken = i < n && i != 3 && i != 4;
                GA2T_CHECK(R32(obj(i) + 0x60) == (taken ? fb(a) : 0x11111111u));
                GA2T_CHECK(R32(obj(i) + 0x64) == (taken ? fb(b) : 0x22222222u));
            }
        };
        struct C { float a, b, expectB; };
        const C cases[] = {{1.5f, 2.5f, 2.5f},        {1.5f, -1.0f, 1.5f},    {-1.0f, -1.0f, -1.0f}, {0.0f, -1.0f, 0.0f},
                           {3.25f, 0.0f, 0.0f},       {3.25f, -0.0f, -0.0f},  {2.0f, bf(0xBF800001u), bf(0xBF800001u)},
                           {2.0f, bf(0xBF7FFFFFu), bf(0xBF7FFFFFu)}, {7.0f, 1.0f, 1.0f}};
        for (const C &c : cases)
            for (uint32_t n : {0u, 1u, 3u, 5u, 8u})
            {
                setup(n);
                const auto start = snap(kSelf, 0x100);
                Game_SetCgListFloats60W458_C07186(c.a, c.b, gptr<void>(kSelf));
                check(n, c.a, c.expectB);
                GA2T_CHECK(snap(kSelf, 0x100) == start);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71SetCgListFloats60);

    // ------------------------------------------------------------------------------------------------ C07206
    namespace
    {
        struct Env71
        {
            uint8_t *oldArena = ::ga2::g_arena;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            uint64_t oldCycles = ::ga2::g_env.liveCycles;
            PS2Runtime runtime;
            uint8_t *ram = nullptr;
            R5900Context *ctx = nullptr;
            bool ready = false;
            Env71()
            {
                ready = runtime.memory().initialize();
                if (!ready)
                    return;
                ram = runtime.memory().getRDRAM();
                R5900Context seed{};
                runtime.eeScheduler().reset(ram, seed);
                runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
                ctx = runtime.eeScheduler().currentContext();
                if (!ctx)
                {
                    ready = false;
                    return;
                }
                ::ga2::g_arena = ram;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.runtime = &runtime;
            }
            ~Env71()
            {
                ::ga2::g_arena = oldArena;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.liveCycles = oldCycles;
            }
        };
    }

    int runW71StepSlotGapTimer()
    {
        const int before = counters().failures;
        Env71 env;
        GA2T_CHECK(env.ready);
        if (!env.ready)
            return counters().failures - before;
        constexpr uint32_t kChild = 0x00a00000u, kGap = 0x00a01000u, kMgr = 0x00a02000u;
        // The slot manager is the global kData_SlotMgr_t71; slot n = id & 0xff lies at mgr + 0xa0 + 0x48 n (flags +8, id +0x10).
        // The gap object: n spans byte at +0, end halfword at +2, so with no span the answer is 1 while the frame
        // trunc(t * 60 + 0.5) is below the end halfword and 0 from then on. The child's word +0 bit 0 is set by the answer
        // when it differs; the word +0xa0 is cleared with it.
        auto setup = [&](uint32_t id, uint32_t slotId, uint32_t slotFlags, uint32_t gapEnd, uint32_t childWord) {
            auto &ctx = *env.ctx;
            ctx = R5900Context{};
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            ctx.r[31] = _mm_cvtsi64_si128(0x00101234);
            ctx.pc = 0x00100000u;
            std::memset(mem(kSelf), 0x44, 0x100);
            std::memset(mem(kChild), 0, 0x100);
            std::memset(mem(kGap), 0, 0x40);
            std::memset(mem(kMgr), 0, 0x400);
            W32(kData_SlotMgr_t71, kMgr);
            W32(kSelf + 0x10, kChild);
            W32(kSelf + 0x5C, 0x5C5C5C5Cu);
            W32(kSelf + 0x60, id);
            W32(kSelf + 0x64, kGap);
            W32(kSelf + 0x68, fb(0.5f));
            const uint32_t n = id & 0xFFu;
            if (n < 4u)
            {
                W32(kMgr + 0xA0u + 0x48u * n + 0x10u, slotId);
                W32(kMgr + 0xA0u + 0x48u * n + 8u, slotFlags);
            }
            W16(kGap + 2, static_cast<uint16_t>(gapEnd));
            W32(kChild, childWord);
            W32(kChild + 0xA0, 0xDEADBEEFu);
        };
        auto run = [&](float delta) { Game_StepSlotGapTimer_C07206(delta, gptr<void>(kSelf)); };
        // success: the flag bit 0 of the slot named by the id; the time grows, the answer decides the child's bit 0
        for (uint32_t id : {0x01u, 0x101u, 0x03u, 0xFFFFFF01u, 0x7FFFFF02u, 0x80000000u + 3u})
        {
            // frame 45 < 100: answer 1 (set); child word 0 -> 1, word +0xa0 cleared
            setup(id, id, 0x7u, 100u, 0u);
            run(0.25f);
            GA2T_CHECK(R32(kSelf + 0x68) == fb(0.5f + 0.25f));
            GA2T_CHECK(R32(kChild) == 1u && R32(kChild + 0xA0) == 0u);
            GA2T_CHECK(R32(kSelf + 0x60) == id && R32(kSelf + 0x64) == kGap && R32(kSelf + 0x5C) == 0x5C5C5C5Cu);
            // the answer equals the bit already there: nothing is cleared
            setup(id, id, 0x1u, 100u, 0x10u | 1u);
            run(0.25f);
            GA2T_CHECK(R32(kChild) == 0x11u && R32(kChild + 0xA0) == 0xDEADBEEFu);
            // frame 120 >= 100: answer 0, child bit 0 cleared (other bits kept) and the word +0xa0 cleared
            setup(id, id, 0x1u, 100u, 0x10u | 1u);
            run(1.5f);
            GA2T_CHECK(R32(kSelf + 0x68) == fb(0.5f + 1.5f));
            GA2T_CHECK(R32(kChild) == 0x10u && R32(kChild + 0xA0) == 0u);
            setup(id, id, 0x1u, 100u, 0x10u);
            run(1.5f);
            GA2T_CHECK(R32(kChild) == 0x10u && R32(kChild + 0xA0) == 0xDEADBEEFu);
        }
        // failure: the slot holds another id, or has its flag bit 0 clear, or the id names a slot number of 4 and more
        struct Fail { uint32_t id, slotId, flags; };
        const Fail fails[] = {{0x01u, 0x02u, 0x1u}, {0x01u, 0x01u, 0x0u}, {0x01u, 0x01u, 0x6u}, {0x04u, 0x04u, 0x1u},
                              {0xFFu, 0xFFu, 0x1u}, {0xFFFFFF01u, 0x00000001u, 0x1u}, {0x101u, 0x102u, 0x1u}};
        for (const Fail &f : fails)
        {
            setup(f.id, f.slotId, f.flags, 100u, 1u | 0x20u);
            run(0.25f);
            GA2T_CHECK(R32(kSelf + 0x60) == 0u && R32(kSelf + 0x5C) == 0xFFFFFFFFu && R32(kSelf + 0x64) == 0u);
            GA2T_CHECK(R32(kSelf + 0x68) == fb(0.5f)); // the time does not move
            GA2T_CHECK(R32(kChild) == 0x20u && R32(kChild + 0xA0) == 0u);
            setup(f.id, f.slotId, f.flags, 100u, 0x20u);
            run(0.25f);
            GA2T_CHECK(R32(kSelf + 0x60) == 0u && R32(kSelf + 0x5C) == 0xFFFFFFFFu && R32(kSelf + 0x64) == 0u);
            GA2T_CHECK(R32(kChild) == 0x20u && R32(kChild + 0xA0) == 0xDEADBEEFu);
        }
        // nothing at all happens without the gap object (+0x64) or without the id (+0x60)
        for (int which = 0; which < 2; ++which)
        {
            setup(0x01u, 0x01u, 0x1u, 100u, 0u);
            W32(kSelf + (which ? 0x60u : 0x64u), 0u);
            const auto start = snap(kSelf, 0x100);
            const auto childStart = snap(kChild, 0x100);
            run(0.25f);
            GA2T_CHECK(snap(kSelf, 0x100) == start && snap(kChild, 0x100) == childStart);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71StepSlotGapTimer);
#endif

    // ------------------------------------------------------------------------------------------------ C01063
    int runW71ConfigWin1Vfn8()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        // The getter words of the argument: Game_GetWord1F0 (+0x1f0, +0x1f8 mugen-1 / eigou-2, +0x258 eigou-1) and
        // Game_GetWord_C01540 (+0x1f4, +0x254 eigou-1). The first call of the listing (its result is compared with 0x1e) is
        // Game_GetWord1F0 on zettai / mugen-2 and Game_GetWord_C01540 on the other discs; the second (tested for zero) the other one.
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFirst = 0x254u, kSecond = 0x258u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kFirst = 0x1F4u, kSecond = 0x1F8u;
#else
        constexpr uint32_t kFirst = 0x1F0u, kSecond = 0x1F4u;
#endif
        constexpr uint32_t kArg = 0x00810000u;
        beginCtx();
        auto setup = [&](uint32_t w8, uint32_t g1, uint32_t g2) { // g1: the word compared with 0x1e, g2: the word tested for zero
            ctxOnly();
            std::memset(mem(kSelf), 0x77, 0x40);
            std::memset(mem(kArg), 0, 0x300);
            W32(kSelf + 8, w8);
            W32(kArg + kFirst, g1);
            W32(kArg + kSecond, g2);
        };
        auto run = [&](int64_t mode) { CConfigWin1_vfn_8(gptr<void>(kSelf), gptr<void>(kArg), mode); };
        const uint32_t g1s[] = {0u, 0x1Eu, 0x1Fu, 0x1Du, 0xFFFFFFFFu, 0x8000001Eu};
        const uint32_t g2s[] = {0u, 1u, 0xFFFFFFFFu, 0x80000000u, 0x1Eu};
        for (uint32_t g1 : g1s)
            for (uint32_t g2 : g2s)
            {
                // mode 0: the second getter non-zero or the first one not 0x1e only clears +8; both zero / 0x1e also store +0xc = 2
                setup(5u, g1, g2);
                run(0);
                GA2T_CHECK(R32(kSelf + 8) == 0u);
                GA2T_CHECK(R32(kSelf + 0xC) == ((g2 == 0u && g1 == 0x1Eu) ? 2u : 0x77777777u));
                // mode 1: +8 cleared and nothing else
                setup(5u, g1, g2);
                run(1);
                GA2T_CHECK(R32(kSelf + 8) == 0u && R32(kSelf + 0xC) == 0x77777777u);
                // other modes (a whole register): nothing changes
                for (int64_t mode : {int64_t(2), int64_t(-1), int64_t(0x100000000ll), int64_t(0x100000001ll), int64_t(INT64_MIN),
                                     int64_t(0x7FFFFFFFFFFFFFFFll), int64_t(0xFFFFFFFFll)})
                {
                    setup(5u, g1, g2);
                    const auto start = snap(kSelf, 0x40);
                    run(mode);
                    GA2T_CHECK(snap(kSelf, 0x40) == start);
                }
                // the word +8 zero: nothing for any mode
                for (int64_t mode : {int64_t(0), int64_t(1), int64_t(2)})
                {
                    setup(0u, g1, g2);
                    const auto start = snap(kSelf, 0x40);
                    run(mode);
                    GA2T_CHECK(snap(kSelf, 0x40) == start);
                }
            }
        // a non-zero +8 of any value counts (it is a word, not a flag)
        setup(0x80000000u, 0x1Eu, 0u);
        run(0);
        GA2T_CHECK(R32(kSelf + 8) == 0u && R32(kSelf + 0xC) == 2u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71ConfigWin1Vfn8);

    // ------------------------------------------------------------------------------------------------ C01066
    int runW71ReplaceThreeReferences()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        constexpr uint32_t kRef = 0x00810000u, kV34 = 0x00820000u, kV38 = 0x00821000u;
        auto ref = [](uint32_t i) { return kRef + 0x1000u * i; };
        // references at +0x28 + 4 i; the value is the word +0x38 for the entry the word +0x3c names, else the word +0x34
        auto setup = [&](uint32_t current, uint32_t present) {
            beginCtx();
            std::memset(mem(kSelf), 0x5A, 0x100);
            W32(kSelf + 0x20, 0x20202020u);
            W32(kSelf + 0x34, kV34);
            W32(kSelf + 0x38, kV38);
            W32(kSelf + 0x3C, current);
            for (uint32_t i = 0; i < 3; ++i)
            {
                W32(kSelf + 0x28 + 4 * i, (present >> i) & 1u ? ref(i) : 0u);
                W32(ref(i) + 8, 0u);
                W32(ref(i) + 0x28, 0u);
            }
            W32(kV34 + 0x18, 10u);
            W32(kV38 + 0x18, 20u);
        };
        for (uint32_t current : {0u, 1u, 2u, 3u, 0xFFFFFFFFu, 0x80000001u, 0x100u})
            for (uint32_t present = 0; present < 8; ++present)
            {
                setup(current, present);
                const auto start = snap(kSelf, 0x100);
                Game_ReplaceThreeReferences_C01066(gptr<void>(kSelf));
                GA2T_CHECK(snap(kSelf, 0x100) == start);
                uint32_t others = 0, named = 0;
                for (uint32_t i = 0; i < 3; ++i)
                {
                    if (!((present >> i) & 1u))
                        continue;
                    const bool isNamed = current == i;
                    GA2T_CHECK(R32(ref(i) + 0x28) == (isNamed ? kV38 : kV34));
                    (isNamed ? named : others) += 1u;
                }
                GA2T_CHECK(R32(kV34 + 0x18) == 10u + others && R32(kV38 + 0x18) == 20u + named);
            }
        // a busy reference (word +8 set) keeps its old content and takes no reference count
        setup(1u, 7u);
        W32(ref(1) + 8, 1u);
        Game_ReplaceThreeReferences_C01066(gptr<void>(kSelf));
        GA2T_CHECK(R32(ref(0) + 0x28) == kV34 && R32(ref(1) + 0x28) == 0u && R32(ref(2) + 0x28) == kV34);
        GA2T_CHECK(R32(kV34 + 0x18) == 12u && R32(kV38 + 0x18) == 20u);
        // a zero value takes nothing and stores zero
        setup(1u, 7u);
        W32(kSelf + 0x34, 0u);
        Game_ReplaceThreeReferences_C01066(gptr<void>(kSelf));
        GA2T_CHECK(R32(ref(0) + 0x28) == 0u && R32(ref(1) + 0x28) == kV38 && R32(ref(2) + 0x28) == 0u);
        GA2T_CHECK(R32(kV38 + 0x18) == 21u && R32(kV34 + 0x18) == 10u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71ReplaceThreeReferences);

    // ------------------------------------------------------------------------------------------------ C01208
    int runW71InitFloatRecord()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        beginCtx();
        // the tuple of Game_StoreFloatTuple_C01209 (four float words at +0x6c on zettai / mugen-2, +0x7c elsewhere)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTuple = 0x6Cu, kBlock = 0x14u;
#else
        constexpr uint32_t kTuple = 0x7Cu, kBlock = 0x1Cu;
#endif
        std::vector<uint8_t> expect(0x100, 0xAB);
        auto put = [&](uint32_t off, uint32_t v) { std::memcpy(expect.data() + off, &v, 4); };
        std::memset(mem(kSelf), 0xAB, 0x100);
        // a non-zero byte block is cleared (0x40 bytes), everything around it is kept
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        put(0, 0u);
        put(0x54, 0u);
        put(0x60, 0x3F800000u);
        put(0x58, 0u);
        put(0xC, 1u);
        put(0x5C, 0u);
        put(4, 0u);
        put(8, 1u);
#else
        put(0, 0u);
        put(0x5C, 0u);
        put(0x60, 0u);
        put(0x64, 0u);
        put(0x70, 0x3F800000u);
        put(0x68, 0u);
        put(0x18, 1u);
        put(0x6C, 0u);
        put(4, 0u);
        put(8, 0u);
        put(0xC, 1u);
        put(0x10, 1u);
#endif
        put(kTuple + 0, 0x3D4CCCCCu);
        put(kTuple + 4, 0x3D4CCCCCu);
        put(kTuple + 8, 0xBDEEEEEEu);
        put(kTuple + 12, 0x3DEEEEEEu);
        std::memset(expect.data() + kBlock, 0, 0x40);
        const gptr<void> result = Game_InitFloatRecord_C01208(gptr<void>(kSelf));
        GA2T_CHECK(result.addr == kSelf + kBlock);
        GA2T_CHECK(snap(kSelf, 0x100) == expect);
        GA2T_CHECK(R32(kSelf + 0x100) == 0u); // the arena is zero beyond the record
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71InitFloatRecord);

    // ------------------------------------------------------------------------------------------------ C01369
    int runW71StepCgTimeAndBit30()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        // time word, three entry words at +kObjects (two, then the third at +8), the flag word
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTime = 0xE38u, kObjects = 0x180u, kFlag = 0xE44u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTime = 0x10A4u, kObjects = 0x148u, kFlag = 0x10B4u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kTime = 0xE3Cu, kObjects = 0x180u, kFlag = 0xE48u;
#else
        constexpr uint32_t kTime = 0xCFCu, kObjects = 0x110u, kFlag = 0xD08u;
#endif
        constexpr uint32_t kMgr = 0x00890000u, kTimed = 0x00810000u, kDesc = 0x00811000u, kO1 = 0x00820000u, kO2 = 0x00821000u,
                           kO3 = 0x00822000u;
        const float sixtieth = bf(0x3C888888u);
        beginCtx();
        auto setup = [&](uint32_t timed, int32_t timeWord, uint32_t flag, uint32_t flags0) {
            ctxOnly();
            std::memset(mem(kSelf), 0x19, 0x1200);
            W32(kSelf, kMgr);
            W32(kSelf + 4, timed);
            W32(kSelf + kTime, static_cast<uint32_t>(timeWord));
            W32(kSelf + kFlag, flag);
            W32(kSelf + kObjects, kO1);
            W32(kSelf + kObjects + 4, kO2);
            W32(kSelf + kObjects + 8, kO3);
            std::memset(mem(kTimed), 0, 0x100);
            W32(kTimed + 8, 4u);          // kind 4
            W32(kTimed + 0x10, 0x11u);
            W32(kTimed + 0x28, kDesc);
            W32(kTimed + 0x30, 0x77777777u);
            W16(kDesc + 0xE, 600u);        // duration 600 / 60 s
            for (uint32_t o : {kO1, kO2, kO3})
                W32(o + 0x10, flags0);
        };
        auto expectTime = [&](int32_t word) {
            const float dur = 600.0f * sixtieth;
            const float t = static_cast<float>(word) * sixtieth;
            if (!(t < dur) ? dur < 0.0f : t < 0.0f)
                return 0u;
            return fb(t < dur ? t : dur);
        };
        for (int32_t word : {0, 1, 30, 599, 600, 601, 100000, -1, -30, INT32_MIN, INT32_MAX})
            for (uint32_t flag : {0u, 1u, 5u, 0x80000000u, 0xFFFFFFFFu})
                for (uint32_t flags0 : {0u, 0xFFFFFFFFu, 0x40000000u, 0xA5A5A5A5u})
                {
                    setup(kTimed, word, flag, flags0);
                    Game_StepCgTimeAndBit30_C01369(gptr<void>(kSelf));
                    GA2T_CHECK(R32(kTimed + 0x30) == expectTime(word));
                    GA2T_CHECK(R32(kTimed + 0x10) == (0x11u | 0x800u));
                    const uint32_t set = flags0 | 0x40000000u, clear = flags0 & 0xBFFFFFFFu;
                    GA2T_CHECK(R32(kO1 + 0x10) == (flag == 0u ? set : clear));
                    GA2T_CHECK(R32(kO2 + 0x10) == (flag == 0u ? set : clear));
                    GA2T_CHECK(R32(kO3 + 0x10) == (flag != 0u ? set : clear));
                }
        // without the timed object nothing happens at all (the other objects keep their flags)
        setup(0u, 30, 0u, 0xA5A5A5A5u);
        const auto start = snap(kSelf, 0x1200);
        Game_StepCgTimeAndBit30_C01369(gptr<void>(kSelf));
        GA2T_CHECK(snap(kSelf, 0x1200) == start && R32(kO1 + 0x10) == 0xA5A5A5A5u && R32(kO3 + 0x10) == 0xA5A5A5A5u);
        // a null entry is refused by Cg_SetBit30 (nothing else changes)
        setup(kTimed, 30, 0u, 0u);
        W32(kSelf + kObjects + 4, 0u);
        Game_StepCgTimeAndBit30_C01369(gptr<void>(kSelf));
        GA2T_CHECK(R32(kO1 + 0x10) == 0x40000000u && R32(kO2 + 0x10) == 0u && R32(kO3 + 0x10) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71StepCgTimeAndBit30);

    // ------------------------------------------------------------------------------------------------ C02033
    int runW71CopyRowAndSumVector()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRow = 0x710u, kVec = 0x180u, kCopy = 0x190u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRow = 0x870u, kVec = 0x190u, kCopy = 0x1A0u;
#else
        constexpr uint32_t kRow = 0x780u, kVec = 0x190u, kCopy = 0x1A0u;
#endif
        constexpr uint32_t kTable = 0x00810000u, kOther = 0x00820000u;
        beginCtx();
        std::memset(mem(kSelf), 0x5A, 0x200);
        W32(kSelf + 0x54, kTable);
        W32(kSelf + 0x58, kOther);
        W32(kOther + 0xD0, 0u);
        for (uint32_t i = 0; i < 0x40; ++i)
            W8(kTable + kRow + i, static_cast<uint8_t>(0x80u + i));
        const float vec[4] = {1.5f, -2.25f, 1000.0f, 0.0f};
        const uint32_t vecW = 0x7FC12345u; // a NaN payload: the w lane of the sum is the vector's own
        for (uint32_t i = 0; i < 3; ++i)
            W32(kTable + kVec + 4 * i, fb(vec[i]));
        W32(kTable + kVec + 12, vecW);
        for (uint32_t i = 0; i < 16; ++i)
            W8(kTable + kCopy + i, static_cast<uint8_t>(0xC0u + i));
        W32(kSelf + 0xDC, 0x3F000000u); // the w lane of the added vector is not used
        // the randomiser (C02035) adds a row of its table and a spread of its scale: non-zero values make the sum observable
        for (uint32_t i = 0; i < 20; ++i)
            W32(kData_Table_RandomRows_C02035 + 4 * i, fb(1.0f + static_cast<float>(i)));
        W32(kData_Float_RandomScale_C02035, fb(4.0f));
        std::memset(mem(kSelf + 0x70), 0x5A, 0x60);
        const uint32_t result = Game_CopyRowAndSumVector_C02033(gptr<void>(kSelf));
        GA2T_CHECK(result == 1u);
        // Game_RandomizeFloatRow_C02035 filled +0xd0 .. +0xd8: the sum is (vector + that), w from the vector
        float added[3];
        for (uint32_t i = 0; i < 3; ++i)
            added[i] = bf(R32(kSelf + 0xD0 + 4 * i));
        for (uint32_t i = 0; i < 3; ++i)
            GA2T_CHECK(R32(kSelf + 0xA0 + 4 * i) == fb(vec[i] + added[i]));
        GA2T_CHECK(R32(kSelf + 0xAC) == vecW);
        // the first 0x30 bytes of the row land at +0x70 (the rest of the 0x40 byte copy is overwritten by the sum)
        for (uint32_t i = 0; i < 0x30; ++i)
            GA2T_CHECK(*mem(kSelf + 0x70 + i) == static_cast<uint8_t>(0x80u + i));
        for (uint32_t i = 0; i < 0x10; ++i)
        {
            GA2T_CHECK(*mem(kSelf + 0xB0 + i) == 0x5Au); // between the copies
            GA2T_CHECK(*mem(kSelf + 0xC0 + i) == static_cast<uint8_t>(0xC0u + i));
        }
        GA2T_CHECK(R32(kSelf + 0xF4) != 0x5A5A5A5Au); // the randomiser ran (it stores a random float at +0xf4)
        GA2T_CHECK(R32(kSelf + 0x48) == 2u && R32(kOther + 0xD0) == 1u);
        GA2T_CHECK(R32(kSelf + 0x54) == kTable && R32(kSelf + 0x58) == kOther && R32(kSelf + 0xDC) == 0x3F000000u);
        // vf4 holds the sum and vf5 the added vector
        alignas(16) uint32_t v4[4], v5[4];
        _mm_store_si128(reinterpret_cast<__m128i *>(v4), _mm_castps_si128(::ga2::g_env.ctx->vu0_vf[4]));
        _mm_store_si128(reinterpret_cast<__m128i *>(v5), _mm_castps_si128(::ga2::g_env.ctx->vu0_vf[5]));
        for (uint32_t i = 0; i < 3; ++i)
            GA2T_CHECK(v4[i] == fb(vec[i] + added[i]));
        GA2T_CHECK(v4[3] == vecW);
        for (uint32_t i = 0; i < 3; ++i)
            GA2T_CHECK(v5[i] == fb(added[i]));
        GA2T_CHECK(v5[3] == 0x3F000000u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71CopyRowAndSumVector);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02731
    int runW71UpdateSlot190ByState()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        // the state word of Game_GetWord2F4 (+0x334 mugen-1 / eigou-2, +0x354 eigou-1) and the flag word (+0x340, +0x360 eigou-1)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x354u, kFlag = 0x360u;
#else
        constexpr uint32_t kState = 0x334u, kFlag = 0x340u;
#endif
        constexpr uint32_t kObject = 0x00900000u;
        beginCtx();
        auto setup = [&](uint32_t object, uint32_t state, uint32_t flag) {
            ctxOnly();
            std::memset(mem(kSelf), 0x37, 0x200);
            std::memset(mem(kObject), 0x21, 0x400);
            W32(kData_Ptr_C02731, object);
            W32(kObject + kState, state);
            W32(kObject + kFlag, flag);
        };
        for (uint32_t state : {0u, 1u, 2u, 3u, 4u, 5u, 0xFFFFFFFFu, 0x80000002u, 0x80000003u, 0x20u, 0x30u})
            for (uint32_t flag : {0u, 1u, 0x80000000u, 0xFFFFFFFFu})
            {
                setup(kObject, state, flag);
                const auto start = snap(kSelf, 0x200);
                const auto objStart = snap(kObject, 0x400);
                const uint32_t r = Game_UpdateSlot190ByState_C02731(gptr<void>(kSelf));
                const bool yes = (state == 2u || state == 3u) && flag != 0u;
                GA2T_CHECK(r == (yes ? 1u : 0u));
                GA2T_CHECK(R32(kSelf + 0x190) == (yes ? 2u : 0xFFFFFFFFu));
                auto expect = start;
                const uint32_t v = yes ? 2u : 0xFFFFFFFFu;
                std::memcpy(expect.data() + 0x190, &v, 4);
                GA2T_CHECK(snap(kSelf, 0x200) == expect);
                GA2T_CHECK(snap(kObject, 0x400) == objStart);
            }
        // no object: -1 and 0
        setup(0u, 2u, 1u);
        GA2T_CHECK(Game_UpdateSlot190ByState_C02731(gptr<void>(kSelf)) == 0u && R32(kSelf + 0x190) == 0xFFFFFFFFu);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71UpdateSlot190ByState);
#endif

    // ------------------------------------------------------------------------------------------------ C03608
    int runW71SelectModeResult()
    {
        CtxGuard71 guard;
        const int before = counters().failures;
        constexpr int64_t kIndexes[] = {0, 1, 2, 5, 100, 0x7FFFFFFF, 0x80000000ll, 0xFFFFFFFFll, 0x100000000ll, 0x100000005ll,
                                        -1, -2, -100, int64_t(INT32_MIN), -0x80000001ll, INT64_MIN, INT64_MAX, int64_t(-0x100000000ll)};
        auto idx32 = [](int64_t index) { return static_cast<int32_t>(static_cast<uint32_t>(index)); };
        beginCtx();
        for (uint32_t word48 : {0u, 4u, 0x200u, 0x204u, 0xFFFFFFFFu, 0xFFFFFDFBu, 0x10u})
        {
            const bool bit2 = (word48 & 4u) != 0u, bit9 = (word48 & 0x200u) != 0u;
            for (uint32_t modeHigh : {0u, 0x10u, 0xFFFFFFF8u, 0x100u})
                for (uint32_t modeLow = 0; modeLow < 8; ++modeLow)
                    for (int64_t index : kIndexes)
                        for (uint64_t flag : {uint64_t(0), uint64_t(1), uint64_t(0x100000000ull), uint64_t(0x8000000000000000ull)})
                        {
                            W32(kSelf + 0x48, word48);
                            const uint32_t mode = modeHigh | modeLow;
                            int32_t expected;
#if GA2_DISC_IS(EIGOU_1)
                            const uint32_t m = mode & 7u;
                            if (m == 3u)
                                expected = 12;
                            else if (m == 2u || m == 4u)
                                expected = index >= 0 ? idx32(index) + 14 : 13;
                            else if (flag != 0u)
                                expected = 6;
                            else if (index < 0)
                                expected = bit2 ? 0 : 6;
                            else
                                expected = bit9 ? 3 : idx32(index) + 1;
#else
                            const uint32_t m = mode & 3u;
                            if (m == 3u)
                                expected = 10;
                            else if (m == 2u)
                                expected = index >= 0 ? idx32(index) + 12 : 11;
                            else if (index < 0)
                                expected = bit2 ? 0 : 4;
                            else
                                expected = bit9 ? 2 : idx32(index) + 1;
#endif
                            GA2T_CHECK(Game_SelectModeResult_C03608(gptr<void>(kSelf), mode, index, flag) == expected);
                        }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW71SelectModeResult);
}
GA2_END_DISC_NS
