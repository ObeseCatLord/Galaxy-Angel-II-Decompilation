// t233 test support: the t213 image comparison plus the pieces the t233 cases share (key list, CG nodes, vtables).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t233.h"
#include "w_t157_support.h"
#include "w_t213_support.h"

GA2_BEGIN_DISC_NS
namespace t233test
{
    using namespace t213test;

    constexpr uint32_t kObj233 = 0x00700000u, kList233 = 0x00704000u, kTables233 = 0x00710000u, kTex233 = 0x00712000u,
                       kBody233 = 0x00720000u, kVtable233 = 0x00720800u, kRecord233 = 0x00721000u, kHeaderAt233 = 0x00721800u,
                       kParent233 = 0x00722000u, kCg233 = 0x00730000u, kCgHead233 = 0x00731000u, kClumps233 = 0x00740000u,
                       kVectors233 = 0x00750000u, kPanels233 = 0x00752000u, kBuffer233 = 0x00760000u;

    inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // both sides of a comparison (first in every seed): read-only data as origcheck's original gets it, quiet stubs
    inline void begin()
    {
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        stubs().effect = nullptr;
        put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
    }
    // handle table whose slot 1 (generation 7) holds `value`
    inline void handles(uint32_t value)
    {
        std::memset(mem(kTables233), 0, 0x400u);
        put32(kTables233 + 4u, kTables233 + 0x100u);
        put32(kTables233 + 8u, kTables233 + 0x108u);
        put32(kTables233 + 0x14u, kTables233 + 0x120u);
        put32(kTables233 + 0x18u, kTables233 + 0x128u);
        put32(kTables233 + 0x104u, value);
        put32(kTables233 + 0x124u, 7u);
        put32(kTables233 + 0x20u, kTables233 + 0x200u);
        put32(kTables233 + 0x24u, kTables233 + 0x200u);
        put32(kTables233 + 0x28u, kTables233 + 0x210u);
        put32(kTables233 + 0x2cu, kTables233 + 0x220u);
        put32(kData_Ptr_HandleTables_t105, kTables233);
    }
    // the holder's key list with one node holding `key`; `global` is the holder pointer word
    inline void keyList(uint32_t global, uint32_t key)
    {
        constexpr uint32_t kHolderAt = kList233 + 0x200u;
        std::memset(mem(kList233), 0, 0x300u);
        const uint32_t node = t181test::heapTake(0x10u), sentinel = kList233 + 0x100u;
        put32(global, kHolderAt);
        put32(kHolderAt + 4u, kList233);
        put32(kList233 + 0x2cu, sentinel);
        put32(sentinel, node);
        put32(sentinel + 4u, node);
        put32(node, sentinel);
        put32(node + 4u, sentinel);
        put32(node + 8u, key);
    }
    inline bool keyListEmpty() { return get32(kList233 + 0x100u) == kList233 + 0x100u; }
    // CG nodes of type 3 (released by unlinking and returning them to the node pool) in one ring headed by kCgHead233
    constexpr uint32_t cgNode(uint32_t i) { return kCg233 + 0x40u * i; }
    inline void cgRing(uint32_t count)
    {
        std::memset(mem(kCg233), 0, 0x200u);
        std::memset(mem(kCgHead233), 0, 0x40u);
        put32(kData_Pool_CgNodes_t173, kCg233);
        put32(kData_Pool_CgNodes_t173 + 4u, 0x40u);
        put32(kData_Pool_CgNodes_t173 + 8u, 8u);
        put32(kData_Pool_CgNodes_t173 + 0xcu, 0u);
        put32(kData_Pool_CgNodes_t173 + 0x10u, 0u);
        uint32_t previous = kCgHead233;
        for (uint32_t i = 0; i < count; ++i)
        {
            put32(cgNode(i) + 8u, 3u);
            put32(previous, cgNode(i));
            put32(cgNode(i) + 4u, previous);
            previous = cgNode(i);
        }
        put32(previous, kCgHead233);
        put32(kCgHead233 + 4u, previous);
    }
    inline uint32_t cgFree() { return get32(kData_Pool_CgNodes_t173 + 0xcu); }
    inline bool argsAre(size_t i, uint64_t a0, uint64_t a1)
    {
        return stubs().seen.size() > i && stubs().seen[i].a0 == a0 && stubs().seen[i].a1 == a1;
    }
}
GA2_END_DISC_NS
