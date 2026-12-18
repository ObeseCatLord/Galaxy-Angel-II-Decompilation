// Art-free tests of the wave t103 natives (compiled once per disc), second group: the frame buffer user C03959, the float pair
// setter C03712 (src/game/w_t103_handle2.cpp) and the tree walk C00129 (src/common/w_t103_common.cpp). Expected values come
// from the dossier listings (the effect of each callee is written out directly); callees that are native run for real.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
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
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kNodes = 0x00813000u,
                           kObjs = 0x00814000u, kTree = 0x00820000u;
        constexpr uint32_t kSlotCount = 4u;
        uint32_t node(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        void buildTable()
        {
            W32(kTable + 4, kSlots);
            W32(kTable + 8, kSlots + 4u * kSlotCount);
            W32(kTable + 0x14, kGens);
            for (uint32_t k = 0; k < kSlotCount; ++k)
            {
                W32(kSlots + 4u * k, node(k));
                W32(kGens + 4u * k, 0x10u + k);
            }
            W32(kData_Word_2b64c0_t103, kTable);
        }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C03959
    int runW103IndexedBitsAndVisible()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        const uint32_t indices[5] = {3u, 7u, 0u, 9u, 3u};
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Tbl_2e5d50_t103 == 0x2E0000u + 0x5D50u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Tbl_2e5d50_t103 == 0x300000u + 0x3498u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Tbl_2e5d50_t103 == 0x2E0000u + 0x79F0u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Tbl_2e5d50_t103 == 0x310000u + 0x1CD8u);
#else
        GA2T_CHECK(kData_Tbl_2e5d50_t103 == 0x300000u + 0x4918u);
#endif
        const uint64_t flags[] = {0ull, 1ull, 0x100000000ull, 0xFFFFFFFF00000000ull, 0x80000000ull, 0xFFFFFFFFFFFFFFFFull};
        for (const bool existing : {true, false})
            for (const uint64_t flag : flags)
            {
                env.reseed();
                for (uint32_t i = 0; i < 5; ++i)
                    W32(kData_Tbl_2e5d50_t103 + 4u * i, indices[i]);
                uint32_t modelBlock = kTable;
                if (existing)
                    buildTable();
                // the objects (kind 0 / 1, flag words with bit 29 and bit 0 variations) and the self fields
                W32(kObjs + 8, 0u);
                W32(kObjs + 0x10, 0x12345678u);
                W32(kObjs + 0x100 + 8, 1u);
                W32(kObjs + 0x100 + 0x10, 0xFFFFFFFEu);
                W32(kSelf + 8, 0x00700000u);
                W32(kSelf + 0x6C, kObjs);
                W32(kSelf + 0x70, kObjs + 0x100);
                if (!existing)
                {
                    // the block the lazy creation will take: the same heap state gives the same block
                    env.reseed();
                    for (uint32_t i = 0; i < 5; ++i)
                        W32(kData_Tbl_2e5d50_t103 + 4u * i, indices[i]);
                    W32(kObjs + 8, 0u);
                    W32(kObjs + 0x10, 0x12345678u);
                    W32(kObjs + 0x100 + 8, 1u);
                    W32(kObjs + 0x100 + 0x10, 0xFFFFFFFEu);
                    W32(kSelf + 8, 0x00700000u);
                    W32(kSelf + 0x6C, kObjs);
                    W32(kSelf + 0x70, kObjs + 0x100);
                    const gptr<void> block = C00059(0x144Cu);
                    Common_InitRaHandleTables_C00077(block);
                    modelBlock = block.addr;
                    env.reseed();
                    for (uint32_t i = 0; i < 5; ++i)
                        W32(kData_Tbl_2e5d50_t103 + 4u * i, indices[i]);
                    W32(kObjs + 8, 0u);
                    W32(kObjs + 0x10, 0x12345678u);
                    W32(kObjs + 0x100 + 8, 1u);
                    W32(kObjs + 0x100 + 0x10, 0xFFFFFFFEu);
                    W32(kSelf + 8, 0x00700000u);
                    W32(kSelf + 0x6C, kObjs);
                    W32(kSelf + 0x70, kObjs + 0x100);
                }
                const auto selfBefore = snap(kSelf, 0x100);
                if (existing)
                    for (uint32_t i = 0; i < 5; ++i)
                        W32(kTable + 0xC30u + 4u * indices[i], 0xA5A5A5A4u ^ (i == 2 ? 1u : 0u)); // some words with bit 0 set, some clear
                Game_SetRaHandleIndexedBitsAndVisible_C03959(gptr<void>(kSelf), flag);
                const uint32_t table = R32(kData_Word_2b64c0_t103);
                GA2T_CHECK(table != 0u);
                if (!existing)
                    GA2T_CHECK(table == modelBlock);
                // SetBit0OfIndexedWords: bit 0 of the word at table + 0xc30 + 4 * index set when the flag register is not 0, else cleared
                for (uint32_t i = 0; i < 5; ++i)
                {
                    const uint32_t w = R32(table + 0xC30u + 4u * indices[i]);
                    GA2T_CHECK((w & 1u) == (flag != 0 ? 1u : 0u));
                }
                if (existing)
                {
                    // untouched neighbours; index 3 / 7 / 0 / 9 words changed only in bit 0 (index 2 had bit 0 set before)
                    GA2T_CHECK(R32(table + 0xC30u + 4u * 3u) == (flag != 0 ? 0xA5A5A5A5u : 0xA5A5A5A4u));
                    GA2T_CHECK(R32(table + 0xC30u + 4u * 0u) == (flag != 0 ? 0xA5A5A5A5u : 0xA5A5A5A4u));
                    GA2T_CHECK(R32(table + 0xC30u + 4u * 4u) == 0u);
                }
                // Cg_SetVisible(word +8, obj, flag == 0): the third argument is 1 for flag == 0: bit 29 set then, cleared otherwise
                GA2T_CHECK(R32(kObjs + 0x10) == (flag == 0 ? (0x12345678u | 0x20000000u) : (0x12345678u & 0xDFFFFFFFu)));
                GA2T_CHECK(R32(kObjs + 0x100 + 0x10) == (flag == 0 ? 0xFFFFFFFEu : 0xDFFFFFFEu));
                GA2T_CHECK(snap(kSelf, 0x100) == selfBefore);
            }
        // a null object in the second slot is skipped by Cg_SetVisible, the first one still handled
        env.reseed();
        for (uint32_t i = 0; i < 5; ++i)
            W32(kData_Tbl_2e5d50_t103 + 4u * i, indices[i]);
        buildTable();
        W32(kObjs + 0x10, 0u);
        W32(kSelf + 0x6C, 0u);
        W32(kSelf + 0x70, kObjs);
        Game_SetRaHandleIndexedBitsAndVisible_C03959(gptr<void>(kSelf), 0u);
        GA2T_CHECK(R32(kObjs + 0x10) == 0x20000000u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103IndexedBitsAndVisible);

    // ------------------------------------------------------------------------------------------------ C03712
    int runW103HandleNodePairs()
    {
        const int before = counters().failures;
        t57env::Env57 env;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffX = 0x64u, kOffY = 0x68u, kOtherA = 0x60u, kOtherB = 0x6Cu;
        constexpr uint32_t kPerGroup = 6u;
#else
        constexpr uint32_t kOffX = 0x60u, kOffY = 0x64u, kOtherA = 0x68u, kOtherB = 0x5Cu;
        constexpr uint32_t kPerGroup =
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            4u;
#else
            3u;
#endif
#endif
        const uint32_t xs[] = {fb(1.5f), fb(-0.0f), fb(123456.75f), 0x7FC00001u};
        const uint32_t ys[] = {fb(-2.25f), fb(0.0f), fb(1e-30f), 0xFF800000u};
        for (const bool existing : {true, false})
            for (uint32_t c = 0; c < 4; ++c)
            {
                env.reseed();
                if (existing)
                    buildTable();
                // an unresolved node is address 0, whose +0x88 / +0x8c words are slot pointers of the second callee on some discs
                // (4 or 6 pairs per group): there the floats are bit patterns of addresses inside the arena
                const uint32_t xv = existing ? xs[c] : 0x00880000u + 0x100u * c, yv = existing ? ys[c] : 0x00881000u + 0x100u * c;
                W32(kSelf + kOffX, xv);
                W32(kSelf + kOffY, yv);
                W32(kSelf + kOtherA, 0x11111111u);
                W32(kSelf + kOtherB, 0x22222222u);
                W32(kSelf + 0x14, handleOf(0));
                W32(kSelf + 0x18, handleOf(1));
                // node(1): the pairs at +0x50 (group 0, pair 0) and the first pair of group 1 point at objects, the last pair of group 0 as well
                const uint32_t o0 = kObjs, o1 = kObjs + 0x100, o2 = kObjs + 0x200;
                W32(node(1) + 0x50u, o0);
                W32(node(1) + 0x50u + kPerGroup * 8u, o1);
                W32(node(1) + 0x50u + (kPerGroup - 1u) * 8u, o2);
                const auto selfBefore = snap(kSelf, 0x100);
                const auto node0Before = snap(node(0), 0x100);
                Game_SetRaHandleNodePairs_C03712(gptr<void>(kSelf));
                GA2T_CHECK(snap(kSelf, 0x100) == selfBefore);
                GA2T_CHECK(R32(kData_Word_2b64c0_t103) != 0u);
                if (existing)
                {
                    // Game_SetCgPairAndStep on node(0): the pair at +0x88 / +0x8c, nothing else (no entries at +0x50 / +0x54)
                    GA2T_CHECK(R32(node(0) + 0x88) == xs[c]);
                    GA2T_CHECK(R32(node(0) + 0x8C) == ys[c]);
                    auto expected = node0Before;
                    std::memcpy(expected.data() + 0x88, &xs[c], 4);
                    std::memcpy(expected.data() + 0x8C, &ys[c], 4);
                    GA2T_CHECK(snap(node(0), 0x100) == expected);
                }
                else
                {
                    // a fresh table resolves nothing: both calls run on the object at address 0
                    GA2T_CHECK(R32(0x88) == xv);
                    GA2T_CHECK(R32(0x8C) == yv);
                    GA2T_CHECK(R32(o0 + 0x24) == 0u && R32(o1 + 0x24) == 0u);
                }
                if (existing)
                {
                    // Game_SetSlotObjectFloatPair on node(1): +0x24 = x, +0x28 = y of the objects of the non-skipped pairs
                    GA2T_CHECK(R32(o0 + 0x24) == xs[c] && R32(o0 + 0x28) == ys[c]);
                    GA2T_CHECK(R32(o1 + 0x24) == xs[c] && R32(o1 + 0x28) == ys[c]);
#if GA2_DISC_IS(EIGOU_1)
                    GA2T_CHECK(R32(o2 + 0x24) == 0u && R32(o2 + 0x28) == 0u); // eigou-1 skips the last pair of each group
#else
                    GA2T_CHECK(R32(o2 + 0x24) == xs[c] && R32(o2 + 0x28) == ys[c]);
#endif
                }
            }
        // unresolved first handle with a table that exists: the pair lands on address 0
        env.reseed();
        buildTable();
        W32(kSelf + kOffX, 0x00882000u);
        W32(kSelf + kOffY, 0x00883000u);
        W32(kSelf + 0x14, 0u);
        W32(kSelf + 0x18, 0u);
        Game_SetRaHandleNodePairs_C03712(gptr<void>(kSelf));
        GA2T_CHECK(R32(0x88) == 0x00882000u && R32(0x8C) == 0x00883000u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103HandleNodePairs);

    // ------------------------------------------------------------------------------------------------ C00129
    // The walk's visible effects are the lazy table (created once, on the first node) and the absence of any other write; its
    // path through the tree is checked by termination on every shape (the original ends at the header exactly as the in-order
    // successor does) and by planting a table whose slot array the walk would run over if it left the tree early or late.
    int runW103TreeWalk()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0xC00129u);
        for (unsigned round = 0; round < 300; ++round)
        {
            env.reseed();
            const unsigned count = rng.below(12);
            // a binary search tree over `count` keys 0 .. count-1 built by random insertion (parent +4, left +8, right +0xc, key +0x10)
            const uint32_t header = kTree;
            auto nodeAddr = [&](unsigned k) { return kTree + 0x40u * (k + 1u); };
            std::vector<int> left(count, -1), right(count, -1), parent(count, -1);
            std::vector<unsigned> order(count);
            for (unsigned i = 0; i < count; ++i)
                order[i] = i;
            for (unsigned i = count; i > 1; --i)
                std::swap(order[i - 1], order[rng.below(i)]);
            int root = -1;
            for (unsigned i = 0; i < count; ++i)
            {
                const int k = static_cast<int>(order[i]);
                if (root < 0)
                {
                    root = k;
                    continue;
                }
                int cur = root;
                for (;;)
                {
                    int &next = k < cur ? left[static_cast<unsigned>(cur)] : right[static_cast<unsigned>(cur)];
                    if (next < 0)
                    {
                        next = k;
                        parent[static_cast<unsigned>(k)] = cur;
                        break;
                    }
                    cur = next;
                }
            }
            int leftmost = root, rightmost = root;
            while (leftmost >= 0 && left[static_cast<unsigned>(leftmost)] >= 0)
                leftmost = left[static_cast<unsigned>(leftmost)];
            while (rightmost >= 0 && right[static_cast<unsigned>(rightmost)] >= 0)
                rightmost = right[static_cast<unsigned>(rightmost)];
            auto addrOf = [&](int k) { return k < 0 ? 0u : nodeAddr(static_cast<unsigned>(k)); };
            W32(header + 4, root < 0 ? 0u : addrOf(root)); // header: parent = root, left = leftmost, right = rightmost (empty: itself)
            W32(header + 8, root < 0 ? header : addrOf(leftmost));
            W32(header + 0xC, root < 0 ? header : addrOf(rightmost));
            for (unsigned k = 0; k < count; ++k)
            {
                const uint32_t a = nodeAddr(k);
                W32(a + 4, parent[k] < 0 ? header : addrOf(parent[k]));
                W32(a + 8, addrOf(left[k]));
                W32(a + 0xC, addrOf(right[k]));
                W32(a + 0x10, rng.next());
            }
            // self holds the header at +4
            W32(kSelf + 4, header);
            const bool existing = (round & 1u) != 0;
            if (existing)
                buildTable();
            const auto treeBefore = snap(kTree, 0x40u * (count + 2u));
            const auto tableBefore = snap(kTable, 0x2000);
            Common_WalkTreeHandleValues_C00129(gptr<void>(kSelf));
            GA2T_CHECK(snap(kTree, 0x40u * (count + 2u)) == treeBefore);
            GA2T_CHECK(snap(kTable, 0x2000) == tableBefore);
            GA2T_CHECK(R32(kSelf + 4) == header);
            if (count == 0)
                GA2T_CHECK(existing || R32(kData_Word_2b64c0_t103) == 0u); // nothing to walk: no table is made
            else if (existing)
                GA2T_CHECK(R32(kData_Word_2b64c0_t103) == kTable);
            else
            {
                // created on the first node: the block C00059 / C00077 make on the same heap
                const uint32_t block = R32(kData_Word_2b64c0_t103);
                const auto nativeHeap = t57env::heapImage57();
                const auto nativeBlock = snap(block, 0x144C);
                env.reseed();
                const gptr<void> modelBlock = C00059(0x144Cu);
                Common_InitRaHandleTables_C00077(modelBlock);
                W32(kData_Word_2b64c0_t103, modelBlock.addr); // the word sits inside the heap image window
                GA2T_CHECK(modelBlock.addr == block);
                GA2T_CHECK(t57env::heapImage57() == nativeHeap);
                GA2T_CHECK(snap(block, 0x144C) == nativeBlock);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103TreeWalk);
} // namespace tests
GA2_END_DISC_NS
