// t181 test support: the node pools the release natives give their nodes back to, and the default heap.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t40.h"
#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace t181test
{
    using namespace ::t115test;
    using ::ga2::gptr;

    constexpr uint32_t kSelf = 0x00900000u, kPoolNodes = 0x00a00000u, kCgPoolMemory = 0x00a10000u, kCgNodes = 0x00a20000u,
                       kHeapBlock = 0x00b00000u, kHeapSize = 0x00040000u;

    // The shared node pool (C00038): a chain of free nodes, so the n-th released value ends up in node n at +8.
    inline void seedNodePool()
    {
        const uint32_t pool = kData_Obj_NodePool_C00038;
        for (uint32_t i = 0; i < 0x400u; ++i)
            put32(kPoolNodes + 0x20u * i + 0x10u, kPoolNodes + 0x20u * (i + 1u));
        put32(pool + 8u, kPoolNodes);
        put32(pool + 0xcu, 0u);
        put32(pool + 0x10u, 0u);
        put32(pool + 0x14u, 0u);
    }
    inline std::vector<uint32_t> released()
    {
        std::vector<uint32_t> values;
        for (uint32_t i = 0; i < get32(kData_Obj_NodePool_C00038 + 0x10u); ++i)
            values.push_back(get32(kPoolNodes + 0x20u * i + 8u));
        return values;
    }

    // CG nodes of type 3 (no extra release) linked into scratch words of their own; C00549 returns them to its pool.
    inline uint32_t cgNode(uint32_t i)
    {
        const uint32_t node = kCgNodes + 0x40u * i;
        put32(node, node + 0x20u);
        put32(node + 4u, node + 0x30u);
        put32(node + 8u, 3u);
        return node;
    }
    inline void seedCgPool()
    {
        const uint32_t pool = kData_Pool_CgNodes_t173;
        AxlFixedMemPool_Init(gptr<void>(pool), kCgPoolMemory, 0x400, 0x40);
        put32(pool + 0xcu, 0u);
        put32(pool + 0x10u, 0u);
    }
    // the CG nodes given back, in the order of the calls
    inline std::vector<uint32_t> freedCg()
    {
        std::vector<uint32_t> nodes;
        for (uint32_t node = get32(kData_Pool_CgNodes_t173 + 0x10u); node != 0u && nodes.size() < 64u; node = get32(node))
            nodes.insert(nodes.begin(), node);
        return nodes;
    }

    inline void seedDefaultHeap() { seedHeap(kData_Heap_t181, kHeapBlock, kHeapSize); }
    // the heap's count of bytes in use
    inline uint32_t heapUsed() { return get32(kData_Heap_t181 + 0x34u); }
    inline uint32_t heapTake(uint32_t bytes)
    {
        put32(0x00930300u, 0u);
        return C00022(gptr<void>(kData_Heap_t181), bytes, 0x10u, gptr<const char>(0x00930300u),
                      gptr<const char>(0x00930300u), 1u)
            .addr;
    }

    // one case: a machine with the pools and the heap, registers patterned
    struct Fixture
    {
        Env env;
        Fixture()
        {
            if (!env.ok)
                return;
            std::memset(mem(kSelf), 0, 0x3000u);
            seedNodePool();
            seedCgPool();
            seedDefaultHeap();
            env.prepare();
        }
    };
}
GA2_END_DISC_NS
