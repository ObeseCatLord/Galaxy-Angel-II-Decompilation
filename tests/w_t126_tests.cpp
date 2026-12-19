// t126: art-free tests of the slice's small natives (C04530, C06101, C06102, C05575, C03465). Each case runs as a guest entry (through
// the call-in thunk) and as a C++ call. Expected values are worked out from the listings; the callees that have effects (C00089,
// the jalr target of C05575) are observed through stubs in the test function table.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "w_t115_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // ---------------------------------------------------------------------------------------------- C04530
        constexpr uint32_t kRing = 0x00900000u;
    }

    int runW126WholeRing()
    {
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            uint32_t used, end, first, size, start, guard;
            uint64_t expect;
        };
        // fields: +0x38 span (used), +0x34 end, +0x30 first, +0x2c size, +0x28 start, +0x24 guard
        const Case cases[] = {
            {"nothing used", 0u, 0x1000u, 0x2000u, 0x1800u, 0x100u, 0x500u, 1u},
            {"size zero", 7u, 0x1000u, 0x2000u, 0u, 0x100u, 0x500u, 1u},
            {"guard in the way of the wrap", 5u, 0x1000u, 0x2000u, 0x1800u, 0x100u, 0x500u, 0u},
            {"size wraps to zero (sign-extended word)", 5u, 0x1000u, 0x2000u, 0xfffff000u, 0x100u, 0x500u, 1u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kRing + 0x24u, c.guard);
                put32(kRing + 0x28u, c.start);
                put32(kRing + 0x2cu, c.size);
                put32(kRing + 0x30u, c.first);
                put32(kRing + 0x34u, c.end);
                put32(kRing + 0x38u, c.used);
                const std::vector<uint8_t> image(mem(kRing), mem(kRing) + 0x100u);
                const uint64_t got = invoke<&Axl_MakeRoomForWholeRing_C04530>(env, guest, kAddr_Axl_MakeRoomForWholeRing_C04530, gptr<void>(kRing));
                if (got != c.expect)
                    std::printf("t126 C04530 case '%s' result %llx\n", c.name, static_cast<unsigned long long>(got));
                GA2T_CHECK(got == c.expect);
                GA2T_CHECK(std::vector<uint8_t>(mem(kRing), mem(kRing) + 0x100u) == image);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126WholeRing);

    namespace
    {
        // ---------------------------------------------------------------------------------------------- C06101 / C06102
        constexpr uint32_t kSelf = 0x00880000u, kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kVt = 0x00922000u;
        constexpr uint32_t kObjects = 0x00920000u, kNodes = 0x00930000u;
        constexpr uint32_t objectOf(uint32_t i) { return kObjects + 0x100u * i; }
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x100u * i; }
        std::vector<uint8_t> g_deep;
        void snapshot(unsigned stub, R5900Context *)
        {
            if (stub == 0u && g_deep.empty())
                g_deep.assign(mem(kStack - 0xf0u), mem(kStack - 0xf0u) + 0xf0u);
        }

        // Four nodes, each with the handle of a distinct object (index i, generation 0x40 + i); queueing a node notifies its
        // object once (the stub at stubAddress(0), argument object + 0x20) and flags it, so the stub's calls are the visit order.
        void world()
        {
            put32(kData_Ptr_C03487_Handles, kTab);
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 16u);
            put32(kTab + 0x14u, kGen);
            for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                put32(kTab + o, 0u);
            put16(kVt + 0x18u, 0x20u);
            put32(kVt + 0x1cu, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * i, objectOf(i));
                put32(kGen + 4u * i, 0x40u + i);
                put32(objectOf(i) + 0x3cu, 0u);
                put32(objectOf(i) + 8u, kVt);
                put32(nodeOf(i) + 0x3cu, 0u);
                put32(nodeOf(i) + 0x30u, ((0x40u + i) << 16) | i);
                put32(nodeOf(i), 0u);
                put32(nodeOf(i) + 0x10u, 0u);
                put32(nodeOf(i) + 0x1cu, 0u);
            }
            stubs().results[0] = {0x55u};
        }
        std::vector<uint32_t> visited()
        {
            std::vector<uint32_t> order;
            for (const auto &s : stubs().seen)
                order.push_back(static_cast<uint32_t>(s.a0));
            return order;
        }
        std::vector<uint32_t> expectedVisits(std::initializer_list<uint32_t> nodes)
        {
            std::vector<uint32_t> out;
            for (uint32_t n : nodes)
                out.push_back(objectOf(n) + 0x20u);
            return out;
        }
        void links(uint32_t entryAddress, std::initializer_list<uint32_t> nodes)
        {
            uint32_t slot = entryAddress;
            for (uint32_t n : nodes)
            {
                put32(slot, nodeOf(n) + 0x1cu);
                slot = nodeOf(n) + 0x1cu;
            }
            put32(slot, 0u);
        }
    }

    int runW126NodeLists()
    {
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            int64_t first, last;
            std::vector<uint32_t> expect;
        };
        const std::vector<Case> cases = {
            {"entries 1 and 2", 1, 3, {1u, 2u}},
            {"all four entries", 0, 4, {0u, 1u, 2u, 3u}},
            {"last entry only", 3, 4, {3u}},
            {"empty range", 2, 2, {}},
            {"reversed range", 3, 1, {}},
            {"upper bits make first greater", 0x100000001ll, 1, {}},
            {"negative first (entries -1 and 0)", -1, 1, {0u}},
        };
        for (bool guest : {true, false})
        {
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                // entries from +0x30, 12 bytes each: 0 -> [n0], 1 -> [n1, n2], 2 -> empty, 3 -> [n3]
                for (uint32_t o = 0; o < 0x60u; o += 4u)
                    put32(kSelf + o, 0u);
                links(kSelf + 0x30u, {0u});
                links(kSelf + 0x3cu, {1u, 2u});
                links(kSelf + 0x54u, {3u});
                const uint64_t a1 = 0x1234567800000000ull;
                invoke<&Common_QueueNodeListsInRange_C06101>(env, guest, kAddr_Common_QueueNodeListsInRange_C06101, gptr<void>(kSelf), a1,
                                                             c.first, c.last);
                const std::vector<uint32_t> got = visited();
                if (got.size() != c.expect.size())
                    std::printf("t126 C06101 case '%s' visited %zu\n", c.name, got.size());
                std::vector<uint32_t> want;
                for (uint32_t n : c.expect)
                    want.push_back(objectOf(n) + 0x20u);
                GA2T_CHECK(got == want);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    bool seen = false;
                    for (uint32_t n : c.expect)
                        seen = seen || n == i;
                    GA2T_CHECK(get32(objectOf(i) + 0x3cu) == (seen ? 2u : 0u));
                }
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == pattern(18) &&
                           get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        }
        // a first entry whose low word is -1 (0xffffffff) but whose register is positive: two entries, -1 and 0 (count = low(last - first))
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            world();
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(kSelf + o, 0u);
            links(kSelf + 0x24u, {2u});
            links(kSelf + 0x30u, {0u, 3u});
            invoke<&Common_QueueNodeListsInRange_C06101>(env, guest, kAddr_Common_QueueNodeListsInRange_C06101, gptr<void>(kSelf), 0u,
                                                         0xffffffffll, 0x100000001ll);
            GA2T_CHECK(visited() == expectedVisits({2u, 0u, 3u}));
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126NodeLists);

    int runW126NodeTree()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            world();
            // tree: n0 (root) -> children n1, n2 (chain by +0); n1 -> child n3
            put32(nodeOf(0) + 0x10u, nodeOf(1));
            put32(nodeOf(1), nodeOf(2));
            put32(nodeOf(1) + 0x10u, nodeOf(3));
            g_deep.clear();
            stubs().effect = &snapshot;
            invoke<&Common_QueueNodeTree_C06102>(env, guest, kAddr_Common_QueueNodeTree_C06102, 0x1111222233334444ull, 0x5555666677778888ull,
                                                 gptr<void>(nodeOf(0)));
            GA2T_CHECK(visited() == expectedVisits({3u, 1u, 2u, 0u}));
            for (uint32_t i = 0; i < 4u; ++i)
                GA2T_CHECK(get32(objectOf(i) + 0x3cu) == 2u);
            // the root's frame (0x30 bytes): the caller's s0 .. s3 and ra
            for (unsigned n = 0; n < 4u; ++n)
                GA2T_CHECK(get64(kStack - 0x30u + 8u * n) == pattern(16u + n));
            GA2T_CHECK(get64(kStack - 0x30u + 0x20u) == kReturn);
            // while the first node (n3, depth 2) was queued: the frames of the depth 1 and 2 calls hold the parent's registers and the
            // address after the jal (entry + 0x3c)
            GA2T_CHECK(g_deep.size() == 0xf0u);
            if (g_deep.size() == 0xf0u)
            {
                const auto word = [&](uint32_t below, uint32_t offset) {
                    uint64_t v;
                    std::memcpy(&v, &g_deep[0xf0u - below + offset], 8);
                    return v;
                };
                // depth 1 (n1): s0 = n1, s1 = a1, s2 = a0, s3 = n0
                GA2T_CHECK(word(0x60u, 0) == sx(nodeOf(1)) && word(0x60u, 8) == 0x5555666677778888ull && word(0x60u, 0x10) == 0x1111222233334444ull);
                GA2T_CHECK(word(0x60u, 0x18) == sx(nodeOf(0)) && word(0x60u, 0x20) == kAddr_Common_QueueNodeTree_C06102 + 0x3cu);
                // depth 2 (n3): s0 = n3, s1 = a1, s2 = a0, s3 = n1
                GA2T_CHECK(word(0x90u, 0) == sx(nodeOf(3)) && word(0x90u, 8) == 0x5555666677778888ull && word(0x90u, 0x10) == 0x1111222233334444ull);
                GA2T_CHECK(word(0x90u, 0x18) == sx(nodeOf(1)) && word(0x90u, 0x20) == kAddr_Common_QueueNodeTree_C06102 + 0x3cu);
            }
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        // a leaf: no children, one visit
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            world();
            invoke<&Common_QueueNodeTree_C06102>(env, guest, kAddr_Common_QueueNodeTree_C06102, 0u, 0u, gptr<void>(nodeOf(2)));
            GA2T_CHECK(visited() == expectedVisits({2u}));
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126NodeTree);

    namespace
    {
        // ---------------------------------------------------------------------------------------------- C05575
        constexpr uint32_t kObj = 0x00900000u, kTable = 0x00910000u;
        uint64_t g_t0 = 0, g_local[3];
        uint32_t g_write0 = 0, g_write1 = 0;
        void localsEffect(unsigned, R5900Context *ctx)
        {
            g_t0 = get(*ctx, 8u);
            const uint32_t locals = static_cast<uint32_t>(g_t0);
            g_local[0] = get32(locals);
            g_local[1] = get32(locals + 4u);
            g_local[2] = get32(locals + 8u);
            put32(locals, g_write0);
            put32(locals + 4u, g_write1);
        }
    }

    int runW126CallEntry()
    {
        const int before = counters().failures;
        constexpr uint32_t kOut = 0x00920000u;
        struct Case
        {
            const char *name;
            int16_t adjust;
            uint64_t result;
            uint32_t write0, write1;
            int32_t expect;
            bool stored;
        };
        const Case cases[] = {
            {"second local 6", 0x20, 0, 0xcafe0001u, 6u, 1, true},
            {"second local 5", -8, 0, 0xcafe0002u, 5u, 0, true},
            {"second local 7", 0, 0, 0xcafe0003u, 7u, 1, true},
            {"second local negative", 4, 0, 0xcafe0004u, 0xffffffffu, 0, true},
            {"second local 0x80000000", 4, 0, 0xcafe0005u, 0x80000000u, 0, true},
            {"nonzero result", 0x10, 1u, 0xcafe0006u, 9u, 0, false},
            {"result only in the upper word", 0x10, 0x100000000ull, 0xcafe0007u, 9u, 0, false},
            {"negative result", 0x10, 0xffffffffffffffffull, 0xcafe0008u, 9u, 0, false},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kObj + 4u, kTable);
                put16(kTable + 0x10u, static_cast<uint16_t>(c.adjust));
                put32(kTable + 0x14u, stubAddress(0));
                put32(kOut, 0x13572468u);
                // dirty frame memory: the locals must be zeroed by the function
                for (uint32_t o = 0; o < 0x20u; o += 4u)
                    put32(kStack - 0x20u + o, 0xdeadbeefu);
                stubs().results[0] = {c.result};
                stubs().effect = &localsEffect;
                g_write0 = c.write0;
                g_write1 = c.write1;
                g_t0 = 0;
                const uint64_t a1 = 0x0123456789abcdefull, a2 = 0xfedcba9876543210ull;
                const uint64_t got = invoke<&Common_CallEntry0x10WithLocals_C05575>(env, guest, kAddr_Common_CallEntry0x10WithLocals_C05575,
                                                                                    gptr<void>(kObj), a1, a2, gptr<void>(kOut));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(kObj + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                    GA2T_CHECK(seen[0].a1 == 6u && seen[0].a2 == a1 && seen[0].a3 == a2);
                    GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                }
                GA2T_CHECK(g_t0 == kStack - 0x20u);
                GA2T_CHECK(g_local[0] == 0u && g_local[1] == 0u && g_local[2] == 0u);
                GA2T_CHECK(got == static_cast<uint64_t>(static_cast<int64_t>(c.expect)));
                GA2T_CHECK(get32(kOut) == (c.stored ? c.write0 : 0x13572468u));
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126CallEntry);
}
GA2_END_DISC_NS
