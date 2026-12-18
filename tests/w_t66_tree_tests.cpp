// Art-free tests of the wave t66 CTaskGroup record natives (C06113 assignment, C06119 range copy, C06120 fill) on a default heap seeded
// with one free block (the t57 environment, a live scheduler context). The expected image is made by a model written in this file
// from the listings' steps (the callees C06121, C00024, C00022 and C06118 run for real, as the listings call them) on the same start
// state; the native then runs from the restored start state and must leave the same image and result. Structural checks (the copy
// equals the source tree, the header words, the count) are made independently of the model.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t57env;

    namespace
    {
        constexpr uint32_t kRecs = 0x00c60000u, kRecSpan = 0x400u, kDstRecs = 0x00c60200u;
        uint32_t R(uint32_t a) { return get32(a); }
        void W(uint32_t a, uint32_t v) { put32(a, v); }
        uint64_t wide(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> v = heapImage57();
            const std::vector<uint8_t> recs = snapshot57(kRecs, kRecSpan);
            v.insert(v.end(), recs.begin(), recs.end());
            return v;
        }
        void restore(const std::vector<uint8_t> &data)
        {
            const std::vector<std::pair<uint32_t, uint32_t>> regions = {{kData_Heap_Default - 0x100u, 0x300u}, {kBlock57, kBlockSize57 + 0x40u}, {kRecs, kRecSpan}};
            size_t pos = 0;
            for (const auto &r : regions)
            {
                std::memcpy(mem(r.first), data.data() + pos, r.second);
                pos += r.second;
            }
        }

        uint32_t newNode(Rng &rng, uint32_t value)
        {
            const uint32_t n = allocate57(0x14u).addr;
            W(n + 0, rng.below(2));
            W(n + 4, 0);
            W(n + 8, 0);
            W(n + 0xC, 0);
            W(n + 0x10, value);
            return n;
        }
        // a header node (allocated) holding a random tree of `nodes` nodes (the invariants: root, leftmost, rightmost) and the record at `rec`
        void buildRecord(uint32_t rec, uint32_t nodes, Rng &rng, uint32_t byteValue)
        {
            const uint32_t header = allocate57(0x14u).addr;
            W(header, 0);
            std::vector<uint32_t> all;
            for (uint32_t i = 0; i < nodes; ++i)
            {
                const uint32_t n = newNode(rng, rng.next());
                if (i == 0)
                    W(n + 4, header);
                else
                    for (;;)
                    {
                        const uint32_t at = all[rng.below(static_cast<uint32_t>(all.size()))];
                        const uint32_t side = rng.below(2) ? 8u : 0xCu;
                        if (R(at + side) == 0)
                        {
                            W(at + side, n);
                            W(n + 4, at);
                            break;
                        }
                    }
                all.push_back(n);
            }
            if (nodes == 0)
            {
                W(header + 4, 0);
                W(header + 8, header);
                W(header + 0xC, header);
            }
            else
            {
                uint32_t left = all[0], right = all[0];
                while (R(left + 8))
                    left = R(left + 8);
                while (R(right + 0xC))
                    right = R(right + 0xC);
                W(header + 4, all[0]);
                W(header + 8, left);
                W(header + 0xC, right);
            }
            W(rec + 0, 0xA5A50000u + rec);
            W(rec + 4, header);
            W(rec + 8, nodes);
            *mem(rec + 0xC) = static_cast<uint8_t>(byteValue);
        }
        bool sameTree(uint32_t a, uint32_t b, uint32_t parentOfB)
        {
            if (!a != !b)
                return false;
            if (!a)
                return true;
            return a != b && R(a) == R(b) && R(a + 0x10) == R(b + 0x10) && R(b + 4) == parentOfB && sameTree(R(a + 8), R(b + 8), b) &&
                   sameTree(R(a + 0xC), R(b + 0xC), b);
        }
        // the record `dst` holds an equal tree of the record `src` (header words included)
        bool sameRecord(uint32_t dst, uint32_t src)
        {
            const uint32_t hd = R(dst + 4), hs = R(src + 4);
            if (hd == hs || R(dst + 8) != R(src + 8) || *mem(dst + 0xC) != *mem(src + 0xC))
                return false;
            if (!sameTree(R(hs + 4), R(hd + 4), hd))
                return false;
            if (R(hs + 4) == 0)
                return R(hd + 4) == 0 && R(hd + 8) == hd && R(hd + 0xC) == hd;
            uint32_t l = R(hd + 4), r = R(hd + 4);
            while (R(l + 8))
                l = R(l + 8);
            while (R(r + 0xC))
                r = R(r + 0xC);
            return R(hd + 8) == l && R(hd + 0xC) == r;
        }

        const gptr<void> kHeapObj(kData_Heap_Default);

        // the steps of the record copy of C06119 / C06120 (the listing's body), from the Ghidra shape
        void modelRecordCopy(uint64_t dstReg, uint32_t s)
        {
            const uint32_t d = static_cast<uint32_t>(dstReg);
            W(d + 4, 0);
            const uint32_t node = C00022(kHeapObj, 0x14u, 0x10u, gptr<const char>(R(kData_Label_TaskGroupTag)), gptr<const char>(kData_File_Repalloc_2d8610), 0x7Bu).addr;
            W(d + 8, 0);
            W(d + 4, node);
            *mem(d + 0xC) = *mem(s + 0xC);
            const uint32_t srcRoot = R(R(s + 4) + 4);
            if (srcRoot == 0)
            {
                W(node + 4, 0);
                W(node + 0, 0);
                W(R(d + 4) + 8, R(d + 4));
                W(R(d + 4) + 0xC, R(d + 4));
            }
            else
            {
                W(node, 0);
                const uint32_t copy = Game_CopyTaskGroupTree_C06118(dstReg, gptr<void>(srcRoot), gptr<void>(node)).addr;
                W(R(d + 4) + 4, copy);
                uint32_t left = R(R(d + 4) + 4);
                while (R(left + 8))
                    left = R(left + 8);
                W(R(d + 4) + 8, left);
                uint32_t right = R(R(d + 4) + 4);
                while (R(right + 0xC))
                    right = R(right + 0xC);
                W(R(d + 4) + 0xC, right);
            }
            W(d + 8, R(s + 8));
        }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C06113
    int runW66TaskGroupAssign()
    {
        const int before = counters().failures;
        Env57 env;
        const uint32_t kinds[] = {0, 1, 2, 5, 9, 14};
        uint32_t seed = 0;
        for (uint32_t dstNodes : kinds)
            for (uint32_t srcNodes : kinds)
                for (uint32_t variant = 0; variant < 2; ++variant)
                {
                    env.reseed();
                    Rng rng(++seed);
                    const uint32_t dst = kRecs, src = kRecs + 0x40u;
                    buildRecord(dst, dstNodes, rng, 0x11);
                    buildRecord(src, srcNodes, rng, 0x22 + variant);
                    if (variant == 1 && dstNodes == 0)
                    {
                        // a non-empty count with an empty tree (the header's root is 0): only the leftmost link is reset
                        W(dst + 8, 3);
                    }
                    const auto start = image();
                    // the model: the steps of the listing
                    if (R(dst + 8) != 0)
                    {
                        const uint32_t head = R(dst + 4);
                        const uint32_t root = R(head + 4);
                        if (root == 0)
                            W(head + 8, head);
                        else
                        {
                            std::vector<uint32_t> chain;
                            for (uint32_t x = root; x != 0; x = R(x + 8))
                                chain.push_back(x);
                            for (uint32_t x : chain)
                            {
                                C06121(gptr<void>(dst), gptr<void>(R(x + 0xC)));
                                C00024(kHeapObj, gptr<void>(x), kData_File_Repalloc_2d8610, 0x86u);
                            }
                            W(R(dst + 4) + 8, R(dst + 4));
                        }
                        W(dst + 8, 0);
                        W(R(dst + 4) + 4, 0);
                        W(R(dst + 4) + 0xC, R(dst + 4));
                        W(dst + 8, 0);
                    }
                    else
                        W(dst + 8, 0);
                    *mem(dst + 0xC) = *mem(src + 0xC);
                    const uint32_t srcRoot = R(R(src + 4) + 4);
                    if (srcRoot == 0)
                    {
                        W(R(dst + 4) + 4, 0);
                        W(R(dst + 4) + 8, R(dst + 4));
                        W(R(dst + 4) + 0xC, R(dst + 4));
                    }
                    else
                    {
                        const uint32_t copy = Game_CopyTaskGroupTree_C06118(dst, gptr<void>(srcRoot), gptr<void>(R(dst + 4))).addr;
                        W(R(dst + 4) + 4, copy);
                        uint32_t left = R(R(dst + 4) + 4), right = left;
                        while (R(left + 8))
                            left = R(left + 8);
                        while (R(right + 0xC))
                            right = R(right + 0xC);
                        W(R(dst + 4) + 8, left);
                        W(R(dst + 4) + 0xC, right);
                        W(dst + 8, R(src + 8));
                    }
                    const auto expected = image();
                    restore(start);
                    GA2T_CHECK(Game_AssignTaskGroupTree_C06113(dst, src) == dst);
                    GA2T_CHECK(image() == expected);
                    if (srcNodes != 0)
                        GA2T_CHECK(sameRecord(dst, src));
                    else
                        GA2T_CHECK(R(R(dst + 4) + 4) == 0 && R(R(dst + 4) + 8) == R(dst + 4) && R(R(dst + 4) + 0xC) == R(dst + 4) && *mem(dst + 0xC) == *mem(src + 0xC));
                }
        // the same record twice (whole registers equal): nothing happens and the register comes back; upper bits make them differ
        {
            env.reseed();
            Rng rng(7);
            buildRecord(kRecs, 5, rng, 9);
            const auto idle = image();
            GA2T_CHECK(Game_AssignTaskGroupTree_C06113(kRecs, kRecs) == kRecs);
            GA2T_CHECK(Game_AssignTaskGroupTree_C06113(0x1234567800000000ull + kRecs, 0x1234567800000000ull + kRecs) == 0x1234567800000000ull + kRecs);
            GA2T_CHECK(image() == idle);
            // self with upper bits against the same low address: not equal as registers, the copy runs on the same record and returns
            // the register unchanged (a whole register: no sign extension)
            const uint64_t self = 0x0000000100000000ull + kRecs;
            GA2T_CHECK(Game_AssignTaskGroupTree_C06113(self, kRecs) == self);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW66TaskGroupAssign);

    // ------------------------------------------------------------------------------------------------ C06119, C06120
    int runW66TaskGroupRecords()
    {
        const int before = counters().failures;
        Env57 env;
        uint32_t seed = 100;
        for (uint32_t records : {0u, 1u, 2u, 3u})
            for (uint32_t treeMask = 0; treeMask < (1u << records); ++treeMask)
                for (int variant = 0; variant < 4; ++variant)
                {
                    if (records == 0 && variant == 1)
                        continue; // first != last as registers: the loop would run away
                    env.reseed();
                    Rng rng(++seed);
                    for (uint32_t i = 0; i < records; ++i)
                        buildRecord(kRecs + 0x10u * i, (treeMask >> i) & 1u ? 1u + rng.below(7) : 0u, rng, 0x30 + i);
                    for (uint32_t i = 0; i < 0x40; ++i)
                        *mem(kDstRecs + i) = 0xCC;
                    const uint64_t first = kRecs + (variant == 1 ? (1ull << 40) : 0ull), last = kRecs + 0x10u * records;
                    const uint64_t dest = variant == 2 ? 0ull : kDstRecs + (variant == 3 ? (1ull << 33) : 0ull);
                    const auto start = image();
                    const auto startDst = snapshot57(kDstRecs, 0x40);
                    // the model
                    uint64_t d = dest;
                    for (uint32_t i = 0; i < records; ++i)
                    {
                        if (d != 0)
                            modelRecordCopy(d, kRecs + 0x10u * i);
                        d = wide(static_cast<uint32_t>(d) + 0x10u);
                    }
                    const auto expected = image();
                    const auto expectedDst = snapshot57(kDstRecs, 0x40);
                    restore(start);
                    std::memcpy(mem(kDstRecs), startDst.data(), 0x40);
                    const uint64_t result = Game_CopyTaskGroupRecords_C06119(first, last, dest);
                    GA2T_CHECK(result == (records == 0 ? dest : d));
                    GA2T_CHECK(image() == expected && snapshot57(kDstRecs, 0x40) == expectedDst);
                    if (dest != 0)
                        for (uint32_t i = 0; i < records; ++i)
                            GA2T_CHECK(sameRecord(kDstRecs + 0x10u * i, kRecs + 0x10u * i));
                }
        // C06120: count copies of one record
        for (uint32_t srcNodes : {0u, 1u, 6u})
            for (uint64_t count : {0ull, 1ull, 2ull, 3ull, 0x100000002ull})
                for (int variant = 0; variant < 3; ++variant)
                {
                    env.reseed();
                    Rng rng(++seed);
                    buildRecord(kRecs, srcNodes, rng, 0x41);
                    for (uint32_t i = 0; i < 0x40; ++i)
                        *mem(kDstRecs + i) = 0xCC;
                    const uint64_t dest = variant == 1 ? 0ull : kDstRecs + (variant == 2 ? (1ull << 36) : 0ull);
                    const auto start = image();
                    const auto startDst = snapshot57(kDstRecs, 0x40);
                    uint64_t d = dest;
                    const uint32_t n = static_cast<uint32_t>(count);
                    for (uint32_t i = 0; i < n; ++i)
                    {
                        if (d != 0)
                            modelRecordCopy(d, kRecs);
                        d = wide(static_cast<uint32_t>(d) + 0x10u);
                    }
                    const auto expected = image();
                    const auto expectedDst = snapshot57(kDstRecs, 0x40);
                    restore(start);
                    std::memcpy(mem(kDstRecs), startDst.data(), 0x40);
                    const uint64_t result = Game_FillTaskGroupRecords_C06120(dest, count, gptr<const void>(kRecs));
                    GA2T_CHECK(result == (count == 0 ? dest : d));
                    GA2T_CHECK(image() == expected && snapshot57(kDstRecs, 0x40) == expectedDst);
                    if (dest != 0)
                        for (uint32_t i = 0; i < n; ++i)
                            GA2T_CHECK(sameRecord(kDstRecs + 0x10u * i, kRecs));
                }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW66TaskGroupRecords);
} // namespace tests
GA2_END_DISC_NS
