// t139: art-free test of C05608 (Common_TypeMatch_C05608, src/common/w_t139_typematch.cpp). The two type_info nodes, the table of each
// (word +4: halfword adjust, thunk word), the type object the thunk returns and the records the queries answer are built in guest
// memory; the natives Common_RunThreeThunksAndQuery_C05612, Common_QueryRecord_C05576, Common_StringSlotsEqual_C05571,
// Common_CallEntry0x10WithLocals_C05575 and Common_TypeInfo_C05613 run for real. The thunks (stub 0, and handlers bound at the program's
// tag addresses) and the vtable slots the queries call (stub 3: fills the answer record from a model; stub 1: the entry of C05575) are
// stubs. A model maps (node, tag) to the record the query answers; the expected result comes from a reference written in the shape of
// the decompiled function (a recursive-free walk with named variables), which also logs the (node, tag) queries in order: the native must
// issue exactly these. Many seeded random models cover the branches; the reference reports which exits were taken.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t39.h"
#include "w_t127_support.h"

#include <cstdio>
#include <set>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag[5] = {0u, 0x2a0000u - 0x7a88u, 0x2a0000u - 0x7638u, 0x2a0000u - 0x7580u, 0x2a0000u - 0x7410u};
        constexpr uint32_t kTagThird = 0x2a0000u - 0x7ca0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTag[5] = {0u, 0x2b0000u + 0x4a30u, 0x2b0000u + 0x4e80u, 0x2b0000u + 0x4f38u, 0x2b0000u + 0x50a8u};
        constexpr uint32_t kTagThird = 0x2b0000u + 0x4818u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag[5] = {0u, 0x2a0000u - 0x5f78u, 0x2a0000u - 0x5b28u, 0x2a0000u - 0x5a70u, 0x2a0000u - 0x5900u};
        constexpr uint32_t kTagThird = 0x2a0000u - 0x6190u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTag[5] = {0u, 0x2c0000u + 0x2aa0u, 0x2c0000u + 0x2ef0u, 0x2c0000u + 0x2fa8u, 0x2c0000u + 0x3118u};
        constexpr uint32_t kTagThird = 0x2c0000u + 0x2888u;
#else
        constexpr uint32_t kTag[5] = {0u, 0x2b0000u + 0x5ab0u, 0x2b0000u + 0x5f00u, 0x2b0000u + 0x5fb8u, 0x2b0000u + 0x6128u};
        constexpr uint32_t kTagThird = 0x2b0000u + 0x5898u;
#endif
        constexpr uint32_t kN = 0x00a00000u, kTab = 0x00a30000u, kTI = 0x00a31000u, kVT = 0x00a32000u, kTab2 = 0x00a33000u, kStr = 0x00a34000u;
        constexpr uint32_t kE = 0x00a40000u, kR = 0x00a50000u, kF = 0x00a60000u, kG = 0x00a70000u;
        constexpr unsigned kNodes = 8, kEntries = 3, kRecs = 6;
        constexpr uint32_t kOut = 0x00a80000u;
        constexpr uint64_t kTagId[5] = {0u, 0x51u, 0x52u, 0x53u, 0x54u};
        constexpr uint64_t kThirdId = 0x60u;
        constexpr uint32_t kAdjust = 8u;
        constexpr int16_t kEntryAdjust = -4;

        uint32_t nodeAt(unsigned i) { return i < kNodes ? kN + 0x100u * i : kData_Obj_C05613_node; } // 8 = the void node
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        struct Rng
        {
            uint64_t s;
            uint32_t next()
            {
                s = s * 6364136223846793005ull + 1442695040888963407ull;
                return static_cast<uint32_t>(s >> 33);
            }
            uint32_t below(uint32_t n) { return next() % n; }
        };

        struct World
        {
            uint32_t result[9][5] = {}; // (node slot, tag) -> record address (0: no answer)
            int nameId[9] = {};
        };
        World g_world;
        std::vector<std::pair<uint32_t, int>> g_queries; // what the fill stub saw
        uint32_t g_local0 = 0u, g_local1 = 0u;

        int slotOf(uint32_t node)
        {
            for (unsigned i = 0; i < 9u; ++i)
                if (nodeAt(i) == node)
                    return static_cast<int>(i);
            return -1;
        }
        int nameOf(uint32_t node) { return node == 0u ? 100 : g_world.nameId[slotOf(node)]; }

        // stub 3: the slot function of the type object: fills the answer record (w0 result, w3 status 7)
        void effect(unsigned stub, R5900Context *ctx)
        {
            if (stub == 3u)
            {
                const uint32_t base = static_cast<uint32_t>(get(*ctx, 11u));
                const uint32_t node = static_cast<uint32_t>(get(*ctx, 10u));
                const uint64_t id = get(*ctx, 7u);
                int tag = 0;
                for (int t = 1; t <= 4; ++t)
                    if (kTagId[t] == id)
                        tag = t;
                const int slot = slotOf(node);
                g_queries.push_back({node, tag});
                put32(base, slot >= 0 && tag != 0 ? g_world.result[slot][tag] : 0xdead0000u);
                put32(base + 0xcu, 7u);
            }
            else if (stub == 1u)
            {
                const uint32_t locals = static_cast<uint32_t>(get(*ctx, 8u));
                put32(locals, g_local0);
                put32(locals + 4u, g_local1);
            }
        }
        template <unsigned T>
        void tagHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, T == 0u ? kThirdId : kTagId[T]);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        // the reference: the decompiled function's shape. M(node, tag) is the model; every query of a non-null node is logged.
        struct Ref
        {
            int result = 0;
            bool endless = false;
            bool tail = false;
            uint32_t self = 0u;
            uint64_t other = 0u;
            std::vector<std::pair<uint32_t, int>> log;
            std::set<int> exits;
            uint32_t m(uint64_t node, int tag)
            {
                if (node == 0u)
                    return 0u;
                const uint32_t n = static_cast<uint32_t>(node);
                log.push_back({n, tag});
                return g_world.result[slotOf(n)][tag];
            }
            static uint32_t word(uint32_t at) { return get32(at); }
            static bool same(uint64_t a, uint64_t b) { return a == b || nameOf(static_cast<uint32_t>(a)) == nameOf(static_cast<uint32_t>(b)); }
            int done(int exit, int value)
            {
                exits.insert(exit);
                result = value;
                return value;
            }
            void tailTo(int exit, uint32_t record, uint64_t o)
            {
                exits.insert(exit);
                tail = true;
                self = record;
                other = o;
            }
            void run(uint64_t a0, uint64_t a1)
            {
                if (same(a0, a1))
                {
                    done(1, 1);
                    return;
                }
                uint64_t y = a1, x = a0; // y: second node (the tested one), x: first node
                if (const uint32_t e = m(y, 1))
                {
                    tailTo(2, e, x);
                    return;
                }
                const uint32_t ry = m(y, 2);
                if (ry == 0u)
                {
                    done(3, 0);
                    return;
                }
                const uint32_t rx = m(x, 2);
                if (rx == 0u)
                {
                    done(4, 0);
                    return;
                }
                uint64_t yt = word(ry + 8u), xt = word(rx + 8u);
                uint32_t yf = 0u, xf = 0u;
                if (const uint32_t f = m(yt, 3))
                {
                    yt = word(f + 8u);
                    yf = word(f + 0xcu);
                }
                if (const uint32_t f = m(xt, 3))
                {
                    xt = word(f + 8u);
                    xf = word(f + 0xcu);
                }
                uint32_t keep = xf & 1u;
                if ((xf & 1u) < (yf & 1u))
                {
                    done(5, 0);
                    return;
                }
                if ((xf & 2u) < (yf & 2u))
                {
                    done(6, 0);
                    return;
                }
                if (same(xt, yt))
                {
                    done(7, 1);
                    return;
                }
                if (same(xt, kData_Obj_C05613_node))
                {
                    if (yt == 0u)
                    {
                        done(8, 1);
                        return;
                    }
                    if (m(yt, 4) == 0u)
                    {
                        done(9, 1);
                        return;
                    }
                }
                if (const uint32_t e = m(yt, 1))
                {
                    tailTo(10, e, xt);
                    return;
                }
                uint32_t qy = m(yt, 2);
                if (qy == 0u)
                {
                    done(11, 0);
                    return;
                }
                uint32_t qx = m(xt, 2);
                if (qx == 0u)
                {
                    done(12, 0);
                    return;
                }
                xt = word(qx + 8u);
                yt = word(qy + 8u);
                for (unsigned iteration = 0;; ++iteration)
                {
                    if (iteration > 40u)
                    {
                        endless = true;
                        return;
                    }
                    uint32_t yflags = 0u, xflags = 0u;
                    if (const uint32_t f = m(yt, 3))
                    {
                        yt = word(f + 8u);
                        yflags = word(f + 0xcu);
                    }
                    if (const uint32_t f = m(xt, 3))
                    {
                        xt = word(f + 8u);
                        xflags = word(f + 0xcu);
                    }
                    if ((xflags & 1u) < (yflags & 1u))
                    {
                        done(13, 0);
                        return;
                    }
                    if ((xflags & 2u) < (yflags & 2u))
                    {
                        done(14, 0);
                        return;
                    }
                    if (keep == 0u)
                    {
                        if ((yflags & 1u) < (xflags & 1u))
                        {
                            done(15, 0);
                            return;
                        }
                        if ((yflags & 2u) < (xflags & 2u))
                        {
                            done(16, 0);
                            return;
                        }
                    }
                    if (same(xt, yt))
                    {
                        done(17, 1);
                        return;
                    }
                    const uint32_t qb = m(xt, 2); // the listing asks the first node (s1) before the second (s0), then tests both
                    const uint32_t qa = m(yt, 2);
                    if (qb == 0u)
                    {
                        done(18, 0);
                        return;
                    }
                    if (qa == 0u)
                    {
                        done(19, 0);
                        return;
                    }
                    xt = word(qb + 8u);
                    yt = word(qa + 8u);
                    if ((xflags & 1u) == 0u)
                        keep = 0u;
                }
            }
        };
    }

    int runW139TypeMatch()
    {
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        std::set<int> exitsSeen;
        unsigned tails = 0u, results[2] = {0u, 0u}, discarded = 0u;
        for (bool guest : {true, false})
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return report(__func__, before, checks0);
            Bind tag1(env.scope.runtime, kTag[1], &tagHandler<1>), tag2(env.scope.runtime, kTag[2], &tagHandler<2>),
                tag3(env.scope.runtime, kTag[3], &tagHandler<3>), tag4(env.scope.runtime, kTag[4], &tagHandler<4>),
                third(env.scope.runtime, kTagThird, &tagHandler<0>);
            if (!(tag1.registered && tag2.registered && tag3.registered && tag4.registered && third.registered))
            {
                // eigou-1 keeps these type_info methods above 0x2c0000, outside the test program's dense function table,
                // so no stub can be bound there (the same limit as C05610's test): skip the disc, but only for that reason.
                GA2T_CHECK((tag1.registered || kTag[1] >= 0x2c0000u) && (tag2.registered || kTag[2] >= 0x2c0000u) &&
                           (tag3.registered || kTag[3] >= 0x2c0000u) && (tag4.registered || kTag[4] >= 0x2c0000u) &&
                           (third.registered || kTagThird >= 0x2c0000u));
                std::printf("[t139] runW139TypeMatch %s: stub addresses outside the test function table, skipped\n", GA2_DISC_NAME);
                return report(__func__, before, checks0);
            }
            Rng rng{guest ? 0x1234abcdull : 0x9876fedcull};
            for (unsigned iteration = 0; iteration < 500u; ++iteration)
            {
                env.prepare();
                // ---- the world
                World &w = g_world;
                w = World{};
                for (unsigned i = 0; i < kNodes; ++i)
                    w.nameId[i] = rng.below(4u) == 0u && i > 0u ? static_cast<int>(rng.below(i)) : static_cast<int>(i);
                w.nameId[8] = 50;
                for (uint32_t o = 0; o < 0x400u; o += 4u)
                    put32(kStr + o, 0u);
                for (int id = 0; id < 8; ++id)
                    put32(kStr + 0x10u * id, ((0x30u + static_cast<uint32_t>(id)) << 8) | 0x6eu); // "n<id>"
                put32(kStr + 0x200u, 0x6f72657au);                                     // "zero"
                put32(0u, kStr + 0x200u);
                put32(kData_Str_C05613_name, 0x76u); // "v"
                for (unsigned i = 0; i < 9u; ++i)
                {
                    const uint32_t node = nodeAt(i);
                    put32(node, i == 8u ? kData_Str_C05613_name : kStr + 0x10u * static_cast<uint32_t>(w.nameId[i]));
                    put32(node + 4u, i == 8u ? kData_Obj_C05613_vtable : kTab);
                }
                put16(kData_Obj_C05613_vtable, kAdjust);
                put32(kData_Obj_C05613_vtable + 4u, stubAddress(0));
                put16(kTab, kAdjust);
                put32(kTab + 4u, stubAddress(0));
                put32(kTI + 4u, kVT);
                put16(kVT + 0x18u, 0u);
                put32(kVT + 0x1cu, stubAddress(3));
                put16(kTab2 + 0x10u, static_cast<uint16_t>(kEntryAdjust));
                put32(kTab2 + 0x14u, stubAddress(1));
                const auto target = [&]() -> uint32_t {
                    const uint32_t r = rng.below(100u);
                    return r < 12u ? 0u : r < 20u ? nodeAt(8) : nodeAt(rng.below(kNodes));
                };
                for (unsigned j = 0; j < kEntries; ++j)
                    put32(kE + 0x100u * j + 4u, kTab2);
                for (unsigned j = 0; j < kRecs; ++j)
                {
                    put32(kR + 0x100u * j + 8u, target());
                    put32(kR + 0x100u * j + 0xcu, 0x5a5a5a5au);
                    put32(kF + 0x100u * j + 8u, target());
                    put32(kF + 0x100u * j + 0xcu, rng.below(5u) == 0u ? rng.below(8u) : rng.below(4u));
                }
                put32(kG + 8u, 0x1234u);
                for (unsigned slot = 0; slot < 9u; ++slot)
                {
                    w.result[slot][1] = rng.below(100u) < 10u ? kE + 0x100u * rng.below(kEntries) : 0u;
                    w.result[slot][2] = rng.below(100u) < 85u ? kR + 0x100u * rng.below(kRecs) : 0u;
                    w.result[slot][3] = rng.below(100u) < 55u ? kF + 0x100u * rng.below(kRecs) : 0u;
                    w.result[slot][4] = rng.below(100u) < 50u ? kG : 0u;
                }
                const auto node = [&]() -> uint64_t {
                    const uint32_t r = rng.below(100u);
                    const uint32_t base = r < 8u ? 0u : r < 15u ? nodeAt(8) : nodeAt(rng.below(kNodes));
                    return base != 0u && rng.below(10u) == 0u ? (0x1234ull << 32) | base : base;
                };
                const uint64_t a0 = node(), a1 = node();
                const uint64_t a2 = rng.next() | (static_cast<uint64_t>(rng.next()) << 32);
                g_local0 = rng.next();
                g_local1 = rng.below(3u) == 0u ? 4u : rng.below(2u) == 0u ? 6u : 9u;
                const uint64_t stub1Result = rng.below(5u) == 0u ? 0x77u : 0u;
                // ---- the expectation
                Ref ref;
                ref.run(a0, a1);
                if (ref.endless)
                {
                    ++discarded;
                    continue;
                }
                // ---- the call
                stubs().reset();
                stubs().effect = &effect;
                stubs().results[0] = std::vector<uint64_t>(600u, kTI);
                stubs().results[1] = {stub1Result};
                g_queries.clear();
                put32(kOut, 0x99999999u);
                const uint64_t got = invoke<&Common_TypeMatch_C05608>(env, guest, kAddr_Common_TypeMatch_C05608, a0, a1, a2, gptr<void>(kOut));
                uint32_t wantOut = static_cast<uint32_t>(a2);
                int wantResult = ref.result;
                if (ref.tail)
                {
                    ++tails;
                    wantResult = 0;
                    if (stub1Result == 0u)
                    {
                        wantOut = g_local0;
                        wantResult = static_cast<int32_t>(g_local1) >= 6 ? 1 : 0;
                    }
                }
                ++results[wantResult != 0 ? 1 : 0];
                exitsSeen.insert(ref.exits.begin(), ref.exits.end());
                const bool ok = got == static_cast<uint64_t>(wantResult) && get32(kOut) == wantOut && g_queries == ref.log;
                if (!ok)
                    std::printf("t139 typematch case %u (%s): a0 %llx a1 %llx result %llx want %d, out %x want %x, queries %zu want %zu\n", iteration,
                                guest ? "guest" : "c++", static_cast<unsigned long long>(a0), static_cast<unsigned long long>(a1),
                                static_cast<unsigned long long>(got), wantResult, get32(kOut), wantOut, g_queries.size(), ref.log.size());
                GA2T_CHECK(got == static_cast<uint64_t>(wantResult));
                GA2T_CHECK(get32(kOut) == wantOut);
                GA2T_CHECK(g_queries == ref.log);
                unsigned entries = 0u;
                for (const Seen &sn : stubs().seen)
                {
                    if (sn.stub == 1u)
                    {
                        ++entries;
                        GA2T_CHECK(ref.tail && static_cast<uint32_t>(sn.a0) == ref.self + static_cast<uint32_t>(static_cast<int32_t>(kEntryAdjust)));
                        GA2T_CHECK(sn.a1 == 6u && sn.a2 == ref.other && sn.a3 == a2);
                        GA2T_CHECK(static_cast<uint32_t>(sn.sp) == kStack - 0x20u - kCalloutGap);
                    }
                    else if (sn.stub == 0u)
                    {
                        // C05612's frame (0x40) sits below ours (0x50): s0 .. s6 from the registers, ra
                        GA2T_CHECK(static_cast<uint32_t>(sn.sp) == kStack - 0x50u - 0x40u - kCalloutGap);
                        for (unsigned r = 0; r < 7u; ++r)
                            GA2T_CHECK(sn.frame[r] == pattern(16u + r));
                        GA2T_CHECK(sn.frame[7] == kReturn);
                    }
                }
                GA2T_CHECK(entries == (ref.tail ? 1u : 0u));
                // after a tail call the callee's frame (0x20) reuses the top of ours: only the words below it are intact
                for (unsigned r = 0; r < (ref.tail ? 6u : 8u); ++r)
                    GA2T_CHECK(get64(kStack - 0x50u + 8u * r) == pattern(16u + r));
                if (!ref.tail)
                    GA2T_CHECK(get64(kStack - 0x50u + 0x40u) == pattern(30u) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        }
        std::printf("[t139] typematch: %u results 1, %u results 0, %u tails, %u endless models skipped, exits:", results[1], results[0], tails, discarded);
        for (int e : exitsSeen)
            std::printf(" %d", e);
        std::printf("\n");
        for (int e : {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19})
            if (exitsSeen.count(e) == 0)
                std::printf("t139 typematch: exit %d never taken\n", e);
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW139TypeMatch);
}
GA2_END_DISC_NS
