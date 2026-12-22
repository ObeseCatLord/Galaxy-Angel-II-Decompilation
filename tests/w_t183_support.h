// t183 test support: CG nodes in the real node pool, pool-node push records, a heap with real blocks and AGI images.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/data_addr_wave_t40.h"
#include "w_t171_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace t183test
{
    using namespace t171test;

    constexpr uint32_t kCgNodes = 0x00a00000u, kSentinels = 0x00a40000u;
    constexpr uint32_t kPushNodes = 0x00a60000u, kBlocks = 0x00b00000u, kBlocksSize = 0x20000u;

    // The CG node pool with `count` nodes of 0x80 bytes, each allocated, type 3 (nothing more to release) and linked
    // alone to its own sentinel, so a released node leaves the sentinel pointing at itself.
    struct CgNodes
    {
        std::vector<uint32_t> nodes;
        explicit CgNodes(uint32_t count)
        {
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_CgNodes_t183), kCgNodes, count * 0x80u, 0x80);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t node = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_CgNodes_t183)).addr;
                const uint32_t sentinel = kSentinels + 8u * i;
                put32(node, sentinel);
                put32(node + 4u, sentinel);
                put32(node + 8u, 3u);
                put32(sentinel, node);
                put32(sentinel + 4u, node);
                nodes.push_back(node);
            }
        }
        bool released(uint32_t i) const
        {
            const uint32_t s = kSentinels + 8u * i;
            return get32(s) == s && get32(s + 4u) == s;
        }
        bool linked(uint32_t i) const { return get32(kSentinels + 8u * i) == nodes[i]; }
        static uint32_t freeCount() { return get32(kData_Pool_CgNodes_t183 + 0xcu); }
        // the free list from its head: the released nodes, the last released first
        std::vector<uint32_t> freeList() const
        {
            std::vector<uint32_t> out;
            uint32_t p = get32(kData_Pool_CgNodes_t183 + 0x10u);
            for (uint32_t i = 0; i < freeCount(); ++i, p = get32(p))
                out.push_back(p);
            return out;
        }
    };

    // The pool C00195 pushes to: `count` free nodes chained through +0x10.
    inline void seedPushPool(uint32_t count = 0x80u)
    {
        const uint32_t pool = kData_Obj_NodePool_C00038;
        for (uint32_t i = 0; i < count; ++i)
            put32(kPushNodes + 0x20u * i + 0x10u, i + 1u < count ? kPushNodes + 0x20u * (i + 1u) : 0u);
        put32(pool + 8u, kPushNodes);
        put32(pool + 0xcu, 0u);
        put32(pool + 0x10u, 0u);
        put32(pool + 0x14u, 0u);
    }
    // The values pushed (node +8), in push order.
    inline std::vector<uint32_t> pushed()
    {
        const uint32_t pool = kData_Obj_NodePool_C00038;
        std::vector<uint32_t> out;
        for (uint32_t i = 0; i < get32(pool + 0x10u); ++i)
            out.push_back(get32(kPushNodes + 0x20u * i + 8u));
        return out;
    }

    inline void seedDefaultHeap() { seedHeap(kData_Heap_Default_t183, kBlocks, kBlocksSize); }
    inline uint32_t heapBlock(uint32_t size)
    {
        static const uint32_t kName = 0x00a7f000u;
        put32(kName, 0u);
        return C00022(gptr<void>(kData_Heap_Default_t183), size, 0x10u, gptr<const char>(kName), gptr<const char>(kName), 1u).addr;
    }
    // the heap's bookkeeping words: equal again once every block taken since the snapshot has been released
    inline std::vector<uint32_t> heapState()
    {
        std::vector<uint32_t> out;
        for (uint32_t offset = 0x20u; offset <= 0x48u; offset += 4u)
            if (offset != 0x30u)
                out.push_back(get32(kData_Heap_Default_t183 + offset));
        return out;
    }

    // What AxlTexCreateFromAGI needs: the error strings, format names, the texture and raster pools and the list.
    constexpr uint32_t kTexEntries = 0x00a90000u;
    inline void seedTextures(uint32_t entries)
    {
        text(kData_Str_AgiError_t171, "E:%s ");
        text(kData_Str_AgiName_t171, "agi");
        text(kData_Str_AgiNoName_t171, "noname");
        text(kData_Str_AgiWidth_t171, "width %s %s %d;");
        text(kData_Str_AgiSize_t171, "size %s %d;");
        text(kData_Str_AgiNoTexture_t171, "notex;");
        text(kData_Str_AgiNoRaster_t171, "noras;");
        text(kData_Str_ImagePrefix_t171, "I:");
        for (uint32_t i = 0; i < 40u; ++i)
        {
            text(kTexEntries + 0x2000u + 8u * i, format("f%u", i).c_str());
            put32(kData_Tbl_PsmNames_t171 + 4u * i, kTexEntries + 0x2000u + 8u * i);
        }
        AxlFixedMemPool_Init(gptr<void>(kData_TexPool_t171), kTexEntries, entries * 0x60u, 0x60);
        AxlFixedMemPool_Init(gptr<void>(kData_RasterPool_t171), kTexEntries + 0x1000u, 0x200, 0x20);
        put32(kData_TexList_t171, kData_TexList_t171);
        put32(kData_TexList_t171 + 4u, kData_TexList_t171);
    }
    // one raster record at +8 of an image without a clut
    inline void image(uint32_t at, uint32_t offset, uint8_t fmt, uint16_t width, uint16_t height)
    {
        put16(at + 4u, 1u);
        put16(at + 6u, 0u);
        put32(at + 8u, offset);
        mem(at + 14u)[0] = fmt;
        put16(at + 0x18u, width);
        put16(at + 0x1au, height);
    }
}
GA2_END_DISC_NS
