// Art-free tests of the wave t153 CTaskGroup tree natives (C06114 insertion, C06115 range erase) on a default heap seeded with
// one free block (the t57 environment). Trees are built by C06114 itself. The expected memory is made by a model written here
// from the textbook red-black algorithms (SGI _Rb_tree insert and erase): the model keeps the node words, the allocator and
// release callees run for real in the listings' order from the same start state, and the whole heap image must match. The
// red-black invariants and the key order are checked independently, and every rebalance case is counted and required.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t57env;

    namespace
    {
        constexpr uint32_t kRecs153 = 0x00c60000u, kRecSpan153 = 0x100u;
        constexpr uint32_t kTree153 = kRecs153, kOut153 = kRecs153 + 0x20u, kFirst153 = kRecs153 + 0x30u, kLast153 = kRecs153 + 0x34u,
                           kKey153 = kRecs153 + 0x38u;
        uint32_t R153(uint32_t a) { return get32(a); }
        void W153(uint32_t a, uint32_t v) { put32(a, v); }
        const gptr<void> kHeap153(kData_Heap_Default);

        std::vector<uint8_t> image153()
        {
            std::vector<uint8_t> v = heapImage57();
            const std::vector<uint8_t> recs = snapshot57(kRecs153, kRecSpan153);
            v.insert(v.end(), recs.begin(), recs.end());
            return v;
        }
        void restore153(const std::vector<uint8_t> &data)
        {
            const std::pair<uint32_t, uint32_t> regions[] = {{kData_Heap_Default - 0x100u, 0x300u}, {kBlock57, kBlockSize57 + 0x40u}, {kRecs153, kRecSpan153}};
            size_t pos = 0;
            for (const auto &r : regions)
            {
                std::memcpy(mem(r.first), data.data() + pos, r.second);
                pos += r.second;
            }
        }

        struct Node153
        {
            uint32_t color, parent, left, right, key;
        };
        struct Model153
        {
            uint32_t header = 0;
            std::map<uint32_t, Node153> n;
            std::set<std::string> *cases = nullptr;

            void hit(const char *name) { cases->insert(name); }
            uint32_t root() { return n[header].parent; }
            void setRoot(uint32_t v) { n[header].parent = v; }
            void rotate(uint32_t x, bool toLeft)
            {
                auto down = [&](uint32_t node, bool left) -> uint32_t & { return left ? n[node].left : n[node].right; };
                const uint32_t y = down(x, !toLeft);
                down(x, !toLeft) = down(y, toLeft);
                if (down(y, toLeft))
                    n[down(y, toLeft)].parent = x;
                n[y].parent = n[x].parent;
                if (x == root())
                    setRoot(y);
                else if (x == n[n[x].parent].left)
                    n[n[x].parent].left = y;
                else
                    n[n[x].parent].right = y;
                down(y, toLeft) = x;
                n[x].parent = y;
            }
            void insert(uint32_t z, uint32_t y, bool left, uint32_t key, bool linkLeftmost = true)
            {
                if (left)
                {
                    n[y].left = z;
                    if (y == header)
                    {
                        setRoot(z);
                        n[header].right = z;
                    }
                    else if (y == n[header].left && linkLeftmost)
                        n[header].left = z;
                }
                else
                {
                    n[y].right = z;
                    if (y == n[header].right && linkLeftmost)
                        n[header].right = z;
                }
                n[z] = Node153{0u, y, 0u, 0u, key};
                uint32_t x = z;
                while (x != root() && n[n[x].parent].color == 0u)
                {
                    const uint32_t p = n[x].parent, g = n[p].parent;
                    const bool pl = p == n[g].left;
                    const uint32_t u = pl ? n[g].right : n[g].left;
                    if (u && n[u].color == 0u)
                    {
                        hit(pl ? "ins-red-uncle-L" : "ins-red-uncle-R");
                        n[p].color = n[u].color = 1u;
                        n[g].color = 0u;
                        x = g;
                        continue;
                    }
                    if (x == (pl ? n[p].right : n[p].left))
                    {
                        hit(pl ? "ins-inner-L" : "ins-inner-R");
                        x = p;
                        rotate(x, pl);
                    }
                    hit(pl ? "ins-outer-L" : "ins-outer-R");
                    n[n[x].parent].color = 1u;
                    n[n[n[x].parent].parent].color = 0u;
                    rotate(n[n[x].parent].parent, !pl);
                }
                n[root()].color = 1u;
            }
            uint32_t extreme(uint32_t x, bool left)
            {
                while (x && (left ? n[x].left : n[x].right))
                    x = left ? n[x].left : n[x].right;
                return x;
            }
            uint32_t next(uint32_t x)
            {
                if (n[x].right)
                {
                    hit(n[n[x].right].left ? "inc-descend" : "inc-right");
                    return extreme(n[x].right, true);
                }
                uint32_t y = n[x].parent;
                while (x == n[y].right)
                {
                    hit("inc-climb");
                    x = y;
                    y = n[y].parent;
                }
                return n[x].right != y ? y : x;
            }
            void transplant(uint32_t u, uint32_t v)
            {
                if (root() == u)
                    setRoot(v);
                else if (n[n[u].parent].left == u)
                    n[n[u].parent].left = v;
                else
                    n[n[u].parent].right = v;
            }
            void erase(uint32_t z)
            {
                uint32_t y = z, x = 0, xp = 0;
                if (!n[z].left)
                    x = n[z].right;
                else if (!n[z].right)
                    x = n[z].left;
                else
                {
                    y = extreme(n[z].right, true);
                    x = n[y].right;
                }
                const bool wasRoot = root() == z;
                if (y != z)
                {
                    n[n[z].left].parent = y;
                    n[y].left = n[z].left;
                    if (y != n[z].right)
                    {
                        hit(x ? "erase-deep-successor-x" : "erase-deep-successor-null");
                        xp = n[y].parent;
                        if (x)
                            n[x].parent = xp;
                        n[n[y].parent].left = x;
                        n[y].right = n[z].right;
                        n[n[z].right].parent = y;
                    }
                    else
                    {
                        hit("erase-successor-child");
                        xp = y;
                    }
                    transplant(z, y);
                    n[y].parent = n[z].parent;
                    std::swap(n[y].color, n[z].color);
                }
                else
                {
                    xp = n[z].parent;
                    if (x)
                        n[x].parent = xp;
                    transplant(z, x);
                    if (n[header].left == z)
                    {
                        hit(n[z].right ? "erase-leftmost-child" : "erase-leftmost");
                        n[header].left = n[z].right ? extreme(x, true) : n[z].parent;
                    }
                    if (n[header].right == z)
                    {
                        hit(n[z].left ? "erase-rightmost-child" : "erase-rightmost");
                        n[header].right = n[z].left ? extreme(x, false) : n[z].parent;
                    }
                }
                if (wasRoot)
                    hit("erase-root");
                if (n[z].color == 0u)
                {
                    hit("erase-red");
                    return;
                }
                auto black = [&](uint32_t node) { return !node || n[node].color == 1u; };
                while (x != root() && black(x))
                {
                    const bool xl = x == n[xp].left;
                    auto near = [&](uint32_t node) -> uint32_t { return xl ? n[node].left : n[node].right; };
                    auto far = [&](uint32_t node) -> uint32_t { return xl ? n[node].right : n[node].left; };
                    uint32_t w = far(xp);
                    if (n[w].color == 0u)
                    {
                        hit(xl ? "erase-red-sibling-L" : "erase-red-sibling-R");
                        n[w].color = 1u;
                        n[xp].color = 0u;
                        rotate(xp, xl);
                        w = far(xp);
                    }
                    if (black(near(w)) && black(far(w)))
                    {
                        hit(xl ? "erase-black-children-L" : "erase-black-children-R");
                        n[w].color = 0u;
                        x = xp;
                        xp = n[xp].parent;
                        continue;
                    }
                    if (black(far(w)))
                    {
                        hit(xl ? "erase-near-red-L" : "erase-near-red-R");
                        n[near(w)].color = 1u;
                        n[w].color = 0u;
                        rotate(w, !xl);
                        w = far(xp);
                    }
                    hit(xl ? "erase-far-red-L" : "erase-far-red-R");
                    n[w].color = n[xp].color;
                    n[xp].color = 1u;
                    if (far(w))
                        n[far(w)].color = 1u;
                    rotate(xp, xl);
                    break;
                }
                if (x)
                    n[x].color = 1u;
            }
            std::vector<uint32_t> inorder()
            {
                std::vector<uint32_t> out;
                walk(root(), out);
                return out;
            }
            void walk(uint32_t x, std::vector<uint32_t> &out)
            {
                if (!x)
                    return;
                walk(n[x].left, out);
                out.push_back(x);
                walk(n[x].right, out);
            }
            void write(uint32_t node)
            {
                const Node153 &v = n[node];
                W153(node + 0, v.color);
                W153(node + 4, v.parent);
                W153(node + 8, v.left);
                W153(node + 0xC, v.right);
            }
            void writeAll(const std::vector<uint32_t> &live)
            {
                write(header);
                for (uint32_t node : live)
                    write(node);
            }
            // black height of the subtree, -1 on any violated invariant (read from guest memory)
            static int check(uint32_t x, uint32_t parent)
            {
                if (!x)
                    return 1;
                if (R153(x + 4) != parent || R153(x) > 1u)
                    return -1;
                const uint32_t l = R153(x + 8), r = R153(x + 0xC);
                if (R153(x) == 0u && ((l && R153(l) == 0u) || (r && R153(r) == 0u)))
                    return -1;
                const int a = check(l, x), b = check(r, x);
                if (a < 0 || a != b)
                    return -1;
                return a + static_cast<int>(R153(x));
            }
        };

        struct Tree153
        {
            Env57 &env;
            Model153 m;
            uint32_t count = 0;
            Tree153(Env57 &e, std::set<std::string> &cases) : env(e)
            {
                env.reseed();
                m.cases = &cases;
                W153(kData_Label_TaskGroupTag, 0x00d01230u);
                m.header = allocate57(0x14u).addr;
                m.n[m.header] = Node153{0u, 0u, m.header, m.header, 0u};
                W153(m.header + 0, 0);
                m.writeAll({});
                W153(kTree153 + 0, 0xA5A5A5A5u);
                W153(kTree153 + 4, m.header);
                W153(kTree153 + 8, 0);
            }
            // the descent of the insert (equal keys go right)
            uint32_t find(uint32_t key, bool &left)
            {
                uint32_t y = m.header, x = m.root();
                left = true;
                while (x)
                {
                    y = x;
                    left = key < m.n[x].key;
                    x = left ? m.n[x].left : m.n[x].right;
                }
                return y;
            }
            // one insertion through the native, compared with the model: parentReg / addLeft are the registers passed in
            void insertAt(uint64_t parentReg, uint64_t addLeft, uint32_t key, bool left, bool linkExtremes = true)
            {
                const uint32_t y = static_cast<uint32_t>(parentReg);
                W153(kKey153, key);
                W153(kOut153, 0x99999999u);
                const auto start = image153();
                const uint64_t out = 0x0000000700000000ull + kOut153;
                GA2T_CHECK(Game_InsertTaskGroupTreeNode_C06114(out, gptr<void>(kTree153), addLeft, parentReg, gptr<const uint32_t>(kKey153)) == out);
                const uint32_t z = R153(kOut153);
                const auto after = image153();
                restore153(start);
                const uint32_t mine = C00022(kHeap153, 0x14u, 0x10u, gptr<const char>(0x00d01230u), gptr<const char>(kData_File_Repalloc_2d8610), 0x7Bu).addr;
                GA2T_CHECK(mine == z && mine != 0u);
                W153(mine + 0x10, key);
                m.insert(mine, y, left, key, linkExtremes);
                m.writeAll(m.inorder());
                ++count;
                W153(kTree153 + 8, count);
                W153(kOut153, mine);
                GA2T_CHECK(image153() == after);
                restore153(after);
            }
            void insert(uint32_t key)
            {
                bool left = true;
                const uint32_t y = find(key, left);
                insertAt(sx(y), 0u, key, left);
            }
            void invariants()
            {
                const uint32_t root = R153(m.header + 4);
                GA2T_CHECK(root == 0u || R153(root) == 1u);
                GA2T_CHECK(Model153::check(root, m.header) >= 0);
                const std::vector<uint32_t> order = m.inorder();
                GA2T_CHECK(order.size() == count && R153(kTree153 + 8) == count);
                GA2T_CHECK(R153(m.header + 8) == (order.empty() ? m.header : order.front()));
                GA2T_CHECK(R153(m.header + 0xC) == (order.empty() ? m.header : order.back()));
                for (size_t i = 1; i < order.size(); ++i)
                    GA2T_CHECK(R153(order[i - 1] + 0x10) <= R153(order[i] + 0x10));
            }
            // erase of the in-order positions [from, to) through the native, compared with the model
            void eraseRange(size_t from, size_t to)
            {
                const std::vector<uint32_t> order = m.inorder();
                const uint32_t first = from < order.size() ? order[from] : m.header;
                const uint32_t last = to < order.size() ? order[to] : m.header;
                W153(kFirst153, first);
                W153(kLast153, last);
                const auto start = image153();
                Game_EraseTaskGroupTreeRange_C06115(gptr<void>(kTree153), gptr<uint32_t>(kFirst153), gptr<const uint32_t>(kLast153));
                const auto after = image153();
                restore153(start);
                if (from == 0 && last == m.header)
                {
                    if (count != 0u)
                    {
                        for (uint32_t cur = m.root(); cur != 0u;)
                        {
                            C06121(gptr<void>(kTree153), gptr<void>(m.n[cur].right));
                            const uint32_t nx = m.n[cur].left;
                            C00024(kHeap153, gptr<void>(cur), kData_File_Repalloc_2d8610, 0x86u);
                            cur = nx;
                        }
                        W153(m.header + 8, m.header);
                        W153(kTree153 + 8, 0);
                        W153(m.header + 4, 0);
                        W153(m.header + 0xC, m.header);
                        m.n[m.header] = Node153{m.n[m.header].color, 0u, m.header, m.header, 0u};
                        count = 0;
                        m.cases->insert("clear");
                    }
                    else
                        m.cases->insert("clear-empty");
                }
                else
                {
                    uint32_t it = first;
                    while (it != last)
                    {
                        const uint32_t old = it;
                        it = m.next(it);
                        W153(kFirst153, it);
                        m.erase(old);
                        --count;
                        m.writeAll(m.inorder());
                        m.write(old);
                        C00024(kHeap153, gptr<void>(old), kData_File_Repalloc_2d8610, 0x86u);
                        W153(kTree153 + 8, count);
                    }
                    if (first == last)
                        m.cases->insert("empty-range");
                }
                GA2T_CHECK(image153() == after);
                restore153(after);
            }
        };
    }

    int runW153TreeInsert()
    {
        const int before = counters().failures;
        Env57 env;
        std::set<std::string> cases;
        for (uint32_t pattern = 0; pattern < 4; ++pattern)
        {
            Tree153 t(env, cases);
            for (uint32_t i = 0; i < 48; ++i)
            {
                // ascending, descending, converging from both ends, keys across the sign bit (with repeats)
                const uint32_t key = pattern == 0 ? i : pattern == 1 ? 1000u - i : pattern == 2 ? (i & 1u ? 1000u - i : i) : (i % 7u) * 0x30000000u;
                t.insert(key);
                t.invariants();
            }
        }
        for (uint32_t seed = 0; seed < 12; ++seed)
        {
            Tree153 t(env, cases);
            Rng rng(seed + 100);
            const uint32_t total = 2u + rng.below(60);
            for (uint32_t i = 0; i < total; ++i)
                t.insert(rng.next());
            t.invariants();
        }
        for (const char *name : {"ins-red-uncle-L", "ins-red-uncle-R", "ins-inner-L", "ins-inner-R", "ins-outer-L", "ins-outer-R"})
            GA2T_CHECK(cases.count(name) == 1);
        // addLeft is a whole register: only upper bits set still forces the left side although the key is not smaller
        {
            Tree153 t(env, cases);
            t.insert(10);
            t.insertAt(sx(t.m.root()), 0x100000000ull, 20, true);
            GA2T_CHECK(R153(t.m.header + 8) == R153(t.m.root() + 8));
        }
        // the key comparison is unsigned: 0x80000000 goes right of 1
        {
            Tree153 t(env, cases);
            t.insert(1);
            const uint32_t root = t.m.root();
            t.insert(0x80000000u);
            GA2T_CHECK(R153(root + 0xC) != 0u && R153(root + 8) == 0u);
        }
        // parent is compared with leftmost / rightmost as a whole register: with upper bits the extreme pointer stays
        for (int side = 0; side < 2; ++side)
        {
            Tree153 t(env, cases);
            t.insert(50);
            t.insert(10);
            t.insert(90);
            const uint32_t extreme = R153(t.m.header + (side == 0 ? 8u : 0xCu));
            t.insertAt(0x100000000ull + extreme, 0u, side == 0 ? 5u : 95u, side == 0, false);
            GA2T_CHECK(R153(t.m.header + (side == 0 ? 8u : 0xCu)) == extreme);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW153TreeInsert);

    int runW153TreeErase()
    {
        const int before = counters().failures;
        Env57 env;
        std::set<std::string> cases;
        for (uint32_t seed = 0; seed < 160; ++seed)
        {
            Tree153 t(env, cases);
            Rng rng(seed + 1);
            const uint32_t total = 1u + rng.below(40);
            for (uint32_t i = 0; i < total; ++i)
                t.insert(seed % 3u == 0u ? i : seed % 3u == 1u ? rng.below(16) : rng.next());
            // random ranges until the tree is small, then the rest
            for (int round = 0; round < 24 && t.count != 0u; ++round)
            {
                const size_t from = rng.below(t.count);
                const size_t to = from + 1u + rng.below(rng.below(4) == 0 ? t.count - static_cast<uint32_t>(from) : 1u);
                t.eraseRange(from, to);
                t.invariants();
            }
            t.eraseRange(0, t.count);
            t.invariants();
        }
        // empty ranges inside a tree and at its ends, the whole tree at once, and an already empty tree
        {
            Tree153 t(env, cases);
            t.eraseRange(0, 0);
            for (uint32_t i = 0; i < 20; ++i)
                t.insert((i * 7u) % 20u);
            t.eraseRange(0, 0);
            t.eraseRange(5, 5);
            t.eraseRange(20, 20);
            t.invariants();
            t.eraseRange(0, 20);
            t.invariants();
        }
        for (const char *name : {"inc-descend", "inc-right", "inc-climb", "erase-deep-successor-x", "erase-deep-successor-null",
                                 "erase-successor-child", "erase-leftmost", "erase-leftmost-child", "erase-rightmost", "erase-rightmost-child",
                                 "erase-root", "erase-red", "erase-red-sibling-L", "erase-red-sibling-R", "erase-black-children-L",
                                 "erase-black-children-R", "erase-near-red-L", "erase-near-red-R", "erase-far-red-L", "erase-far-red-R",
                                 "clear", "clear-empty", "empty-range"})
        {
            if (cases.count(name) == 0)
                std::fprintf(stderr, "w153: erase case not reached: %s\n", name);
            GA2T_CHECK(cases.count(name) == 1);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW153TreeErase);
}
GA2_END_DISC_NS
