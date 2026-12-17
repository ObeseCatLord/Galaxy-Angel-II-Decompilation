// Art-free tests of the t54 hinted map insertions (C06169, C06171, C06342, C06375 with CFixString<64> keys; C06327 with signed 32
// bit keys). The expected tree is kept by the independent red-black model of the t36 tests (colours: red 0, black 1; header at
// tree+4: root +4, leftmost +8, rightmost +0xc; node: colour +0, parent +4, left +8, right +0xc, key at +0x10).
//  - Sequences: every key is inserted with a hint taken from the model in turn (end, leftmost, the node after the key, the node
//    before it, the root, another node): a new key must end up (new node, 1 word written at result) where the standard insertion
//    puts it whatever the hint, a key already present gives its node; the second word of the result pair stays as it was.
//  - Hand-built trees whose keys are not in order: the hint arms (insert next to the hint without a walk from the root) and the
//    fall-throughs to insert_unique then give different places, so the arm a case takes shows in where the node ends up.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_rb_model.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t tree = 0x00900000u, header = 0x00910000u, keySlot = 0x00920000u, pairSlot = 0x00920200u,
                           hintSlot = 0x00920300u, block = 0x00a00000u, handNodes = 0x00930000u, stack = 0x01fc0000u;
        constexpr uint64_t pairArg = 0x00000007'00000000ull | pairSlot; // the upper half of a0 is returned untouched
        constexpr uint32_t sentinel = 0xbeefu;

        using Fn = uint64_t (*)(uint64_t, gptr<void>, gptr<void>, gptr<const void>);

        void seedEmptyTree()
        {
            installArena();
            seedHeap(kData_Heap_Default, block, 0x4000u);
            put32(tree + 4u, header);
            put32(tree + 8u, 0u);
            put32(header, 0u);
            put32(header + 4u, 0u);
            put32(header + 8u, header);
            put32(header + 0xcu, header);
        }

        // Keys as the callers lay them out (a key slot, or the key part of a node at node + 0x10).
        void putKey(uint32_t base, const std::string &key)
        {
            std::memset(mem(base), 0, 0x60);
            std::memcpy(mem(base), key.c_str(), key.size() + 1u);
            ::ga2::store<uint8_t>(base + 0x41u, static_cast<uint8_t>(key.size()));
            put32(base + 0x48u, 0x5a5a0000u + static_cast<uint32_t>(key.size()));
        }
        void putKey(uint32_t base, int32_t key)
        {
            std::memset(mem(base), 0, 0x20);
            put32(base, static_cast<uint32_t>(key));
            put32(base + 4u, 0x7700u + static_cast<uint32_t>(key & 0xff));
        }
        bool nodeKeyIs(uint32_t node, const std::string &key)
        {
            return std::memcmp(mem(node + 0x10u), key.c_str(), key.size() + 1u) == 0 &&
                   ::ga2::load<uint8_t>(node + 0x10u + 0x41u) == key.size() && get32(node + 0x10u + 0x48u) == 0x5a5a0000u + key.size();
        }
        bool nodeKeyIs(uint32_t node, int32_t key)
        {
            return static_cast<int32_t>(get32(node + 0x10u)) == key && get32(node + 0x14u) == 0x7700u + static_cast<uint32_t>(key & 0xff);
        }
        // The key of a rank (order of the ranks is the order of the keys).
        std::string rankKey(int rank, const std::string *) { char b[16]; std::snprintf(b, sizeof(b), "k%03d", rank); return b; }
        int32_t rankKey(int rank, const int32_t *) { return rank; }

        template <class K>
        void checkTree(Model<K> &m, uint32_t count)
        {
            bool ok = get32(tree + 8u) == count && get32(header + 4u) == m.root() && get32(header + 8u) == m.leftmost() &&
                      get32(header + 0xcu) == m.rightmost();
            for (const auto &[addr, n] : m.nodes)
            {
                if (addr == header)
                    continue;
                ok = ok && get32(addr) == n.color && get32(addr + 4u) == n.parent && get32(addr + 8u) == n.left &&
                     get32(addr + 0xcu) == n.right && nodeKeyIs(addr, m.keys[addr]);
            }
            GA2T_CHECK(ok);
        }

        // One call: the result pair slot is primed (word 0 with a marker, word 1 with the sentinel), the hint slot holds the
        // iterator; the return value, the sentinel, the hint slot and the stack pointer are checked here.
        template <class K>
        void callHint(Fn fn, uint32_t hintNode, const K &key)
        {
            putKey(keySlot, key);
            put32(pairSlot, 0xfeedu);
            put32(pairSlot + 4u, sentinel);
            put32(hintSlot, hintNode);
            auto &ctx = installContext();
            ctx = R5900Context{};
            set(ctx, 29u, stack);
            ::ga2::g_env.ctx = &ctx;
            const uint64_t ret = fn(pairArg, gptr<void>(tree), gptr<void>(hintSlot), gptr<const void>(keySlot));
            GA2T_CHECK(ret == pairArg);
            GA2T_CHECK(get32(pairSlot + 4u) == sentinel);
            GA2T_CHECK(get32(hintSlot) == hintNode);
            GA2T_CHECK(get(ctx, 29u) == stack);
        }

        // Expectations after callHint: a new node under `parent`, or the node of a duplicate with nothing changed.
        template <class K>
        void expectInserted(Model<K> &m, uint32_t &count, uint32_t parent, bool left, const K &key)
        {
            const uint32_t node = get32(pairSlot);
            GA2T_CHECK(node >= block && node < block + 0x4000u);
            m.insert(node, parent, left, key);
            ++count;
            checkTree(m, count);
        }
        template <class K>
        void expectFound(Model<K> &m, uint32_t count, uint32_t found)
        {
            GA2T_CHECK(get32(pairSlot) == found);
            checkTree(m, count);
        }

        // Inserts the keys in order (repeats are duplicates), each with a hint of the next mode in the cycle.
        template <class K>
        void insertAll(Fn fn, const std::vector<K> &keys)
        {
            seedEmptyTree();
            Model<K> m;
            m.header = header;
            m.nodes[header] = Node{0u, 0u, header, header};
            uint32_t count = 0;
            unsigned step = 0;
            for (const K &key : keys)
            {
                // the hint candidates from the model
                uint32_t successor = header, existing = 0, another = header;
                bool haveSuccessor = false;
                unsigned seen = 0;
                for (const auto &[addr, k] : m.keys)
                {
                    if (k == key)
                        existing = addr;
                    if (k > key && (!haveSuccessor || k < m.keys[successor]))
                    {
                        successor = addr;
                        haveSuccessor = true;
                    }
                    if (seen++ == step % (m.keys.empty() ? 1u : static_cast<unsigned>(m.keys.size())))
                        another = addr;
                }
                uint32_t hint = header;
                switch (step % 6u)
                {
                case 0: hint = header; break;
                case 1: hint = m.leftmost(); break;
                case 2: hint = successor; break; // the correct hint of a new key
                case 3: hint = existing ? existing : successor; break;
                case 4: hint = m.root() ? m.root() : header; break;
                default: hint = another; break;
                }
                ++step;
                callHint(fn, hint, key);
                if (existing)
                    expectFound(m, count, existing);
                else
                {
                    bool left = true;
                    const uint32_t parent = m.find(key, left);
                    expectInserted(m, count, parent, left, key);
                }
            }
        }

        // Hand-built tree: node records with explicit links; keys by rank.
        struct HandNode
        {
            uint32_t color, parent, left, right;
            int rank;
        };

        template <class K>
        struct Hand
        {
            Model<K> m;
            uint32_t count = 0;
            uint32_t addr(unsigned i) const { return handNodes + 0x100u * i; }
        };

        // The five node tree R (root, black) with L (black) and Q (black) below it, L with LL (red, leftmost) and LR (red);
        // indexes 0 R, 1 L, 2 Q, 3 LL, 4 LR. `ranks` order R, L, Q, LL, LR; `size` goes to tree+8 (the real one is 5).
        template <class K>
        void buildFive(Hand<K> &h, const int (&ranks)[5], uint32_t size = 5u)
        {
            seedEmptyTree();
            const uint32_t R = h.addr(0), L = h.addr(1), Q = h.addr(2), LL = h.addr(3), LR = h.addr(4);
            const HandNode spec[5] = {{1u, header, L, Q, ranks[0]}, {1u, R, LL, LR, ranks[1]}, {1u, R, 0u, 0u, ranks[2]},
                                      {0u, L, 0u, 0u, ranks[3]},    {0u, L, 0u, 0u, ranks[4]}};
            h.m = Model<K>();
            h.m.header = header;
            h.m.nodes[header] = Node{0u, R, LL, Q};
            put32(header + 4u, R);
            put32(header + 8u, LL);
            put32(header + 0xcu, Q);
            put32(tree + 8u, size);
            for (unsigned i = 0; i < 5; ++i)
            {
                const uint32_t a = h.addr(i);
                put32(a, spec[i].color);
                put32(a + 4u, spec[i].parent);
                put32(a + 8u, spec[i].left);
                put32(a + 0xcu, spec[i].right);
                const K key = rankKey(spec[i].rank, static_cast<const K *>(nullptr));
                putKey(a + 0x10u, key);
                h.m.nodes[a] = Node{spec[i].color, spec[i].parent, spec[i].left, spec[i].right};
                h.m.keys[a] = key;
            }
            h.count = 5;
        }

        // A hand-built case: where the new node must end up (parent index in the five node tree and side).
        template <class K>
        void fiveCase(Fn fn, const int (&ranks)[5], unsigned hintIndex, int keyRank, unsigned parentIndex, bool left, uint32_t size = 5u)
        {
            seedEmptyTree();
            Hand<K> h;
            buildFive<K>(h, ranks, size);
            h.count = size; // the real count word is what the insertion increments
            const K key = rankKey(keyRank, static_cast<const K *>(nullptr));
            callHint(fn, hintIndex == 5u ? header : h.addr(hintIndex), key);
            expectInserted(h.m, h.count, h.addr(parentIndex), left, key);
        }

        template <class K>
        void handBuiltTrees(Fn fn)
        {
            // keys of the five node tree in order R, L, Q, LL, LR; each case names the arm in the comment.
            // leftmost hint LL (20) and a key below it: left child of LL, though the walk from R (1) would end under Q
            fiveCase<K>(fn, {1, 50, 90, 20, 80}, 3, 5, 3, true);
            // leftmost hint, key not below it: insert_unique, whose walk (30 right of R, left of Q) ends under Q
            fiveCase<K>(fn, {1, 50, 90, 20, 80}, 3, 30, 2, true);
            // leftmost hint and key below it but the count word is zero: insert_unique again (5 right of R, left of Q)
            fiveCase<K>(fn, {1, 50, 90, 20, 80}, 3, 5, 2, true, 0u);
            // end hint (the header), key above the rightmost (Q, 90): right child of Q, though the walk from R (1000) goes left
            fiveCase<K>(fn, {1000, 50, 90, 20, 80}, 5, 95, 2, false);
            // end hint, key not above the rightmost: insert_unique (85: left of R, right of L, right of LR)
            fiveCase<K>(fn, {1000, 50, 90, 20, 80}, 5, 85, 4, false);
            // hint LR (no left child; the node before it is L, which has LR as its right child), key between L and LR:
            // left child of LR, though the walk from R (1) goes right
            fiveCase<K>(fn, {1, 50, 90, 20, 80}, 4, 60, 4, true);
            // hint Q (no left child, the node before it is R, whose right child is Q), key between: left child of Q
            fiveCase<K>(fn, {40, 50, 90, 20, 80}, 2, 60, 2, true);
            // hint L (black, the node before it is LL with no right child), key between LL and L: right child of LL, the
            // walk from R (1) would go right
            fiveCase<K>(fn, {1, 50, 90, 20, 80}, 1, 30, 3, false);
            // the same hint, key below the node before it: insert_unique (10 right of R, left of Q)
            fiveCase<K>(fn, {1, 50, 90, 20, 80}, 1, 10, 2, true);
            // the same hint, key above the hint's key: insert_unique (60 right of R, left of Q)
            fiveCase<K>(fn, {1, 50, 90, 20, 80}, 1, 60, 2, true);
            // hint R (the root; the node before it is LR, the rightmost of its left subtree, with no right child): right child
            // of LR
            fiveCase<K>(fn, {100, 50, 90, 20, 80}, 0, 85, 4, false);
            // hint R, key not below R (the node before it, LR, is below the key but R is not above it): insert_unique (101
            // right of R's 100... left of Q's 130)
            fiveCase<K>(fn, {100, 50, 130, 20, 80}, 0, 101, 2, true);
        }

        // A red root N (so its parent's parent is N itself) that is not the leftmost: the node before it is its right child M.
        template <class K>
        void redRootCases(Fn fn)
        {
            for (int variant = 0; variant < 2; ++variant)
            {
                seedEmptyTree();
                const uint32_t N = handNodes, M = handNodes + 0x100u, X = handNodes + 0x200u;
                Model<K> m;
                m.header = header;
                m.nodes[header] = Node{0u, N, X, M};
                m.nodes[N] = Node{0u, header, 0u, M};
                m.nodes[M] = Node{1u, N, 0u, 0u};
                const K nKey = rankKey(9, static_cast<const K *>(nullptr)), mKey = rankKey(5, static_cast<const K *>(nullptr));
                m.keys[N] = nKey;
                m.keys[M] = mKey;
                put32(header + 4u, N);
                put32(header + 8u, X); // the leftmost word names another node, so N is not the leftmost
                put32(header + 0xcu, M);
                put32(tree + 8u, 2u);
                put32(N, 0u);
                put32(N + 4u, header);
                put32(N + 8u, 0u);
                put32(N + 0xcu, M);
                putKey(N + 0x10u, nKey);
                put32(M, 1u);
                put32(M + 4u, N);
                put32(M + 8u, 0u);
                put32(M + 0xcu, 0u);
                putKey(M + 0x10u, mKey);
                uint32_t count = 2;
                if (variant == 0)
                {
                    // key 7 between M (5) and N (9): the node before N is M, which has no right child: right child of M
                    const K key = rankKey(7, static_cast<const K *>(nullptr));
                    callHint(fn, N, key);
                    expectInserted(m, count, M, false, key);
                }
                else
                {
                    // key 3 below M: insert_unique, whose predecessor step (the same red-root arm) finds M, which is not
                    // below 3: the pair is (M, 0) and nothing is inserted
                    const K key = rankKey(3, static_cast<const K *>(nullptr));
                    callHint(fn, N, key);
                    expectFound(m, count, M);
                }
            }
        }

        struct Case
        {
            Fn fn;
            bool text;
        };
    }

    int runWT54MapHintTests()
    {
        std::fprintf(stderr, "[t54] runWT54MapHintTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        const Case cases[] = {
            {&Common_FixStringMapInsertHint_C06169, true}, {&Common_FixStringMapInsertHint_C06171, true},
            {&Common_FixStringMapInsertHint_C06342, true}, {&Game_FixStringMapInsertHint_C06375, true},
            {&Game_UnitSectionNameMapInsertHint_C06327, false},
        };
        std::vector<std::string> textSets[3];
        for (int i = 0; i < 14; ++i)
        {
            char buf[16];
            std::snprintf(buf, sizeof(buf), "item_%02d", i);
            textSets[0].push_back(buf);
            std::snprintf(buf, sizeof(buf), "item_%02d", 13 - i);
            textSets[1].push_back(buf);
            std::snprintf(buf, sizeof(buf), "item_%02d", (i * 5 + 2) % 14);
            textSets[2].push_back(buf);
        }
        for (auto &set : textSets)
        {
            set.push_back(set[0]);
            set.push_back(set[7]);
            set.push_back(set[13]);
            set.push_back(set[7]);
        }
        textSets[2].push_back("a");
        textSets[2].push_back("zzz");
        textSets[2].push_back("item_0"); // a prefix of the others
        textSets[2].push_back("item_05x");
        std::vector<int32_t> numberSets[4];
        for (int i = 0; i < 16; ++i)
        {
            numberSets[0].push_back(i - 4);
            numberSets[1].push_back(100 - i);
            numberSets[2].push_back((i % 2 ? 1 : -1) * (i / 2 + 1) * 3);
            numberSets[3].push_back(static_cast<int32_t>((i * 7 + 3) % 16) - 8);
        }
        for (auto &set : numberSets)
        {
            set.push_back(set[0]);
            set.push_back(set[8]);
            set.push_back(set[15]);
            set.push_back(set[8]);
        }
        numberSets[3].push_back(INT32_MIN);
        numberSets[3].push_back(INT32_MAX);
        numberSets[3].push_back(-1);
        numberSets[3].push_back(INT32_MIN);
        numberSets[3].push_back(INT32_MAX);
        for (const Case &c : cases)
        {
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                continue;
            if (c.text)
            {
                for (const auto &set : textSets)
                    insertAll<std::string>(c.fn, set);
                handBuiltTrees<std::string>(c.fn);
                redRootCases<std::string>(c.fn);
            }
            else
            {
                for (const auto &set : numberSets)
                    insertAll<int32_t>(c.fn, set);
                handBuiltTrees<int32_t>(c.fn);
                redRootCases<int32_t>(c.fn);
            }
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT54MapHintTests);
}
GA2_END_DISC_NS
