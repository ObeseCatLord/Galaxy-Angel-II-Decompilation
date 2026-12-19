// t126: art-free test of C03465 (Game_RekeyCgSlotsOfWord8_C03465, src/game/w_t126_game.cpp). Slot entries as in the C03426 test: words +4
// (list head) and +0x18 (node) point into one circular node list (key at node + 0xc, as Cg_GetWord0C reads it) and the word +8 is the
// slot's id. The comparison function qsort calls inside C03426 (the listing's constant address, a spy here) orders the records by their
// value. The expected re-key calls (entry, rank) are worked out by hand from the listings of both functions; the expected memory is made
// by running Common_ReinsertSortedNodeIfAny with those arguments on the same starting image. Each case runs as a guest entry and as a
// C++ call.
#include "ga2gen.h"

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
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSlots = 3u, kCmp = 0x1e0000u - 0x7488u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSlots = 4u, kCmp = 0x1f0000u + 0x1218u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSlots = 3u, kCmp = 0x1e0000u - 0x59e0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlots = 6u, kCmp = 0x200000u - 0x4ab0u;
#else
        constexpr uint32_t kSlots = 4u, kCmp = 0x1f0000u + 0x1df8u;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kEntries = 0x00910000u, kNodes = 0x00920000u, kHead = 0x00930000u;
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        void comparator(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t a = static_cast<uint32_t>(get(*ctx, 4u)), b = static_cast<uint32_t>(get(*ctx, 5u));
            const uint32_t va = get32(get32(a) + 4u), vb = get32(get32(b) + 4u);
            set(*ctx, 2u, static_cast<uint64_t>(static_cast<int64_t>(va < vb ? -1 : va > vb ? 1 : 0)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        struct Binding
        {
            PS2Runtime &runtime;
            uint32_t address;
            PS2Runtime::RecompiledFunction old;
            Binding(PS2Runtime &rt, uint32_t a, PS2Runtime::RecompiledFunction fn)
                : runtime(rt), address(a), old(rt.hasFunction(a) ? rt.lookupFunction(a) : PS2Runtime::RecompiledFunction{})
            {
                GA2T_CHECK(runtime.registerFunction(address, fn));
            }
            ~Binding() { runtime.registerFunction(address, old); }
        };

        constexpr uint32_t kNone = 0xffffffffu; // no entry in the slot
        uint32_t entryOf(uint32_t slot) { return kEntries + 0x40u * slot; }
        uint32_t nodeOf(uint32_t slot) { return kNodes + 0x40u * slot; }

        struct Case
        {
            const char *name;
            std::vector<uint32_t> keys;   // the Cg word of each slot's node (kNone: empty slot)
            std::vector<uint32_t> words;  // the word +8 of each slot's entry
            uint64_t key;                 // the argument
            std::vector<std::pair<uint32_t, uint32_t>> rekeys; // (slot index, rank) in call order, for kSlots slots
        };

        void build(const Case &c)
        {
            for (uint32_t o = 0; o < 0x80u; o += 4u)
                put32(kSelf + o, 0u);
            std::vector<uint32_t> nodes;
            for (uint32_t i = 0; i < c.keys.size(); ++i)
            {
                if (c.keys[i] == kNone)
                    continue;
                put32(kSelf + 0x50u + 8u * i, entryOf(i));
                put32(entryOf(i) + 4u, kHead);
                put32(entryOf(i) + 8u, c.words[i]);
                put32(entryOf(i) + 0x18u, nodeOf(i));
                nodes.push_back(nodeOf(i));
                put32(nodeOf(i) + 0xcu, c.keys[i]);
            }
            put32(kHead, nodes.empty() ? kHead : nodes.front());
            put32(kHead + 4u, nodes.empty() ? kHead : nodes.back());
            for (size_t i = 0; i < nodes.size(); ++i)
            {
                put32(nodes[i], i + 1 < nodes.size() ? nodes[i + 1] : kHead);
                put32(nodes[i] + 4u, i == 0 ? kHead : nodes[i - 1]);
            }
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x100u);
            for (uint32_t base : {kEntries, kNodes, kHead})
                all.insert(all.end(), mem(base), mem(base) + 0x400u);
            return all;
        }
    }

    int runW126RekeyOfWord8()
    {
        const int before = counters().failures;
        const uint32_t k0 = 0x1000u, k1 = 0x1001u, k2 = 0x1002u, k3 = 0x1003u, k4 = 0x1004u;
        std::vector<Case> cases = {
            {"match slot 1", {0x4c1u, 0x4bdu, 0x4bau}, {k0, k1, k2}, k1, {{2u, 0u}, {0u, 1u}, {1u, 2u}}},
            {"match slot 0", {0x4c1u, 0x4bdu, 0x4bau}, {k0, k1, k2}, k0, {{2u, 0u}, {1u, 1u}, {0u, 2u}}},
            {"match slot 2, empty slot 0", {kNone, 0x4bdu, 0x4c1u}, {k0, k1, k2}, k2, {{1u, 0u}, {2u, 1u}}},
            {"no match", {0x4c1u, 0x4bdu, 0x4bau}, {k0, k1, k2}, 0x2000u, {}},
            {"match in range low limit", {0x4bau, 0x4bdu, 0x4bbu}, {k0, k1, k2}, k0, {{2u, 0u}, {1u, 1u}, {0u, 2u}}},
            {"match in range high limit", {0x4c3u, 0x4bdu, 0x4bbu}, {k0, k1, k2}, k0, {{2u, 0u}, {1u, 1u}, {0u, 2u}}},
            {"match below the range", {0x4b9u, 0x4bdu, 0x4bbu}, {k0, k1, k2}, k0, {}},
            {"match above the range", {0x4c4u, 0x4bdu, 0x4bbu}, {k0, k1, k2}, k0, {}},
            {"key zero", {0u, 0x4bdu, 0x4bbu}, {k0, k1, k2}, k0, {}},
            {"first of two equal words wins", {0x4c1u, 0x4bdu, 0x4bau}, {k1, k1, k2}, k1, {{2u, 0u}, {1u, 1u}, {0u, 2u}}},
            {"upper bits in the key match nothing", {0x4c1u, 0x4bdu, 0x4bau}, {k0, k1, k2}, 0x100000000ull | k1, {}},
            {"sign-extended word", {0x4c1u, 0x4bdu, 0x4bau}, {k0, 0x80000000u, k2}, 0xffffffff80000000ull, {{2u, 0u}, {0u, 1u}, {1u, 2u}}},
            {"unsigned word does not match", {0x4c1u, 0x4bdu, 0x4bau}, {k0, 0x80000000u, k2}, 0x80000000ull, {}},
            {"empty slot never matches", {kNone, 0x4bdu, 0x4bau}, {0u, k1, k2}, 0u, {}},
            // slot 3 is scanned only where the disc has more than three slots; slot 4 and 5 only on eigou-1
            {"match in slot 3", {0x4c0u, kNone, 0x4bbu, 0x4bcu}, {k0, k1, k2, k3}, k3, {}},
            {"match in slot 5", {0x4c0u, kNone, 0x4bbu, kNone, 0x4beu, 0x4bcu}, {k0, k1, k2, k3, k4, 0x1005u}, 0x1005u, {}},
        };
        // the expected re-keys of the last two cases follow the disc's slot count
        if (kSlots > 3u)
            cases[14].rekeys = {{2u, 0u}, {0u, 1u}, {3u, 2u}};
        // case 15: the others by key are slot 2 (0x4bb), 4 (0x4be), 0 (0x4c0); the selected slot 5 follows
        if (kSlots > 5u)
            cases[15].rekeys = {{2u, 0u}, {4u, 1u}, {0u, 2u}, {5u, 3u}};
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                std::vector<uint8_t> expected;
                for (int pass = 0; pass < 2; ++pass)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    Binding cmp(env.scope.runtime, kCmp, &comparator);
                    build(c);
                    if (pass == 0)
                    {
                        for (const auto &call : c.rekeys)
                        {
                            const uint32_t entry = entryOf(call.first);
                            (void)Common_ReinsertSortedNodeIfAny(gptr<void>(get32(entry + 4u)), gptr<void>(get32(entry + 0x18u)), 0x4bau + call.second,
                                                                 0u);
                        }
                        expected = image();
                    }
                    else
                    {
                        invoke<&Game_RekeyCgSlotsOfWord8_C03465>(env, guest, kAddr_Game_RekeyCgSlotsOfWord8_C03465, gptr<void>(kSelf), c.key);
                        if (image() != expected)
                            std::printf("t126 C03465 case '%s' memory differs\n", c.name);
                        GA2T_CHECK(image() == expected);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126RekeyOfWord8);

    // ---------------------------------------------------------------------------------------------------- C03466
    int runW126RekeyByLevel()
    {
        const int before = counters().failures;
        const uint32_t k0 = 0x1000u, k1 = 0x1001u, k2 = 0x1002u, k3 = 0x1003u;
        struct LCase
        {
            const char *name;
            std::vector<uint32_t> keys, words;
            int64_t key, level;
        };
        std::vector<LCase> cases;
        const std::vector<uint32_t> keys3 = {0x4c1u, 0x4bdu, 0x4bau};
        const std::vector<uint32_t> words3 = {k0, k1, k2};
        const std::vector<int64_t> levels = {-5, 0, 9, 10, 15, 19, 20, 29, 30, 1000, 0x100000005ll, -0x100000000ll, 0x7fffffffll,
                                             static_cast<int64_t>(0x8000000000000000ull)};
        for (int64_t level : levels)
            cases.push_back({"level, match slot 1", keys3, words3, k1, level});
        for (int64_t level : std::vector<int64_t>{12, 25})
        {
            cases.push_back({"level, match slot 0", keys3, words3, k0, level});
            cases.push_back({"level, match slot 2", keys3, words3, k2, level});
            cases.push_back({"level, no match", keys3, words3, 0x2000, level});
            cases.push_back({"level, key upper bits", keys3, words3, 0x100000000ll | k1, level});
            cases.push_back({"level, empty slot 0", {kNone, 0x4bdu, 0x4bau}, words3, k0, level});
            cases.push_back({"level, first equal word wins", keys3, {k1, k1, k2}, k1, level});
            cases.push_back({"level, sign-extended word", keys3, {k0, 0x80000000u, k2}, static_cast<int64_t>(static_cast<int32_t>(0x80000000u)), level});
            cases.push_back({"level, unsigned word", keys3, {k0, 0x80000000u, k2}, 0x80000000ll, level});
            cases.push_back({"level, slot 3", {0x4c0u, kNone, 0x4bbu, 0x4bcu}, {k0, k1, k2, k3}, k3, level});
        }
        for (bool guest : {true, false})
            for (const LCase &c : cases)
            {
                const Case shape{c.name, c.keys, c.words, 0u, {}};
                // the listing's clamp and the two uses of the level
                const int64_t clamped = c.level < 0 ? 0 : c.level < 0x1e ? c.level : 0x1d;
                const bool sorted = clamped >= 10 && clamped < 20;
                // the first slot (of the disc's count) that is nonempty and whose word matches the whole-register key
                int match = -1;
                for (uint32_t i = 0; i < c.keys.size() && i < kSlots && match < 0; ++i)
                    if (c.keys[i] != kNone && static_cast<int64_t>(static_cast<int32_t>(c.words[i])) == c.key)
                        match = static_cast<int>(i);
                std::vector<uint8_t> expected;
                uint64_t expectedResult = 0u;
                for (int pass = 0; pass < 2; ++pass)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    Binding cmp(env.scope.runtime, kCmp, &comparator);
                    build(shape);
                    if (pass == 0)
                    {
                        if (match >= 0 && !sorted)
                        {
                            const uint32_t entry = entryOf(static_cast<uint32_t>(match));
                            expectedResult = sx(Common_ReinsertSortedNodeIfAny(gptr<void>(get32(entry + 4u)), gptr<void>(get32(entry + 0x18u)),
                                                                              0x4b0u + static_cast<uint32_t>(clamped), 0u));
                        }
                        else if (match >= 0)
                        {
                            // the others in range, ascending by key (the keys of a case differ), then the selected one
                            std::vector<std::pair<uint32_t, uint32_t>> others;
                            for (uint32_t i = 0; i < c.keys.size() && i < kSlots; ++i)
                                if (c.keys[i] != kNone && static_cast<int>(i) != match && c.keys[i] - 0x4bau < 10u)
                                    others.emplace_back(c.keys[i], i);
                            for (size_t a = 0; a < others.size(); ++a)
                                for (size_t b = a + 1; b < others.size(); ++b)
                                    if (others[b].first < others[a].first)
                                        std::swap(others[a], others[b]);
                            others.emplace_back(0u, static_cast<uint32_t>(match));
                            uint32_t rank = 0;
                            for (const auto &o : others)
                            {
                                const uint32_t entry = entryOf(o.second);
                                expectedResult = sx(Common_ReinsertSortedNodeIfAny(gptr<void>(get32(entry + 4u)), gptr<void>(get32(entry + 0x18u)),
                                                                                  0x4bau + rank++, 0u));
                            }
                        }
                        expected = image();
                    }
                    else
                    {
                        const uint64_t got = invoke<&Game_RekeyCgSlotOfWord8ByLevel_C03466>(
                            env, guest, kAddr_Game_RekeyCgSlotOfWord8ByLevel_C03466, gptr<void>(kSelf), c.key, c.level, 0x7777000088880000ull);
                        if (got != expectedResult || image() != expected)
                            std::printf("t126 C03466 case '%s' level %lld: result %llx expected %llx, memory %s\n", c.name, static_cast<long long>(c.level),
                                        static_cast<unsigned long long>(got), static_cast<unsigned long long>(expectedResult),
                                        image() == expected ? "same" : "differs");
                        GA2T_CHECK(got == expectedResult);
                        GA2T_CHECK(image() == expected);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW126RekeyByLevel);
}
GA2_END_DISC_NS
