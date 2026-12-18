// Art-free test of the row sweep C06082 of wave t73 (compiled once per disc). The routine's callees (C00139 slot address, C00137
// tree lookup) are the register-handing natives of the t37 family: the test enters it the way recompiled code does (pc at the
// entry, sp and ra set) on a live scheduler context. The sweep writes nothing and returns nothing; what it does is observable in
// the registers it must leave alone and in the cycles the 0x40 lookups per node charge (C00137 charges 8 once per call).
#include "ga2gen.h"

#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t57env;

    namespace
    {
        constexpr uint32_t kRows = 0x00c40000u, kObj = 0x00c41000u, kTables = 0x00c42000u, kTrees = 0x00c43000u, kSentinel = 0x00c44000u,
                           kNodes = 0x00c45000u, kSpan = 0x6000u;
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        struct Xs
        {
            uint64_t s = 0x1234567887654321ull;
            uint32_t next()
            {
                s ^= s << 13;
                s ^= s >> 7;
                s ^= s << 17;
                return static_cast<uint32_t>(s >> 9);
            }
        };
    }

    int runW73Sweep()
    {
        const int before = counters().failures;
        Env57 env;
        Xs rng;
        for (int round = 0; round < 40; ++round)
        {
            env.reseed();
            std::memset(mem(kRows), 0x3d, kSpan);
            // object: *kObj = kTables; the slot table has the tree array pointer at +4 (tree i at kTrees + 16 i); every tree holds the
            // sentinel at +4 and the sentinel has no root (+4 = 0), so every lookup ends at the sentinel
            W32(kObj, kTables);
            W32(kTables + 0x143Cu + 4u, kTrees);
            for (uint32_t i = 0; i < 0x40u; ++i)
                W32(kTrees + 16u * i + 4u, kSentinel);
            W32(kSentinel + 4u, 0u);
            // rows 0..5: 0..3 nodes each (node = link - 0x1c, key at +0x30, next link at +0x1c)
            uint32_t nodeCount[6] = {};
            uint32_t next = kNodes;
            for (uint32_t row = 0; row < 6u; ++row)
            {
                nodeCount[row] = rng.next() % 4u;
                uint32_t previousLinkField = kRows + 0x30u + 12u * row;
                for (uint32_t n = 0; n < nodeCount[row]; ++n)
                {
                    const uint32_t node = next;
                    next += 0x80u;
                    W32(node + 0x30u, rng.next());
                    W32(node + 0x1cu, 0u);
                    W32(previousLinkField, node + 0x1cu);
                    previousLinkField = node + 0x1cu;
                }
                if (nodeCount[row] == 0u)
                    W32(kRows + 0x30u + 12u * row, 0u);
            }
            const int64_t lows[] = {0, 1, 2, -1, 3, 5, 2, 4};
            const int64_t highs[] = {6, 6, 3, 2, 3, 6, 2, 1};
            const int pick = round % 8;
            int64_t lo = lows[pick], hi = highs[pick];
            // a row range with rows below zero reads the bytes before the table: keep the rows inside the table (lo >= 0), except for the
            // empty ranges (lo >= hi: nothing is read at all)
            if (lo < 0)
                hi = lo;
            uint32_t nodes = 0;
            for (int64_t row = lo; row < hi; ++row)
                nodes += nodeCount[row];
            if (round % 11 == 10)
            {
                // whole registers: hi is negative although its low word is 6, so nothing is swept (a 32 bit compare would sweep 2 rows)
                lo = 4;
                hi = static_cast<int64_t>(0xFFFFFFFF00000006ull);
                nodes = 0;
            }
            const auto before_ = snap(kRows, kSpan);
            for (unsigned r = 16; r <= 23; ++r)
                t36test::set(env.ctx, r, 0x1111111100000000ull + r);
            t36test::set(env.ctx, 30, 0x2222222233333333ull);
            const uint64_t cycles = ::ga2::g_env.liveCycles;
            env.ctx.pc = kAddr_Common_SweepLinkRows_C06082;
            Common_SweepLinkRows_C06082(gptr<void>(kRows), gptr<void>(kObj), lo, hi);
            GA2T_CHECK(snap(kRows, kSpan) == before_);
            GA2T_CHECK(env.ctx.pc == 0x12345678u);
            GA2T_CHECK(t36test::get(env.ctx, 29) == kStack57 && t36test::get(env.ctx, 31) == 0x12345678u);
            for (unsigned r = 16; r <= 23; ++r)
                GA2T_CHECK(t36test::get(env.ctx, r) == 0x1111111100000000ull + r);
            GA2T_CHECK(t36test::get(env.ctx, 30) == 0x2222222233333333ull);
            GA2T_CHECK(::ga2::g_env.liveCycles - cycles == 8ull * 0x40ull * nodes);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73Sweep);
} // namespace tests
GA2_END_DISC_NS
