// t121: art-free test of C03426 (Game_RekeyCgSlotsBySortedWord_C03426, src/game/w_t121_game.cpp). A fixture of slot entries whose
// words +4 (list head) and +0x18 (node) point into one circular node list (key at node + 0xc, as Cg_GetWord0C reads it); the
// comparison function qsort calls (the listing's constant address, a spy here) orders the records by their value, ascending. The
// expected re-key calls (entry, rank) of every case are worked out by hand from the listing; the expected memory is made by running
// Common_ReinsertSortedNodeIfAny with those arguments on the same starting image. Each case runs as a guest entry and as a C++ call.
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
        constexpr uint32_t kSelf = 0x00900000u, kEntries = 0x00910000u, kNodes = 0x00920000u, kHead = 0x00930000u, kLists = 0x00931000u;
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        std::vector<uint32_t> g_cmpCalls;
        void comparator(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t a = static_cast<uint32_t>(get(*ctx, 4u)), b = static_cast<uint32_t>(get(*ctx, 5u));
            const uint32_t va = get32(get32(a) + 4u), vb = get32(get32(b) + 4u);
            g_cmpCalls.push_back(a);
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
        struct Slot
        {
            uint32_t key;     // the Cg word of the entry's node, kNone for an empty slot
            bool noNode;      // the entry has no node (word +0x18 = 0)
        };
        struct Case
        {
            const char *name;
            std::vector<Slot> slots;
            uint64_t selected;
            uint64_t result;                                    // 0 = the result of the last re-key call (computed), else this value
            bool emptyResult;
            std::vector<std::pair<uint32_t, uint32_t>> rekeys; // (slot index, rank) in call order
        };
        uint32_t entryOf(uint32_t slot) { return kEntries + 0x40u * slot; }
        uint32_t nodeOf(uint32_t slot) { return kNodes + 0x40u * slot; }

        void build(const Case &c)
        {
            for (uint32_t o = 0; o < 0x80u; o += 4u)
                put32(kSelf + o, 0u);
            // the list: head (next at +0, previous at +4) and the nodes of the entries that have one, in slot order
            std::vector<uint32_t> nodes;
            for (uint32_t i = 0; i < c.slots.size(); ++i)
            {
                const Slot &s = c.slots[i];
                if (s.key == kNone)
                    continue;
                put32(kSelf + 0x50u + 8u * i, entryOf(i));
                put32(entryOf(i) + 4u, kHead);
                put32(entryOf(i) + 0x18u, s.noNode ? 0u : nodeOf(i));
                if (!s.noNode)
                {
                    nodes.push_back(nodeOf(i));
                    put32(nodeOf(i) + 0xcu, s.key);
                }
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

    int runW121RekeySlots()
    {
        const int before = counters().failures;
        // keys: 0x4ba .. 0x4c3 are in the range the listing accepts (sltiu on key - 0x4ba, 10)
        const std::vector<Case> cases = {
            {"selected slot empty", {{0x4c1u, false}, {kNone, false}, {0x4bau, false}}, 1u, 0u, true, {}},
            {"selected slot empty, upper bits", {{0x4c1u, false}, {kNone, false}, {0x4bau, false}}, 0x100000001ull, 0u, true, {}},
            {"two others sorted, selected 1", {{0x4c1u, false}, {0x4bdu, false}, {0x4bau, false}}, 1u, 0u, false, {{2u, 0u}, {0u, 1u}, {1u, 2u}}},
            {"two others sorted, selected 0", {{0x4c1u, false}, {0x4bdu, false}, {0x4bau, false}}, 0u, 0u, false, {{2u, 0u}, {1u, 1u}, {0u, 2u}}},
            {"range limits", {{0x4bau, false}, {0x4b9u, false}, {0x4c3u, false}}, 1u, 0u, false, {{0u, 0u}, {2u, 1u}, {1u, 2u}}},
            {"keys out of range", {{0x4c4u, false}, {0x4bdu, false}, {0x4b9u, false}}, 1u, 0u, false, {{1u, 0u}}},
            {"zero and huge keys", {{0u, false}, {0x4bdu, false}, {0x80000000u, false}}, 1u, 0u, false, {{1u, 0u}}},
            {"selected with upper bits skips none", {{0x4c1u, false}, {0x4bdu, false}, {0x4bau, false}}, 0x100000001ull, 0u, false,
             {{2u, 0u}, {1u, 1u}, {0u, 2u}, {1u, 3u}}},
            {"empty slot between", {{kNone, false}, {0x4c2u, false}, {0x4bbu, false}}, 2u, 0u, false, {{1u, 0u}, {2u, 1u}}},
            {"only the selected entry", {{kNone, false}, {kNone, false}, {0x4bbu, false}}, 2u, 0u, false, {{2u, 0u}}},
            {"selected entry without a node", {{0x4bbu, false}, {kNone, false}, {0x4bcu, true}}, 2u, 0u, false, {{0u, 0u}, {2u, 1u}}},
            {"entry without a node is skipped", {{0x4bbu, false}, {0x4bcu, true}, {0x4bdu, false}}, 2u, 0u, false, {{0u, 0u}, {2u, 1u}}},
            {"slot 3 and 4 (scanned on discs with more slots)", {{0x4c0u, false}, {kNone, false}, {0x4bbu, false}, {0x4bcu, false}, {0x4beu, false}}, 0u, 0u, false,
             {}},
        };
        Case last = cases.back();
        (void)last;
        for (bool guest : {true, false})
            for (Case c : cases)
            {
                if (c.name[0] == 's' && c.name[1] == 'l' && c.name[2] == 'o')
                {
                    // slots 3 (and 4): scanned when the disc's limit reaches them; the selected entry is slot 0
                    c.rekeys.clear();
                    std::vector<std::pair<uint32_t, uint32_t>> order;
                    const uint32_t keys[5] = {0x4c0u, kNone, 0x4bbu, 0x4bcu, 0x4beu};
                    std::vector<std::pair<uint32_t, uint32_t>> found; // (key, slot)
                    for (uint32_t i = 1; i < 5u && i < kSlots; ++i)
                        if (keys[i] != kNone)
                            found.emplace_back(keys[i], i);
                    for (size_t a = 0; a < found.size(); ++a)
                        for (size_t b = a + 1; b < found.size(); ++b)
                            if (found[b].first < found[a].first)
                                std::swap(found[a], found[b]);
                    uint32_t rank = 0;
                    for (const auto &f : found)
                        c.rekeys.emplace_back(f.second, rank++);
                    c.rekeys.emplace_back(0u, rank);
                }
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
                    g_cmpCalls.clear();
                    build(c);
                    if (pass == 0)
                    {
                        expectedResult = c.emptyResult ? sx(kSelf + 8u * static_cast<uint32_t>(c.selected)) : 0u;
                        for (const auto &call : c.rekeys)
                        {
                            const uint32_t entry = entryOf(call.first);
                            expectedResult = static_cast<uint64_t>(Common_ReinsertSortedNodeIfAny(
                                gptr<void>(get32(entry + 4u)), gptr<void>(get32(entry + 0x18u)), 0x4bau + call.second, 0u));
                        }
                        expected = image();
                    }
                    else
                    {
                        const uint64_t got = invoke<&Game_RekeyCgSlotsBySortedWord_C03426>(
                            env, guest, kAddr_Game_RekeyCgSlotsBySortedWord_C03426, gptr<void>(kSelf), c.selected);
                        if (got != sx(static_cast<uint32_t>(expectedResult)) && !c.emptyResult)
                            std::printf("t121 C03426 case '%s' result %llx expected %llx\n", c.name, (unsigned long long)got,
                                        (unsigned long long)expectedResult);
                        GA2T_CHECK(got == (c.emptyResult ? expectedResult : sx(static_cast<uint32_t>(expectedResult))));
                        GA2T_CHECK(image() == expected);
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        // the save area: s0..s7 and ra at the frame's offsets
#if GA2_DISC_IS(EIGOU_1)
                        constexpr uint32_t kFrame = 0xa0u, kSave = 0x50u;
#else
                        constexpr uint32_t kFrame = 0x80u, kSave = 0x30u;
#endif
                        for (unsigned n = 0; n < 8u; ++n)
                            GA2T_CHECK(get64(kStack - kFrame + kSave + 8u * n) == pattern(16u + n));
                        GA2T_CHECK(get64(kStack - kFrame + kSave + 0x40u) == kReturn);
                    }
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121RekeySlots);
}
GA2_END_DISC_NS
