// t177: the cached route search C03892 on synthetic node records. Expected routes are worked out from the graph.
#include "ga2gen.h"

#include "w_t57_env.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t177r
    {
        using namespace t57env;
        using ::ga2::gptr;
        constexpr uint32_t kSelf = 0x00c70000u, kTree = 0x00c60000u, kHead = 0x00c60040u, kOut = 0x00c62000u,
                           kNodes = 0x00c80000u;

        struct Link
        {
            uint32_t from, to;
            float cost;
        };

        void graph(uint32_t count, const std::vector<Link> &links, const std::vector<uint32_t> &blockedNodes = {})
        {
            std::memset(mem(kNodes), 0, count * 0x60u);
            for (uint32_t i = 0; i < count; ++i)
            {
                put32(kNodes + i * 0x60u + 0x20u, i);
                put32(kNodes + i * 0x60u + 0x24u, 1u);
            }
            for (const uint32_t i : blockedNodes)
                put32(kNodes + i * 0x60u + 0x24u, 4u);
            for (const Link &l : links)
            {
                const uint32_t node = kNodes + l.from * 0x60u;
                const uint32_t n = get32(node + 0x2cu);
                put32(node + 0x30u + n * 4u, kNodes + l.to * 0x60u);
                std::memcpy(mem(node + 0x44u + n * 4u), &l.cost, 4u);
                put32(node + 0x2cu, n + 1u);
            }
            put32(kSelf + 0x1614u, kNodes);
            put32(kSelf + 0x1618u, kNodes + count * 0x60u);
            put32(kSelf + 0x1640u, kTree);
        }
        void emptyCache()
        {
            std::memset(mem(kTree), 0, 0x100u);
            put32(kTree + 4u, kHead);
            put32(kHead + 8u, kHead);
            put32(kHead + 0xcu, kHead);
        }
        int32_t route(uint32_t start, uint32_t goal, uint32_t out)
        {
            return Game_FindRouteCached_C03892(gptr<void>(kSelf), start, goal, gptr<void>(out));
        }
        // the route `nodes` with `length` in the word at +0x100; the other slots keep their fill
        bool routeIs(uint32_t out, const std::vector<uint32_t> &nodes, int32_t length)
        {
            for (uint32_t i = 0; i < 64u; ++i)
                if (get32(out + i * 4u) != (i < nodes.size() ? nodes[i] : 0xccccccccu))
                    return false;
            return static_cast<int32_t>(get32(out + 0x100u)) == length;
        }
        void expectRoute(uint32_t start, uint32_t goal, const std::vector<uint32_t> &nodes, int32_t length, int line)
        {
            emptyCache();
            std::memset(mem(kOut), 0xcc, 0x200u);
            const int32_t got = route(start, goal, kOut);
            const bool ok = got == length && routeIs(kOut, nodes, length);
            if (!ok)
                std::fprintf(stderr, "t177 route at line %d: %d, %u %u %u %u\n", line, got, get32(kOut), get32(kOut + 4u),
                             get32(kOut + 8u), get32(kOut + 12u));
            GA2T_CHECK(ok);
        }
    }

    int runW177Route()
    {
        using namespace t177r;
        const int before = counters().failures;
        Env57 env;
        // no route from a node to itself, or to a node nothing leads to
        graph(4u, {{0u, 1u, 1.0f}, {1u, 0u, 1.0f}});
        expectRoute(0u, 0u, {}, -1, __LINE__);
        expectRoute(0u, 3u, {}, -1, __LINE__);
        // a chain
        graph(4u, {{0u, 1u, 1.5f}, {1u, 2u, 2.0f}, {2u, 3u, 0.5f}});
        expectRoute(0u, 3u, {0u, 1u, 2u, 3u}, 4, __LINE__);
        expectRoute(1u, 3u, {1u, 2u, 3u}, 3, __LINE__);
        // the cheaper of two ways, whichever is listed first
        graph(4u, {{0u, 1u, 10.0f}, {0u, 2u, 1.0f}, {1u, 3u, 1.0f}, {2u, 3u, 2.0f}});
        expectRoute(0u, 3u, {0u, 2u, 3u}, 3, __LINE__);
        graph(4u, {{0u, 2u, 1.0f}, {0u, 1u, 10.0f}, {2u, 3u, 20.0f}, {1u, 3u, 1.0f}});
        expectRoute(0u, 3u, {0u, 1u, 3u}, 3, __LINE__);
        // a node already in the heap gets a cheaper way; an equal one does not replace it
        graph(4u, {{0u, 3u, 10.0f}, {0u, 1u, 1.0f}, {1u, 3u, 2.0f}});
        expectRoute(0u, 3u, {0u, 1u, 3u}, 3, __LINE__);
        graph(4u, {{0u, 3u, 3.0f}, {0u, 1u, 1.0f}, {1u, 3u, 2.0f}});
        expectRoute(0u, 3u, {0u, 3u}, 2, __LINE__);
        // a node of type 4 is reached but not expanded
        graph(4u, {{0u, 1u, 1.0f}, {1u, 3u, 1.0f}, {0u, 2u, 5.0f}, {2u, 3u, 5.0f}}, {1u});
        expectRoute(0u, 3u, {0u, 2u, 3u}, 3, __LINE__);
        expectRoute(0u, 1u, {0u, 1u}, 2, __LINE__);
        // five ways of different cost: the heap order decides which is expanded first
        for (uint32_t best = 1u; best <= 5u; ++best)
        {
            std::vector<Link> links;
            for (uint32_t i = 1u; i <= 5u; ++i)
            {
                const uint32_t order = 1u + (i + 5u - best) % 5u; // 1 for i == best
                links.push_back({0u, i, static_cast<float>(order) * 3.0f});
                links.push_back({i, 6u, 2.0f});
            }
            graph(7u, links);
            expectRoute(0u, 6u, {0u, best, 6u}, 3, __LINE__);
        }
        // routes of 64 nodes and longer: the first 64 nodes are kept
        std::vector<Link> chain;
        for (uint32_t i = 0u; i < 70u; ++i)
            chain.push_back({i, i + 1u, 2.0f});
        graph(71u, chain);
        for (const uint32_t goal : {62u, 63u, 64u, 69u})
        {
            std::vector<uint32_t> nodes;
            for (uint32_t i = 0u; i <= std::min(goal, 63u); ++i)
                nodes.push_back(i);
            expectRoute(0u, goal, nodes, static_cast<int32_t>(goal) + 1, __LINE__);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177Route);

    int runW177RouteCache()
    {
        using namespace t177r;
        const int before = counters().failures;
        for (const uint32_t out : {kOut, kOut + 0x400u + 4u})
        {
            Env57 env;
            graph(4u, {{0u, 1u, 1.5f}, {1u, 2u, 2.0f}});
            emptyCache();
            const uint32_t work = C00063(0x1c04u, 1u).addr;
            (void)C00060(gptr<void>(work));
            std::memset(mem(kOut), 0xcc, 0x800u);
            GA2T_CHECK(route(0u, 2u, kOut) == 3);
            // the work block is released again
            const uint32_t again = C00063(0x1c04u, 1u).addr;
            GA2T_CHECK(work != 0u && again == work);
            (void)C00060(gptr<void>(again));
            const gptr<void> payload = Game_FindIntMapPayload_C03882(gptr<void>(kTree), 0u, 2u);
            GA2T_CHECK(payload.addr != 0u && std::memcmp(mem(payload.addr), mem(kOut), 0x104u) == 0);
            // another graph: the stored route is still answered, all 0x104 bytes of it
            graph(4u, {});
            std::memset(mem(out), 0x11, 0x120u);
            GA2T_CHECK(route(0u, 2u, out) == 3);
            GA2T_CHECK(std::memcmp(mem(out), mem(kOut), 0x104u) == 0 && get32(out + 0x104u) == 0x11111111u);
            // the other direction is another entry
            GA2T_CHECK(route(2u, 0u, out) == -1);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177RouteCache);
} // namespace tests
GA2_END_DISC_NS
