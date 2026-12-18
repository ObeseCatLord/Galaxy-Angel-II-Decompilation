// Art-free tests of the wave t103 native C00092 (src/common/w_t103_common2.cpp): moving the node of an RA handle to the head of
// another list. The expected memory image is built from a list model (vectors of node numbers, head first) and serialised with
// the listing's field layout: node next +0, previous +4, owner +0xc; list header first +0x10, last +0x14, count +0x18.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "test_support.h"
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
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kLists = 0x00820000u, kNodes = 0x00821000u;
        constexpr uint32_t kNodeCount = 5u;
        uint32_t listAddr(uint32_t k) { return kLists + 0x100u * k; }
        uint32_t nodeAddr(uint32_t k) { return kNodes + 0x100u * k; }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }

        struct Model
        {
            std::vector<uint32_t> lists[2];
            uint32_t owner[kNodeCount];
        };
        void serialise(const Model &m)
        {
            for (uint32_t l = 0; l < 2; ++l)
            {
                const auto &v = m.lists[l];
                W32(listAddr(l) + 0x10, v.empty() ? 0u : nodeAddr(v.front()));
                W32(listAddr(l) + 0x14, v.empty() ? 0u : nodeAddr(v.back()));
                W32(listAddr(l) + 0x18, static_cast<uint32_t>(v.size()));
                for (size_t i = 0; i < v.size(); ++i)
                {
                    W32(nodeAddr(v[i]) + 0, i + 1 < v.size() ? nodeAddr(v[i + 1]) : 0u);
                    W32(nodeAddr(v[i]) + 4, i > 0 ? nodeAddr(v[i - 1]) : 0u);
                }
            }
            for (uint32_t k = 0; k < kNodeCount; ++k)
            {
                W32(nodeAddr(k) + 0xC, m.owner[k] == 2u ? 0u : listAddr(m.owner[k]));
                if (m.owner[k] == 2u)
                {
                    W32(nodeAddr(k) + 0, 0u);
                    W32(nodeAddr(k) + 4, 0u);
                }
            }
        }
        void buildTable()
        {
            W32(kTable + 4, kSlots);
            W32(kTable + 8, kSlots + 4u * (kNodeCount + 1u));
            W32(kTable + 0x14, kGens);
            for (uint32_t k = 0; k < kNodeCount + 1u; ++k)
            {
                W32(kSlots + 4u * k, k < kNodeCount ? nodeAddr(k) : 0u); // slot kNodeCount holds no node
                W32(kGens + 4u * k, 0x10u + k);
            }
            W32(kData_Word_2b64c0_t103, kTable);
        }
        void fillers()
        {
            for (uint32_t k = 0; k < kNodeCount; ++k)
                for (uint32_t o = 0x10; o < 0x80; o += 4)
                    W32(nodeAddr(k) + o, 0xABC00000u + k * 0x100u + o);
            for (uint32_t l = 0; l < 2; ++l)
                for (uint32_t o = 0x20; o < 0x80; o += 4)
                    W32(listAddr(l) + o, 0xDEF00000u + l * 0x100u + o);
        }
    } // namespace

    int runW103MoveHandleNode()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0xC00092u);
        for (unsigned round = 0; round < 1500; ++round)
        {
            env.reseed();
            buildTable();
            Model m{};
            // each node: owner list 0 / 1 or none (2); owned nodes are placed in random order
            std::vector<uint32_t> perm(kNodeCount);
            for (uint32_t k = 0; k < kNodeCount; ++k)
                perm[k] = k;
            for (uint32_t i = kNodeCount; i > 1; --i)
                std::swap(perm[i - 1], perm[rng.below(i)]);
            for (const uint32_t k : perm)
            {
                m.owner[k] = rng.below(3);
                if (m.owner[k] < 2u)
                    m.lists[m.owner[k]].push_back(k);
            }
            fillers();
            serialise(m);
            const uint32_t target = rng.below(2);
            const uint32_t pick = rng.below(kNodeCount + 3u);
            uint32_t handle;
            uint32_t node = kNodeCount; // none
            if (pick < kNodeCount)
            {
                handle = handleOf(pick);
                node = pick;
            }
            else if (pick == kNodeCount)
                handle = handleOf(kNodeCount); // the slot holds no node
            else if (pick == kNodeCount + 1)
                handle = handleOf(0) ^ 0x10000u; // wrong generation
            else
                handle = 0u;
            uint32_t expected = 0u;
            Model e = m;
            if (node < kNodeCount)
            {
                expected = 1u;
                if (m.owner[node] != target)
                {
                    if (m.owner[node] < 2u)
                    {
                        auto &v = e.lists[m.owner[node]];
                        v.erase(std::find(v.begin(), v.end(), node));
                    }
                    e.lists[target].insert(e.lists[target].begin(), node);
                    e.owner[node] = target;
                }
            }
            // the model's image: the same region with the expected lists serialised over a copy of the original filler
            const auto start = snap(kLists, 0x2000);
            serialise(e);
            const auto want = snap(kLists, 0x2000);
            std::memcpy(mem(kLists), start.data(), start.size());
            const auto tableBefore = snap(kTable, 0x2000);
            const uint32_t result = Common_MoveHandleNodeToList_C00092(gptr<void>(listAddr(target)), handle);
            GA2T_CHECK(result == expected);
            GA2T_CHECK(snap(kLists, 0x2000) == want);
            GA2T_CHECK(snap(kTable, 0x2000) == tableBefore);
            GA2T_CHECK(R32(kData_Word_2b64c0_t103) == kTable);
        }
        // an empty table word: the table is made from the default heap (C00059(0x144c), C00077); the handle resolves to nothing: 0
        for (const uint32_t handle : {0u, 0x00100000u, 0xFFFFFFFFu})
        {
            env.reseed();
            W32(listAddr(0) + 0x10, 0x1234u);
            const uint32_t result = Common_MoveHandleNodeToList_C00092(gptr<void>(listAddr(0)), handle);
            GA2T_CHECK(result == 0u);
            const uint32_t block = R32(kData_Word_2b64c0_t103);
            const auto heap = t57env::heapImage57();
            const auto image = snap(block, 0x144C);
            GA2T_CHECK(block != 0u && R32(listAddr(0) + 0x10) == 0x1234u);
            env.reseed();
            const gptr<void> modelBlock = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(modelBlock);
            W32(kData_Word_2b64c0_t103, modelBlock.addr); // the word sits inside the heap image window
            GA2T_CHECK(modelBlock.addr == block);
            GA2T_CHECK(t57env::heapImage57() == heap);
            GA2T_CHECK(snap(block, 0x144C) == image);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103MoveHandleNode);
} // namespace tests
GA2_END_DISC_NS
