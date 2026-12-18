// Art-free tests of the wave t68 small natives (compiled once per disc): the two node release C01158, the entry record packer
// C04130, the tree release C04114, the reference replacement C01521, the vector scan C02048 and the keyed entry count C01812
// (src/game/w_t68_small.cpp). Expected values are worked out from the instruction listings (dossiers); the callees run for real:
// the node pool push of C00038 (the node at the free head gets +4 the owner tag, +8 the released node, +0xc 2, +0x10 the old
// used head), the heap release C00060 (the reference run calls it in the listing's order on the same heap image),
// Common_ReplaceReference_C00617 (+0x28 of the object takes the value, the value's word +0x18 is incremented), and
// Game_IsWord48InRange_C02032 (word +0x48 minus 4 below 3, unsigned 64 bit).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t40.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CtxGuard68s
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard68s()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void beginCtx()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kSelf = 0x00800000u;

        // The owner tag of the pool push of C00195 (the address 0x20 before the function on that disc).
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag = 0x10b888u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag = 0x10b908u;
#else
        constexpr uint32_t kTag = 0x10b8f0u; // mugen-1, eigou-1, eigou-2
#endif
        constexpr uint32_t kPool = kData_Obj_NodePool_C00038;
        constexpr uint32_t kNodes = 0x00c02000u; // free pool entries, 0x100 apart
        constexpr uint32_t kReleased = 0x00c03000u;
        uint32_t entry(uint32_t i) { return kNodes + 0x100u * i; }
        // Free list of 4 entries, empty used list, count 1 with high-water mark 1.
        void seedPool()
        {
            for (uint32_t i = 0; i < 4; ++i)
                W32(entry(i) + 0x10, i < 3 ? entry(i + 1) : 0u);
            W32(kPool + 8, entry(0));
            W32(kPool + 0xC, 0x5555u);
            W32(kPool + 0x10, 1u);
            W32(kPool + 0x14, 1u);
        }
        // `k` nodes have been pushed in order (node i = nodes[i]).
        bool poolAfter(const std::vector<uint32_t> &nodes)
        {
            const uint32_t k = static_cast<uint32_t>(nodes.size());
            bool ok = R32(kPool + 8) == entry(k) && R32(kPool + 0x10) == 1u + k && R32(kPool + 0x14) == 1u + k;
            ok = ok && R32(kPool + 0xC) == (k ? entry(k - 1) : 0x5555u);
            for (uint32_t i = 0; i < k; ++i)
                ok = ok && R32(entry(i)) == 0u && R32(entry(i) + 4) == kTag && R32(entry(i) + 8) == nodes[i] &&
                     R32(entry(i) + 0xC) == 2u && R32(entry(i) + 0x10) == (i ? entry(i - 1) : 0x5555u);
            return ok;
        }
    }

    // ------------------------------------------------------------------------------------------------ C01158
    int runW68ReleaseTwoPoolNodes()
    {
        CtxGuard68s guard;
        const int before = counters().failures;
        const uint32_t a = kReleased, b = kReleased + 0x10u;
        struct Case { uint32_t w0, w1; std::vector<uint32_t> pushed; };
        const Case cases[] = {{a, b, {a, b}},
                              {0u, b, {b}},
                              {a, 0u, {a}},
                              {0u, 0u, {}},
                              {0x80001000u, 0xFFFFFFF0u, {0x80001000u, 0xFFFFFFF0u}}};
        for (const Case &c : cases)
        {
            beginCtx();
            seedPool();
            std::memset(mem(kSelf), 0x77, 0x40);
            W32(kSelf, c.w0);
            W32(kSelf + 4, c.w1);
            const auto selfBefore = snap(kSelf, 0x40);
            Game_ReleaseTwoPoolNodes_C01158(gptr<void>(kSelf));
            GA2T_CHECK(poolAfter(c.pushed));
            GA2T_CHECK(snap(kSelf, 0x40) == selfBefore); // nothing is cleared
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68ReleaseTwoPoolNodes);

    // ------------------------------------------------------------------------------------------------ C04130
    int runW68PackEntryRecords()
    {
        CtxGuard68s guard;
        const int before = counters().failures;
        constexpr uint32_t kOut = 0x00810000u;
        // entry i: word at +0x50 + 0x10 i (the low half is the value), flags at +0x4c + 0x10 i, halfwords at +0x54 / +0x56 + 0x10 i
        struct Entry { uint32_t word, flags; uint16_t h14, h16; };
        auto runOne = [&](const Entry (&e)[8]) {
            installArena();
            std::memset(mem(kSelf), 0xCD, 0x100);
            std::memset(mem(kOut), 0xEE, 0x80);
            for (uint32_t i = 0; i < 8; ++i)
            {
                W32(kSelf + 0x50 + 0x10 * i, e[i].word);
                W32(kSelf + 0x4C + 0x10 * i, e[i].flags);
                W16(kSelf + 0x54 + 0x10 * i, e[i].h14);
                W16(kSelf + 0x56 + 0x10 * i, e[i].h16);
            }
            const auto selfBefore = snap(kSelf, 0x100);
            const uint32_t r = Game_PackEntryRecords_C04130(gptr<void>(kSelf), gptr<void>(kOut));
            GA2T_CHECK(r == 0u);
            GA2T_CHECK(snap(kSelf, 0x100) == selfBefore);
            // the model: a list of records
            std::vector<uint16_t> expected;
            uint32_t count = 0;
            for (uint32_t i = 0; i < 8; ++i)
            {
                const bool negative = (e[i].word & 0x80000000u) != 0u;
                if (negative || (e[i].flags & 4u))
                    continue;
                const uint16_t low = static_cast<uint16_t>(e[i].word & 0xFFFFu);
                uint16_t value;
                if (e[i].flags & 1u)
                    value = static_cast<uint16_t>(low << 1);
                else if (e[i].flags & 2u)
                    value = static_cast<uint16_t>((low << 1) | 1u);
                else
                    continue;
                ++count;
                expected.push_back(static_cast<uint16_t>(i));
                expected.push_back(value);
                expected.push_back(e[i].h14);
                expected.push_back(e[i].h16);
            }
            GA2T_CHECK(R32(kOut) == count);
            for (uint32_t k = 0; k < expected.size(); ++k)
                GA2T_CHECK(R16(kOut + 4 + 2 * k) == expected[k]);
            // nothing beyond the records and the count word is written
            for (uint32_t o = 4 + 2 * static_cast<uint32_t>(expected.size()); o < 0x80; ++o)
                GA2T_CHECK(*mem(kOut + o) == 0xEE);
            return count;
        };
        // all entries usable, flags 1 (shift), flags 2 (shift and or)
        Entry all[8];
        for (uint32_t i = 0; i < 8; ++i)
            all[i] = {0x1000u + 0x111u * i, (i & 1u) ? 2u : 1u, static_cast<uint16_t>(0xA000u + i), static_cast<uint16_t>(0xB000u + i)};
        GA2T_CHECK(runOne(all) == 8u);
        // each skip rule on its own: a negative word (also with usable flags), bit 2 (also with bits 0/1), no flag bits
        Entry skips[8] = {{0x80000001u, 1u, 1, 2},  {0x7FFFFFFFu, 5u, 3, 4}, {0x2222u, 6u, 5, 6},  {0x3333u, 0u, 7, 8},
                          {0xFFFF8000u, 2u, 9, 10}, {0x4444u, 4u, 11, 12},   {0x00018000u, 3u, 13, 14}, {0x55u, 0xFFFFFFF8u, 15, 16}};
        GA2T_CHECK(runOne(skips) == 1u); // only entry 6 is kept (flags 3: bit 0 wins, the value is 0x8000 << 1 = 0 in 16 bits)
        // the low halfword shifts out (bit 15 lost); the high halfword of the word is ignored
        Entry shifts[8] = {{0xFFFF8000u + 0u, 1u, 0, 0}, {0x00018001u, 1u, 0, 0}, {0x00007FFFu, 2u, 0, 0}, {0x0000FFFFu, 2u, 0, 0},
                           {0x7FFF0000u, 1u, 0, 0},      {0x7FFF0001u, 2u, 0, 0}, {0x00000000u, 3u, 0, 0}, {0x00000000u, 2u, 0xFFFF, 0xFFFF}};
        runOne(shifts);
        // a pseudo random sweep over the flag and word combinations
        uint32_t seed = 0x12345678u;
        auto next = [&]() { seed = seed * 1664525u + 1013904223u; return seed >> 8; };
        for (int round = 0; round < 60; ++round)
        {
            Entry e[8];
            for (auto &x : e)
                x = {next() ^ (next() << 16), next() & 7u, static_cast<uint16_t>(next()), static_cast<uint16_t>(next())};
            runOne(e);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68PackEntryRecords);

    // ------------------------------------------------------------------------------------------------ C04114
    int runW68ReleaseTreeNode()
    {
        CtxGuard68s guard;
        const int before = counters().failures;
        using namespace t57env;
        auto image = [&]() { return heapImage57(); };
        auto restore = [&](const std::vector<uint8_t> &img) {
            // the layout of heapImage57: the heap object window, then the pool block
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300u);
            std::memcpy(mem(kBlock57), img.data() + 0x300u, img.size() - 0x300u);
        };
        auto node = [&](uint32_t kind, uint32_t l, uint32_t r) {
            const uint32_t p = allocate57(0x20u).addr;
            std::memset(mem(p), 0, 0x20);
            W32(p, kind);
            W32(p + 4, l);
            W32(p + 8, r);
            return p;
        };
        // the model: children (kind 2 or 3) first, left before right, then the node; each goes to the default heap with C00060
        std::vector<uint32_t> order;
        auto walk = [&](auto &&self, uint32_t n) -> void {
            if (n == 0u)
                return;
            const uint32_t kind = R32(n);
            if (kind == 2u || kind == 3u)
            {
                self(self, R32(n + 4));
                self(self, R32(n + 8));
            }
            order.push_back(n);
        };
        // runs the function on the tree under `root` (a whole register) and compares the heap with the listing's order of releases
        auto check = [&](uint32_t rootAddr, uint64_t root) {
            order.clear();
            walk(walk, rootAddr);
            const auto start = image();
            for (uint32_t n : order)
                (void)C00060(gptr<void>(n));
            const auto expected = image();
            restore(start);
            Game_ReleaseTreeNode_C04114(gptr<void>(0x1234u), root);
            GA2T_CHECK(image() == expected);
            return order.size();
        };
        // a leaf of each non-branching kind: only the node itself is released
        for (uint32_t kind : {0u, 1u, 4u, 0xFFFFFFFFu, 0x80000002u, 0x80000003u, 0x00010002u})
        {
            Env57 env;
            const uint32_t child = node(0u, 0u, 0u);
            const uint32_t leaf = node(kind, child, child); // the words +4 / +8 are not followed
            GA2T_CHECK(check(leaf, leaf) == 1u);
        }
        // kind 2 and 3 with children: left, right, then the node; null children are skipped by the recursion
        for (uint32_t kind : {2u, 3u})
        {
            Env57 env;
            const uint32_t l = node(0u, 0u, 0u), r = node(1u, 0u, 0u);
            const uint32_t root = node(kind, l, r);
            GA2T_CHECK(check(root, root) == 3u);
        }
        {
            Env57 env;
            const uint32_t r = node(0u, 0u, 0u);
            const uint32_t root = node(2u, 0u, r);
            GA2T_CHECK(check(root, root) == 2u);
        }
        {
            Env57 env;
            const uint32_t l = node(0u, 0u, 0u);
            const uint32_t root = node(3u, l, 0u);
            GA2T_CHECK(check(root, root) == 2u);
        }
        // a deeper tree: root(2) -> [a(3) -> [b(0), c(2) -> [d(1), e(0)]], f(0)]
        {
            Env57 env;
            const uint32_t b = node(0u, 0u, 0u), d = node(1u, 0u, 0u), e = node(0u, 0u, 0u), f = node(0u, 0u, 0u);
            const uint32_t c = node(2u, d, e);
            const uint32_t a = node(3u, b, c);
            const uint32_t root = node(2u, a, f);
            GA2T_CHECK(check(root, root) == 7u);
        }
        // a zero node does nothing at all
        {
            Env57 env;
            node(0u, 0u, 0u);
            const auto start = image();
            Game_ReleaseTreeNode_C04114(gptr<void>(0x1234u), 0u);
            GA2T_CHECK(image() == start);
        }
        // the node is a whole register that is tested for zero: bit 32 set with the node's address in the low word
        {
            Env57 env;
            const uint32_t l = node(0u, 0u, 0u);
            const uint32_t root = node(2u, l, 0u);
            GA2T_CHECK(check(root, 0x100000000ull + root) == 2u);
        }
        // upper bits only: the register is not zero, the node at address 0 (kind 0) goes to C00060 as a null payload
        {
            Env57 env;
            const auto start = image();
            (void)C00060(gptr<void>(0u));
            const auto expected = image();
            restore(start);
            Game_ReleaseTreeNode_C04114(gptr<void>(0x1234u), 0x100000000ull);
            GA2T_CHECK(image() == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68ReleaseTreeNode);

    // ------------------------------------------------------------------------------------------------ C01521
    int runW68ReplaceReferencesByModeBit()
    {
        CtxGuard68s guard;
        const int before = counters().failures;
        constexpr uint32_t kRef = 0x00810000u, kV64 = 0x00820000u, kV68 = 0x00821000u;
        auto ref = [](uint32_t i) { return kRef + 0x1000u * i; };
        // mask: the word +0x70; present: which of the four reference words are set; the word +0x74 starts as 0x77
        auto setup = [&](uint32_t mask, unsigned present) {
            beginCtx();
            std::memset(mem(kSelf), 0x5A, 0x100);
            W32(kSelf + 0x70, mask);
            W32(kSelf + 0x74, 0x77u);
            W32(kSelf + 0x48, 0x4848u);
            W32(kSelf + 0x64, kV64);
            W32(kSelf + 0x68, kV68);
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(kSelf + 0x54 + 4 * i, (present >> i) & 1u ? ref(i) : 0u);
                W32(ref(i) + 8, 0u);
                W32(ref(i) + 0x28, 0u);
            }
            W32(kV64 + 0x18, 10u);
            W32(kV68 + 0x18, 20u);
        };
        auto run = [&](uint64_t mode) { return Game_ReplaceReferencesByModeBit_C01521(gptr<void>(kSelf), mode); };
        // every mode below 4 with its mask bit set and every subset of references
        for (uint32_t mode = 0; mode < 4; ++mode)
            for (unsigned present = 0; present < 16; ++present)
            {
                setup(0xFu, present);
                GA2T_CHECK(run(mode) == 0u);
                GA2T_CHECK(R32(kSelf + 0x74) == mode);
                uint32_t others = 0, current = 0;
                for (uint32_t i = 0; i < 4; ++i)
                {
                    if (!((present >> i) & 1u))
                    {
                        GA2T_CHECK(R32(ref(i) + 0x28) == 0u);
                        continue;
                    }
                    GA2T_CHECK(R32(ref(i) + 0x28) == (i == mode ? kV68 : kV64));
                    (i == mode ? current : others) += 1u;
                }
                GA2T_CHECK(R32(kV64 + 0x18) == 10u + others && R32(kV68 + 0x18) == 20u + current);
            }
        // the mask word decides: only the bit of the mode counts; a clear bit returns that bit and changes nothing
        for (uint32_t mode = 0; mode < 4; ++mode)
        {
            setup(0xFu & ~(1u << mode), 0xFu);
            const auto start = snap(kSelf, 0x100);
            GA2T_CHECK(run(mode) == (1u << mode) && snap(kSelf, 0x100) == start);
            GA2T_CHECK(R32(ref(0) + 0x28) == 0u && R32(kV64 + 0x18) == 10u);
            setup(0xFFFFFFF0u, 0xFu);
            GA2T_CHECK(run(mode) == (1u << mode) && R32(kSelf + 0x74) == 0x77u);
            setup(1u << mode, 0xFu);
            GA2T_CHECK(run(mode) == 0u && R32(kSelf + 0x74) == mode);
        }
        // modes of 4 and more (the whole register is compared): result 0, nothing changes, even with the bit in the mask
        for (uint64_t mode : {4ull, 5ull, 31ull, 32ull, 0xFFFFFFFFull, 0x100000000ull, 0x100000001ull, 0xFFFFFFFFFFFFFFFFull})
        {
            setup(0xFFFFFFFFu, 0xFu);
            const auto start = snap(kSelf, 0x100);
            GA2T_CHECK(run(mode) == 0u && snap(kSelf, 0x100) == start);
            GA2T_CHECK(R32(ref(0) + 0x28) == 0u && R32(kV64 + 0x18) == 10u && R32(kV68 + 0x18) == 20u);
        }
        // a busy reference object (word +8 set) is left alone by Common_ReplaceReference_C00617
        setup(0xFu, 0xFu);
        W32(ref(1) + 8, 1u);
        GA2T_CHECK(run(2u) == 0u && R32(ref(1) + 0x28) == 0u && R32(ref(0) + 0x28) == kV64 && R32(ref(2) + 0x28) == kV68);
        GA2T_CHECK(R32(kV64 + 0x18) == 12u && R32(kV68 + 0x18) == 21u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68ReplaceReferencesByModeBit);

    // ------------------------------------------------------------------------------------------------ C02048
    int runW68NoElementWord48InRange()
    {
        CtxGuard68s guard;
        const int before = counters().failures;
        // the listings' vector offsets
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVec = 0xBA0;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kVec = 0xAA0;
#else
        constexpr uint32_t kVec = 0x9B0;
#endif
        constexpr uint32_t kArray = 0x00810000u, kObj = 0x00820000u;
        auto obj = [](uint32_t i) { return kObj + 0x100u * i; };
        // the elements (0 for none) in an array of n words; word48[i] is the word +0x48 of element object i + 1
        auto setup = [&](const std::vector<uint32_t> &elements) {
            installArena();
            beginCtx();
            std::memset(mem(kSelf), 0x33, 0x1000);
            W32(kSelf + kVec + 4, kArray);
            W32(kSelf + kVec + 8, kArray + 4u * static_cast<uint32_t>(elements.size()));
            for (uint32_t i = 0; i < elements.size(); ++i)
                W32(kArray + 4u * i, elements[i]);
        };
        auto setWord48 = [&](uint32_t i, uint32_t v) { W32(obj(i) + 0x48, v); };
        auto run = [&]() { return Game_NoElementWord48InRange_C02048(gptr<void>(kSelf)); };
        // an empty vector, and a byte span below one word (the count is the shifted span)
        setup({});
        GA2T_CHECK(run() == 1u);
        for (uint32_t span = 1; span < 4; ++span)
        {
            setup({obj(1)});
            setWord48(1, 5u);
            W32(kSelf + kVec + 8, kArray + span);
            GA2T_CHECK(run() == 1u);
        }
        // words +0x48 in range (4, 5, 6) end the scan with 0; 3, 7, 0, -1 and the lowest value are out of range
        for (uint32_t v : {4u, 5u, 6u})
        {
            setup({obj(1)});
            setWord48(1, v);
            GA2T_CHECK(run() == 0u);
        }
        for (uint32_t v : {3u, 7u, 0u, 0xFFFFFFFFu, 0x80000000u, 0x80000005u})
        {
            setup({obj(1)});
            setWord48(1, v);
            GA2T_CHECK(run() == 1u);
        }
        // null elements are skipped; the first in range one in any position ends the scan (an earlier out of range one does not)
        setup({0u, 0u, obj(1), 0u});
        setWord48(1, 9u);
        GA2T_CHECK(run() == 1u);
        setup({0u, obj(1), 0u, obj(2), obj(3)});
        setWord48(1, 9u);
        setWord48(2, 4u);
        setWord48(3, 0u);
        GA2T_CHECK(run() == 0u);
        setup({obj(1), obj(2), obj(3)});
        setWord48(1, 1u);
        setWord48(2, 2u);
        setWord48(3, 6u);
        GA2T_CHECK(run() == 0u);
        setup({obj(1), obj(2), obj(3)});
        setWord48(1, 1u);
        setWord48(2, 2u);
        setWord48(3, 7u);
        GA2T_CHECK(run() == 1u);
        // the vector words of the other discs' offsets are not looked at
        setup({obj(1)});
        setWord48(1, 5u);
        for (uint32_t other : {0x9B0u, 0xAA0u, 0xBA0u})
            if (other != kVec)
            {
                W32(kSelf + other + 4, kArray);
                W32(kSelf + other + 8, kArray);
            }
        GA2T_CHECK(run() == 0u);
        // a vector whose end is below its begin has a negative count: not zero, and in the loop the sign extended count is a huge
        // unsigned number, so the scan goes on past the first elements until one is in range
        setup({0u, obj(1), obj(2)});
        setWord48(1, 9u);
        setWord48(2, 5u);
        W32(kSelf + kVec + 4, kArray);
        W32(kSelf + kVec + 8, kArray - 8u);
        GA2T_CHECK(run() == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68NoElementWord48InRange);

    // ------------------------------------------------------------------------------------------------ C01812
    int runW68CountEntriesOfKeyedRecord()
    {
        CtxGuard68s guard;
        const int before = counters().failures;
        constexpr uint32_t kRecs = 0x00810000u, kEnt = 0x00820000u, kArr = 0x00830000u;
        const int32_t keys[3] = {-5, 15, 25};
        const uint32_t n[3] = {3, 2, 4}; // entries per record
        auto entryAddr = [&](uint32_t k, uint32_t j) { return kEnt + 0x1000u * k + 0x18u * j; };
        auto arrAddr = [&](uint32_t k, uint32_t j) { return kArr + 0x4000u * k + 0x800u * j; };
        auto cnt = [&](uint32_t k, uint32_t j) { return 1u + j + k; }; // the count of the callee's records of the entry (k, j)
        auto setup = [&]() {
            beginCtx();
            std::memset(mem(kSelf), 0, 0x200);
            W32(kSelf + 4, kRecs);
            W32(kSelf + 8, kRecs + 3u * 0x14u);
            for (uint32_t k = 0; k < 3; ++k)
            {
                const uint32_t rec = kRecs + 0x14u * k;
                W32(rec, static_cast<uint32_t>(keys[k]));
                W32(rec + 8, entryAddr(k, 0));
                W32(rec + 0xC, entryAddr(k, n[k]));
                for (uint32_t j = 0; j < n[k]; ++j)
                {
                    const uint32_t e = entryAddr(k, j);
                    const uint32_t c = cnt(k, j);
                    W32(e + 0xC, arrAddr(k, j));
#if GA2_DISC_IS(EIGOU_1)
                    W32(e + 0x10, arrAddr(k, j) + 0x24u * c);
                    for (uint32_t r = 0; r < c; ++r)
                    {
                        const uint32_t rr = arrAddr(k, j) + 0x24u * r;
                        W32(rr, 0x5555u);
                        W32(rr + 4, 0x1235u);
                        W16(rr + 0x1C, 1u);
                        W8(rr + 0x1F, 1u);
                        W8(rr + 0x20, 0u);
                    }
#else
                    W32(e + 0x10, arrAddr(k, j) + 0x20u * c);
                    for (uint32_t r = 0; r < c; ++r)
                    {
                        const uint32_t rr = arrAddr(k, j) + 0x20u * r;
                        W32(rr, 0x5555u);
                        W32(rr + 4, 0x1235u);
                        W8(rr + 0xD, 1u);
                        W8(rr + 0xE, 1u);
                        W8(rr + 0xF, 0u);
                    }
#endif
                }
            }
#if GA2_DISC_IS(EIGOU_1)
            W32(kData_Thresholds_C01799 + 4u, 4u);
#else
            W32(kData_Table6_2e0260 + 4u, 1u);
#endif
        };
        auto run = [&](int32_t key, uint64_t selection, int64_t index) {
            return Game_CountEntriesOfKeyedRecord_C01812(gptr<void>(kSelf), key, selection, index);
        };
        // the key picks the record, the index the entry: the callee's count of that entry
        setup();
        for (uint32_t k = 0; k < 3; ++k)
            for (uint32_t j = 0; j < n[k]; ++j)
                GA2T_CHECK(run(keys[k], 1u, j) == static_cast<int32_t>(cnt(k, j)));
        // no such key, or an index outside the entry count (negative, equal to it, above it)
        GA2T_CHECK(run(6, 1u, 0) == 0 && run(-6, 1u, 0) == 0 && run(26, 1u, 0) == 0);
        for (uint32_t k = 0; k < 3; ++k)
        {
            GA2T_CHECK(run(keys[k], 1u, -1) == 0);
            GA2T_CHECK(run(keys[k], 1u, n[k]) == 0);
            GA2T_CHECK(run(keys[k], 1u, n[k] + 1) == 0);
            GA2T_CHECK(run(keys[k], 1u, 1000) == 0);
            GA2T_CHECK(run(keys[k], 1u, INT64_MIN) == 0);
        }
        // the index is a whole signed register: the low word of these is a valid index, the register is not
        GA2T_CHECK(run(15, 1u, 0x100000000ll) == 0 && run(15, 1u, 0x100000001ll) == 0);
        GA2T_CHECK(run(15, 1u, static_cast<int64_t>(0xFFFFFFFF00000000ull)) == 0 && run(15, 1u, static_cast<int64_t>(0xFFFFFFFF00000001ull)) == 0);
        GA2T_CHECK(run(15, 1u, 0x7FFFFFFFll) == 0);
        // the selection register goes to the callee as it is: 6 and more, or any upper bit, select nothing
        GA2T_CHECK(run(15, 6u, 1) == 0 && run(15, 0x100000001ull, 1) == 0 && run(15, 0xFFFFFFFFFFFFFFFFull, 1) == 0);
        GA2T_CHECK(run(15, 1u, 1) == static_cast<int32_t>(cnt(1, 1)));
#if !GA2_DISC_IS(EIGOU_1)
        // the ring is self + 0xbc (sixteen 8 byte records of key and word, the search index at self + 0x140): the record 0 of the
        // entry (2, 3) finds the ring record 0, so it is skipped by the callee; the others (key 0x1235) are not in the ring
        setup();
        W32(kSelf + 0xBC, 0x1234u);
        W32(kSelf + 0xBC + 4, 0x5555u);
        W32(arrAddr(2, 3) + 4, 0x1234u);
        GA2T_CHECK(run(25, 1u, 3) == static_cast<int32_t>(cnt(2, 3)) - 1);
        GA2T_CHECK(*mem(arrAddr(2, 3) + 0xF) == 8u);
        GA2T_CHECK(run(25, 1u, 2) == static_cast<int32_t>(cnt(2, 2)));
#else
        setup();
        W32(kSelf + 0xBC, 0x1234u);
        W32(kSelf + 0xBC + 4, 0x5555u);
        W32(arrAddr(2, 3) + 4, 0x1234u);
        GA2T_CHECK(run(25, 1u, 3) == static_cast<int32_t>(cnt(2, 3)) - 1);
        GA2T_CHECK(*mem(arrAddr(2, 3) + 0x20) == 8u);
        GA2T_CHECK(run(25, 1u, 2) == static_cast<int32_t>(cnt(2, 2)));
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68CountEntriesOfKeyedRecord);
} // namespace tests
GA2_END_DISC_NS
