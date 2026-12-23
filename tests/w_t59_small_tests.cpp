// Art-free tests of the wave t59 small natives (compiled once per disc): the pool node release of an entry table (C01187), the
// LOD model element reset (C02343), the CG list hiding (C02200), the limited float step (C03077), the entry vector destructor (C04082)
// and the crossing test with the grid resolver tail call (C01770). Expected values are worked out from the instruction listings
// (dossiers); the callees run for real (heap fixture as in tests/w_t53_c_tests.cpp) and the per-disc numbers below are the listings'
// lui / addiu pairs and offsets, not the sources under test.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t59.h"
#include "ga2/vu0.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t pair59(uint32_t high, int32_t low) { return (high << 16) + static_cast<uint32_t>(low); }
        constexpr uint32_t kPool = 0x900000u;
        constexpr uint32_t kGrow = 0xA00u; // the free block of the fixture is enlarged by this much (its size words and footer follow)
        constexpr uint32_t kPoolBytes = 0x1000u + kGrow;
        uint32_t w59(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        void put59(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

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

        // The heap fixture of tests/w_t53_c_tests.cpp: a real memory map and scheduler context, the default heap of the disc reseeded
        // with one free block at kPool + 0x200; body(ctx, seed) runs inside it.
        template <class F>
        [[maybe_unused]] int withHeap59(F body)
        {
            const int before = counters().failures;
            auto *oldRam = ::ga2::g_env.rdram;
            auto *oldCtx = ::ga2::g_env.ctx;
            auto *oldArena = ::ga2::g_arena;
            auto *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime rt;
            GA2T_CHECK(rt.memory().initialize());
            if (rt.memory().getRDRAM())
            {
                auto *ram = rt.memory().getRDRAM();
                R5900Context initial{};
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                auto *ctx = rt.eeScheduler().currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.ctx = ctx;
                    ::ga2::g_env.runtime = &rt;
                    ::ga2::g_arena = ram;
                    auto seed = [&]() {
                        ::ga2::abi::setScalarReg(ctx->r[29], 0x1fc0000u);
                        ::ga2::abi::setScalarReg(ctx->r[31], 0x12345678u);
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool;
                        for (uint32_t o = 0; o < 0x70u; o += 4u) put59(h + o, 0u);
                        put59(debug[GA2_DISC], UINT32_MAX);
                        put59(debug[GA2_DISC] + 4u, 0u);
                        put59(debug[GA2_DISC] + 8u, 0u);
                        put59(h + 0x20u, base + 0x200u);
                        put59(h + 0x24u, 0x1a0u + kGrow);
                        put59(h + 0x28u, base + 0x210u);
                        put59(h + 0x2cu, 1u);
                        put59(h + 0x3cu, 0x180u + kGrow);
                        put59(h + 0x40u, 0x190u + kGrow);
                        put59(h + 0x44u, 0x180u + kGrow);
                        put59(h + 0x48u, 1u);
                        put59(h + 0x5cu, 0xffffu);
                        put59(h + 0x60u, 0xffffu);
                        put59(base + 0x200u, 0u);
                        put59(base + 0x204u, 0u);
                        put59(base + 0x208u, 3u);
                        put59(base + 0x20cu, 0x180u + kGrow);
                        put59(base + 0x210u, 0u);
                        put59(base + 0x214u, 0u);
                        put59(base + 0x218u, 0u);
                        put59(base + 0x21cu, 0x180u + kGrow);
                        put59(base + 0x390u + kGrow, 0x180u + kGrow);
                        put59(base + 0x398u + kGrow, 1u);
                        put59(base + 0x39cu + kGrow, 0u);
                    };
                    seed();
                    body(ctx, seed);
                }
            }
            ::ga2::g_env.rdram = oldRam;
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.runtime = oldRuntime;
            return counters().failures - before;
        }
    } // namespace

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C01187
    int runW59ReleaseEntryPoolNodes()
    {
        GA2T_CHECK(kData_Obj_NodePool_C00038 == 0x2E0A10u); // the listing of C00195 on eigou-1 (t40 tests)
        constexpr uint32_t self = 0x00A30000u, table = 0x00A40000u, poolNodes = 0x00A20000u;
        constexpr uint32_t tag = 0x10B910u - 0x20u; // the listing of C00195 on eigou-1 (0x10b910), minus 0x20
        return withHeap59([&](R5900Context *, auto &&seed) {
            const uint32_t pool = kData_Obj_NodePool_C00038;
            uint32_t n[8];
            auto setup = [&](int32_t count, std::vector<uint32_t> payloads) {
                seed();
                std::memset(mem(poolNodes), 0, 0x400);
                for (uint32_t i = 0; i < 8; ++i)
                    n[i] = poolNodes + 0x40 * i;
                put59(pool + 8, n[0]);
                put59(pool + 0xc, 0u);
                put59(pool + 0x10, 6u);
                put59(pool + 0x14, 1u);
                for (uint32_t i = 0; i < 8; ++i)
                    put59(n[i] + 0x10, i + 1 < 8 ? n[i + 1] : 0u);
                for (uint32_t o = 0; o < 0x150u * 6u; o += 4)
                    put59(table + o, 0x5A5A5A5Au);
                for (size_t i = 0; i < payloads.size(); ++i)
                    put59(table + 0x150u * static_cast<uint32_t>(i) + 0x14Cu, payloads[i]);
                put59(self + 0x28, static_cast<uint32_t>(count));
                put59(self + 0x34, table);
            };
            auto entryIntact = [&](uint32_t i) { return w59(table + 0x150u * i) == 0x5A5A5A5Au && w59(table + 0x150u * i + 0x148u) == 0x5A5A5A5Au; };
            const std::vector<uint32_t> payloads = {0x00C03000u, 0u, 0x00C03100u, 0x80000010u, 0x00C03200u};
            // five entries: four non-zero words are released in order and cleared; the others of the entries stay
            setup(5, payloads);
            Game_ReleaseEntryPoolNodes_C01187(gptr<void>(self));
            const uint32_t expect[4] = {0x00C03000u, 0x00C03100u, 0x80000010u, 0x00C03200u};
            for (uint32_t j = 0; j < 4; ++j)
            {
                GA2T_CHECK(w59(n[j]) == 0u && w59(n[j] + 4) == tag && w59(n[j] + 8) == expect[j] && w59(n[j] + 0xc) == 2u);
                GA2T_CHECK(w59(n[j] + 0x10) == (j == 0 ? 0u : n[j - 1]));
            }
            GA2T_CHECK(w59(pool + 8) == n[4] && w59(pool + 0xc) == n[3] && w59(pool + 0x10) == 10u && w59(pool + 0x14) == 10u);
            for (uint32_t i = 0; i < 5; ++i)
                GA2T_CHECK(w59(table + 0x150u * i + 0x14Cu) == 0u && entryIntact(i));
            GA2T_CHECK(w59(table + 0x150u * 5 + 0x14Cu) == 0x5A5A5A5Au);
            // a count of 2: only the first two entries
            setup(2, payloads);
            Game_ReleaseEntryPoolNodes_C01187(gptr<void>(self));
            GA2T_CHECK(w59(n[0] + 8) == 0x00C03000u && w59(n[1] + 8) == 0u && w59(pool + 8) == n[1] && w59(pool + 0xc) == n[0] && w59(pool + 0x10) == 7u);
            GA2T_CHECK(w59(table + 0x14Cu) == 0u && w59(table + 0x150u + 0x14Cu) == 0u && w59(table + 0x150u * 2 + 0x14Cu) == 0x00C03100u);
            // a count of 1 releases only the first
            setup(1, payloads);
            Game_ReleaseEntryPoolNodes_C01187(gptr<void>(self));
            GA2T_CHECK(w59(pool + 0x10) == 7u && w59(table + 0x14Cu) == 0u && w59(table + 0x150u + 0x14Cu) == 0u && w59(table + 0x150u * 3 + 0x14Cu) == 0x80000010u);
            // a count of 0, a negative count and the minimum: nothing at all
            for (int32_t count : {0, -1, static_cast<int32_t>(0x80000000u)})
            {
                setup(count, payloads);
                Game_ReleaseEntryPoolNodes_C01187(gptr<void>(self));
                GA2T_CHECK(w59(pool + 8) == n[0] && w59(pool + 0xc) == 0u && w59(pool + 0x10) == 6u && w59(table + 0x14Cu) == 0x00C03000u);
            }
        });
    }
    GA2T_REGISTER(runW59ReleaseEntryPoolNodes);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02343
    int runW59ResetLodModelElement()
    {
        constexpr uint32_t e = 0x00830000u, o0 = 0x00840000u, tab = 0x00850000u, ent = 0x00860000u;
        return withHeap59([&](R5900Context *ctx, auto &&) {
            auto fill = [&](uint32_t a, uint32_t bytes, uint32_t v) {
                for (uint32_t o = 0; o < bytes; o += 4)
                    put59(a + o, v);
            };
            auto lanes = [&](unsigned r, float (&out)[4]) { std::memcpy(out, &ctx->vu0_vf[r], 16); };
            auto prepare = [&]() {
                ctx->vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                for (unsigned r = 4; r < 8; ++r)
                    ctx->vu0_vf[r] = _mm_set1_ps(9.0f);
                fill(e, 0x100, 0x5A5A5A5Au);
                fill(o0, 0x120, 0x5A5A5A5Au);
                put59(e + 0x90, 0x11111111u);
                put59(e + 8, o0);
                put59(o0 + 0x44, tab);
                put59(o0 + 0x48, tab + 4);
                put59(tab, ent);
                put59(ent + 4, 0xFFFFFFFFu); // negative state: Common_SelectEntryByIndex stops after storing the index
            };
            auto checkElement = [&]() {
                GA2T_CHECK(w59(e + 0x94) == 0u && w59(e + 0xC0) == 0u && w59(e + 0x9C) == 0u && w59(e + 0xBC) == 0u && w59(e + 0xE4) == 0u);
                GA2T_CHECK(w59(e + 0xAC) == 1u && w59(e + 0x98) == 1u && w59(e + 0x8C) == 0x11111111u && w59(e + 0x90) == 0x11111111u);
                const uint32_t one = 0x3F800000u;
                for (uint32_t row = 0; row < 4; ++row)
                    for (uint32_t col = 0; col < 4; ++col)
                        GA2T_CHECK(w59(e + 0x40 + row * 16 + col * 4) == (row == col ? one : 0u));
                // the words around the written ones keep their fill
                GA2T_CHECK(w59(e + 0x88) == 0x5A5A5A5Au && w59(e + 0x84) == 0x5A5A5A5Au && w59(e + 0x80) == 0x5A5A5A5Au && w59(e + 0xA0) == 0x5A5A5A5Au);
                GA2T_CHECK(w59(e + 0xB0) == 0x5A5A5A5Au && w59(e + 0xC4) == 0x5A5A5A5Au && w59(e + 0xE8) == 0x5A5A5A5Au && w59(e + 0xF0) == 0x5A5A5A5Au);
                GA2T_CHECK(w59(e + 0x3C) == 0x5A5A5A5Au && w59(e + 0x00) == 0x5A5A5A5Au);
                // the registers vf4 .. vf7 hold the identity rows
                const float rows[4][4] = {{0, 0, 0, 1}, {0, 0, 1, 0}, {0, 1, 0, 0}, {1, 0, 0, 0}};
                for (unsigned r = 0; r < 4; ++r)
                {
                    float l[4];
                    lanes(4 + r, l);
                    for (unsigned k = 0; k < 4; ++k)
                        GA2T_CHECK(bitsOf(l[k]) == bitsOf(rows[r][k]));
                }
            };
            // one entry in the list of the object at +8 of the element + 4's word: CLODModel_vfn_5(element + 4, 0) runs
            prepare();
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5], 1u); // the index of vfn_5 is the native's 0, not what a1 held
            Game_ResetLodModelElement_C02343(gptr<void>(e));
            checkElement();
            GA2T_CHECK(w59(o0 + 0x50) == 0u && w59(o0 + 0x100) == 0u);
            // no object: the count is 0 and vfn_5 does not run
            prepare();
            put59(e + 8, 0u);
            Game_ResetLodModelElement_C02343(gptr<void>(e));
            checkElement();
            GA2T_CHECK(w59(o0 + 0x50) == 0x5A5A5A5Au && w59(o0 + 0x100) == 0x5A5A5A5Au);
            // a list whose end is below its begin counts negative: vfn_5 does not run
            prepare();
            put59(o0 + 0x44, tab + 8);
            put59(o0 + 0x48, tab);
            Game_ResetLodModelElement_C02343(gptr<void>(e));
            checkElement();
            GA2T_CHECK(w59(o0 + 0x50) == 0x5A5A5A5Au && w59(o0 + 0x100) == 0x5A5A5A5Au);
            // an empty list
            prepare();
            put59(o0 + 0x48, tab);
            Game_ResetLodModelElement_C02343(gptr<void>(e));
            checkElement();
            GA2T_CHECK(w59(o0 + 0x50) == 0x5A5A5A5Au);
        });
    }
    GA2T_REGISTER(runW59ResetLodModelElement);

    // ------------------------------------------------------------------------------------------------ C02200
    int runW59HideCgLists()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kObj = 0x00800000u, kObjs = 0x00820000u, kGame = 0x00850000u, kMgr = 0x00860000u, kArr = 0x00810000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t mgrOff = 0x500u;
        GA2T_CHECK(kData_Flag_C02200 == pair59(0x30, -0x7F8C));
        const uint32_t first[10] = {0x974, 0xA04, 0xA28, 0xA4C, 0xA70, 0xADC, 0xB00, 0xAB8, 0xA94, 0xB2C};
        const uint32_t extra[3] = {0x998, 0x9BC, 0x9E0};
#else
        constexpr uint32_t mgrOff = 0x460u;
        const uint32_t first[10] = {0x86C, 0x8FC, 0x920, 0x944, 0x968, 0x9D4, 0x9F8, 0x9B0, 0x98C, 0xA24};
        const uint32_t extra[3] = {0x890, 0x8B4, 0x8D8};
#if GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Flag_C02200 == pair59(0x2F, -0x607C));
#else
        GA2T_CHECK(kData_Flag_C02200 == pair59(0x2F, -0x4FCC));
#endif
#endif
        // first / extra: the listings' offsets of the first ten lists and of the three behind the flag, in the call order
        auto setup = [&](uint32_t flag) {
            installArena();
            installContext().r[29] = _mm_cvtsi64_si128(0x00F00000);
            W32(kData_Flag_C02200, flag);
            W32(kData_Holder_t59, kGame);
            W32(kGame + mgrOff, kMgr);
            for (uint32_t l = 0; l < 13; ++l)
            {
                const uint32_t list = kObj + (l < 10 ? first[l] : extra[l - 10]);
                const uint32_t arr = kArr + l * 0x100u;
                const uint32_t cg = kObjs + l * 0x100u;
                W32(list + 4, arr);
                W32(list + 8, arr + 4);
                W32(list + 0x10, 0u);
                W32(list + 0x1C, 0xF1u);
                W32(arr, cg);
                W32(cg + 8, 0u);
                W32(cg + 0x10, 0x20000000u); // visible
            }
        };
        auto hidden = [&](uint32_t l) {
            const uint32_t list = kObj + (l < 10 ? first[l] : extra[l - 10]);
            return R32(list + 0x1C) == 0xF0u && R32(kObjs + l * 0x100u + 0x10) == 0u;
        };
        auto shown = [&](uint32_t l) {
            const uint32_t list = kObj + (l < 10 ? first[l] : extra[l - 10]);
            return R32(list + 0x1C) == 0xF1u && R32(kObjs + l * 0x100u + 0x10) == 0x20000000u;
        };
        for (uint32_t flag : {0u, 1u, 0x80000000u})
        {
            setup(flag);
            Game_HideCgListsOfObject_C02200(gptr<void>(kObj));
            for (uint32_t l = 0; l < 10; ++l)
                GA2T_CHECK(hidden(l));
            for (uint32_t l = 10; l < 13; ++l)
                GA2T_CHECK(flag == 0u ? shown(l) : hidden(l));
        }
        setup(0xFFFFFFFFu);
        Game_HideCgListsOfObject_C02200(gptr<void>(kObj));
        for (uint32_t l = 0; l < 13; ++l)
            GA2T_CHECK(hidden(l));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW59HideCgLists);

    // ------------------------------------------------------------------------------------------------ C03077
    int runW59StepFloat20()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kParams = 0x00801000u;
        struct Block
        {
            float rate, lo, hi, upper, lower;
        };
        // the listing, step by step on the registers f0 / f1 (mtc1 zero, f1 first): returns the final bits of the float at +0x20
        auto listing = [](float f12, float f13, float cur, const Block &b) {
            float f0, f1 = 0.0f;
            f0 = b.lo;
            if (f13 <= f0)
                f1 = b.rate;        // the delay slot lwc1 f1
            else
            {
                f0 = b.hi;
                if (f0 <= f13)
                {
                    f0 = b.rate;
                    f1 = -f0;       // neg.s
                }
                // else f1 stays 0.0 (bc1fl taken: the delay slot is the multiplication)
            }
            f1 = f1 * f12;
            f0 = cur;
            f0 = f0 + f1;
            float stored = f0;
            f1 = b.upper;
            if (f1 <= f0)
                stored = f1;       // bc1tl delay slot swc1
            f1 = b.lower;
            f0 = stored;
            if (f0 <= f1)
                stored = f1;
            return bitsOf(stored);
        };
        const float pool[] = {-5.0f, -1.0f, -0.0f, 0.0f, 0.5f, 1.0f, 2.0f, 3.25f, 10.0f, 100.0f, -100.0f, 0.1f, 1.0e-3f};
        Rng rng(59);
        installArena(); // every word the native reads is written in each iteration
        auto pick = [&]() { return pool[rng.below(sizeof pool / sizeof pool[0])]; };
        for (int iteration = 0; iteration < 40000; ++iteration)
        {
            const Block blockOn{pick(), pick(), pick(), pick(), pick()};   // +0xd4, +0xd8, +0xdc, +0xcc, +0xd0
            const Block blockOff{pick(), pick(), pick(), pick(), pick()};  // +0xa4, +0xa8, +0xac, +0x9c, +0xa0
            W32(kSelf + 0x30, kParams);
            const uint32_t flags[] = {0u, 1u, 0x80000000u, 0xFFFFFFFFu, 0x100u};
            const uint32_t flag = flags[rng.below(5)];
            W32(kSelf + 0x58, flag);
            W32(kParams + 0xD4, bitsOf(blockOn.rate)); W32(kParams + 0xD8, bitsOf(blockOn.lo)); W32(kParams + 0xDC, bitsOf(blockOn.hi));
            W32(kParams + 0xCC, bitsOf(blockOn.upper)); W32(kParams + 0xD0, bitsOf(blockOn.lower));
            W32(kParams + 0xA4, bitsOf(blockOff.rate)); W32(kParams + 0xA8, bitsOf(blockOff.lo)); W32(kParams + 0xAC, bitsOf(blockOff.hi));
            W32(kParams + 0x9C, bitsOf(blockOff.upper)); W32(kParams + 0xA0, bitsOf(blockOff.lower));
            const float delta = pick(), position = pick(), cur = pick();
            W32(kSelf + 0x20, bitsOf(cur));
            Game_StepFloat20WithLimits_C03077(delta, position, gptr<void>(kSelf));
            const uint32_t want = listing(delta, position, cur, flag != 0u ? blockOn : blockOff);
            GA2T_CHECK(R32(kSelf + 0x20) == want);
            // nothing else changes: the parameter words and the flag word
            GA2T_CHECK(R32(kSelf + 0x58) == flag && R32(kParams + 0xD4) == bitsOf(blockOn.rate) && R32(kParams + 0xA4) == bitsOf(blockOff.rate));
        }
        // fixed corner cases: the position equal to a limit, the negative zero step, the clamps
        {
            installArena();
            W32(kSelf + 0x30, kParams);
            W32(kSelf + 0x58, 0u);
            W32(kParams + 0xA4, bitsOf(2.0f)); W32(kParams + 0xA8, bitsOf(1.0f)); W32(kParams + 0xAC, bitsOf(3.0f));
            W32(kParams + 0x9C, bitsOf(50.0f)); W32(kParams + 0xA0, bitsOf(-50.0f));
            W32(kSelf + 0x20, bitsOf(10.0f));
            Game_StepFloat20WithLimits_C03077(4.0f, 1.0f, gptr<void>(kSelf)); // position <= lo: +rate * delta = 8
            GA2T_CHECK(R32(kSelf + 0x20) == bitsOf(18.0f));
            Game_StepFloat20WithLimits_C03077(4.0f, 3.0f, gptr<void>(kSelf)); // hi <= position: -rate * delta = -8
            GA2T_CHECK(R32(kSelf + 0x20) == bitsOf(10.0f));
            Game_StepFloat20WithLimits_C03077(4.0f, 2.0f, gptr<void>(kSelf)); // between: 0 * delta = 0
            GA2T_CHECK(R32(kSelf + 0x20) == bitsOf(10.0f));
            Game_StepFloat20WithLimits_C03077(100.0f, 0.0f, gptr<void>(kSelf)); // 200 is above the upper limit: 50
            GA2T_CHECK(R32(kSelf + 0x20) == bitsOf(50.0f));
            Game_StepFloat20WithLimits_C03077(-100.0f, 0.0f, gptr<void>(kSelf)); // 50 - 200 below the lower limit: -50
            GA2T_CHECK(R32(kSelf + 0x20) == bitsOf(-50.0f));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW59StepFloat20);
#endif

    // ------------------------------------------------------------------------------------------------ C04082
    int runW59DestroyEntryVector()
    {
        // the generated data addresses against the listings' lui / addiu numbers
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Heap_C04082 == pair59(0x2B, 0x6420) && kData_File_C04082 == pair59(0x2E, 0x6130));
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Heap_C04082 == pair59(0x2D, 0x2920) && kData_File_C04082 == pair59(0x30, 0x38C0));
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Heap_C04082 == pair59(0x2B, 0x7F20) && kData_File_C04082 == pair59(0x2E, 0x7DD0));
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Heap_C04082 == pair59(0x2E, 0x9A0) && kData_File_C04082 == pair59(0x31, 0x2108));
#else
        GA2T_CHECK(kData_Heap_C04082 == pair59(0x2D, 0x39A0) && kData_File_C04082 == pair59(0x30, 0x4D48));
#endif
        constexpr uint32_t nameStr = 0x00A00300u;
        return withHeap59([&](R5900Context *, auto &&seed) {
            put59(nameStr, 0u);
            const uint32_t heap = kData_Heap_C04082;
            auto alloc = [&](uint32_t bytes) {
                return C00022(gptr<void>(heap), bytes, 0x10u, gptr<const char>(nameStr), gptr<const char>(kData_File_C04082), 0x7Bu).addr;
            };
            auto grab = [&]() {
                std::vector<uint8_t> v(mem(heap - 0x20), mem(heap - 0x20) + 0xC0);
                v.insert(v.end(), mem(kPool), mem(kPool) + kPoolBytes);
                return v;
            };
            auto restore = [&](const std::vector<uint8_t> &s) {
                std::memcpy(mem(heap - 0x20), s.data(), 0xC0);
                std::memcpy(mem(kPool), s.data() + 0xC0, kPoolBytes);
            };
            // shapes: the entry nodes (0 = no node); `buffer` false: no buffer at all (begin = end = 0)
            const std::vector<std::vector<int>> shapes = {{}, {1}, {0}, {1, 0, 1}, {1, 1, 1, 1, 1}, {0, 0, 1}};
            for (size_t shape = 0; shape <= shapes.size(); ++shape)
            {
                for (uint32_t flags : {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu})
                {
                    seed();
                    const bool noBuffer = shape == shapes.size();
                    const std::vector<int> &nodes = noBuffer ? shapes[0] : shapes[shape];
                    const uint32_t self = alloc(0x20);
                    for (uint32_t o = 0; o < 0x20; o += 4)
                        put59(self + o, 0x5A5A5A5Au);
                    uint32_t buffer = 0u;
                    std::vector<uint32_t> nodeWords;
                    if (!noBuffer)
                    {
                        buffer = alloc(0x80);
                        for (uint32_t o = 0; o < 0x80; o += 4)
                            put59(buffer + o, 0x77777777u);
                        for (size_t i = 0; i < nodes.size(); ++i)
                        {
                            const uint32_t node = nodes[i] ? alloc(0x30) : 0u;
                            nodeWords.push_back(node);
                            put59(buffer + 8u * static_cast<uint32_t>(i), 0x12340000u + static_cast<uint32_t>(i));
                            put59(buffer + 8u * static_cast<uint32_t>(i) + 4u, node);
                        }
                    }
                    put59(self + 4, buffer);
                    put59(self + 8, buffer + 8u * static_cast<uint32_t>(nodes.size()));
                    const auto before = grab();
                    const uint64_t got = Game_DestroyEntryVector_C04082(gptr<void>(self), flags);
                    const auto mine = grab();
                    // the same calls in the listing's order on the restored state: the entry nodes, the buffer when not 0, the object
                    restore(before);
                    for (uint32_t node : nodeWords)
                        if (node != 0u)
                            (void)C00060(gptr<void>(node));
                    if (buffer != 0u)
                        (void)C00024(gptr<void>(heap), gptr<void>(buffer), kData_File_C04082, 0x86u);
                    if (flags & 1u)
                        (void)C00060(gptr<void>(self)); // its result is the hardware timer word: not comparable between runs
                    const auto reference = grab();
                    GA2T_CHECK(mine == reference);
                    if (!(flags & 1u))
                    {
                        GA2T_CHECK(got == 0u);
                        GA2T_CHECK(w59(self + 4) == buffer && w59(self + 0x10) == 0x5A5A5A5Au); // the object itself is not released
                    }
                    GA2T_CHECK(mine != before || (nodeWords.empty() && buffer == 0u && !(flags & 1u)));
                }
            }
        });
    }
    GA2T_REGISTER(runW59DestroyEntryVector);

    // ------------------------------------------------------------------------------------------------ C01770
    int runW59ResolveTransitionIfNoCrossing()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00c00000u, kCols = 0x00c01000u, kCells = 0x00c02000u, kHeads = 0x00c10000u;
        constexpr uint32_t kRecs = 0x00c30000u, kPointA = 0x00c50000u, kPointB = 0x00c50020u, kOut = 0x00c50040u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kArr = 0x18, kCnt = 0x1C, colOff = 0x14;
        constexpr bool familyA = true;
#else
        constexpr uint32_t kArr = 0x20, kCnt = 0x24, colOff = 0x1c;
        constexpr bool familyA = false;
#endif
        constexpr uint32_t entry = kAddr_Game_ResolveTransitionIfNoCrossing_C01770;
        auto setup = [&](uint32_t segmentX) {
            installArena();
            installContext().r[29] = _mm_cvtsi64_si128(0x01fc0000);
            // the map: one vertical segment x = segmentX (float), y -1 .. 1 whose payload floats are 3.5 / 4.5
            W32(kSelf + kCnt, 1u);
            W32(kSelf + kArr, kRecs);
            W32(kRecs + 0, segmentX); W32(kRecs + 4, bitsOf(-1.0f)); W32(kRecs + 8, segmentX); W32(kRecs + 12, bitsOf(1.0f));
            W32(kRecs + 16, bitsOf(3.5f)); W32(kRecs + 20, bitsOf(4.5f));
            // the grid: 32 x 32 cells with empty lists, so that no point resolves
            W32(kSelf + 4, 16u); W32(kSelf + 8, 24u);
            W32(kSelf + 0x0c, 16u); W32(kSelf + 0x10, 24u);
            W32(kSelf + colOff, kCols);
            for (uint32_t x = 0; x < 32; ++x)
            {
                W32(kCols + x * 4, kCells + x * 0x200u);
                for (uint32_t y = 0; y < 32; ++y)
                {
                    const uint32_t head = kHeads + (x * 32u + y) * 0x10u;
                    W32(kCells + x * 0x200u + y * 8u + 4u, head);
                    W32(head, head);
                }
            }
            // points: x at +0, y at +4, z at +8, a fourth word at +12
            W32(kPointA + 0, bitsOf(-1000.0f)); W32(kPointA + 4, 0x11111111u); W32(kPointA + 8, bitsOf(0.0f)); W32(kPointA + 12, 0x41200000u);
            W32(kPointB + 0, bitsOf(1000.0f)); W32(kPointB + 4, 0x22222222u); W32(kPointB + 8, bitsOf(0.0f)); W32(kPointB + 12, 0x41300000u);
            for (uint32_t i = 0; i < 4; ++i)
                W32(kOut + 4 * i, 0xEEEEEE00u + i);
        };
        auto run = [&]() {
            return Game_ResolveTransitionIfNoCrossing_C01770(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB));
        };
        auto outUntouched = [&]() { return R32(kOut) == 0xEEEEEE00u && R32(kOut + 4) == 0xEEEEEE01u && R32(kOut + 8) == 0xEEEEEE02u; };
        // a segment at x = 1.5: the scaled (0.001) x of the points (-1 .. 1) does not reach it, the unscaled ones would: no crossing, the
        // three floats of point B go to out (the fourth word stays) and 1 is returned
        setup(bitsOf(1.5f));
        GA2T_CHECK(run() == 1u);
        GA2T_CHECK(R32(kOut) == bitsOf(1000.0f) && R32(kOut + 4) == 0x22222222u && R32(kOut + 8) == bitsOf(0.0f) && R32(kOut + 12) == 0xEEEEEE03u);
        // a segment at x = 0.5 crosses: the grid resolver runs (no point resolves: 0 and point B copied the way it does)
        setup(bitsOf(0.5f));
        GA2T_CHECK(run() == 0u);
        GA2T_CHECK(R32(kOut) == bitsOf(1000.0f) && R32(kOut + 4) == 0x22222222u && R32(kOut + 8) == bitsOf(0.0f));
        GA2T_CHECK(familyA ? R32(kOut + 12) == 0xEEEEEE03u : R32(kOut + 12) == 0x41300000u);
        // the z coordinates are the second values of the pairs: points at z = -3000 (-3 scaled) miss the segment's y range
        setup(bitsOf(0.5f));
        W32(kPointA + 8, bitsOf(-3000.0f)); W32(kPointB + 8, bitsOf(-3000.0f));
        GA2T_CHECK(run() == 1u);
        GA2T_CHECK(R32(kOut) == bitsOf(1000.0f) && R32(kOut + 8) == bitsOf(-3000.0f) && R32(kOut + 12) == 0xEEEEEE03u);
        // the A / B order of the arguments: a segment crossed only by the scaled A.x .. B.x range with the y between A.z and B.z
        setup(bitsOf(0.5f));
        W32(kPointA + 8, bitsOf(-3000.0f)); W32(kPointB + 8, bitsOf(3000.0f)); // (-1,-3) .. (1,3) crosses x = 0.5 at y = 1.5: above the segment
        GA2T_CHECK(run() == 1u);
        setup(bitsOf(0.5f));
        W32(kPointA + 8, bitsOf(-500.0f)); W32(kPointB + 8, bitsOf(500.0f)); // (-1,-0.5) .. (1,0.5) crosses x = 0.5 at y = 0.25: inside
        GA2T_CHECK(run() == 0u);
        // a NaN-pattern word of point B is copied bit for bit on the early path
        setup(bitsOf(1.5f));
        W32(kPointB + 4, 0x7FC00001u);
        GA2T_CHECK(run() == 1u && R32(kOut + 4) == 0x7FC00001u);
        // entered as the call-in thunk does (pc at the entry): the tail jump leaves the context as C01700's does before the callee returns
        setup(bitsOf(0.5f));
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x01fc0000);
            ::ga2::abi::setScalarReg(ctx.r[31], 0x00123450u);
            ctx.pc = entry;
            GA2T_CHECK(run() == 0u);
            GA2T_CHECK(ctx.pc == 0x00123450u); // the resolver ends with its own return to ra
            GA2T_CHECK(R32(kOut) == bitsOf(1000.0f));
        }
        // entered at the entry with a miss of the crossing test: the context is not touched by the early return
        setup(bitsOf(1.5f));
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x01fc0000);
            ctx.pc = entry;
            GA2T_CHECK(run() == 1u && ctx.pc == entry);
        }
        (void)outUntouched;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW59ResolveTransitionIfNoCrossing);
} // namespace tests
GA2_END_DISC_NS
