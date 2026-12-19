// t117: art-free test of C04522 (Axl_ReleaseNodesInRange_C04522, src/axl/w_t117_axl.cpp). The hook of the owner is a stub handler in the
// test function table (tests/w_t112_support.h). Each case builds a doubly linked node list (children lists at node + 0x10) in guest
// memory, runs the native as a guest entry (through the real call-in thunk) and as a C++ call, and compares every word written by the
// build with a shadow model that applies the listing's steps (release the prefix of nodes inside [lo, hi), unlink, hook, count, bounds).
// The model of Axl_UnlinkNodeTree_C04540 (children first, unlink, hook) and of Common_C04539 (follow +0x14 while bit 1 of +8) is written
// out here from their listings, not taken from the natives.
#include "ga2gen.h"

#include <cstdio>

#include "w_t112_support.h"

#include <map>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        constexpr uint32_t kOwner = 0x00900000u;
        struct Node
        {
            uint32_t addr;
            uint16_t flags;
            uint32_t size;
            std::vector<Node> kids;
        };
        struct World
        {
            std::map<uint32_t, uint32_t> words;
            void put(uint32_t a, uint32_t v)
            {
                words[a] = v;
                put32(a, v);
            }
            uint32_t at(uint32_t a) const { return words.at(a); }
        };

        void buildList(World &w, uint32_t head, const std::vector<Node> &list)
        {
            if (list.empty())
            {
                w.put(head, head);
                w.put(head + 4u, head);
                return;
            }
            w.put(head, list.front().addr);
            w.put(head + 4u, list.back().addr);
            for (size_t i = 0; i < list.size(); ++i)
            {
                const Node &n = list[i];
                w.put(n.addr, i + 1u < list.size() ? list[i + 1u].addr : head);
                w.put(n.addr + 4u, i > 0 ? list[i - 1u].addr : head);
                w.put(n.addr + 8u, 0xabcd0000u | n.flags); // the halfword flags in the low half
                w.put(n.addr + 0xCu, n.size);
                buildList(w, n.addr + 0x10u, n.kids);
            }
        }

        // listing of C04540 (recursive release of a child) on the shadow model; hooks are recorded in order
        void releaseChild(World &w, uint32_t node, std::vector<uint32_t> &hooks, const Node &desc)
        {
            if ((w.at(node + 8u) & 2u) != 0u)
                for (const Node &kid : desc.kids)
                    releaseChild(w, kid.addr, hooks, kid);
            const uint32_t prev = w.at(node + 4u), next = w.at(node);
            w.put(prev, next);
            w.put(w.at(node) + 4u, w.at(node + 4u));
            hooks.push_back(node);
        }

        // Common_C04539: follow +0x14 while bit 1 of the halfword at +8 is set, then the node's address plus its word +0xc
        uint32_t chainEnd(const World &w, uint32_t p)
        {
            while ((w.at(p + 8u) & 2u) != 0u)
                p = w.at(p + 0x14u);
            return p + w.at(p + 0xCu);
        }

        uint32_t nodeAddr(unsigned k) { return 0x00910000u + 0x100u * k; }

        void runCase(bool guest, const std::vector<Node> &list, uint64_t lo, uint64_t hi, bool hook, uint32_t spare)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            World w;
            const uint32_t head = kOwner + 0x10u;
            buildList(w, head, list);
            w.put(kOwner + 0x18u, static_cast<uint32_t>(list.size()) + spare);
            w.put(kOwner + 0x28u, 0x00800000u);
            w.put(kOwner + 0x2Cu, 0x00001000u);
            w.put(kOwner + 0x30u, 0x11111111u);
            w.put(kOwner + 0x34u, 0x22222222u);
            w.put(kOwner + 0x38u, 0x33333333u);
            w.put(kOwner + 0x3Cu, hook ? stubAddress(0) : 0u);
            w.put(kOwner + 0x40u, 0x80000001u);
            // the model: the prefix of nodes inside [lo, hi)
            std::vector<uint32_t> hooks;
            size_t index = 0;
            std::vector<Node> remaining = list;
            while (index < list.size())
            {
                const uint64_t address = list[index].addr;
                if (address < lo || !(address < hi))
                    break;
                const Node &n = list[index];
                if ((n.flags & 2u) != 0u)
                    for (const Node &kid : n.kids)
                        releaseChild(w, kid.addr, hooks, kid);
                const uint32_t prev = w.at(n.addr + 4u), next = w.at(n.addr);
                w.put(prev, next);
                w.put(w.at(n.addr) + 4u, w.at(n.addr + 4u));
                if (hook)
                    hooks.push_back(n.addr);
                w.put(kOwner + 0x18u, w.at(kOwner + 0x18u) - 1u);
                ++index;
            }
            if (!hook)
                hooks.clear();
            // the bounds
            const uint32_t first = w.at(head);
            if (first == head)
            {
                w.put(kOwner + 0x38u, 0u);
                w.put(kOwner + 0x34u, w.at(kOwner + 0x28u));
                w.put(kOwner + 0x30u, w.at(kOwner + 0x28u));
            }
            else
            {
                const uint32_t last = w.at(head + 4u);
                const uint32_t end = (w.at(last + 8u) & 2u) != 0u ? chainEnd(w, w.at(last + 0x14u)) : last + w.at(last + 0xCu);
                w.put(kOwner + 0x30u, first);
                w.put(kOwner + 0x34u, end);
                w.put(kOwner + 0x38u, first < end ? end - first : w.at(kOwner + 0x2Cu) - (first - end));
            }
            // the original's state before the call (a second World instance would repeat the build): rebuild fresh and run
            World fresh;
            buildList(fresh, head, list);
            for (const auto &entry : {std::pair<uint32_t, uint32_t>{kOwner + 0x18u, static_cast<uint32_t>(list.size()) + spare},
                                      {kOwner + 0x28u, 0x00800000u}, {kOwner + 0x2Cu, 0x00001000u}, {kOwner + 0x30u, 0x11111111u},
                                      {kOwner + 0x34u, 0x22222222u}, {kOwner + 0x38u, 0x33333333u}, {kOwner + 0x3Cu, hook ? stubAddress(0) : 0u},
                                      {kOwner + 0x40u, 0x80000001u}})
                fresh.put(entry.first, entry.second);
            set(f.ctx, 4u, kOwner);
            set(f.ctx, 5u, lo);
            set(f.ctx, 6u, hi);
            if (guest)
            {
                f.ctx.pc = kAddr_Axl_ReleaseNodesInRange_C04522;
                ::ga2::abi::callin<&Axl_ReleaseNodesInRange_C04522, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                f.ctx.pc = 0x00400100u;
                Axl_ReleaseNodesInRange_C04522(gptr<void>(kOwner), lo, hi);
            }
            for (const auto &entry : w.words)
                GA2T_CHECK(get32(entry.first) == entry.second);
            // the frame: s0 .. s7 at +0 .. +0x38, ra at +0x40
            for (unsigned k = 0; k < 8u; ++k)
                GA2T_CHECK(ld64(kStack - 0x50u + 8u * k) == kJunk + 16u + k);
            GA2T_CHECK(ld64(kStack - 0x50u + 0x40u) == kReturn);
            // the hook calls: (0, node sign-extended, the word at +0x40 sign-extended), in order
            GA2T_CHECK(g_stubs[0].seen.size() == hooks.size());
            for (size_t i = 0; i < hooks.size() && i < g_stubs[0].seen.size(); ++i)
            {
                GA2T_CHECK(g_stubs[0].seen[i].a0 == 0u);
                GA2T_CHECK(g_stubs[0].seen[i].a1 == sx(hooks[i]));
                GA2T_CHECK(g_stubs[0].seen[i].a2 == sx(0x80000001u));
                GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[i].sp) < kStack - 0x50u);
            }
            GA2T_CHECK(get(f.ctx, 29u) == kStack && get(f.ctx, 31u) == kReturn);
            for (unsigned r = 16u; r <= 23u; ++r)
                GA2T_CHECK(get(f.ctx, r) == kJunk + r);
        }

        Node leaf(uint32_t addr, uint16_t flags, uint32_t size) { return Node{addr, flags, size, {}}; }
    }

    int runW117ReleaseNodes()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        // list shapes: node k at nodeAddr(k); children and grandchildren in their own regions
        auto kid = [](uint32_t base, uint16_t flags, uint32_t size) { return leaf(0x00920000u + base, flags, size); };
        const std::vector<std::vector<Node>> lists = {
            {},
            {leaf(nodeAddr(0), 0, 0x40)},
            {leaf(nodeAddr(0), 0, 0x40), leaf(nodeAddr(1), 0, 0x80)},
            {leaf(nodeAddr(0), 0, 0x40), leaf(nodeAddr(1), 1, 0x80), leaf(nodeAddr(2), 0x8000, 0x20)},
            // bit 1 with children: released first
            {Node{nodeAddr(0), 2, 0x40, {kid(0x00, 0, 0x10), kid(0x40, 1, 0x20)}}, leaf(nodeAddr(1), 0, 0x80)},
            // bit 1 with an empty child list, bit 1 clear with children (left alone)
            {leaf(nodeAddr(0), 2, 0x40), Node{nodeAddr(1), 0, 0x80, {kid(0x80, 0, 0x10)}}, leaf(nodeAddr(2), 0, 0x10)},
            // nested children (the bit 1 child has a child of its own)
            {Node{nodeAddr(0), 2, 0x40, {Node{0x00920000u, 2, 0x10, {leaf(0x00921000u, 0, 0x8)}}, kid(0x40, 0, 0x20)}}, leaf(nodeAddr(1), 0, 0x80)},
            // the last node survives with bit 1: its chain of last children gives the end
            {leaf(nodeAddr(0), 0, 0x40), Node{nodeAddr(1), 2, 0x80, {kid(0x00, 0, 0x30), Node{0x00920040u, 3, 0x10, {leaf(0x00921000u, 0, 0x44), leaf(0x00921100u, 0, 0x55)}}}}},
            // a descending list (the last node below the first): the second span formula
            {leaf(nodeAddr(2), 0, 0x40), leaf(nodeAddr(1), 0, 0x80), leaf(nodeAddr(0), 0, 0x20)},
            // node sizes that wrap
            {leaf(nodeAddr(0), 0, 0xfffffff0u), leaf(nodeAddr(1), 0, 0x80000000u)},
        };
        for (const bool guest : {true, false})
        {
            for (const auto &list : lists)
            {
                const std::vector<std::pair<uint64_t, uint64_t>> windows = {
                    {0u, ~0ull},
                    {0u, 0x100000000ull},
                    {0x100000000ull, ~0ull},
                    {0x80000000ull, ~0ull},
                    {0u, 0x80000000ull},
                    {0xffffffff00000000ull, ~0ull},
                    {nodeAddr(0), nodeAddr(0) + 1u},
                    {nodeAddr(0) + 1u, ~0ull},
                    {0u, nodeAddr(0)},
                    {0u, nodeAddr(1)},
                    {nodeAddr(0), nodeAddr(1)},
                    {nodeAddr(0), nodeAddr(2) + 1u},
                    {nodeAddr(2), nodeAddr(1)},
                    {nodeAddr(1), nodeAddr(2)},
                    {nodeAddr(0), nodeAddr(2)},
                };
                for (const auto &window : windows)
                {
                    runCase(guest, list, window.first, window.second, true, 0u);
                    runCase(guest, list, window.first, window.second, false, 3u);
                }
            }
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117ReleaseNodes);
}
GA2_END_DISC_NS
