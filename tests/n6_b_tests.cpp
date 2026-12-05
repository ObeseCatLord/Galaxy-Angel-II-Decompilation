// Art-free tests of the N6 group B natives (compiled once per disc): small accessors against hand-built objects, the
// vector/bit-test chain, the list helpers against a vector model, the named-table readers, the VU0 matrix builder against a
// scalar model, memchr/memcmp against std::memchr/std::memcmp, the entry scans, and the sprite packet builder against a model
// written from the packet layout (the strips of 64 pixel columns). The real check against the original code is the lockstep
// harness (L1).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kHeap = 0x00900000u;
        constexpr uint32_t kOut = 0x00a00000u;
        constexpr uint32_t kStack = 0x01f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint32_t v) { const uint16_t x = static_cast<uint16_t>(v); std::memcpy(mem(a), &x, 2); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint32_t v) { *mem(a) = static_cast<uint8_t>(v); }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        void setupStack()
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }

        // ---------------------------------------------------------------------------------------- common accessors

        void testCommonAccessors()
        {
            installArena();
            setupStack();
            W32(kObj, 0xdeadbeefu);
            W32(kObj + 4, 0xdeadbeefu);
            Common_SetVtblCAmtAt4(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj) == 0u && R32(kObj + 4) == kData_Vtbl_CAmt);

            for (uint32_t w = 0; w < 16; ++w)
            {
                W32(kObj + 0x3c, w | 0xa0u);
                GA2T_CHECK(Common_TestFlagBits3C(gptr<void>(kObj)) == (((w & 4u) != 0 || (w & 2u) != 0) ? 1u : 0u));
            }

            W32(kObj + 0x48, kHeap);
            Common_SetWordInArray48(gptr<void>(kObj), 3, 0x11223344u);
            GA2T_CHECK(R32(kHeap + 12) == 0x11223344u);
            Common_SetWordInArray48(gptr<void>(kObj), 0, 0x55u);
            GA2T_CHECK(R32(kHeap) == 0x55u);
            Common_SetWordInArray48(gptr<void>(kObj), -2, 0x66u);
            GA2T_CHECK(R32(kHeap - 8) == 0x66u);

            W32(kObj, 0);
            GA2T_CHECK(Common_GetWord18OfWord0(gptr<void>(kObj)) == 0u);
            W32(kObj, kHeap + 0x100);
            W32(kHeap + 0x118, 0x99aabbccu);
            GA2T_CHECK(Common_GetWord18OfWord0(gptr<void>(kObj)) == 0x99aabbccu);

            for (uint32_t f = 0; f < 8; ++f)
            {
                W32(kObj + 0x90, f | 0x10u);
                const uint32_t want = (f & 1u) ? 2u : ((f & 4u) ? 3u : 1u);
                GA2T_CHECK(Common_GetNodeState90(gptr<void>(kObj)) == want);
            }

            // bounded indexed pointer: word +0x34 plus idx for 0 <= idx < unsigned word +0x38
            W32(kObj + 0x34, 0x1000u);
            W32(kObj + 0x38, 10u);
            GA2T_CHECK(Common_GetIndexedPtrBounded(gptr<void>(kObj), 0) == 0x1000u);
            GA2T_CHECK(Common_GetIndexedPtrBounded(gptr<void>(kObj), 9) == 0x1009u);
            GA2T_CHECK(Common_GetIndexedPtrBounded(gptr<void>(kObj), 10) == 0u);
            GA2T_CHECK(Common_GetIndexedPtrBounded(gptr<void>(kObj), -1) == 0u);
            W32(kObj + 0x38, 0xffffffffu);
            GA2T_CHECK(Common_GetIndexedPtrBounded(gptr<void>(kObj), 0x7fffffff) == 0x1000u + 0x7fffffffu);
            W32(kObj + 0x38, 10u);
            // through the object the word +0x1c holds, at its +0x24
            W32(kHeap + 0x200 + 0x24, kObj);
            const uint32_t outer = kObj + 0x100;
            W32(outer + 0x1c, 0);
            GA2T_CHECK(Common_GetIndexedPtrOfWord1C(gptr<void>(outer), 3) == 0u);
            W32(outer + 0x1c, kHeap + 0x200);
            GA2T_CHECK(Common_GetIndexedPtrOfWord1C(gptr<void>(outer), 3) == 0x1003u);
            GA2T_CHECK(Common_GetIndexedPtrOfWord1C(gptr<void>(outer), 10) == 0u);
        }

        // ---------------------------------------------------------------------------------------- the vector of 284 byte elements

        void testElemVector()
        {
            installArena();
            setupStack();
            const uint32_t vec = kObj, begin = kHeap;
            W32(kData_ElemVecPtr_2b694c, vec);
            for (uint32_t n : {0u, 1u, 2u, 7u, 300u})
            {
                W32(vec + 4, begin);
                W32(vec + 8, begin + n * 284u);
                for (int32_t idx : {-5, -1, 0, 1, 2, 6, 7, 8, 299, 300, 301, 100000, 0x7fffffff})
                {
                    const uint32_t want = (idx >= 0 && static_cast<uint32_t>(idx) < n) ? begin + static_cast<uint32_t>(idx) * 284u : 0u;
                    GA2T_CHECK(Common_GetElem284(gptr<void>(vec), idx).addr == want);
                }
            }
            // bit tests: element 2 has count 70 and a bit array at kOut
            const uint32_t n = 5;
            W32(vec + 4, begin);
            W32(vec + 8, begin + n * 284u);
            const uint32_t elem2 = begin + 2 * 284u;
            W32(elem2 + 0xc, 70u);
            W32(elem2 + 0x14, kOut);
            W32(kOut, 0x00000005u);
            W32(kOut + 4, 0x80000001u);
            W32(kOut + 8, 0x00000040u);
            for (int32_t bit = -3; bit < 80; ++bit)
            {
                bool want = false;
                if (bit >= 0 && bit < 70)
                {
                    const uint32_t word = R32(kOut + static_cast<uint32_t>(bit >> 5) * 4u);
                    want = ((word >> (bit & 31)) & 1u) != 0;
                }
                GA2T_CHECK(Common_TestBitSet(gptr<void>(elem2), bit) == (want ? 1u : 0u));
                // packed: element 2, bit
                const int32_t packed = (2 << 16) | (bit & 0xffff);
                if (bit >= 0)
                    GA2T_CHECK(Common_TestFlagByPackedIndex(packed) == (want ? 1u : 0u));
            }
            GA2T_CHECK(Common_TestFlagByPackedIndex(-1) == 0u);
            GA2T_CHECK(Common_TestFlagByPackedIndex(static_cast<int32_t>(0xffff0001u)) == 0u); // index -1: no element, count 0
            GA2T_CHECK(Common_TestFlagByPackedIndex((9 << 16) | 0) == 0u);                        // index past the end
            // CScreamSoundServiceMngImp slot 4: the word +4 of the element
            W32(elem2 + 4, 0x31415926u);
            GA2T_CHECK(CScreamSoundServiceMngImp_GetEntryWord4(gptr<void>(kObj + 0x400), 2) == 0x31415926u);
            W32(begin + 4, 0x2718u);
            GA2T_CHECK(CScreamSoundServiceMngImp_GetEntryWord4(gptr<void>(0u), 0) == 0x2718u);
        }

        // ---------------------------------------------------------------------------------------- lists

        // links the nodes (addresses) into a circular list headed at head (next +0, prev +4)
        void linkList(uint32_t head, const std::vector<uint32_t> &nodes)
        {
            uint32_t prev = head;
            for (uint32_t n : nodes)
            {
                W32(prev, n);
                W32(n + 4, prev);
                prev = n;
            }
            W32(prev, head);
            W32(head + 4, prev);
        }
        // the nodes in order; checks the previous links too (ok = false when they are inconsistent)
        std::vector<uint32_t> walkList(uint32_t head, bool &ok)
        {
            std::vector<uint32_t> out;
            ok = true;
            uint32_t prev = head;
            uint32_t n = R32(head);
            int guard = 0;
            while (n != head && guard++ < 100)
            {
                if (R32(n + 4) != prev)
                    ok = false;
                out.push_back(n);
                prev = n;
                n = R32(n);
            }
            if (R32(head + 4) != prev)
                ok = false;
            return out;
        }

        void testListedNodes()
        {
            installArena();
            setupStack();
            // Common_AllListedNodesStateOne: nodes are 0x88 below their links in the list headed at +0x78
            const uint32_t self = kObj;
            const uint32_t head = self + 0x78;
            const uint32_t nodeBase = kHeap;
            auto nodeAt = [&](int i) { return nodeBase + static_cast<uint32_t>(i) * 0x200u; };
            // empty list
            W32(head, head);
            W32(head + 4, head);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 5) == 1u);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), -1) == 1u);
            std::vector<uint32_t> links;
            for (int i = 0; i < 4; ++i)
                links.push_back(nodeAt(i) + 0x88);
            linkList(head, links);
            const uint32_t keys[4] = {7, 8, 7, 9};
            const uint32_t flags[4] = {0, 0, 0, 0};
            for (int i = 0; i < 4; ++i)
            {
                W32(nodeAt(i) + 0x94, keys[i]);
                W32(nodeAt(i) + 0x90, flags[i]);
            }
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 7) == 1u);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), -1) == 1u);
            W32(nodeAt(2) + 0x90, 1u);                                                  // state 2 on a key 7 node
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 7) == 0u);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 8) == 1u);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 9) == 1u);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 5) == 1u);       // no such key
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), -1) == 0u);
            W32(nodeAt(2) + 0x90, 0u);
            W32(nodeAt(3) + 0x90, 4u);                                                  // state 3
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 9) == 0u);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), 7) == 1u);
            GA2T_CHECK(Common_AllListedNodesStateOne(gptr<void>(self), -1) == 0u);
        }

        // the order of the nodes after moving `node` to key k in a sorted list: after every other node whose key is not above k
        std::vector<uint32_t> modelMove(std::vector<uint32_t> order, uint32_t node, uint32_t k, const std::vector<std::pair<uint32_t, uint32_t>> &keys)
        {
            auto keyOf = [&](uint32_t n) { for (auto &p : keys) if (p.first == n) return p.second; return 0u; };
            order.erase(std::find(order.begin(), order.end(), node));
            size_t pos = 0;
            while (pos < order.size() && keyOf(order[pos]) <= k)
                ++pos;
            order.insert(order.begin() + static_cast<long>(pos), node);
            return order;
        }

        void testSortedLists()
        {
            installArena();
            setupStack();
            Rng rng(77);
            const uint32_t head = kObj;
            for (int round = 0; round < 400; ++round)
            {
                const int n = 1 + static_cast<int>(rng.below(6));
                std::vector<uint32_t> keyv(static_cast<size_t>(n));
                for (auto &k : keyv)
                    k = rng.below(6);
                std::sort(keyv.begin(), keyv.end());
                std::vector<uint32_t> order;
                std::vector<std::pair<uint32_t, uint32_t>> keys;
                for (int i = 0; i < n; ++i)
                {
                    const uint32_t a = kHeap + static_cast<uint32_t>(i) * 0x100u;
                    order.push_back(a);
                    W32(a + 0xc, keyv[static_cast<size_t>(i)]);
                    keys.push_back({a, keyv[static_cast<size_t>(i)]});
                }
                linkList(head, order);
                const uint32_t node = order[rng.below(static_cast<uint32_t>(n))];
                const uint32_t k = rng.below(7);
                const uint32_t oldKey = R32(node + 0xc);
                const uint32_t a3 = rng.below(2) ? 0u : 0x123u;
                if (round & 1)
                {
                    GA2T_CHECK(Common_ReinsertSortedNodeIfAny(gptr<void>(head), gptr<void>(node), k, a3) == 1u);
                }
                else
                {
                    Common_ReinsertSortedNode(gptr<void>(head), gptr<void>(node), k, a3);
                }
                bool ok;
                const std::vector<uint32_t> got = walkList(head, ok);
                GA2T_CHECK(ok);
                if (k == oldKey && a3 == 0u)
                {
                    GA2T_CHECK(got == order);
                    GA2T_CHECK(R32(node + 0xc) == oldKey);
                }
                else
                {
                    GA2T_CHECK(got == modelMove(order, node, k, keys));
                    GA2T_CHECK(R32(node + 0xc) == k);
                }
            }
            // the null node: no effect, result 0
            W32(head, head);
            W32(head + 4, head);
            GA2T_CHECK(Common_ReinsertSortedNodeIfAny(gptr<void>(head), gptr<void>(0u), 3u, 1u) == 0u);
            GA2T_CHECK(R32(head) == head && R32(head + 4) == head);
        }

        void testAllocSortedNode()
        {
            installArena();
            setupStack();
            const uint32_t pool = kData_FixedPool_2b6690;
            const uint32_t blockA = kHeap + 0x1000, blockB = kHeap + 0x2000;
            const uint32_t head = kObj;
            std::vector<uint32_t> order;
            // an existing list of three nodes with keys 2, 4, 4
            std::vector<std::pair<uint32_t, uint32_t>> keys;
            const uint32_t k0[3] = {2, 4, 4};
            for (int i = 0; i < 3; ++i)
            {
                const uint32_t a = kHeap + 0x4000 + static_cast<uint32_t>(i) * 0x100u;
                order.push_back(a);
                W32(a + 0xc, k0[i]);
                keys.push_back({a, k0[i]});
            }
            linkList(head, order);
            for (uint32_t i = 0; i < 0x80; ++i)
            {
                W32(blockA + i * 4, 0xccccccccu);
                W32(blockB + i * 4, 0xccccccccu);
            }
            W32(pool + 0xc, 2u);
            W32(pool + 0x10, blockA);
            W32(blockA, blockB);
            W32(blockB, 0u);
            // key 3 goes between the 2 and the 4s; flag 0
            gptr<void> n = Common_AllocSortedNode(gptr<void>(head), 0xaaaa0001u, 0xbbbb0002u, 0u, 3u);
            GA2T_CHECK(n.addr == blockA);
            GA2T_CHECK(R32(pool + 0xc) == 1u && R32(pool + 0x10) == blockB);
            bool ok;
            std::vector<uint32_t> got = walkList(head, ok);
            GA2T_CHECK(ok);
            keys.push_back({blockA, 3u});
            std::vector<uint32_t> want = {order[0], blockA, order[1], order[2]};
            GA2T_CHECK(got == want);
            GA2T_CHECK(R32(blockA + 8) == 3u && R32(blockA + 0x10) == 0x40000000u && R32(blockA + 0x38) == 0xffffffffu &&
                       R32(blockA + 0x34) == 0xffffffffu && RF(blockA + 0x5c) == 0.0f && RF(blockA + 0x64) == 1.0f &&
                       RF(blockA + 0x60) == 1.0f && R32(blockA + 0x78) == 0xaaaa0001u && R32(blockA + 0x7c) == 0xbbbb0002u &&
                       R32(blockA + 0xc) == 3u && R32(blockA + 0x14) == 0u && R8(blockA + 0x18) == 0u && R32(blockA + 0x28) == 0u &&
                       R32(blockA + 0x2c) == 0u && R32(blockA + 0x30) == 0u && R32(blockA + 0x68) == 0u && R32(blockA + 0x6c) == 0u);
            const uint32_t floatZero[] = {0x3c, 0x40, 0x44, 0x48, 0x4c, 0x50, 0x54, 0x58};
            for (uint32_t o : floatZero)
                GA2T_CHECK(R32(blockA + o) == 0u);
            // fields the function does not write keep their contents
            GA2T_CHECK(R32(blockA + 0x1c) == 0xccccccccu && R32(blockA + 0x20) == 0xccccccccu && R32(blockA + 0x24) == 0xccccccccu &&
                       R32(blockA + 0x70) == 0xccccccccu && R32(blockA + 0x74) == 0xccccccccu && R32(blockA + 0x80) == 0xccccccccu);
            // flag set, a key above all: appended; flag selects 0x60000000
            n = Common_AllocSortedNode(gptr<void>(head), 1u, 2u, 5u, 9u);
            GA2T_CHECK(n.addr == blockB && R32(blockB + 0x10) == 0x60000000u && R32(blockB + 0xc) == 9u);
            GA2T_CHECK(R32(pool + 0xc) == 0u && R32(pool + 0x10) == 0u);
            got = walkList(head, ok);
            GA2T_CHECK(ok);
            want = {order[0], blockA, order[1], order[2], blockB};
            GA2T_CHECK(got == want);
            // the pool is empty: 0 and the list is untouched
            GA2T_CHECK(Common_AllocSortedNode(gptr<void>(head), 1u, 2u, 0u, 1u).addr == 0u);
            got = walkList(head, ok);
            GA2T_CHECK(ok && got == want);
            // an empty list, a smaller key goes first
            const uint32_t head2 = kObj + 0x400;
            W32(head2, head2);
            W32(head2 + 4, head2);
            W32(pool + 0xc, 1u);
            W32(pool + 0x10, blockA);
            W32(blockA, 0u);
            n = Common_AllocSortedNode(gptr<void>(head2), 0u, 0u, 0u, 4u);
            GA2T_CHECK(n.addr == blockA);
            got = walkList(head2, ok);
            GA2T_CHECK(ok && got.size() == 1 && got[0] == blockA);
            // a key below the first node of a one-node list goes in front
            W32(pool + 0xc, 1u);
            W32(pool + 0x10, blockB);
            W32(blockB, 0u);
            n = Common_AllocSortedNode(gptr<void>(head2), 0u, 0u, 0u, 1u);
            got = walkList(head2, ok);
            GA2T_CHECK(ok && got.size() == 2 && got[0] == blockB && got[1] == blockA);
            // an equal key goes behind the existing ones
            W32(pool + 0xc, 1u);
            W32(pool + 0x10, kHeap + 0x3000);
            W32(kHeap + 0x3000, 0u);
            n = Common_AllocSortedNode(gptr<void>(head2), 0u, 0u, 0u, 4u);
            got = walkList(head2, ok);
            GA2T_CHECK(ok && got.size() == 3 && got[2] == kHeap + 0x3000 && got[1] == blockA);
        }

        // ---------------------------------------------------------------------------------------- named tables

        void testNamedTables()
        {
            installArena();
            setupStack();
            const uint32_t t = kData_NamedTables;
            // record 0: both words set; record 1: first word 0; record 2: word +0x24 zero; record 3 is a searchable record
            W32(t + 0 * 0x28, 1u);
            W32(t + 0 * 0x28 + 0x24, 1u);
            W32(t + 1 * 0x28, 0u);
            W32(t + 1 * 0x28 + 0x24, 1u);
            W32(t + 2 * 0x28, 1u);
            W32(t + 2 * 0x28 + 0x24, 0u);
            W32(t + 7 * 0x28, 0x77u);
            W32(t + 7 * 0x28 + 0x24, 0x88u);
            const uint32_t want[8] = {1, 0, 0, 0, 0, 0, 0, 1};
            for (uint32_t i = 0; i < 8; ++i)
                GA2T_CHECK(Common_NamedTableHasWord24(i) == want[i]);
            GA2T_CHECK(Common_NamedTableHasWord24(8) == 0u);
            GA2T_CHECK(Common_NamedTableHasWord24(0xffffffffu) == 0u);
            // the pointer form: a negative word is 1
            const uint32_t p = kObj;
            for (int32_t v : {-1, -100, 0, 1, 2, 7, 8, 9})
            {
                W32(p, static_cast<uint32_t>(v));
                const uint32_t w = v < 0 ? 1u : (v < 8 ? want[v] : 0u);
                GA2T_CHECK(Common_NamedTableHasWord24OfWord0(gptr<int32_t>(p)) == w);
            }

            // Common_GetNamedEntryInfo: record 3 searched by Common_FindNamedEntry
            const uint32_t rec = t + 3 * 0x28;
            const uint32_t header = kHeap, entries = kHeap + 0x100, base = kHeap + 0x1000;
            W32(header + 4, 3u);
            W32(rec + 4, header);
            W32(rec + 8, entries);
            W32(rec + 0xc, base);
            W32(rec + 0x24, 1u);
            const char *names[3] = {"aa", "bb", "cc"};
            const int32_t packed[3] = {0, 5, -3};
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t nm = kHeap + 0x400 + i * 8;
                for (uint32_t k = 0; k < 3; ++k)
                    W8(nm + k, static_cast<uint8_t>(names[i][k]));
                W32(entries + i * 0x10, nm);
                W32(entries + i * 0x10 + 4, 0x20u + i * 0x10u);
                W32(entries + i * 0x10 + 8, 0x100u + i);
                W32(entries + i * 0x10 + 0xc, static_cast<uint32_t>(packed[i]));
            }
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t nameBuf = kOut;
                for (uint32_t k = 0; k < 3; ++k)
                    W8(nameBuf + k, static_cast<uint8_t>(names[i][k]));
                const uint32_t out = kOut + 0x100;
                for (uint32_t k = 0; k < 4; ++k)
                    W32(out + k * 4, 0xeeeeeeeeu);
                GA2T_CHECK(Common_GetNamedEntryInfo(gptr<const char>(nameBuf), gptr<uint32_t>(out)) == 1u);
                GA2T_CHECK(R32(out) == (packed[i] > 0 ? 1u : 0u));
                GA2T_CHECK(R32(out + 4) == base + 0x20u + i * 0x10u);
                GA2T_CHECK(R32(out + 8) == 0x100u + i);
                GA2T_CHECK(R32(out + 12) == static_cast<uint32_t>(packed[i]));
            }
            {
                const uint32_t nameBuf = kOut;
                W8(nameBuf, 'z'); W8(nameBuf + 1, 'z'); W8(nameBuf + 2, 0);
                const uint32_t out = kOut + 0x100;
                for (uint32_t k = 0; k < 4; ++k)
                    W32(out + k * 4, 0xeeeeeeeeu);
                GA2T_CHECK(Common_GetNamedEntryInfo(gptr<const char>(nameBuf), gptr<uint32_t>(out)) == 0u);
                for (uint32_t k = 0; k < 4; ++k)
                    GA2T_CHECK(R32(out + k * 4) == 0xeeeeeeeeu);
            }
            // leave the table zero for the other tests
            for (uint32_t i = 0; i < 8 * 0x28; ++i)
                W8(t + i, 0);
        }

        // ---------------------------------------------------------------------------------------- fixed strings

        void testFixStringCopy()
        {
            installArena();
            setupStack();
            const uint32_t src = kHeap, dst = kHeap + 0x1000;
            const char *strs[3] = {"", "abc", "hello world"};
            for (uint32_t i = 0; i < 3; ++i)
            {
                for (uint32_t k = 0; k < 0x28; ++k)
                    W8(src + i * 0x28 + k, 0x10u + k);
                for (uint32_t k = 0; strs[i][k] != 0; ++k)
                    W8(src + i * 0x28 + k, static_cast<uint8_t>(strs[i][k]));
                W8(src + i * 0x28 + std::strlen(strs[i]), 0);
                W16(src + i * 0x28 + 0x20, static_cast<uint32_t>(std::strlen(strs[i])));
            }
            for (uint32_t k = 0; k < 0x28 * 3; ++k)
                W8(dst + k, 0xcc);
            const gptr<void> end = Common_FixString30_CopyElems(gptr<void>(src), gptr<void>(src + 3 * 0x28), gptr<void>(dst));
            GA2T_CHECK(end.addr == dst + 3 * 0x28);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t len = static_cast<uint32_t>(std::strlen(strs[i]));
                for (uint32_t k = 0; k <= len; ++k)
                    GA2T_CHECK(R8(dst + i * 0x28 + k) == R8(src + i * 0x28 + k));
                for (uint32_t k = len + 1; k < 0x20; ++k)
                    GA2T_CHECK(R8(dst + i * 0x28 + k) == 0xccu);
                GA2T_CHECK(R16(dst + i * 0x28 + 0x20) == len);
                GA2T_CHECK(R32(dst + i * 0x28 + 0x24) == kData_VtblFixString30);
            }
            // an empty range returns dst; a null destination copies nothing but still steps
            GA2T_CHECK(Common_FixString30_CopyElems(gptr<void>(src), gptr<void>(src), gptr<void>(dst)).addr == dst);
            GA2T_CHECK(Common_FixString30_CopyElems(gptr<void>(src), gptr<void>(src + 2 * 0x28), gptr<void>(0u)).addr == 2 * 0x28);
        }

        // ---------------------------------------------------------------------------------------- C00071 on VU0

        void testMatrixBuilder()
        {
            Rng rng(5);
            for (int round = 0; round < 6; ++round)
            {
                installArena();
                R5900Context &c = installContext();
                for (unsigned n = 0; n < 32; ++n)
                    c.vu0_vf[n] = _mm_set_ps(n * 10.0f + 3.5f, n * 10.0f + 2.5f, n * 10.0f + 1.5f, n * 10.0f + 0.5f);
                c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                c.vu0_acc = _mm_set_ps(-1.0f, -2.0f, -3.0f, -4.0f);
                const __m128 vf0 = c.vu0_vf[0];
                float m[4][4];
                auto rnd = [&]() { return static_cast<float>(static_cast<int>(rng.below(2001)) - 1000) / 64.0f; };
                for (auto &row : m)
                    for (float &v : row)
                        v = rnd();
                const uint32_t mAddr = kHeap, out = kOut;
                for (int i = 0; i < 4; ++i)
                    for (int j = 0; j < 4; ++j)
                        WF(mAddr + static_cast<uint32_t>(i * 16 + j * 4), m[i][j]);
                for (uint32_t i = 0; i < 0x60; i += 4)
                    W32(out + i, 0xdddddddd);
                float f12 = 0.5f + static_cast<float>(rng.below(300)) / 100.0f;
                float f13 = 0.25f + static_cast<float>(rng.below(300)) / 100.0f;
                float f14 = 1.0f + static_cast<float>(rng.below(300)) / 100.0f;
                float f15 = rnd();
                float f16 = rnd();
                if (round == 5)
                    f14 = 0.0f; // 0 / sqrt(..) = 0; (and f12 = f13 = 0 makes the root's operand 0 below)
                if (round == 4)
                {
                    f12 = 0.0f;
                    f13 = 0.0f;
                    f14 = 0.0f; // the root's operand is 0: the largest float with the sign of the dividend
                }
                Common_BuildSixRowsMulTransposed(gptr<float>(out), gptr<const float>(mAddr), f12, f13, f14, f15, f16);

                // the model
                auto rs = [](float a, float b) { return b == 0.0f ? std::copysign(3.402823466e+38f, a) : a / std::sqrt(std::fabs(b)); };
                const float h1 = f12 * 0.5f, h2 = f13 * 0.5f, s = f14 * f14;
                const float d1 = h1 * h1 + s, d2 = h2 * h2 + s;
                const float A = rs(f14, d1), B = rs(h1, d1), C = rs(f14, d2), D = rs(h2, d2);
                // the 24 floats of the block by word index (offset / 4); the zero words stay 0
                float w[24] = {};
                w[0] = -A;
                w[2] = -B;
                w[4] = A;
                w[6] = -B;
                w[9] = -C;
                w[10] = -D;
                w[13] = C;
                w[14] = -D;
                w[18] = 1.0f;
                w[19] = -f16;
                w[22] = -1.0f;
                w[23] = f15;
                float mulOut[6][4];
                for (int row = 0; row < 6; ++row)
                {
                    const float *p = &w[row * 4];
                    for (int k = 0; k < 4; ++k)
                    {
                        float acc = m[k][0] * p[0];
                        acc = acc + m[k][1] * p[1];
                        acc = acc + m[k][2] * p[2];
                        mulOut[row][k] = acc + m[k][3] * p[3];
                    }
                }
                for (int row = 0; row < 6; ++row)
                    for (int k = 0; k < 4; ++k)
                        GA2T_CHECK(R32(out + static_cast<uint32_t>(row * 16 + k * 4)) == bitsOf(mulOut[row][k]));
                // registers: vf4..vf7 are the columns of m, vf8 the last row before the product, vf9 the last product
                for (int j = 0; j < 4; ++j)
                {
                    uint32_t l[4];
                    std::memcpy(l, &c.vu0_vf[4 + j], 16);
                    for (int k = 0; k < 4; ++k)
                        GA2T_CHECK(l[k] == bitsOf(m[k][j]));
                }
                {
                    uint32_t l[4];
                    std::memcpy(l, &c.vu0_vf[8], 16);
                    for (int k = 0; k < 4; ++k)
                        GA2T_CHECK(l[k] == bitsOf(w[20 + k]));
                    std::memcpy(l, &c.vu0_vf[9], 16);
                    for (int k = 0; k < 4; ++k)
                        GA2T_CHECK(l[k] == bitsOf(mulOut[5][k]));
                    // ACC after the last vmaddaz: m[k][0]*p0 + m[k][1]*p1 + m[k][2]*p2
                    std::memcpy(l, &c.vu0_acc, 16);
                    for (int k = 0; k < 4; ++k)
                    {
                        float acc = m[k][0] * w[20];
                        acc = acc + m[k][1] * w[21];
                        acc = acc + m[k][2] * w[22];
                        GA2T_CHECK(l[k] == bitsOf(acc));
                    }
                }
                GA2T_CHECK(std::memcmp(&c.vu0_vf[0], &vf0, 16) == 0);
                GA2T_CHECK(c.vu0_vf[10][0] == 10.0f * 10.0f + 0.5f);
            }
        }

        // ---------------------------------------------------------------------------------------- C00450 and C00453

        void testViewScreen()
        {
            installArena();
            setupStack();
            // C00453
            const gptr<void> st = Axl_GetStateMember();
            const uint32_t words[] = {0u, 1u, 100u, 0x7fffffffu, 0x80000000u, 0x80000001u, 0xfffffff3u, 0xffffffffu, 0x01000001u};
            const float angles[] = {1.0f, 0.5f, -0.3f, 2.0f, 0.0f};
            for (uint32_t wv : words)
            {
                for (float ang : angles)
                {
                    W32(st.addr + 0x1c, wv);
                    W32(kObj + 0xbc, 0x12345678u);
                    Common_SetAngleA0AndScaleBC(gptr<void>(kObj), ang);
                    GA2T_CHECK(R32(kObj + 0xa0) == bitsOf(ang));
                    const float t = Libc_tanf(ang * 0.5f);
                    // (Libc_tanf reads its coefficient tables from guest memory, which the test arena leaves zero: no host comparison)
                    const float num = static_cast<float>(wv) * 0.5f;
                    const float want = ::ga2::fdivS(num, t);
                    GA2T_CHECK(R32(kObj + 0xbc) == bitsOf(want));
                }
            }

            // C00450: the pair (1856, 1856) and the 200 byte block built from the nine floats, in the original's order
            const float vals[9] = {1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f, 8.5f, 9.5f};
            const uint32_t offs[9] = {0xbc, 0xc0, 0xc4, 0xb4, 0xb8, 0xa4, 0xa8, 0xac, 0xb0};
            for (int i = 0; i < 9; ++i)
                WF(kObj + offs[i], vals[i]);
            uint32_t expect[0x300 / 4];
            for (uint32_t i = 0; i < 0x300; ++i)
                W8(kData_AxlTab + i, 0);
            for (uint32_t i = 0; i < 0x100; ++i)
                W8(kOut + i, 0);
            Axl_SetTablePair(1856.0f, 1856.0f);
            Axl_SetupViewScreenMatrices(gptr<void>(kOut), vals[0], vals[1], vals[2], vals[3], vals[4], vals[5], vals[6], vals[7], vals[8]);
            Axl_SetTableBlock(gptr<const void>(kOut));
            for (uint32_t i = 0; i < 0x300; i += 4)
                expect[i / 4] = R32(kData_AxlTab + i);
            GA2T_CHECK(expect[0x210 / 4] == bitsOf(1856.0f) && expect[0x214 / 4] == bitsOf(1856.0f));
            for (uint32_t i = 0; i < 0x300; ++i)
                W8(kData_AxlTab + i, 0);
            Common_SetViewScreenFromObject(gptr<void>(kObj));
            for (uint32_t i = 0; i < 0x300; i += 4)
                GA2T_CHECK(R32(kData_AxlTab + i) == expect[i / 4]);
            for (int i = 0; i < 9; ++i)
                GA2T_CHECK(RF(kObj + offs[i]) == vals[i]);
        }

        // ---------------------------------------------------------------------------------------- memchr, memcmp

        void testMem()
        {
            installArena();
            setupStack();
            Rng rng(9);
            const uint32_t base = kHeap;
            for (int round = 0; round < 600; ++round)
            {
                const uint32_t off = (round % 3 == 0) ? 0u : rng.below(40);
                const uint32_t n = rng.below(120);
                const uint32_t a = base + off;
                std::vector<uint8_t> buf(n + 1);
                for (auto &b : buf)
                    b = static_cast<uint8_t>(rng.below(round % 4 == 0 ? 3u : 256u));
                for (uint32_t i = 0; i <= n; ++i)
                    W8(a + i, buf[i]);
                const int c = static_cast<int>(rng.below(300)) - 20;
                const uint8_t cb = static_cast<uint8_t>(c);
                const void *f = n ? std::memchr(buf.data(), cb, n) : nullptr;
                const uint32_t want = f ? a + static_cast<uint32_t>(static_cast<const uint8_t *>(f) - buf.data()) : 0u;
                GA2T_CHECK(Libc_memchr(gptr<const void>(a), c, n).addr == want);
                // memcmp against a copy with one changed byte
                const uint32_t b2 = kHeap + 0x1000 + rng.below(40);
                for (uint32_t i = 0; i < n; ++i)
                    W8(b2 + i, buf[i]);
                std::vector<uint8_t> other(buf.begin(), buf.begin() + static_cast<long>(n));
                if (n != 0 && (round & 1))
                {
                    const uint32_t pos = rng.below(n);
                    other[pos] = static_cast<uint8_t>(other[pos] + 1 + rng.below(250));
                    W8(b2 + pos, other[pos]);
                }
                int first = 0;
                for (uint32_t i = 0; i < n; ++i)
                    if (buf[i] != other[i])
                    {
                        first = static_cast<int>(buf[i]) - static_cast<int>(other[i]);
                        break;
                    }
                GA2T_CHECK(Libc_memcmp(gptr<const void>(a), gptr<const void>(b2), n) == first);
            }
        }

        // ---------------------------------------------------------------------------------------- game accessors

        void testGameAccessors()
        {
            installArena();
            setupStack();
            for (uint32_t w : {0u, 0x1u, 0x200u, 0x201u, 0xfffffdffu, 0xffffffffu, 0x80000200u})
            {
                W32(kObj + 0x48, w);
                GA2T_CHECK(Game_GetBit9OfWord48(gptr<void>(kObj)) == ((w >> 9) & 1u));
                GA2T_CHECK(Game_GetBit0OfWord48(gptr<void>(kObj)) == (w & 1u));
            }
            W32(kObj + 0x228, 0xa1b2c3d4u);
            GA2T_CHECK(Game_GetWord228(gptr<void>(kObj)) == 0xa1b2c3d4u);
            WF(kObj + 0x70, 1.25f);
            W32(kObj + 0x74, 0x7fc00123u);
            W32(kOut, 0);
            W32(kOut + 4, 0);
            Game_GetFloats70And74(gptr<void>(kObj), gptr<float>(kOut), gptr<float>(kOut + 4));
            GA2T_CHECK(R32(kOut) == bitsOf(1.25f) && R32(kOut + 4) == 0x7fc00123u);
            for (uint32_t i = 0; i < 12; ++i)
            {
                const uint32_t want = i < 8 ? kObj + i * 40u : kData_DefaultEntry_2e43e8;
                GA2T_CHECK(Game_GetEntry40OrDefault(gptr<void>(kObj), i).addr == want);
            }
            GA2T_CHECK(Game_GetEntry40OrDefault(gptr<void>(kObj), 0xffffffffu).addr == kData_DefaultEntry_2e43e8);
            // CEnemyUnitModel slot 18
            W32(kObj + 0x14, kHeap);
            W32(kHeap + 8, 0x4000u);
            GA2T_CHECK(CEnemyUnitModel_GetAddrFC(gptr<void>(kObj)).addr == 0x40fcu);
            // Game_GetCgWord0COfMembers64And68: the object at +0x68 (0 gives 0)
            W32(kObj + 0x64, 0x1234u);
            W32(kObj + 0x68, 0);
            GA2T_CHECK(Game_GetCgWord0COfMembers64And68(gptr<void>(kObj)) == 0u);
            W32(kObj + 0x68, kHeap + 0x40);
            W32(kHeap + 0x4c, 0x8badf00du);
            GA2T_CHECK(Game_GetCgWord0COfMembers64And68(gptr<void>(kObj)) == 0x8badf00du);
        }

        void testBlitReaders()
        {
            installArena();
            setupStack();
            const uint32_t blk = kData_BlitState_2cfa28;
            // Axl_GetBlitModeResult
            W32(blk, 1u);
            W32(blk + 0x110, 3u);
            GA2T_CHECK(Axl_GetBlitModeResult() == 1u);
            W32(blk + 0x110, 2u);
            GA2T_CHECK(Axl_GetBlitModeResult() == 0u);
            W32(blk, 2u);
            W32(blk + 0x48, kHeap);
            W32(kHeap, 0x5566u);
            GA2T_CHECK(Axl_GetBlitModeResult() == 0x5566u);
            GA2T_CHECK(Axl_GetWordOfWord40(gptr<void>(blk + 8)) == 0x5566u);
            W32(blk, 0u);
            GA2T_CHECK(Axl_GetBlitModeResult() == 1u);
            W32(blk, 7u);
            GA2T_CHECK(Axl_GetBlitModeResult() == 1u);
            // Axl_IsWord58NotBelow4C / Axl_IsBlitRangeValid
            for (int32_t a : {-5, 0, 3})
                for (int32_t b : {-6, -5, -4, 0, 2, 3, 4})
                {
                    W32(kObj + 0x4c, static_cast<uint32_t>(a));
                    W32(kObj + 0x58, static_cast<uint32_t>(b));
                    GA2T_CHECK(Axl_IsWord58NotBelow4C(gptr<void>(kObj)) == (b < a ? 0u : 1u));
                    W32(blk + 0x118 + 0x4c, static_cast<uint32_t>(a));
                    W32(blk + 0x118 + 0x58, static_cast<uint32_t>(b));
                    W32(blk + 0x19c, 0u);
                    GA2T_CHECK(Axl_IsBlitRangeValid() == 1u);
                    W32(blk + 0x19c, 5u);
                    GA2T_CHECK(Axl_IsBlitRangeValid() == (b < a ? 0u : 1u));
                }
            W32(blk, 0);
            W32(blk + 0x19c, 0);
        }

        void testByteTable()
        {
            installArena();
            setupStack();
            const uint32_t t = kData_ByteTable_2cf630;
            for (uint32_t i = 0; i < 0x60; ++i)
                W8(t + i, 0x5a);
            Axl_SetByteTable(0x101, 0x202, 0x303, 0x404, 0x505, 0x606, 0x707, 0x808, 0x909, 0xa0a, 0xb0b, 0xc0c, 0xd0d, 0xe0e, 0xf0f, 0x1010);
            const uint32_t want[16] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10};
            const uint32_t offs[16] = {0x18, 0x19, 0x1a, 0x1b, 0x28, 0x29, 0x2a, 0x2b, 0x38, 0x39, 0x3a, 0x3b, 0x48, 0x49, 0x4a, 0x4b};
            for (int i = 0; i < 16; ++i)
                GA2T_CHECK(R8(t + offs[i]) == want[i]);
            // nothing else changed
            for (uint32_t i = 0; i < 0x60; ++i)
            {
                bool listed = false;
                for (uint32_t o : offs)
                    listed = listed || o == i;
                if (!listed)
                    GA2T_CHECK(R8(t + i) == 0x5au);
            }
        }

        // ---------------------------------------------------------------------------------------- game: countdown, scans

        void testCountdown()
        {
            installArena();
            setupStack();
            // self names a structure S (the stream); S+8 points at a table whose word 1 + idx is a float
            const uint32_t self = kObj, S = kHeap, tab = kHeap + 0x100, state = kHeap + 0x200;
            W32(self, S);
            W32(S + 8, tab);
            WF(tab + 4, 2.5f);
            W32(S + 0x10, 0x77u);
            W32(state + 0xc, 0u);
            W32(state + 8, 0u);
            GA2T_CHECK(Game_StepCountdown(gptr<uint32_t>(self), gptr<void>(state), 1.0f) == 1u);
            GA2T_CHECK(R32(state + 0xc) == 1u && RF(state + 8) == 2.5f && R32(S + 0x10) == 0u);
            W32(S + 0x10, 0x77u);
            GA2T_CHECK(Game_StepCountdown(gptr<uint32_t>(self), gptr<void>(state), 1.0f) == 1u);
            GA2T_CHECK(RF(state + 8) == 1.5f && R32(state + 0xc) == 1u && R32(S + 0x10) == 0u);
            W32(S + 0x10, 0x77u);
            GA2T_CHECK(Game_StepCountdown(gptr<uint32_t>(self), gptr<void>(state), 1.0f) == 1u);
            GA2T_CHECK(RF(state + 8) == 0.5f && R32(S + 0x10) == 0u);
            W32(S + 0x10, 0x77u);
            GA2T_CHECK(Game_StepCountdown(gptr<uint32_t>(self), gptr<void>(state), 1.0f) == 0u);
            GA2T_CHECK(RF(state + 8) == 0.0f && R32(state + 0xc) == 0u && R32(S + 0x10) == 0x77u);
            // exactly zero after the step also ends it
            W32(state + 0xc, 1u);
            WF(state + 8, 1.0f);
            GA2T_CHECK(Game_StepCountdown(gptr<uint32_t>(self), gptr<void>(state), 1.0f) == 0u);
            GA2T_CHECK(R32(state + 0xc) == 0u && R32(state + 8) == 0u);
        }

        void testScans()
        {
            installArena();
            setupStack();
            const uint32_t self = kObj;
            // Game_SumStringSlotSizes: slot i object pointer at +0x50 + i*0xa0, string at +0x70 + i*0xa0
            Rng rng(21);
            for (int round = 0; round < 64; ++round)
            {
                uint32_t total = 4;
                int counted = 0;
                for (uint32_t i = 0; i < 4; ++i)
                {
                    const uint32_t objp = kHeap + i * 0x2000;
                    W32(self + 0x50 + i * 0xa0, objp);
                    const bool zero = (round >> i) & 1;
                    W32(objp + 0x1c08, zero ? 0u : 1u);
                    const uint32_t len = rng.below(60);
                    for (uint32_t k = 0; k < len; ++k)
                        W8(self + 0x70 + i * 0xa0 + k, 'a' + (k % 20));
                    W8(self + 0x70 + i * 0xa0 + len, 0);
                    if (!zero) // the slot counts when the word at +0x1c08 is non zero? (Game_IsWord1C08Zero == 0)
                    {
                        counted += 1;
                        total += (len + 0x14) & ~3u;
                    }
                }
                GA2T_CHECK(Game_SumStringSlotSizes(gptr<void>(self)) == (counted ? total : 0u));
            }

            // Game_CountReadyEntriesSize: entries 0..7 at +0x50 + i*0x10 (word) and +0x4c + i*0x10 (flags)
            for (int round = 0; round < 500; ++round)
            {
                int count = 0;
                for (uint32_t i = 0; i < 8; ++i)
                {
                    const uint32_t w = rng.below(5) == 0 ? 0x80000000u + rng.below(10) : rng.below(100);
                    const uint32_t flags = rng.below(8);
                    W32(self + 0x50 + i * 0x10, w);
                    W32(self + 0x4c + i * 0x10, flags);
                    const bool neg = static_cast<int32_t>(w) < 0;
                    if (!neg && !(flags & 4) && (flags & 3))
                        ++count;
                }
                const uint32_t want = count == 0 ? 0u : ((static_cast<uint32_t>(count) * 8u + 0x13u) / 16u) * 16u;
                GA2T_CHECK(Game_CountReadyEntriesSize(gptr<void>(self)) == want);
            }

            // Game_SetEntryValueByKey: four groups
            for (int round = 0; round < 200; ++round)
            {
                const uint32_t base = kHeap + 0x10000;
                for (uint32_t i = 0; i < 0x2400 / 4; ++i)
                    W32(base + i * 4, 0u);
                uint32_t counts[4];
                for (uint32_t g = 0; g < 4; ++g)
                {
                    counts[g] = rng.below(5) == 0 ? 0u : rng.below(9);
                    W32(base + g * 4, round % 7 == 0 && g == 1 ? 0xfffffff0u : counts[g]);
                    if (round % 7 == 0 && g == 1)
                        counts[g] = 0;
                    for (uint32_t e = 0; e < 9; ++e)
                        W32(base + 0x10 + g * 0x580 + e * 0x58 + 4, 100 + g * 20 + e);
                }
                const uint32_t key = 90 + rng.below(110);
                const uint32_t value = 0x1000u + rng.below(1000);
                uint32_t hit = 0;
                for (uint32_t g = 0; g < 4 && !hit; ++g)
                    for (uint32_t e = 0; e < counts[g]; ++e)
                        if (100 + g * 20 + e == key)
                        {
                            hit = base + 0x10 + g * 0x580 + e * 0x58 + 0x14;
                            break;
                        }
                const uint32_t got = Game_SetEntryValueByKey(gptr<void>(base), key, value);
                GA2T_CHECK(got == (hit ? key : 0u));
                for (uint32_t g = 0; g < 4; ++g)
                    for (uint32_t e = 0; e < 9; ++e)
                    {
                        const uint32_t a = base + 0x10 + g * 0x580 + e * 0x58 + 0x14;
                        GA2T_CHECK(R32(a) == (a == hit ? value : 0u));
                    }
            }
        }

        void testObjState()
        {
            installArena();
            setupStack();
            const uint32_t obj = kHeap + 0x10; // a 16 byte aligned object
            for (uint32_t state : {0u, 1u, 2u, 3u, 0xffffffffu})
                for (uint32_t p3 : {0u, 7u})
                {
                    for (uint32_t i = 0; i < 0x1a0; i += 4)
                        W32(obj + i, 0x10000000u + i);
                    W32(obj + 0x150, state);
                    Game_SetObjState150(gptr<void>(obj), 0xabcdu, 0x1234u, p3, 3.75f);
                    const bool go = (state != 1u && state != 2u) || p3 != 0u;
                    if (go)
                    {
                        GA2T_CHECK(R32(obj + 0x170) == 0xabcdu && R32(obj + 0x154) == 0x1234u && RF(obj + 0x17c) == 3.75f &&
                                   RF(obj + 0x178) == 3.75f && R32(obj + 0x150) == 2u);
                        for (uint32_t i = 0; i < 16; i += 4)
                            GA2T_CHECK(R32(obj + 0x180 + i) == R32(obj + i));
                    }
                    else
                    {
                        GA2T_CHECK(R32(obj + 0x170) == 0x10000170u && R32(obj + 0x154) == 0x10000154u && R32(obj + 0x150) == state &&
                                   R32(obj + 0x180) == 0x10000180u);
                    }
                }
            // Game_BeginObjState24
            const uint32_t holder = kHeap + 0x400, chain = kHeap + 0x500, self = kHeap + 0x600;
            W32(kData_ObjPtr_2b6640, holder);
            W32(holder + 0xc, chain);
            W32(chain, obj);
            W32(obj + 0x150, 0u);
            GA2T_CHECK(Game_BeginObjState24(gptr<void>(self), 0x77u, 0x88u, 0u, 1.5f) == 1u);
            GA2T_CHECK(R32(obj + 0x170) == 0x77u && R32(obj + 0x154) == 0x88u && R32(obj + 0x150) == 2u && RF(obj + 0x178) == 1.5f);
            GA2T_CHECK(R32(self + 0x20) == 0x77u && R32(self + 0x24) == 1u);
            // busy (state 2) and p3 = 0: the object keeps its state, the caller's words are still written
            GA2T_CHECK(Game_BeginObjState24(gptr<void>(self), 0x99u, 0xaau, 0u, 9.5f) == 1u);
            GA2T_CHECK(R32(obj + 0x170) == 0x77u && RF(obj + 0x178) == 1.5f && R32(self + 0x20) == 0x99u);
        }

        // ---------------------------------------------------------------------------------------- the sprite packet builder

        // the packet words the builder writes, from the layout in the function's comment
        struct Qw
        {
            uint64_t lo, hi;
        };
        std::vector<Qw> modelPacket(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t r, uint32_t g, uint32_t b, uint32_t a, bool fa, bool fb2)
        {
            std::vector<Qw> q;
            const uint64_t mode = fa ? (fb2 ? 0x30000u : 0x31001u) : 0x32001u;
            q.push_back({0, 0}); // the header, filled in at the end
            q.push_back({mode, 0x47});
            q.push_back({0, 0x18});
            const int64_t ex = x + w - 1, ey = y + h - 1;
            q.push_back({static_cast<uint64_t>(static_cast<int64_t>(x)) | (static_cast<uint64_t>(ey) << 48) | (static_cast<uint64_t>(static_cast<int64_t>(y)) << 32) |
                             (static_cast<uint64_t>(ex) << 16),
                         0x40});
            q.push_back({0, 0x45});
            q.push_back({6, 0});
            q.push_back({(r & 0xff) | ((g & 0xffull) << 8) | ((b & 0xffull) << 16) | ((a & 0xffull) << 24) | (0x3f800000ull << 32), 1});
            auto xy = [&](int32_t px, int32_t py) {
                return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(px) << 4))) |
                       (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(py) << 4))) << 16);
            };
            // 64 pixel columns: x0 = x rounded up to a multiple of 64 (towards +inf for the +0x3f / +0x7e form), x1 = x + w rounded down
            auto roundDown64 = [](int32_t v) { int32_t t = v < 0 ? v + 0x3f : v; return (t >> 6) << 6; };
            auto roundUp64 = [](int32_t v) { int32_t t = v + 0x3f; if (t < 0) t = v + 0x7e; return (t >> 6) << 6; };
            const int32_t x0 = roundUp64(x), x1 = roundDown64(x + w);
            auto strip = [&](int32_t s, int32_t e) {
                q.push_back({xy(s, y), 5});
                q.push_back({xy(e, y + h), 5});
            };
            if (x1 < x0)
            {
                strip(x, x + w);
            }
            else
            {
                if (x0 != x)
                    strip(x, x0);
                for (int32_t c = x0; c < x1; c += 0x40)
                    strip(c, c + 0x40);
                if (x1 != x + w)
                    strip(x1, x + w);
            }
            q[0] = {(q.size() - 1) | 0x8000ull | 0x1000000000000000ull, 0xe};
            return q;
        }

        void testSpritePacket()
        {
            installArena();
            setupStack();
            Rng rng(1234);
            const uint32_t pkt = kOut;
            for (int round = 0; round < 800; ++round)
            {
                int32_t x = static_cast<int32_t>(rng.below(700)) - 40;
                int32_t y = static_cast<int32_t>(rng.below(500)) - 20;
                int32_t w = 1 + static_cast<int32_t>(rng.below(600));
                int32_t h = 1 + static_cast<int32_t>(rng.below(300));
                if (round % 5 == 0)
                    x = static_cast<int32_t>(rng.below(8)) * 64; // aligned left edge
                if (round % 7 == 0)
                    w = static_cast<int32_t>(1 + rng.below(8)) * 64 - (round % 14 == 0 ? 0 : static_cast<int32_t>(x % 64)); // aligned right edge
                if (round % 11 == 0)
                    w = 1 + static_cast<int32_t>(rng.below(60)); // narrow
                const uint32_t r = rng.below(300), g = rng.below(300), b = rng.below(300), a = rng.below(300);
                const bool fa = rng.below(2), fb2 = rng.below(2);
                for (uint32_t i = 0; i < 0x400; i += 4)
                    W32(pkt + i, 0x99999999u);
                const int32_t n = Axl_BuildRectSpritePacket(pkt, x, y, w, h, r, g, b, a, 0xdeadu, fa ? 1u : 0u, fb2 ? 7u : 0u);
                const std::vector<Qw> q = modelPacket(x, y, w, h, r, g, b, a, fa, fb2);
                GA2T_CHECK(n == static_cast<int32_t>(q.size()));
                bool same = true;
                for (size_t i = 0; i < q.size(); ++i)
                    same = same && R64(pkt + static_cast<uint32_t>(i) * 16) == q[i].lo && R64(pkt + static_cast<uint32_t>(i) * 16 + 8) == q[i].hi;
                GA2T_CHECK(same);
                // nothing beyond the packet was written
                GA2T_CHECK(R32(pkt + static_cast<uint32_t>(q.size()) * 16) == 0x99999999u);
            }
            // a negative left edge: the leading strip runs up to 0
            {
                const int32_t n = Axl_BuildRectSpritePacket(pkt, -70, 3, 200, 5, 1, 2, 3, 4, 0, 1, 1);
                const std::vector<Qw> q = modelPacket(-70, 3, 200, 5, 1, 2, 3, 4, true, true);
                GA2T_CHECK(n == static_cast<int32_t>(q.size()));
                bool same = true;
                for (size_t i = 0; i < q.size(); ++i)
                    same = same && R64(pkt + static_cast<uint32_t>(i) * 16) == q[i].lo && R64(pkt + static_cast<uint32_t>(i) * 16 + 8) == q[i].hi;
                GA2T_CHECK(same);
            }
        }
    } // namespace

    int runN6B()
    {
        const int before = counters().failures;
        testCommonAccessors();
        testElemVector();
        testListedNodes();
        testSortedLists();
        testAllocSortedNode();
        testNamedTables();
        testFixStringCopy();
        testMatrixBuilder();
        testViewScreen();
        testMem();
        testGameAccessors();
        testBlitReaders();
        testByteTable();
        testCountdown();
        testScans();
        testObjState();
        testSpritePacket();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
