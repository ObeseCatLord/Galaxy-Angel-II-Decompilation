// Art-free tests of C06162 (Common_RemoveTreeEntryByObject_C06162, src/common/w_t113_tree_erase.cpp). Red-black trees of 1..31 nodes
// (balanced, last level red) are built on the heap fixture (nodes are real blocks of the repalloc heap) and emptied by erasing
// entries in several orders; after every erase the tree is checked from memory against the red-black rules (colors, equal black height,
// no red-red, parent links, header leftmost / rightmost / root, node count) and against the expected in-order list; the virtual
// release (stub in the test function table) is checked for its arguments and order. Not-found and whole-register cases leave all
// memory alone. The heap effect (C06179, C00024) is compared with the callees' own effect on a one-node tree, where the erase writes
// nothing else inside the heap.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t84.h"
#include "w_t113_support.h"

#include <algorithm>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kHandler0 = 0x002bff00u;
        constexpr uint64_t kReturn = 0x0000000000401230ull, kMark = 0x4b5a690000000000ull;
        constexpr uint32_t kSelf = 0x00900400u, kTree = kSelf + 4u, kHeader = 0x00910000u;
        constexpr uint32_t kObjects = 0x00920000u, kVtables = 0x00924000u, kBlock = 0x00a00000u, kBlockSize = 0x10000u;
        constexpr uint32_t kHeap = kData_RepallocHeap_2b6420;
        constexpr int32_t kAdjust[4] = {0x30, -0x20, 0, 0x7ff0};

        uint32_t rd32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        uint64_t rd64(uint32_t a) { return ::ga2::load<uint64_t>(a); }
        void wr32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct Tree
        {
            std::vector<uint32_t> addr;  // node i (in key order)
            std::vector<int> order;      // the in-order list of node numbers still in the tree
        };
        uint32_t objectOf(int i) { return i % 4 == 2 ? 0u : kObjects + 0x100u * static_cast<uint32_t>(i); }

        uint32_t build(Tree &t, int lo, int hi, int depth, int levels, bool full, uint32_t parent)
        {
            if (lo > hi)
                return 0u;
            const int mid = (lo + hi) / 2;
            const uint32_t a = t.addr[static_cast<std::size_t>(mid)];
            wr32(a + 0, (!full && depth == levels - 1) ? 0u : 1u);
            wr32(a + 4, parent);
            wr32(a + 8, build(t, lo, mid - 1, depth + 1, levels, full, a));
            wr32(a + 0xC, build(t, mid + 1, hi, depth + 1, levels, full, a));
            return a;
        }

        // lays out a tree of n nodes; returns false when the heap ran out
        void makeTree(Tree &t, int n)
        {
            t = Tree{};
            const uint32_t name = 0x00930300u;
            wr32(name, 0u);
            for (int i = 0; i < n; ++i)
            {
                const uint32_t p = C00022(gptr<void>(kHeap), 0x60u, 0x10u, gptr<const char>(name), gptr<const char>(kData_RepallocFile_2d9ed0), 0x7Bu).addr;
                for (uint32_t o = 0; o < 0x60u; o += 4u)
                    wr32(p + o, 0u);
                t.addr.push_back(p);
                t.order.push_back(i);
            }
            int levels = 0;
            while ((1 << levels) - 1 < n)
                ++levels;
            const bool full = n == (1 << levels) - 1;
            const uint32_t root = build(t, 0, n - 1, 0, levels, full, kHeader);
            for (int i = 0; i < n; ++i)
            {
                const uint32_t a = t.addr[static_cast<std::size_t>(i)];
                wr32(a + 0x58, objectOf(i));
                if (objectOf(i) != 0u)
                {
                    const uint32_t object = objectOf(i);
                    const uint32_t vtable = kVtables + 0x40u * static_cast<uint32_t>(i % 8);
                    wr32(object + 8, vtable);
                    ::ga2::store<uint16_t>(vtable + 8u, static_cast<uint16_t>(kAdjust[i % 4]));
                    wr32(vtable + 0xCu, kHandler0);
                }
            }
            wr32(kHeader + 0, 0u);
            wr32(kHeader + 4, root);
            wr32(kHeader + 8, n ? t.addr.front() : kHeader);
            wr32(kHeader + 0xC, n ? t.addr.back() : kHeader);
            wr32(kSelf, 0u);
            wr32(kTree + 4, kHeader);
            wr32(kTree + 8, static_cast<uint32_t>(n));
        }

        void collect(uint32_t node, std::vector<uint32_t> &out)
        {
            if (node == 0u)
                return;
            collect(rd32(node + 8), out);
            out.push_back(node);
            collect(rd32(node + 0xC), out);
        }
        int blackHeight(uint32_t node, uint32_t parent, bool &ok)
        {
            if (node == 0u)
                return 1;
            if (rd32(node + 4) != parent)
                ok = false;
            const uint32_t color = rd32(node);
            if (color > 1u)
                ok = false;
            const uint32_t l = rd32(node + 8), r = rd32(node + 0xC);
            if (color == 0u && ((l != 0u && rd32(l) == 0u) || (r != 0u && rd32(r) == 0u)))
                ok = false;
            const int hl = blackHeight(l, node, ok), hr = blackHeight(r, node, ok);
            if (hl != hr)
                ok = false;
            return hl + (color == 1u ? 1 : 0);
        }
        // the rules, from memory, against the expected in-order list
        void checkTree(const Tree &t, const char *what)
        {
            std::vector<uint32_t> got;
            const uint32_t root = rd32(kHeader + 4);
            collect(root, got);
            std::vector<uint32_t> want;
            for (int i : t.order)
                want.push_back(t.addr[static_cast<std::size_t>(i)]);
            GA2T_CHECK(got == want);
            bool ok = true;
            blackHeight(root, kHeader, ok);
            if (root != 0u)
                GA2T_CHECK(rd32(root) == 1u);
            GA2T_CHECK(ok);
            GA2T_CHECK(rd32(kHeader + 8) == (want.empty() ? kHeader : want.front()));
            GA2T_CHECK(rd32(kHeader + 0xC) == (want.empty() ? kHeader : want.back()));
            GA2T_CHECK(rd32(kTree + 8) == want.size());
            GA2T_CHECK(rd32(kTree + 4) == kHeader && rd32(kHeader) == 0u);
            if (!(got == want && ok))
                std::fprintf(stderr, "[t113] tree check failed: %s\n", what);
        }
    }

    int runW113TreeErase()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        for (const bool guest : {true, false})
        {
            StubTable table(scope.runtime);
            GA2T_CHECK(table.add<0>(kHandler0));
            uint32_t seed = 1;
            // erase sequences: in order, reverse, and three shuffles, on trees of several sizes
            for (const int n : {1, 2, 3, 4, 5, 6, 7, 8, 10, 15, 16, 17, 21, 31})
            {
                for (int mode = 0; mode < 5; ++mode)
                {
                    installArena();
                    seedHeap(kHeap, kBlock, kBlockSize);
                    Tree t;
                    makeTree(t, n);
                    checkTree(t, "built");
                    std::vector<int> sequence = t.order;
                    if (mode == 1)
                        std::reverse(sequence.begin(), sequence.end());
                    else if (mode >= 2)
                    {
                        Rng rng(seed++ * 7919u + static_cast<uint32_t>(n));
                        for (std::size_t i = sequence.size(); i > 1; --i)
                            std::swap(sequence[i - 1], sequence[rng.below(static_cast<uint32_t>(i))]);
                    }
                    for (const int victim : sequence)
                    {
                        stubs().seen.clear();
                        fillRegisters(ctx);
                        set(ctx, 29u, kStack);
                        set(ctx, 31u, kReturn);
                        // the first node in order with that object pointer (several nodes have a null pointer)
                        int expectedNode = -1;
                        for (int i : t.order)
                            if (objectOf(i) == objectOf(victim))
                            {
                                expectedNode = i;
                                break;
                            }
                        GA2T_CHECK(expectedNode >= 0);
                        ctx.pc = guest ? kAddr_Common_RemoveTreeEntryByObject_C06162 : 0x00400100u;
                        if (guest)
                        {
                            set(ctx, 4u, kSelf);
                            set(ctx, 5u, sxw(objectOf(victim)));
                            ::ga2::abi::callin<&Common_RemoveTreeEntryByObject_C06162, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                        }
                        else
                            Common_RemoveTreeEntryByObject_C06162(gptr<void>(kSelf), sxw(objectOf(victim)));
                        t.order.erase(std::find(t.order.begin(), t.order.end(), expectedNode));
                        checkTree(t, "after an erase");
                        const bool hasObject = objectOf(expectedNode) != 0u;
                        GA2T_CHECK(stubs().seen.size() == (hasObject ? 1u : 0u));
                        if (hasObject && stubs().seen.size() == 1u)
                        {
                            const Seen &s = stubs().seen[0];
                            const uint32_t o = objectOf(expectedNode);
                            GA2T_CHECK(static_cast<uint32_t>(s.sp) < kStack - 0x80u);
                            GA2T_CHECK(s.a[0] == sxw(o + static_cast<uint32_t>(kAdjust[expectedNode % 4])) && s.a[1] == 3u && s.a[2] == sxw(o));
                        }
                        // frame words and registers
                        GA2T_CHECK(rd64(kStack - 0x80u + 0x60u) == kMark + 16u && rd64(kStack - 0x80u + 0x68u) == kMark + 17u &&
                                   rd64(kStack - 0x80u + 0x70u) == kReturn);
                        GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn && get(ctx, 16u) == kMark + 16u && get(ctx, 17u) == kMark + 17u);
                    }
                    GA2T_CHECK(t.order.empty() && rd32(kTree + 8) == 0u && rd32(kHeader + 4) == 0u);
                }
            }
            // not found, a whole register that differs only in its upper bits, and an empty tree: nothing changes
            {
                installArena();
                seedHeap(kHeap, kBlock, kBlockSize);
                Tree t;
                makeTree(t, 7);
                const std::vector<uint8_t> heapImage(mem(kBlock), mem(kBlock) + 0x1000u);
                for (const uint64_t object : {0x00123456ull, 0x0000000100000000ull | objectOf(0), 0x0000000100000000ull | objectOf(1), 0xffffffff00000000ull | objectOf(3)})
                {
                    stubs().seen.clear();
                    fillRegisters(ctx);
                    set(ctx, 29u, kStack);
                    ctx.pc = 0x00400100u;
                    Common_RemoveTreeEntryByObject_C06162(gptr<void>(kSelf), object);
                    GA2T_CHECK(stubs().seen.empty());
                    checkTree(t, "not found");
                    GA2T_CHECK(std::equal(heapImage.begin(), heapImage.end(), mem(kBlock)));
                }
                makeTree(t, 0);
                const uint32_t emptyWord = rd32(kTree + 8);
                Common_RemoveTreeEntryByObject_C06162(gptr<void>(kSelf), 0u);
                GA2T_CHECK(rd32(kTree + 8) == emptyWord && rd32(kHeader + 8) == kHeader && stubs().seen.empty());
            }
            // the heap effect on a one-node tree: the node's block is released the way C06179 (node + 0x10, 2) and C00024 do it
            {
                installArena();
                seedHeap(kHeap, kBlock, kBlockSize);
                Tree t;
                makeTree(t, 1);
                const auto snapshot = [&]() { return std::vector<uint8_t>(mem(kBlock - 0x400u), mem(kBlock) + kBlockSize); };
                const auto restore = [&](const std::vector<uint8_t> &s) { std::memcpy(mem(kBlock - 0x400u), s.data(), s.size()); };
                const std::vector<uint8_t> before = snapshot();
                const uint32_t z = t.addr[0];
                fillRegisters(ctx);
                set(ctx, 29u, kStack);
                ctx.pc = 0x00400100u;
                Common_RemoveTreeEntryByObject_C06162(gptr<void>(kSelf), sxw(objectOf(0)));
                const std::vector<uint8_t> mine = snapshot();
                restore(before);
                C06179(gptr<void>(z + 0x10u), 2u);
                (void)C00024(gptr<void>(kHeap), gptr<void>(z), kData_RepallocFile_2d9ed0, 0x86u);
                GA2T_CHECK(mine == snapshot());
                GA2T_CHECK(mine != before);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113TreeErase);
}
GA2_END_DISC_NS
