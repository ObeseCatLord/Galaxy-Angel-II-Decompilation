// t145: art-free tests of C00091 (Common_QueueTreesOfHandleNodeList_C00091, src/common/w_t145_common.cpp) and C00988
// (CGalaxyAngel2::vfn_1, src/game/w_t145_small.cpp). Each case runs as a guest entry (through the call-in thunk) and as a C++ call.
// C00091's elements are queued through the real Common_QueueTreeOfWord30_C00090 on the handle table world of tests/w_t131_common_tests.cpp
// (queued nodes are observed through the object notification stub, stub 0); the heap releases of both are compared with the same
// calls made directly on an identical heap. g_env.ctx, the arena and the runtime are restored on every path (EnvGuard).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t145.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t128_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        int report(const char *name, int failuresBefore, int checksBefore)
        {
            std::printf("[t145] %s %s: %d checks\n", name, GA2_DISC_NAME, ::ga2test::counters().checks - checksBefore);
            return ::ga2test::counters().failures - failuresBefore;
        }
        std::vector<uint8_t> bytes(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        // The object world of tests/w_t131_common_tests.cpp: four objects (slots 0 .. 3 of the handle table kTab) whose queueing notifies
        // them once (stub 0, argument object + 0x20); slots 4 .. 7 hold node 0, node 2, nothing, node 3 (generations 0x51 .. 0x54).
        // tree: node 0 (root) -> children n1, n2 (chain by +0); n1 -> child n3.
        constexpr uint32_t kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kVt = 0x00922000u;
        constexpr uint32_t kObjects = 0x00920000u, kNodes = 0x00930000u;
        constexpr uint32_t objectOf(uint32_t i) { return kObjects + 0x100u * i; }
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x100u * i; }
        constexpr uint32_t handleOf(uint32_t gen, uint32_t index) { return (gen << 16) | index; }

        void world()
        {
            put32(kData_Ptr_C00091_HandleTables_t145, kTab);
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
                put32(nodeOf(i) + 0x30u, handleOf(0x40u + i, i));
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
        std::vector<uint32_t> visits(std::initializer_list<uint32_t> nodes)
        {
            std::vector<uint32_t> out;
            for (uint32_t n : nodes)
                out.push_back(objectOf(n) + 0x20u);
            return out;
        }

        constexpr uint32_t kSelfObj = 0x00950000u, kHolder = 0x00960000u, kElements = 0x00961000u;
        constexpr uint32_t elementOf(uint32_t k) { return kElements + 0x100u * k; }

        struct ListCase
        {
            const char *name;
            uint32_t selfHandle;
            bool holderInSlot6;            // slot 6 (generation 0x53) holds the holder node, else it is empty
            std::vector<uint32_t> handles; // the handle word +0x30 of each list element, in list order
            std::vector<uint32_t> expect;  // the nodes whose tree is queued, in order
        };
    }

    int runW145QueueTreesOfHandleNodeList()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        const uint32_t self6 = handleOf(0x53u, 6u);
        const std::vector<ListCase> cases = {
            {"two elements: node 3, node 2", self6, true, {handleOf(0x54u, 7u), handleOf(0x52u, 5u)}, {3u, 2u}},
            {"an element that resolves nothing between two", self6, true, {handleOf(0x52u, 5u), 0u, handleOf(0x54u, 7u)}, {2u, 3u}},
            {"the root of the tree", self6, true, {handleOf(0x51u, 4u)}, {3u, 1u, 2u, 0u}},
            {"empty list", self6, true, {}, {}},
            {"generation mismatch of the handle", handleOf(0x63u, 6u), true, {handleOf(0x54u, 7u)}, {}},
            {"handle 0", 0u, true, {handleOf(0x54u, 7u)}, {}},
            {"index out of range", handleOf(0x53u, 0x20u), true, {handleOf(0x54u, 7u)}, {}},
            {"empty slot", self6, false, {handleOf(0x54u, 7u)}, {}},
        };
        for (bool guest : {true, false})
            for (const ListCase &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                world();
                put32(kSelfObj + 0x30u, c.selfHandle);
                if (c.holderInSlot6)
                    put32(kFirst + 4u * 6u, kHolder);
                for (uint32_t o = 0; o < 0x40u; o += 4u)
                    put32(kHolder + o, 0u);
                for (size_t k = 0; k < c.handles.size(); ++k)
                {
                    put32(elementOf(static_cast<uint32_t>(k)), k + 1u < c.handles.size() ? elementOf(static_cast<uint32_t>(k) + 1u) : 0u);
                    put32(elementOf(static_cast<uint32_t>(k)) + 0x30u, c.handles[k]);
                }
                put32(kHolder + 0x10u, c.handles.empty() ? 0u : elementOf(0u));
                const std::vector<uint8_t> tableBefore = bytes(kTab, 0x1430u);
                const uint32_t pointerBefore = get32(kData_Ptr_C00091_HandleTables_t145);
                (void)invoke<&Common_QueueTreesOfHandleNodeList_C00091>(env, guest, kAddr_Common_QueueTreesOfHandleNodeList_C00091,
                                                                        gptr<void>(kSelfObj));
                std::vector<uint32_t> want;
                for (uint32_t n : c.expect)
                    want.push_back(objectOf(n) + 0x20u);
                GA2T_CHECK(visited() == want);
                GA2T_CHECK(bytes(kTab, 0x1430u) == tableBefore);
                GA2T_CHECK(get32(kData_Ptr_C00091_HandleTables_t145) == pointerBefore);
                // the frame (0x30): the handle words +0 / +4, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28
                GA2T_CHECK(get32(kStack - 0x30u) == c.selfHandle && get32(kStack - 0x2cu) == c.selfHandle);
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == pattern(18) &&
                           get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        // the table pointer variable per disc, from the lui / addiu pair of the listing
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Ptr_C00091_HandleTables_t145 == 0x2b0000u + 0x64c0u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Ptr_C00091_HandleTables_t145 == 0x2d0000u + 0x29c0u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Ptr_C00091_HandleTables_t145 == 0x2b0000u + 0x7fc0u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Ptr_C00091_HandleTables_t145 == 0x2e0000u + 0xa40u);
#else
        GA2T_CHECK(kData_Ptr_C00091_HandleTables_t145 == 0x2d0000u + 0x3a40u);
#endif
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145QueueTreesOfHandleNodeList);

    // The first call creates the table object: C00059(0x144C) from the default heap, Common_InitRaHandleTables_C00077, stored in the
    // pointer variable (still zero). The same two calls are made on an identical heap for the expected object, variable and heap image.
    int runW145QueueTreesCreateTable()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u;
        for (bool guest : {true, false})
            for (uint32_t handle : {0u, 0x00510004u})
            {
                std::vector<uint8_t> nativeHeap, oracleHeap, nativeTable, oracleTable;
                uint32_t nativeGlobal = 0u, oracleGlobal = 0u;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedHeap(kData_Heap_Default, kPool, kPoolSize);
                    put32(kData_Ptr_C00091_HandleTables_t145, 0u);
                    put32(kSelfObj + 0x30u, handle);
                    (void)invoke<&Common_QueueTreesOfHandleNodeList_C00091>(env, guest, kAddr_Common_QueueTreesOfHandleNodeList_C00091,
                                                                            gptr<void>(kSelfObj));
                    nativeGlobal = get32(kData_Ptr_C00091_HandleTables_t145);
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
                    const uint32_t made = C00059(0x144Cu).addr;
                    Common_InitRaHandleTables_C00077(gptr<void>(made));
                    oracleGlobal = made;
                    oracleTable = bytes(made, 0x144Cu);
                    oracleHeap = bytes(kPool, kPoolSize + 0x40u);
                }
                GA2T_CHECK(nativeGlobal != 0u && nativeGlobal == oracleGlobal);
                GA2T_CHECK(nativeTable == oracleTable);
                GA2T_CHECK(nativeHeap == oracleHeap);
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145QueueTreesCreateTable);

    // ------------------------------------------------------------------------------------------------ C00988
    namespace
    {
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u;
        std::vector<uint8_t> heapImage()
        {
            std::vector<uint8_t> image = bytes(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = bytes(kPool, kPoolSize + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
        struct Layout
        {
            uint32_t self, block, buffer;
        };
        // self (0x40 bytes): the sub object words +0 .. +0xc null, +0x10 the buffer (or null), +0x14 / +0x18 markers, +0x1c the block (or null)
        Layout layoutOf(bool hasBlock, bool hasBuffer)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            const auto allocate = [](uint32_t size) {
                return C00022(gptr<void>(kData_Heap_Default), size, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
            };
            Layout l{};
            l.self = allocate(0x40u);
            l.block = allocate(0x40u);
            l.buffer = allocate(0x40u);
            for (uint32_t o = 0; o < 0x40u; o += 4u)
                put32(l.self + o, 0x2468ace0u + o);
            for (uint32_t o = 0; o < 0x10u; o += 4u)
                put32(l.self + o, 0u);
            put32(l.self + 0x10u, hasBuffer ? l.buffer : 0u);
            put32(l.self + 0x1cu, hasBlock ? l.block : 0u);
            put32(kData_Word_C00314_Clear_t131, 0x77777777u);
            return l;
        }
    }

    int runW145GalaxyAngel2Vfn1()
    {
        EnvGuard guard;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        const uint32_t flagValues[] = {0u, 1u, 2u, 3u, 0x80000000u, 0x80000001u, 0xfffffffeu, 0xffffffffu};
        for (bool guest : {true, false})
            for (bool hasBlock : {false, true})
                for (bool hasBuffer : {false, true})
                    for (uint32_t flags : flagValues)
                    {
                        std::vector<uint8_t> nativeHeap, oracleHeap, nativeSelf, oracleSelf;
                        uint64_t nativeResult = 0u, oracleResult = 0u;
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            const Layout l = layoutOf(hasBlock, hasBuffer);
                            nativeResult = invoke<&CGalaxyAngel2_vfn_1>(env, guest, kAddr_CGalaxyAngel2_vfn_1, gptr<void>(l.self), flags);
                            nativeHeap = heapImage();
                            nativeSelf = bytes(l.self, 0x40u);
                            GA2T_CHECK(get32(kData_Word_C00314_Clear_t131) == 0u);
                            // the frame (0x20): s0 +0, s1 +8, s2 +0x10, ra +0x18
                            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) &&
                                       get64(kStack - 0x10u) == pattern(18) && get64(kStack - 8u) == kReturn);
                            GA2T_CHECK(env.preserved() && entered(env, guest));
                            if ((flags & 1u) == 0u)
                            {
                                GA2T_CHECK(nativeResult == 0u);
                                // self stays: the second vtable word at +0x18, the block word cleared, +0x14 set by CGameFrame::vfn_1
                                GA2T_CHECK(get32(l.self + 0x18u) == kData_Vtbl_CGalaxyAngel2_Second_t145);
                                GA2T_CHECK(get32(l.self + 0x1cu) == 0u);
                                GA2T_CHECK(get32(l.self + 0x14u) == kData_Ptr_Vtbl_CGameFrame_t131);
                            }
                        }
                        {
                            // the listing's calls in order on an identical heap: C00060(block) when set, the block word cleared, CGameFrame::vfn_1(self, 0),
                            // then C00060(self) when bit 0 of flags is set
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            const Layout l = layoutOf(hasBlock, hasBuffer);
                            put32(l.self + 0x14u, kData_Vtbl_CGalaxyAngel2_t145);
                            put32(l.self + 0x18u, kData_Vtbl_CGalaxyAngel2_Second_t145);
                            if (hasBlock)
                            {
                                (void)C00060(gptr<void>(l.block));
                                put32(l.self + 0x1cu, 0u);
                            }
                            CGameFrame_vfn_1(gptr<void>(l.self), 0u);
                            oracleResult = (flags & 1u) != 0u ? C00060(gptr<void>(l.self)) : 0u;
                            oracleHeap = heapImage();
                            oracleSelf = bytes(l.self, 0x40u);
                        }
                        GA2T_CHECK(nativeHeap == oracleHeap);
                        GA2T_CHECK(nativeSelf == oracleSelf);
                        GA2T_CHECK(nativeResult == oracleResult);
                    }
        // the two vtable words per disc, from the lui / addiu pairs of the listings
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Vtbl_CGalaxyAngel2_t145 == 0x2d0000u + 0x42e0u && kData_Vtbl_CGalaxyAngel2_Second_t145 == 0x2d0000u + 0x4308u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Vtbl_CGalaxyAngel2_t145 == 0x2f0000u + 0x8e0u && kData_Vtbl_CGalaxyAngel2_Second_t145 == 0x2f0000u + 0x908u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Vtbl_CGalaxyAngel2_t145 == 0x2d0000u + 0x5de0u && kData_Vtbl_CGalaxyAngel2_Second_t145 == 0x2d0000u + 0x5e08u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Vtbl_CGalaxyAngel2_t145 == 0x300000u - 0x1620u && kData_Vtbl_CGalaxyAngel2_Second_t145 == 0x300000u - 0x15f8u);
#else
        GA2T_CHECK(kData_Vtbl_CGalaxyAngel2_t145 == 0x2f0000u + 0x19a0u && kData_Vtbl_CGalaxyAngel2_Second_t145 == 0x2f0000u + 0x19c8u);
#endif
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW145GalaxyAngel2Vfn1);
}
GA2_END_DISC_NS
