// t131: art-free tests of C00100 (Common_QueueNodeListsInRangeWrapper_C00100), C00102 (Common_QueueTreeOfHandle_C00102), C00090
// (Common_QueueTreeOfWord30_C00090) and C00314 (CGameFrame::vfn_1), src/common/w_t131_common.cpp. Each case runs as a guest entry (through the
// call-in thunk) and as a C++ call. Queued nodes are observed through the object notification stub (stub 0, the vtable entry of the node's
// object, see tests/w_t126_tests.cpp); the virtual calls of C00314 go to stubs 0 .. 2; heap releases are compared with the same calls made
// directly on an identical heap.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t128_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        std::vector<uint8_t> bytes(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        // The object world of C06101 / C06102 / C00089 (tests/w_t126_tests.cpp): four objects whose handles (generation 0x40 + i, index i) are
        // the first four slots of the global RA handle table kTab; queueing a node notifies its object once (stub 0, argument object + 0x20)
        // and flags it +0x3c = 2. Here the table has eight slots: 4 .. 7 hold nodes for the handle lookups of C00090 (slot 4: node 0, slot 5:
        // node 2, slot 6: empty, slot 7: node 3).
        constexpr uint32_t kSelf = 0x00880000u, kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kVt = 0x00922000u;
        constexpr uint32_t kObjects = 0x00920000u, kNodes = 0x00930000u;
        constexpr uint32_t objectOf(uint32_t i) { return kObjects + 0x100u * i; }
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x100u * i; }
        static_assert(kData_Word_C00090_HandleTable_t131 == kData_Ptr_C03487_Handles, "the same RA handle table pointer");

        void world()
        {
            put32(kData_Ptr_C03487_Handles, kTab);
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 32u);
            put32(kTab + 0x14u, kGen);
            for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                put32(kTab + o, 0u);
            put16(kVt + 0x18u, 0x20u);
            put32(kVt + 0x1cu, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * i, objectOf(i));
                put32(kGen + 4u * i, 0x40u + i);
                put32(objectOf(i) + 0x3cu, 0u);
                put32(objectOf(i) + 8u, kVt);
                put32(nodeOf(i) + 0x3cu, 0u);
                put32(nodeOf(i) + 0x30u, ((0x40u + i) << 16) | i);
                put32(nodeOf(i), 0u);
                put32(nodeOf(i) + 0x10u, 0u);
                put32(nodeOf(i) + 0x1cu, 0u);
            }
            const uint32_t slotNode[4] = {nodeOf(0), nodeOf(2), 0u, nodeOf(3)};
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kFirst + 4u * (4u + i), slotNode[i]);
                put32(kGen + 4u * (4u + i), 0x51u + i);
            }
            // tree: node 0 (root) -> children n1, n2 (chain by +0); n1 -> child n3
            put32(nodeOf(0) + 0x10u, nodeOf(1));
            put32(nodeOf(1), nodeOf(2));
            put32(nodeOf(1) + 0x10u, nodeOf(3));
            stubs().results[0] = {0x55u};
        }
        std::vector<uint32_t> visited()
        {
            std::vector<uint32_t> order;
            for (const auto &s : stubs().seen)
                order.push_back(static_cast<uint32_t>(s.a0));
            return order;
        }
        std::vector<uint32_t> expectedVisits(std::initializer_list<uint32_t> nodes)
        {
            std::vector<uint32_t> out;
            for (uint32_t n : nodes)
                out.push_back(objectOf(n) + 0x20u);
            return out;
        }
        void links(uint32_t entryAddress, std::initializer_list<uint32_t> nodes)
        {
            uint32_t slot = entryAddress;
            for (uint32_t n : nodes)
            {
                put32(slot, nodeOf(n) + 0x1cu);
                slot = nodeOf(n) + 0x1cu;
            }
            put32(slot, 0u);
        }
        void checkFlags(std::initializer_list<uint32_t> queued)
        {
            for (uint32_t i = 0; i < 4u; ++i)
            {
                bool seen = false;
                for (uint32_t n : queued)
                    seen = seen || n == i;
                GA2T_CHECK(get32(objectOf(i) + 0x3cu) == (seen ? 2u : 0u));
            }
        }
    }

    // ---------------------------------------------------------------------------------------------- C00100
    int runW131QueueRangeWrapper()
    {
        EnvGuard guard;
        const int before = counters().failures;
        struct Case
        {
            const char *name;
            int64_t first, last;
            std::vector<uint32_t> expect;
        };
        const std::vector<Case> cases = {
            {"entries 1 and 2", 1, 3, {1u, 2u}},
            {"all four entries", 0, 4, {0u, 1u, 2u, 3u}},
            {"last entry only", 3, 4, {3u}},
            {"empty range", 2, 2, {}},
            {"reversed range", 3, 1, {}},
            {"upper bits make first greater", 0x100000001ll, 1, {}},
            {"negative first (entries -1 and 0)", -1, 1, {0u}},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                // entries from +0x30, 12 bytes each: 0 -> [n0], 1 -> [n1, n2], 2 -> empty, 3 -> [n3]
                for (uint32_t o = 0; o < 0x60u; o += 4u)
                    put32(kSelf + o, 0u);
                links(kSelf + 0x30u, {0u});
                links(kSelf + 0x3cu, {1u, 2u});
                links(kSelf + 0x54u, {3u});
                invoke<&Common_QueueNodeListsInRangeWrapper_C00100>(env, guest, kAddr_Common_QueueNodeListsInRangeWrapper_C00100, gptr<void>(kSelf),
                                                                    c.first, c.last);
                const std::vector<uint32_t> got = visited();
                std::vector<uint32_t> want;
                for (uint32_t n : c.expect)
                    want.push_back(objectOf(n) + 0x20u);
                if (got != want)
                    std::printf("t131 C00100 case '%s' visited %zu\n", c.name, got.size());
                GA2T_CHECK(got == want);
                GA2T_CHECK(get32(kSelf + 0x30u) == nodeOf(0) + 0x1cu); // the lists are only read
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    bool seen = false;
                    for (uint32_t n : c.expect)
                        seen = seen || n == i;
                    GA2T_CHECK(get32(objectOf(i) + 0x3cu) == (seen ? 2u : 0u));
                }
                // the wrapper's frame (0x20): ra at +0x10; the callee's frame (0x20 below) holds s0 .. s2 and the caller's ra
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(get64(kStack - 0x40u) == pattern(16) && get64(kStack - 0x38u) == pattern(17) && get64(kStack - 0x30u) == pattern(18));
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131QueueRangeWrapper);

    // ---------------------------------------------------------------------------------------------- C00102 / C00090
    namespace
    {
        constexpr uint32_t kHT = 0x00940000u, kHSlots = 0x00941000u, kHGens = 0x00942000u, kSelfObj = 0x00950000u;
        struct HandleCase
        {
            const char *name;
            uint32_t handle;
            std::vector<uint32_t> expect;
        };
        std::vector<HandleCase> handleCases(uint32_t slotBase, uint32_t gen0)
        {
            // slots slotBase + 0 .. 3 hold node 0, node 2, nothing, node 3 (generations gen0 + 0 .. 3)
            const auto h = [&](uint32_t gen, uint32_t index) { return (gen << 16) | index; };
            return {
                {"slot with the root of the tree", h(gen0, slotBase), {3u, 1u, 2u, 0u}},
                {"slot with a leaf", h(gen0 + 1u, slotBase + 1u), {2u}},
                {"slot with the last node", h(gen0 + 3u, slotBase + 3u), {3u}},
                {"empty slot", h(gen0 + 2u, slotBase + 2u), {}},
                {"generation mismatch", h(gen0 + 9u, slotBase), {}},
                {"index out of range", h(gen0, 0x20u), {}},
                {"handle 0", 0u, {}},
            };
        }
    }

    int runW131QueueTreeOfHandle()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const auto cases = handleCases(0u, 0x70u);
        for (bool guest : {true, false})
            for (size_t k = 0; k < cases.size(); ++k)
            {
                const HandleCase &c = cases[k];
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                // the table object: slots 0 .. 3 hold node 0, node 2, nothing, node 3, generations 0x70 .. 0x73
                put32(kHT + 4u, kHSlots);
                put32(kHT + 8u, kHSlots + 16u);
                put32(kHT + 0x14u, kHGens);
                const uint32_t slotNode[4] = {nodeOf(0), nodeOf(2), 0u, nodeOf(3)};
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(kHSlots + 4u * i, slotNode[i]);
                    put32(kHGens + 4u * i, 0x70u + i);
                }
                const uint64_t a0 = 0xfeedface00000000ull | kHT;
                const uint32_t a1 = c.handle;
                const std::vector<uint8_t> tableBefore = bytes(kHT, 0x3000u);
                (void)invoke<&Common_QueueTreeOfHandle_C00102>(env, guest, kAddr_Common_QueueTreeOfHandle_C00102, a0, a1);
                std::vector<uint32_t> want;
                for (uint32_t n : c.expect)
                    want.push_back(objectOf(n) + 0x20u);
                if (visited() != want)
                    std::printf("t131 C00102 case '%s' visited %zu\n", c.name, visited().size());
                GA2T_CHECK(visited() == want);
                GA2T_CHECK(bytes(kHT, 0x3000u) == tableBefore);
                // the frame (0x20): the handle at +0 and +4, s0 at +0x10, ra at +0x18
                GA2T_CHECK(get32(kStack - 0x20u) == c.handle && get32(kStack - 0x1cu) == c.handle);
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        // a1 with garbage in its upper half (the handle is the low word, the frame words the low word too)
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            env.prepare();
            world();
            put32(kHT + 4u, kHSlots);
            put32(kHT + 8u, kHSlots + 16u);
            put32(kHT + 0x14u, kHGens);
            put32(kHSlots, nodeOf(2));
            put32(kHGens, 0x70u);
            (void)invoke<&Common_QueueTreeOfHandle_C00102>(env, guest, kAddr_Common_QueueTreeOfHandle_C00102, uint64_t{kHT}, uint64_t{0x1357924600000000ull | (0x70u << 16)});
            GA2T_CHECK(visited() == expectedVisits({2u}));
            GA2T_CHECK(get32(kStack - 0x20u) == (0x70u << 16) && get32(kStack - 0x1cu) == (0x70u << 16));
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131QueueTreeOfHandle);

    int runW131QueueTreeOfWord30()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const auto cases = handleCases(4u, 0x51u);
        for (bool guest : {true, false})
            for (const HandleCase &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                for (uint32_t o = 0; o < 0x60u; o += 4u)
                    put32(kSelfObj + o, 0x31310000u + o);
                put32(kSelfObj + 0x30u, c.handle);
                const std::vector<uint8_t> selfBefore = bytes(kSelfObj, 0x60u);
                const uint32_t tableWord = get32(kData_Word_C00090_HandleTable_t131);
                invoke<&Common_QueueTreeOfWord30_C00090>(env, guest, kAddr_Common_QueueTreeOfWord30_C00090, gptr<void>(kSelfObj));
                std::vector<uint32_t> want;
                for (uint32_t n : c.expect)
                    want.push_back(objectOf(n) + 0x20u);
                if (visited() != want)
                    std::printf("t131 C00090 case '%s' visited %zu\n", c.name, visited().size());
                GA2T_CHECK(visited() == want);
                GA2T_CHECK(bytes(kSelfObj, 0x60u) == selfBefore);
                GA2T_CHECK(get32(kData_Word_C00090_HandleTable_t131) == tableWord);
                // the frame (0x30): handle words +0 / +4, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28
                GA2T_CHECK(get32(kStack - 0x30u) == c.handle && get32(kStack - 0x2cu) == c.handle);
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == pattern(18) &&
                           get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131QueueTreeOfWord30);

    // The first call creates the table object: C00059(0x144C) from the default heap, Common_InitRaHandleTables_C00077, stored in the global
    // (still zero). The same two calls are made on an identical heap for the expected object, global and heap image.
    int runW131QueueTreeOfWord30Create()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u;
        const std::vector<uint32_t> handles = {0u, 0x00510004u};
        for (bool guest : {true, false})
            for (uint32_t handle : handles)
            {
                std::vector<uint8_t> nativeHeap, oracleHeap, nativeTable, oracleTable;
                uint32_t nativeGlobal = 0u, oracleGlobal = 0u, oracleAddr = 0u;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedHeap(kData_Heap_Default, kPool, kPoolSize);
                    put32(kData_Word_C00090_HandleTable_t131, 0u);
                    put32(kSelfObj + 0x30u, handle);
                    invoke<&Common_QueueTreeOfWord30_C00090>(env, guest, kAddr_Common_QueueTreeOfWord30_C00090, gptr<void>(kSelfObj));
                    nativeGlobal = get32(kData_Word_C00090_HandleTable_t131);
                    nativeTable = bytes(nativeGlobal, 0x144Cu);
                    nativeHeap = bytes(kPool, kPoolSize + 0x40u);
                    GA2T_CHECK(stubs().seen.empty()); // a fresh table resolves no handle
                    GA2T_CHECK(get32(kStack - 0x30u) == handle && get32(kStack - 0x2cu) == handle);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedHeap(kData_Heap_Default, kPool, kPoolSize);
                    oracleAddr = C00059(0x144Cu).addr;
                    Common_InitRaHandleTables_C00077(gptr<void>(oracleAddr));
                    oracleGlobal = oracleAddr;
                    oracleTable = bytes(oracleAddr, 0x144Cu);
                    oracleHeap = bytes(kPool, kPoolSize + 0x40u);
                }
                GA2T_CHECK(nativeGlobal != 0u && nativeGlobal == oracleGlobal);
                GA2T_CHECK(nativeTable == oracleTable);
                GA2T_CHECK(nativeHeap == oracleHeap);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131QueueTreeOfWord30Create);

    // ---------------------------------------------------------------------------------------------- C00314
    namespace
    {
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u;
        constexpr uint32_t kObj0 = 0x00b10000u, kVt0 = 0x00b20000u, kObj4 = 0x00b30000u, kVt4 = 0x00b40000u, kVtA = 0x00b50000u;
        constexpr int16_t kAdj0 = -0x10, kAdj4 = 0x24, kAdjA = -0x28;
        std::vector<uint8_t> heapImage()
        {
            std::vector<uint8_t> image = bytes(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = bytes(kPool, kPoolSize + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
        struct Frame
        {
            uint32_t self, sub, arr, buf;
        };
        // self (0x40 bytes) with the objects of the mask's bits: bit 0 the sub object +0xc, bit 1 the array +8, bit 2 +4, bit 3 +0,
        // bit 4 the buffer +0x10 (a set bit leaves the word null)
        Frame layout(uint32_t nullMask)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            const auto allocate = [](uint32_t size) {
                return C00022(gptr<void>(kData_Heap_Default), size, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            };
            Frame f{};
            f.self = allocate(0x40u);
            f.sub = allocate(0x40u);
            f.arr = allocate(0x120u);
            f.buf = allocate(0x40u);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
            {
                put32(f.self + o, 0x2468ace0u + o);
                put32(f.sub + o, 0u);
                put32(f.buf + o, 0x13572460u + o);
            }
            put32(f.arr + 0x80u, kVtA);
            put32(kVtA + 8u, static_cast<uint16_t>(kAdjA));
            put32(kVtA + 12u, stubAddress(0));
            put32(kObj4 + 0x44u, kVt4);
            put32(kVt4 + 8u, static_cast<uint16_t>(kAdj4));
            put32(kVt4 + 12u, stubAddress(1));
            put32(kObj0 + 0x34u, kVt0);
            put32(kVt0 + 8u, static_cast<uint16_t>(kAdj0));
            put32(kVt0 + 12u, stubAddress(2));
            put32(f.self + 0xcu, (nullMask & 1u) != 0u ? 0u : f.sub);
            put32(f.self + 8u, (nullMask & 2u) != 0u ? 0u : f.arr);
            put32(f.self + 4u, (nullMask & 4u) != 0u ? 0u : kObj4);
            put32(f.self + 0u, (nullMask & 8u) != 0u ? 0u : kObj0);
            put32(f.self + 0x10u, (nullMask & 0x10u) != 0u ? 0u : f.buf);
            put32(kData_Word_C00314_Clear_t131, 0x77777777u);
            return f;
        }
    }

    int runW131CGameFrameVfn1()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const uint32_t masks[] = {0u, 0x1fu, 0x01u, 0x02u, 0x04u, 0x08u, 0x10u};
        const uint32_t flagValues[] = {0u, 1u, 2u, 3u, 0x80000000u, 0x80000001u, 0xfffffffeu};
        for (bool guest : {true, false})
            for (uint32_t mask : masks)
                for (uint32_t flags : flagValues)
                {
                    std::vector<uint8_t> nativeHeap, oracleHeap;
                    Frame f{};
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        f = layout(mask);
                        const std::vector<uint8_t> selfBefore = bytes(f.self, 0x40u);
                        invoke<&CGameFrame_vfn_1>(env, guest, kAddr_CGameFrame_vfn_1, gptr<void>(f.self), flags);
                        nativeHeap = heapImage();
                        // the virtual calls in the listing's order: the array element (vtable word +0x80, a1 = 2), the +4 object (+0x44), the
                        // +0 object (+0x34), each with a1 = 3 and a0 = object + the sign-extended halfword adjustment
                        struct Expect
                        {
                            unsigned stub;
                            uint32_t object;
                            int16_t adjust;
                            uint64_t a1;
                        };
                        std::vector<Expect> calls;
                        if ((mask & 2u) == 0u)
                            calls.push_back({0u, f.arr, kAdjA, 2u});
                        if ((mask & 4u) == 0u)
                            calls.push_back({1u, kObj4, kAdj4, 3u});
                        if ((mask & 8u) == 0u)
                            calls.push_back({2u, kObj0, kAdj0, 3u});
                        const auto &seen = stubs().seen;
                        GA2T_CHECK(seen.size() == calls.size());
                        for (size_t i = 0; i < calls.size() && i < seen.size(); ++i)
                        {
                            GA2T_CHECK(seen[i].stub == calls[i].stub);
                            GA2T_CHECK(seen[i].a0 == sx(calls[i].object + static_cast<uint32_t>(static_cast<int32_t>(calls[i].adjust))));
                            GA2T_CHECK(seen[i].a1 == calls[i].a1);
                            GA2T_CHECK(seen[i].sp == kStack - 0x30u - kCalloutGap);
                            for (unsigned r = 0; r < 4u; ++r)
                                GA2T_CHECK(seen[i].frame[r] == pattern(16u + r));
                            GA2T_CHECK(seen[i].frame[4] == kReturn);
                        }
                        GA2T_CHECK(get32(kData_Word_C00314_Clear_t131) == 0u);
                        if ((flags & 1u) == 0u)
                        {
                            // self is not released: only the vtable word +0x14 changed
                            std::vector<uint8_t> expectSelf = selfBefore;
                            const uint32_t vt = kData_Ptr_Vtbl_CGameFrame_t131;
                            std::memcpy(&expectSelf[0x14], &vt, 4);
                            GA2T_CHECK(bytes(f.self, 0x40u) == expectSelf);
                        }
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                    }
                    {
                        // the same state, the listing's releases in order: the sub object (through C00461 with a1 = 3: its six words are
                        // null, bit 0 is set, so C00060(sub)), the array, the buffer, then self when bit 0 of flags is set
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        const Frame g = layout(mask);
                        GA2T_CHECK(g.self == f.self && g.sub == f.sub && g.arr == f.arr && g.buf == f.buf);
                        put32(g.self + 0x14u, kData_Ptr_Vtbl_CGameFrame_t131); // the one word of self the destructor writes
                        if ((mask & 1u) == 0u)
                            (void)C00060(gptr<void>(g.sub));
                        if ((mask & 2u) == 0u)
                            (void)C00060(gptr<void>(g.arr));
                        (void)C00060(gptr<void>((mask & 0x10u) == 0u ? g.buf : 0u));
                        if ((flags & 1u) != 0u)
                            (void)C00060(gptr<void>(g.self));
                        oracleHeap = heapImage();
                    }
                    GA2T_CHECK(nativeHeap == oracleHeap);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW131CGameFrameVfn1);
}
GA2_END_DISC_NS
