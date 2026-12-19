// t129: art-free tests of C03954 (set bit 0 and refresh), C04097 (named value table), C04030 (list node classification) and
// C06920 (range 10 floats; zettai and mugen-2 only). Guest entry and C++ call; the native callees run for real (C03954's are
// modelled by running them in the listing's order on the same memory, as the t119 tests do).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t129.h"
#include "w_t104_env.h"
#include "w_t129_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    namespace t = ::t129test;

    namespace
    {
        bool entered(const ::t115test::Env &env, bool guest) { return !guest || env.ctx.pc == ::t115test::kReturn; }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u;
#else
        constexpr uint32_t kRefOffset = 0x7Cu, kWordA = 0x1Cu, kWordB = 0x20u;
#endif
    }

    // ------------------------------------------------------------------------------------------------ C03954
    int runW129SetBit0AndRefresh()
    {
        using namespace t104env;
        const int before = counters().failures;
        constexpr uint32_t kCgMgr = 0x00809000u;
        const uint32_t words[] = {0u, 2u, 0xfffffffeu, 0x80u, 0xbau, 0x7eu, 0x10u, 1u, 0xffffffffu, 0x81u, 0x80000001u};
        unsigned round = 0;
        for (const uint32_t word : words)
            for (const uint32_t cgFlag : {0u, 1u})
            {
                ++round;
                Env104 e;
                t::CtxGuard guard; // after e: restored first
                e.reset();
                buildTable();
                presetHandleTable();
                presetInterfaceMgr();
                auto &ctx = e.env.ctx;
                ::t36test::set(ctx, 16u, 0x4b5a690000000010ull);
                ::t36test::set(ctx, 31u, 0x00401230ull);
                const uint32_t slotRa = 2, slot7 = 3, slot8 = 4, slot6 = 5;
                w32(kMgr + 0x1Cu, handleOf(slot6)); // CIntefaceMgr entries 6, 7, 8
                w32(kMgr + 0x20u, handleOf(slot7));
                w32(kMgr + 0x24u, handleOf(slot8));
                w32(kSelf + 4u, word);
                w32(kSelf + 8u, 0u);
                w32(kSelf + 0x6Cu, 0u);
                w32(kSelf + 0x70u, 0u);
                w32(kSelf + 0x74u, (round % 3u == 0u) ? 0x80000000u : 5u);
                w32(kSelf + 0x18u, node(14));
                w32(node(14) + 4u, 0x55555555u);
                w32(kSelf + 0x24u, handleOf(slotRa));
                const uint32_t ref = node(9);
                w32(kSelf + kRefOffset, ref);
                std::memset(mem(ref), 0x77, 0x100);
                w32(ref + kWordA, cgFlag);
                w32(ref + kWordB, 0u);
                const uint32_t cgs[4] = {node(20), node(21), node(22), node(23)};
                for (const uint32_t cg : cgs)
                {
                    std::memset(mem(cg), 0x31, 0x100);
                    w32(cg + 8u, 0u);
                    w32(cg + 0x10u, 0x00123456u);
                }
                for (const uint32_t slot : {slotRa, slot7, slot8, slot6})
                    std::memset(mem(node(slot)), 0x2A, 0x200);
                w32(node(slot7) + 0x48u, kCgMgr);
                w32(node(slot7) + 0x4Cu, cgs[0]);
                w32(node(slotRa) + 0x80u, kCgMgr);
                w32(node(slotRa) + 0x84u, cgs[1]);
                w32(node(slot8) + 0x48u, kCgMgr);
                w32(node(slot8) + 0x4Cu, cgs[2]);
                w32(node(slot8) + 0x50u, cgs[3]);
                w32(node(slot8) + 0xBCu, cgFlag);
                w32(node(slot8) + 0xC0u, 0u);
                w32(node(slot8) + 0xC8u, 0x3F000000u);
                const auto start = image();
                const uint32_t startTable = r32(kData_Word_2b64c0_t103);
                // the listing: bit 0 of the word at +4 set; C03959(self, 1); C03936(self); C04183(word +0x18); with a set bit the
                // listing leaves everything alone and v0 is the bit
                uint64_t expectedResult;
                if ((word & 1u) == 0u)
                {
                    w32(kSelf + 4u, word | 1u);
                    Game_SetRaHandleIndexedBitsAndVisible_C03959(gptr<void>(kSelf), 1u);
                    Game_UpdateCgDisplayFromFlags_C03936(gptr<void>(kSelf));
                    expectedResult = ::t36test::sx(static_cast<uint32_t>(Game_StoreReturnValue_C04183(gptr<void>(r32(kSelf + 0x18u)))));
                }
                else
                    expectedResult = 1u;
                const auto expected = image();
                const uint32_t expectedTable = r32(kData_Word_2b64c0_t103);
                restore(start);
                w32(kData_Word_2b64c0_t103, startTable);
                const uint64_t got = Game_SetBit0AndRefresh_C03954(gptr<void>(kSelf));
                GA2T_CHECK(got == expectedResult);
                GA2T_CHECK(image() == expected);
                GA2T_CHECK(r32(kData_Word_2b64c0_t103) == expectedTable);
                GA2T_CHECK(r32(kSelf + 4u) == (word | 1u));
                if ((word & 1u) == 0u)
                {
                    GA2T_CHECK(r32(node(14) + 4u) == 0xffffffffu);    // C04183 stored -1 at +4 of the object at +0x18
                    GA2T_CHECK(got == 0xffffffffffffffffull);
                }
                // the frame: s0 at 0, ra at 8 of 0x10 bytes
                GA2T_CHECK(::t115test::get64(t57env::kStack57 - 0x10u) == 0x4b5a690000000010ull);
                GA2T_CHECK(::t115test::get64(t57env::kStack57 - 8u) == 0x00401230ull);
                GA2T_CHECK(::t36test::get(ctx, 29u) == t57env::kStack57);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129SetBit0AndRefresh);

    // ------------------------------------------------------------------------------------------------ C04097
    int runW129FindNamedValue()
    {
        using namespace ::t115test;
        const int before = counters().failures;
        constexpr uint32_t kTables[5] = {0x2e0000u + 0x61c0u, 0x300000u + 0x3950u, 0x2e0000u + 0x7e60u, 0x310000u + 0x2198u,
                                         0x300000u + 0x4dd8u};
        GA2T_CHECK(kData_Table_C04097_2e61c0_t129 == kTables[GA2_DISC]);
        constexpr uint32_t kNames = 0x00940000u;
        struct Table
        {
            const char *names[3];
            uint32_t values[3];
        };
        const Table tables[] = {{{"alpha", "beta", "gamma"}, {7u, 0x80000005u, 0x12345678u}},
                                {{"x", "x", "y"}, {11u, 22u, 33u}}};
        struct Query
        {
            const char *name;
            int32_t expect[2];
        };
        const Query queries[] = {{"alpha", {7, 3}}, {"beta", {static_cast<int32_t>(0x80000005u), 3}}, {"gamma", {0x12345678, 3}},
                                 {"delta", {3, 3}},  {"x", {3, 11}},                                   {"y", {3, 33}},
                                 {"", {3, 3}},       {"alph", {3, 3}},                                 {"alphaa", {3, 3}}};
        for (bool guest : {true, false})
            for (unsigned which = 0; which < 2u; ++which)
                for (const Query &q : queries)
                {
                    t::CtxGuard guard;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    for (unsigned i = 0; i < 3u; ++i)
                    {
                        const uint32_t at = kNames + 0x20u * i;
                        std::memcpy(mem(at), tables[which].names[i], std::strlen(tables[which].names[i]) + 1u);
                        put32(kData_Table_C04097_2e61c0_t129 + 8u * i, at);
                        put32(kData_Table_C04097_2e61c0_t129 + 8u * i + 4u, tables[which].values[i]);
                    }
                    const uint32_t query = kNames + 0x100u;
                    std::memcpy(mem(query), q.name, std::strlen(q.name) + 1u);
                    const uint64_t got = invoke<&Game_FindNamedValue_C04097>(env, guest, kAddr_Game_FindNamedValue_C04097,
                                                                             gptr<const char>(query));
                    GA2T_CHECK(got == sx(static_cast<uint32_t>(q.expect[which])));
                    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) &&
                               get64(kStack - 0x10u) == pattern(18) && get64(kStack - 8u) == kReturn);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129FindNamedValue);

    // ------------------------------------------------------------------------------------------------ C04030
    int runW129ClassifyListNode()
    {
        using namespace ::t115test;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kList = 0x00950000u, kNodes = 0x00951000u;
        const uint16_t kinds[7] = {0u, 1u, 2u, 3u, 4u, 0xffffu, 1u};
        // the listing's mapping of the halfword at +0xA: 2 -> 1, 3 -> 2, 1 -> 0, everything else -> 3
        const auto expected = [](uint32_t kind) { return kind == 2u ? 1 : kind == 3u ? 2 : kind == 1u ? 0 : 3; };
        const int64_t indices[] = {0, 1, 2, 3, 4, 5, 6, 7, 100, -1, static_cast<int64_t>(0x8000000000000000ull),
                                  static_cast<int64_t>(0x8000000000000001ull), 0x80000000ll};
        for (bool guest : {true, false})
            for (const int64_t index : indices)
            {
                t::CtxGuard guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 4u, kList);
                put32(kList + 0x18u, 7u);
                for (uint32_t i = 0; i < 7u; ++i)
                {
                    const uint32_t node = kNodes + 0x40u * i;
                    const uint32_t next = i == 6u ? kList + 0x10u : kNodes + 0x40u * (i + 1u);
                    const uint32_t prev = i == 0u ? kList + 0x10u : kNodes + 0x40u * (i - 1u);
                    put32(node, next);
                    put32(node + 4u, prev);
                    put16(node + 0xAu, kinds[i]);
                }
                put32(kList + 0x10u, kNodes);
                put32(kList + 0x14u, kNodes + 0x40u * 6u);
                const uint64_t got = invoke<&Game_ClassifyListNode_C04030>(env, guest, kAddr_Game_ClassifyListNode_C04030, gptr<void>(kSelf),
                                                                           index);
                const int32_t want = (index >= 0 && index < 7) ? expected(kinds[index]) : 3;
                GA2T_CHECK(got == sx(static_cast<uint32_t>(want)));
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129ClassifyListNode);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06920
    int runW129CopyRange10Floats()
    {
        using namespace ::t115test;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kFirst = 0x00910000u, kSecond = 0x00910010u;
        struct Case
        {
            uint32_t word;
            int32_t base; // Game_RangeBaseOfWord168 for the word (from its listing: 0, 1..5, 10..49, 50, 51..56, 60..69, 70..79)
        };
        const Case cases[] = {{0u, 0},   {3u, 1},    {10u, 10},  {49u, 10},       {50u, 50}, {55u, 51},
                              {65u, 60}, {75u, 70},  {99u, -1},  {0x80000000u, -1}, {0xau, 10}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                t::CtxGuard guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 0x168u, c.word);
                put32(kSelf + 0x6a0u, 0x40490fdbu);
                put32(kSelf + 0x6a4u, 0xc2f6e979u);
                put32(kFirst, 0x11111111u);
                put32(kSecond, 0x22222222u);
                const uint64_t got = invoke<&Game_CopyRange10Floats_C06920>(env, guest, kAddr_Game_CopyRange10Floats_C06920,
                                                                            gptr<void>(kSelf), gptr<void>(kFirst), gptr<void>(kSecond));
                GA2T_CHECK(got == sx(static_cast<uint32_t>(c.base ^ 0xA)));
                GA2T_CHECK(get32(kFirst) == (c.base == 10 ? 0x40490fdbu : 0x11111111u));
                GA2T_CHECK(get32(kSecond) == (c.base == 10 ? 0xc2f6e979u : 0x22222222u));
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) &&
                           get64(kStack - 0x10u) == pattern(18) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW129CopyRange10Floats);
#endif
}
GA2_END_DISC_NS
