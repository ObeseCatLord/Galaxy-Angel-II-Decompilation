// Art-free synthetic tests for wave t63, part 3: C00015 (release of a heap node).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t63.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        constexpr uint32_t kNodes = 0x00c00000u;   // nodes, 0x100 apart
        constexpr uint32_t kOwner2 = 0x00d00000u;  // the list object of C00033 (+0x14 head, +0x18 next links)
        constexpr uint32_t kHeapB = 0x00900000u, kBlockB = 0x00910000u, kSizeB = 0x8000u;
        constexpr uint32_t kSub = 0x00940000u, kBlockSub = 0x00950000u;
        constexpr uint32_t kListObject = 0x00d10000u; // an object whose first node is a list of owners (an arbitrary heap object)

        struct Scn
        {
            int nodes;          // nodes in the list of the owner (0: an empty list)
            int pick;           // index of the node released; -1: a node that is not in the list
            int owner;          // 0 default heap, 1 other heap, 2 no owner (+0 is 0)
            bool block;         // the node has a block at +0x20
            bool sub;           // the sub-heap word is set
            bool bit25;         // the block carries bit 25 (it was made from the sub-heap)
            bool debug;         // the word at +0x30 is not zero
            bool c33;           // the node is linked into a C00033 owner list too
        };

        struct Setup
        {
            uint32_t owner = 0;
            uint32_t self = 0;
            std::vector<uint32_t> list;
        };

        std::vector<uint8_t> world(uint32_t extra = 0u)
        {
            std::vector<uint8_t> image = heapImage57();
            auto add = [&](uint32_t from, uint32_t bytes) { image.insert(image.end(), mem(from), mem(from) + bytes); };
            add(kHeapB - 0x100u, 0x300u);
            add(kBlockB, kSizeB + 0x40u);
            add(kSub - 0x100u, 0x300u);
            add(kBlockSub, kSizeB + 0x40u);
            add(kNodes, 0x800);
            add(kOwner2, 0x100);
            (void)extra;
            return image;
        }

        Setup build(Env57 &env, const Scn &s)
        {
            env.reseed();
            seedHeap(kHeapB, kBlockB, kSizeB);
            seedHeap(kSub, kBlockSub, kSizeB);
            put32(kData_Word_C00015, s.sub ? kSub : 0u);
            Setup r;
            r.owner = s.owner == 0 ? kData_Heap_Default : kHeapB;
            std::memset(mem(kNodes), 0, 0x800);
            std::memset(mem(kOwner2), 0, 0x100);
            const int total = std::max(s.nodes, 1) + 1;
            for (int i = 0; i < total; ++i)
            {
                const uint32_t n = kNodes + 0x100u * static_cast<uint32_t>(i);
                for (uint32_t o = 0x34; o < 0x70; o += 4)
                    put32(n + o, 0x01010100u + o + static_cast<uint32_t>(i));
                put32(n + 0x30, 0u);
                put32(n + 0x20, 0u);
                put32(n + 0x10, 0u);
                put32(n, s.owner == 2 ? 0u : r.owner);
            }
            // the released node is the last one (index total - 1) when it is not in the list; else list[pick]
            r.self = kNodes + 0x100u * static_cast<uint32_t>(s.pick >= 0 ? s.pick : total - 1);
            for (int i = 0; i < s.nodes; ++i)
                r.list.push_back(kNodes + 0x100u * static_cast<uint32_t>(i));
            if (s.owner != 2)
            {
                put32(r.owner + 4, r.list.empty() ? 0u : r.list.front());
                for (size_t i = 0; i < r.list.size(); ++i)
                    put32(r.list[i] + 8, i + 1 < r.list.size() ? r.list[i + 1] : 0u);
            }
            if (s.block)
            {
                uint32_t blockAddr;
                if (s.bit25)
                    blockAddr = C00022(gptr<void>(kSub), 0x80u, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
                else if (s.owner == 1)
                    blockAddr = C00022(gptr<void>(kHeapB), 0x80u, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
                else
                    blockAddr = allocate57(0x80u).addr;
                if (s.bit25)
                    put32(blockAddr - 8u, get32(blockAddr - 8u) | 0x2000000u);
                put32(r.self + 0x20, blockAddr);
            }
            if (s.c33)
            {
                put32(r.self + 0x10, kOwner2);
                put32(kOwner2 + 0x14, r.self);
                put32(r.self + 0x18, 0u);
            }
            if (s.debug)
                put32(r.self + 0x30, 5u);
            return r;
        }
    }

    // C00015: unlink from the owner's list, release the block, clear the node.
    int runWT63ReleaseNode()
    {
        const int before = counters().failures;
        Env57 env;
        std::vector<Scn> scenarios;
        for (int owner = 0; owner < 2; ++owner)
            for (int nodes = 0; nodes <= 4; ++nodes)
                for (int pick = -1; pick < std::max(nodes, 1); ++pick)
                    for (int variant = 0; variant < 5; ++variant)
                    {
                        const Scn s{nodes, pick, owner, variant != 0, variant >= 2, variant == 2, false, variant == 3};
                        if (s.bit25 && owner == 1)
                            continue;
                        if (nodes == 0 && pick >= 0)
                            continue;
                        scenarios.push_back(s);
                    }
        scenarios.push_back({2, 0, 2, true, false, false, false, false}); // no owner
        scenarios.push_back({2, 0, 2, false, true, false, false, true});
        scenarios.push_back({2, 1, 0, true, true, false, true, false});   // the debug word
        scenarios.push_back({3, 1, 1, false, false, false, true, true});
        int counted = 0;
        for (const Scn &s : scenarios)
        {
            const Setup a = build(env, s);
            const std::vector<uint8_t> start = world();
            const uint64_t got = Common_ReleaseHeapNode_C00015(a.self);
            const std::vector<uint8_t> end = world();
            // the oracle: the listing's steps written out again on a freshly built identical world
            const Setup b = build(env, s);
            GA2T_CHECK(world() == start && a.self == b.self);
            uint64_t expect = 0u;
            if (!s.debug && s.owner != 2)
            {
                expect = 1u;
                Common_UnlinkFromOwner_C00033(b.self);
                const uint32_t next = get32(b.self + 8);
                for (size_t i = 0; i < b.list.size(); ++i)
                    if (b.list[i] == b.self)
                    {
                        if (i == 0)
                            put32(b.owner + 4, next);
                        else
                            put32(b.list[i - 1] + 8, next);
                    }
                const uint32_t block = get32(b.self + 0x20);
                if (block != 0u)
                {
                    uint32_t heap = b.owner;
                    if (b.owner == kData_Heap_Default && s.sub && (get32(block - 8u) & 0x2000000u) != 0u)
                        heap = kSub;
                    (void)C00014(gptr<void>(heap), gptr<void>(block), kData_File_C00015, 0xb3du);
                }
                std::memset(mem(b.self), 0, 0x70);
            }
            GA2T_CHECK(got == expect);
            GA2T_CHECK(world() == end);
            if (s.debug || s.owner == 2)
                GA2T_CHECK(end == start);
            else
            {
                GA2T_CHECK(end != start);
                GA2T_CHECK(get32(a.self) == 0u && get32(a.self + 0x20) == 0u && get32(a.self + 0x6c) == 0u);
            }
            ++counted;
        }
        GA2T_CHECK(counted > 50);
        // self is a whole register: the pointer words are compared as sign-extended words, so a self with bits above bit 31
        // set is not found in the list (the unlink walk finds nothing) but the node at its low 32 bits is still cleared
        {
            Scn s{3, 1, 0, true, false, false, false, false};
            const Setup a = build(env, s);
            const uint64_t got = Common_ReleaseHeapNode_C00015(0x500000000ull | a.self);
            GA2T_CHECK(got == 1u);
            GA2T_CHECK(get32(a.self) == 0u && get32(a.self + 0x20) == 0u);
            GA2T_CHECK(get32(a.list[0] + 8) == a.list[1]); // the list is untouched
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63ReleaseNode);
}
GA2_END_DISC_NS
