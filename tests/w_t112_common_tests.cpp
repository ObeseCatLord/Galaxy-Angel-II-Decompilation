// t112: art-free tests of the common natives with an indirect call: C00464 (slot replacement), C00855 (keyed slot release) and C06147
// (tree payload clear). The destructors the originals call are stub handlers in the test function table (tests/w_t112_support.h).
// Every case runs as a guest entry (ctx.pc == entry, through the real call-in thunk) and as a C++ call. Expected values come from the
// listings: what the callee sees (a0 = object + the table's halfword, a1 = 3), the words the listing stores (saved registers at the
// prologue's sp offsets, the table words), the order of the memory effects, and the return value. C06147's tail calls the native C06157
// on the heap fixture of tests/w_t57_env.h; its expected state comes from running C06157 on the restored state, as the listing does.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t112.h"
#include "w_t112_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        constexpr uint32_t kObj = 0x00900400u;

        template <auto Fn, class... Args>
        uint64_t enterC(PS2Runtime &runtime, R5900Context &ctx, bool guest, uint32_t entry, Args... args)
        {
            if (guest)
            {
                ctx.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                return get(ctx, 2u);
            }
            ctx.pc = 0x00400100u;
            if constexpr (std::is_void_v<decltype(Fn(args...))>)
            {
                Fn(args...);
                return 0u;
            }
            else
            {
                return static_cast<uint64_t>(Fn(args...));
            }
        }
        void checkRestored(R5900Context &ctx)
        {
            GA2T_CHECK(get(ctx, 29u) == kStack);
            GA2T_CHECK(get(ctx, 31u) == kReturn);
        }
        uint32_t adjusted(uint32_t object, int16_t adjustment)
        {
            return object + static_cast<uint32_t>(static_cast<int32_t>(adjustment));
        }

        // ------------------------------------------------------------------------------------------------ C00464
        void caseReplaceSlot(bool guest, int32_t index, bool previous, int16_t adjustment)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            constexpr uint32_t kPrev = 0x00910000u, kTable = 0x00911000u, kValue = 0x00920040u;
            const uint32_t slot = kObj + (static_cast<uint32_t>(index) << 2);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(kObj - 0x20u + o, 0x77770000u + o);
            put32(slot, previous ? kPrev : 0u);
            put32(kPrev + 0xc8u, kTable - 8u);
            put16(kTable, static_cast<uint16_t>(adjustment));
            put32(kTable + 4u, stubAddress(0));
            const auto before = std::vector<uint8_t>(mem(kObj - 0x20u), mem(kObj - 0x20u) + 0x80u);
            set(f.ctx, 4u, kObj);
            set(f.ctx, 5u, 0xabcd000000000000ull | static_cast<uint32_t>(index)); // only the low word is shifted into the address
            set(f.ctx, 6u, kValue);
            enterC<&Common_ReplaceSlotObject_C00464>(f.runtime(), f.ctx, guest, kAddr_Common_ReplaceSlotObject_C00464, gptr<void>(kObj),
                                                      index, gptr<void>(kValue));
            if (previous)
            {
                GA2T_CHECK(g_stubs[0].seen.size() == 1u);
                if (g_stubs[0].seen.size() == 1u)
                {
                    GA2T_CHECK(g_stubs[0].seen[0].a0 == adjusted(kPrev, adjustment));
                    GA2T_CHECK(g_stubs[0].seen[0].a1 == 3u);
                    GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x20u);
                }
            }
            else
            {
                GA2T_CHECK(g_stubs[0].seen.empty());
            }
            // the model: the slot gets the value, then the word +0x18 gets -1 (in this order: slot 6 is the word +0x18)
            auto expected = before;
            auto word = [&](uint32_t address, uint32_t value) { std::memcpy(expected.data() + (address - (kObj - 0x20u)), &value, 4); };
            word(slot, kValue);
            word(kObj + 0x18u, 0xffffffffu);
            GA2T_CHECK(std::memcmp(expected.data(), mem(kObj - 0x20u), expected.size()) == 0);
            // frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18
            GA2T_CHECK(ld64(kStack - 0x20u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x20u + 8u) == kJunk + 17u);
            GA2T_CHECK(ld64(kStack - 0x20u + 0x10u) == kJunk + 18u);
            GA2T_CHECK(ld64(kStack - 0x20u + 0x18u) == kReturn);
            checkRestored(f.ctx);
        }

        // ------------------------------------------------------------------------------------------------ C00855
        // the global pointer word, as each disc's listing computes it (lui, lw)
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_KeyedSlotTable_C00855 == (0x2Cu << 16) - 0x5210u);
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_KeyedSlotTable_C00855 == (0x2Du << 16) + 0x72F0u);
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_KeyedSlotTable_C00855 == (0x2Cu << 16) - 0x3710u);
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_KeyedSlotTable_C00855 == (0x2Eu << 16) + 0x5370u);
#else
        static_assert(kData_Ptr_KeyedSlotTable_C00855 == (0x2Eu << 16) - 0x7C90u);
#endif
        constexpr uint32_t kTableBase = 0x00940000u, kTableBytes = 0x2000u, kNode = 0x00950000u, kPrevNode = 0x00951000u, kNextNode = 0x00952000u,
                           kVtable = 0x00953000u;
        constexpr uint32_t kFreeHead = 0x0000f00du, kCount = 7u;

        uint64_t sext(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

        enum class Fault { None, StaleKey, UpperBits, NullObject };

        void caseKeyedSlot(bool guest, uint32_t slot, uint32_t generation, Fault fault, int16_t adjustment)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            const uint32_t keyWord = (generation << 9) | slot; // 32 bit; a key of a high generation is a negative word
            const uint64_t key = sext(keyWord);
            put32(kData_Ptr_KeyedSlotTable_C00855, kTableBase);
            for (uint32_t o = 0; o < kTableBytes; o += 4u)
                put32(kTableBase + o, 0x6000u + o); // every word distinct: a stray write shows
            put32(kTableBase + 0x28u, kFreeHead);
            put32(kTableBase + 0x182cu, kCount);
            put32(kTableBase + 0x82cu + 4u * slot, fault == Fault::StaleKey ? keyWord + 0x200u : keyWord);
            put32(kTableBase + 0x2cu + 4u * slot, fault == Fault::NullObject ? 0u : kNode);
            put32(kNode, kVtable - 0x18u);
            put32(kNode + 4u, kNextNode);
            put32(kNode + 8u, kPrevNode);
            put32(kPrevNode, 0x1111u);
            put32(kNextNode + 4u, 0x2222u);
            put16(kVtable, static_cast<uint16_t>(adjustment));
            put32(kVtable + 4u, stubAddress(0));
            const auto start = std::vector<uint8_t>(mem(kTableBase), mem(kTableBase) + kTableBytes);
            const auto nodes = std::vector<uint8_t>(mem(kNode), mem(kNode) + 0x3100u);
            const uint64_t junkA0 = 0x5a5a5a5a12345678ull;
            const uint64_t passed = fault == Fault::UpperBits ? (key | 0x100000000ull) : key;
            set(f.ctx, 4u, junkA0);
            set(f.ctx, 5u, passed);
            const uint64_t result = enterC<&Common_ReleaseKeyedSlot_C00855>(f.runtime(), f.ctx, guest, kAddr_Common_ReleaseKeyedSlot_C00855,
                                                                            junkA0, passed);
            GA2T_CHECK(ld64(kStack - 0x10u) == kReturn);
            const bool works = fault == Fault::None;
            GA2T_CHECK(result == (works ? 1u : 0u));
            if (!works)
            {
                // nothing is written and the destructor is not called
                GA2T_CHECK(g_stubs[0].seen.empty());
                GA2T_CHECK(std::memcmp(start.data(), mem(kTableBase), kTableBytes) == 0);
                GA2T_CHECK(std::memcmp(nodes.data(), mem(kNode), nodes.size()) == 0);
                checkRestored(f.ctx);
                return;
            }
            // the model of the listing: the generation (bits 9..) goes up by one, from 0x7fffff to 1; the slot's pointer becomes the free
            // head; the slot index is pushed on the free stack; the count goes up; then the node's neighbours are joined
            auto expected = start;
            auto word = [&](uint32_t address, uint32_t value) { std::memcpy(expected.data() + (address - kTableBase), &value, 4); };
            const uint32_t nextGeneration = generation == 0x7fffffu ? 1u : generation + 1u;
            word(kTableBase + 0x82cu + 4u * slot, (nextGeneration << 9) | slot);
            word(kTableBase + 0x2cu + 4u * slot, kFreeHead);
            word(kTableBase + 0x2cu + 0x1000u + 4u * kCount, slot);
            word(kTableBase + 0x182cu, kCount + 1u);
            GA2T_CHECK(std::memcmp(expected.data(), mem(kTableBase), kTableBytes) == 0);
            GA2T_CHECK(get32(kPrevNode) == kNextNode);
            GA2T_CHECK(get32(kNextNode + 4u) == kPrevNode);
            GA2T_CHECK(get32(kNode + 4u) == kNextNode && get32(kNode + 8u) == kPrevNode); // the node itself is not changed
            GA2T_CHECK(g_stubs[0].seen.size() == 1u);
            if (g_stubs[0].seen.size() == 1u)
            {
                GA2T_CHECK(g_stubs[0].seen[0].a0 == adjusted(kNode, adjustment));
                GA2T_CHECK(g_stubs[0].seen[0].a1 == 3u);
                GA2T_CHECK(static_cast<uint32_t>(g_stubs[0].seen[0].sp) < kStack - 0x10u);
            }
            checkRestored(f.ctx);
        }
    }

    int runW112ReplaceSlot()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const int32_t index : {0, 1, 4, 5, 6, 7, -1, -2})
                for (const bool previous : {true, false})
                    caseReplaceSlot(guest, index, previous, static_cast<int16_t>(index & 1 ? -0x28 : 0x18));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112ReplaceSlot);

    int runW112KeyedSlot()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const uint32_t slot : {0u, 1u, 0x123u, 0x1feu, 0x1ffu})
                for (const uint32_t generation : {0u, 1u, 5u, 0x7ffffeu, 0x7fffffu, 0x400000u})
                    caseKeyedSlot(guest, slot, generation, Fault::None, static_cast<int16_t>(slot & 1u ? -0x20 : 0x30));
            for (const Fault fault : {Fault::StaleKey, Fault::UpperBits, Fault::NullObject})
                for (const uint32_t slot : {3u, 0x1ffu})
                    caseKeyedSlot(guest, slot, 9u, fault, 0x10);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112KeyedSlot);

    // ---------------------------------------------------------------------------------------------------- C06147
    namespace
    {
        constexpr uint32_t kTreeSelf = 0x00900400u, kHeader = 0x00960000u, kPayloads = 0x00970000u, kVt = 0x00980000u, kNodes0 = 0x00961000u;

        // a binary search tree from the keys in insertion order; node words: +4 parent, +8 right, +0xc left, +0x58 payload (0 for even keys);
        // the header: +4 root, +8 rightmost, +0xc leftmost; the root's parent is the header
        struct Built
        {
            std::vector<uint32_t> node; // address by insertion number
            std::vector<int> key;
        };
        Built buildTree(const std::vector<int> &keys, const std::function<uint32_t(unsigned)> &nodeAddress)
        {
            Built b;
            for (unsigned i = 0; i < keys.size(); ++i)
            {
                const uint32_t n = nodeAddress(i);
                b.node.push_back(n);
                b.key.push_back(keys[i]);
                for (uint32_t o = 0; o < 0x60u; o += 4u)
                    put32(n + o, 0u);
                put32(n + 0x58u, (keys[i] & 1) != 0 ? kPayloads + 0x100u * static_cast<uint32_t>(keys[i]) : 0u);
            }
            uint32_t root = 0u;
            for (unsigned i = 0; i < keys.size(); ++i)
            {
                if (root == 0u)
                {
                    root = b.node[i];
                    put32(b.node[i] + 4u, kHeader);
                    continue;
                }
                uint32_t at = root;
                for (;;)
                {
                    const unsigned at_i = static_cast<unsigned>(std::find(b.node.begin(), b.node.end(), at) - b.node.begin());
                    const bool left = keys[i] < b.key[at_i];
                    const uint32_t link = at + (left ? 0xcu : 8u);
                    if (get32(link) == 0u)
                    {
                        put32(link, b.node[i]);
                        put32(b.node[i] + 4u, at);
                        break;
                    }
                    at = get32(link);
                }
            }
            put32(kHeader + 4u, root);
            uint32_t most = root, least = root;
            if (root != 0u)
            {
                while (get32(most + 8u) != 0u)
                    most = get32(most + 8u);
                while (get32(least + 0xcu) != 0u)
                    least = get32(least + 0xcu);
            }
            put32(kHeader + 8u, root == 0u ? kHeader : most);
            put32(kHeader + 0xcu, root == 0u ? kHeader : least);
            return b;
        }
        void setPayloads(const Built &b)
        {
            for (unsigned i = 0; i < b.node.size(); ++i)
            {
                const uint32_t p = get32(b.node[i] + 0x58u);
                if (p == 0u)
                    continue;
                const uint32_t vt = kVt + 0x40u * static_cast<uint32_t>(b.key[i]);
                put32(p + 8u, vt - 8u);
                put16(vt, static_cast<uint16_t>(b.key[i] & 2 ? -0x14 : 0x34));
                put32(vt + 4u, stubAddress(0));
            }
        }
        // the payloads must be destroyed in decreasing key order, only the odd keys have one
        void checkDestroyed(const Built &b)
        {
            std::vector<unsigned> order(b.node.size());
            for (unsigned i = 0; i < order.size(); ++i)
                order[i] = i;
            std::sort(order.begin(), order.end(), [&](unsigned x, unsigned y) { return b.key[x] > b.key[y]; });
            std::vector<uint64_t> expected;
            for (const unsigned i : order)
            {
                const uint32_t p = get32(b.node[i] + 0x58u);
                if (p != 0u)
                    expected.push_back(adjusted(p, static_cast<int16_t>(b.key[i] & 2 ? -0x14 : 0x34)));
            }
            GA2T_CHECK(g_stubs[0].seen.size() == expected.size());
            for (size_t i = 0; i < expected.size() && i < g_stubs[0].seen.size(); ++i)
            {
                GA2T_CHECK(g_stubs[0].seen[i].a0 == expected[i]);
                GA2T_CHECK(g_stubs[0].seen[i].a1 == 3u);
            }
        }
        const std::vector<std::vector<int>> kShapes = {
            {}, {5}, {5, 3}, {5, 8}, {4, 2, 6, 1, 3, 5, 7}, {1, 2, 3, 4}, {4, 3, 2, 1}, {6, 2, 9, 1, 4, 8, 11, 3, 5, 10, 7},
            {10, 5, 15, 3, 7, 12, 18, 1, 4, 6, 8, 11, 13, 17, 19}};

        // without the tail (count 0): the walk, the payload calls and the saved registers
        void caseTreeWalk(bool guest, const std::vector<int> &keys)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            put32(kTreeSelf + 8u, kHeader);
            put32(kTreeSelf + 0xcu, 0u);
            const Built b = buildTree(keys, [](unsigned i) { return kNodes0 + 0x100u * i; });
            setPayloads(b);
            const auto start = std::vector<uint8_t>(mem(kHeader), mem(kHeader) + 0x2000u);
            set(f.ctx, 4u, kTreeSelf);
            enterC<&Common_DestroyTreePayloads_C06147>(f.runtime(), f.ctx, guest, kAddr_Common_DestroyTreePayloads_C06147, gptr<void>(kTreeSelf));
            checkDestroyed(b);
            GA2T_CHECK(std::memcmp(start.data(), mem(kHeader), start.size()) == 0); // a tree with count 0 is left as it is
            // frame 0x90: s0 +0x60, s1 +0x68, s2 +0x70, s3 +0x78, ra +0x80
            GA2T_CHECK(ld64(kStack - 0x90u + 0x60u) == kJunk + 16u);
            GA2T_CHECK(ld64(kStack - 0x90u + 0x68u) == kJunk + 17u);
            GA2T_CHECK(ld64(kStack - 0x90u + 0x70u) == kJunk + 18u);
            GA2T_CHECK(ld64(kStack - 0x90u + 0x78u) == kJunk + 19u);
            GA2T_CHECK(ld64(kStack - 0x90u + 0x80u) == kReturn);
            for (const Seen &s : g_stubs[0].seen)
                GA2T_CHECK(static_cast<uint32_t>(s.sp) < kStack - 0x90u);
            checkRestored(f.ctx);
        }

        // a count that is not 0 but no root: the release of nothing and the reset of the header
        void caseEmptyWithCount(bool guest)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            put32(kTreeSelf + 8u, kHeader);
            put32(kTreeSelf + 0xcu, 3u);
            put32(kHeader + 4u, 0u);
            put32(kHeader + 8u, kHeader);
            put32(kHeader + 0xcu, kHeader);
            put32(kHeader + 0x10u, 0x5555u);
            set(f.ctx, 4u, kTreeSelf);
            enterC<&Common_DestroyTreePayloads_C06147>(f.runtime(), f.ctx, guest, kAddr_Common_DestroyTreePayloads_C06147, gptr<void>(kTreeSelf));
            GA2T_CHECK(g_stubs[0].seen.empty());
            GA2T_CHECK(get32(kTreeSelf + 0xcu) == 0u);
            GA2T_CHECK(get32(kHeader + 4u) == 0u && get32(kHeader + 8u) == kHeader && get32(kHeader + 0xcu) == kHeader);
            GA2T_CHECK(get32(kHeader + 0x10u) == 0x5555u);
            checkRestored(f.ctx);
        }

        // with the tail: the nodes are heap blocks and C06157 releases them; the expected state is C06157 on the restored start
        void caseTreeRelease(bool guest, const std::vector<int> &keys)
        {
            t57env::Env57 env;
            GA2T_CHECK(env.scope.ready);
            if (!env.scope.ready)
                return;
            StubGuard stubs(env.scope.runtime, 1);
            GA2T_CHECK(stubs.ok);
            put32(kTreeSelf + 8u, kHeader);
            std::vector<uint32_t> blocks;
            for (size_t i = 0; i < keys.size(); ++i)
                blocks.push_back(t57env::allocate57(0x60u).addr);
            const Built b = buildTree(keys, [&](unsigned i) { return blocks[i]; });
            setPayloads(b);
            put32(kTreeSelf + 0xcu, static_cast<uint32_t>(keys.size()));
            auto region = [&]() {
                std::vector<uint8_t> image = t57env::heapImage57();
                const auto h = t57env::snapshot57(kHeader, 0x1000u), p = t57env::snapshot57(kPayloads, 0x2000u),
                           s = t57env::snapshot57(kTreeSelf, 0x40u);
                image.insert(image.end(), h.begin(), h.end());
                image.insert(image.end(), p.begin(), p.end());
                image.insert(image.end(), s.begin(), s.end());
                return image;
            };
            auto put = [&](const std::vector<uint8_t> &image) {
                size_t at = 0;
                auto copy = [&](uint32_t to, size_t bytes) { std::memcpy(mem(to), image.data() + at, bytes); at += bytes; };
                copy(kData_Heap_Default - 0x100u, 0x300u);
                copy(t57env::kBlock57, t57env::kBlockSize57 + 0x40u);
                copy(kHeader, 0x1000u);
                copy(kPayloads, 0x2000u);
                copy(kTreeSelf, 0x40u);
            };
            const auto start = region();
            // the model: C06157(self + 4, root) on the start state, then the header words the listing writes
            const uint32_t root = get32(kHeader + 4u);
            Common_ReleaseTreeNodes_C06157(kTreeSelf + 4u, root);
            put32(kTreeSelf + 0xcu, 0u);
            put32(kHeader + 8u, kHeader);
            put32(kHeader + 4u, 0u);
            put32(kHeader + 0xcu, kHeader);
            const auto expected = region();
            put(start);
            set(env.ctx, 4u, kTreeSelf);
            set(env.ctx, 29u, kStack);
            set(env.ctx, 31u, kReturn);
            enterC<&Common_DestroyTreePayloads_C06147>(env.scope.runtime, env.ctx, guest, kAddr_Common_DestroyTreePayloads_C06147,
                                                       gptr<void>(kTreeSelf));
            checkDestroyed(b);
            if (!keys.empty())
                GA2T_CHECK(expected != start); // the release did something
            GA2T_CHECK(region() == expected);
            checkRestored(env.ctx);
        }
    }

    int runW112TreeWalk()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const auto &keys : kShapes)
                caseTreeWalk(guest, keys);
            caseEmptyWithCount(guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112TreeWalk);

    int runW112TreeRelease()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const auto &keys : kShapes)
                caseTreeRelease(guest, keys);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112TreeRelease);
}
GA2_END_DISC_NS
