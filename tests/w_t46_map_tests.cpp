// Art-free tests of the t46 map insert_unique natives (C06173, C06175, C06344, C06377 with CFixString<64> keys; C06338, C06408,
// C06525 with signed 32 bit keys). The expected tree is kept by the independent red-black model of the t36 tests (colours: red 0,
// black 1; header at tree+4: root +4, leftmost +8, rightmost +0xc; node: colour +0, parent +4, left +8, right +0xc, key at +0x10)
// and a set of the keys inserted so far: a key already present must give (its node, 0) with the tree unchanged, any other key
// (new node, 1) with the node placed where the standard insertion puts it.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_rb_model.h"
#include "w_t36_support.h"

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
        constexpr uint32_t tree = 0x00900000u, header = 0x00910000u, keySlot = 0x00920000u, pairSlot = 0x00920200u, block = 0x00a00000u,
                           stack = 0x01fc0000u;
        constexpr uint64_t pairArg = 0x00000007'00000000ull | pairSlot; // the upper half of a0 is returned untouched

        using Fn = uint64_t (*)(uint64_t, gptr<void>, gptr<const void>);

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

        // Key slots as the callers build them.
        void writeKey(const std::string &key)
        {
            std::memset(mem(keySlot), 0, 0x60);
            std::memcpy(mem(keySlot), key.c_str(), key.size() + 1u);
            ::ga2::store<uint8_t>(keySlot + 0x41u, static_cast<uint8_t>(key.size()));
            put32(keySlot + 0x48u, 0x5a5a0000u + static_cast<uint32_t>(key.size()));
        }
        void writeKey(int32_t key)
        {
            std::memset(mem(keySlot), 0, 0x20);
            put32(keySlot, static_cast<uint32_t>(key));
            put32(keySlot + 4u, 0x7700u + static_cast<uint32_t>(key & 0xff));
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

        // Inserts the keys in order (repeats are duplicates) and checks the pair, the returned register and the tree after each.
        template <class K>
        void insertAll(Fn fn, const std::vector<K> &keys)
        {
            seedEmptyTree();
            Model<K> m;
            m.header = header;
            m.nodes[header] = Node{0u, 0u, header, header};
            std::set<K> present;
            uint32_t count = 0;
            auto &ctx = installContext();
            for (const K &key : keys)
            {
                writeKey(key);
                put32(pairSlot, 0xfeedu);
                put32(pairSlot + 4u, 0xbeefu);
                ctx = R5900Context{};
                set(ctx, 29u, stack);
                ::ga2::g_env.ctx = &ctx;
                const uint64_t ret = fn(pairArg, gptr<void>(tree), gptr<const void>(keySlot));
                GA2T_CHECK(ret == pairArg);
                GA2T_CHECK(get(ctx, 29u) == stack); // the frame of the temporary pair is given back
                if (present.count(key))
                {
                    uint32_t existing = 0;
                    for (const auto &[addr, k] : m.keys)
                        if (k == key)
                            existing = addr;
                    GA2T_CHECK(get32(pairSlot) == existing && get32(pairSlot + 4u) == 0u);
                }
                else
                {
                    bool left = true;
                    const uint32_t parent = m.find(key, left);
                    const uint32_t node = get32(pairSlot);
                    GA2T_CHECK(get32(pairSlot + 4u) == 1u && node >= block && node < block + 0x4000u);
                    m.insert(node, parent, left, key);
                    present.insert(key);
                    ++count;
                }
                checkTree(m, count);
            }
        }

        struct Case
        {
            Fn fn;
            bool text;
        };
    }

    int runWT46MapInsertTests()
    {
        std::fprintf(stderr, "[t46] runWT46MapInsertTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        const Case cases[] = {
            {&Common_FixStringMapInsertUnique_C06173, true}, {&Common_FixStringMapInsertUnique_C06175, true},
            {&Common_FixStringMapInsertUnique_C06344, true}, {&Game_FixStringMapInsertUnique_C06377, true},
            {&Game_UnitSectionNameMapInsertUnique_C06338, false}, {&Game_TexPairMapInsertUnique_C06408, false},
            {&Game_CharResPairMapInsertUnique_C06525, false},
        };
        // text keys: ascending, descending and scattered orders, each followed by repeats of early, middle and last keys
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
        textSets[2].push_back("a");   // shorter and different first byte: before and after "item_"
        textSets[2].push_back("zzz");
        textSets[2].push_back("item_0"); // a prefix of the others
        textSets[2].push_back("item_05x");
        // numeric keys: negative, zero, positive and the extremes (the compare is signed)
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
                for (const auto &set : textSets)
                    insertAll<std::string>(c.fn, set);
            else
                for (const auto &set : numberSets)
                    insertAll<int32_t>(c.fn, set);
        }

        // Trees no insertion can build, for the arms of the predecessor step that a valid tree does not reach (signed key map).
        {
            const uint32_t rootNode = 0x00930000u, rightNode = 0x00930100u, lastNode = 0x00930200u;
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            auto run = [&](Fn fn, int32_t key) {
                writeKey(key);
                put32(pairSlot, 0xfeedu);
                put32(pairSlot + 4u, 0xbeefu);
                ctx = R5900Context{};
                set(ctx, 29u, stack);
                ::ga2::g_env.ctx = &ctx;
                GA2T_CHECK(fn(pairArg, gptr<void>(tree), gptr<const void>(keySlot)) == pairArg);
            };
            for (const Case &c : cases)
            {
                if (c.text)
                    continue;
                // a red root R whose parent's parent is R, with a right child Q (key 5) and the leftmost word elsewhere: the
                // key 5 goes left of R (R holds 9), R is not the leftmost, so the red-header arm gives R's right child Q as the
                // predecessor; 5 is not above Q's 5, so the pair is (Q, 0)
                seedEmptyTree();
                put32(header + 4u, rootNode);
                put32(header + 8u, lastNode); // leftmost: another node
                put32(rootNode, 0u);          // red
                put32(rootNode + 4u, header);
                put32(rootNode + 8u, 0u);
                put32(rootNode + 0xcu, rightNode);
                put32(rootNode + 0x10u, 9u);
                put32(rightNode, 1u);
                put32(rightNode + 4u, rootNode);
                put32(rightNode + 0x10u, 5u);
                run(c.fn, 5);
                GA2T_CHECK(get32(pairSlot) == rightNode && get32(pairSlot + 4u) == 0u);
                GA2T_CHECK(get32(rootNode + 8u) == 0u && get32(tree + 8u) == 0u); // nothing inserted

                // an empty tree whose header names a leftmost node L other than itself: the walk ends at the (black) header
                // with the key going left, the header is not the leftmost, and its left subtree's rightmost M (key 7) is the
                // predecessor; the key 7 is not above M's, so the pair is (M, 0)
                seedEmptyTree();
                put32(header, 1u); // black
                put32(header + 8u, lastNode);
                put32(lastNode, 1u);
                put32(lastNode + 0xcu, rightNode);
                put32(rightNode + 0x10u, 7u);
                put32(rightNode + 0xcu, 0u);
                run(c.fn, 7);
                GA2T_CHECK(get32(pairSlot) == rightNode && get32(pairSlot + 4u) == 0u && get32(tree + 8u) == 0u);
            }
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT46MapInsertTests);
}
GA2_END_DISC_NS
