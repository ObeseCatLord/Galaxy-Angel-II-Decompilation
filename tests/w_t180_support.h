// t180 test support: the node pool C00195 pushes into, the Cg node pool C00549 frees into, the default heap, all synthetic.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t40.h"
#include "w_t171_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace t180test
{
    using namespace t171test;

    constexpr uint32_t kNodes = 0x00700000u, kCg = 0x00c00000u, kCgLinks = 0x00c80000u, kHeap = 0x00a00000u,
                       kHeapSize = 0x4000u;

    // The node pool gets 64 free records (chained through +0x10); a release puts its payload at +8 of the next one.
    inline void initNodePool()
    {
        const uint32_t pool = kData_Obj_NodePool_C00038;
        put32(pool + 8u, kNodes);
        for (uint32_t o = 0xcu; o <= 0x14u; o += 4u)
            put32(pool + o, 0u);
        for (uint32_t i = 0; i < 64u; ++i)
            put32(kNodes + 0x20u * i + 0x10u, i == 63u ? 0u : kNodes + 0x20u * (i + 1u));
    }
    inline std::vector<uint32_t> releasedNodes()
    {
        std::vector<uint32_t> out;
        for (uint32_t i = 0; i < 64u && get32(kNodes + 0x20u * i + 8u) != 0u; ++i)
            out.push_back(get32(kNodes + 0x20u * i + 8u));
        return out;
    }

    inline uint32_t cgNode(uint32_t i) { return kCg + 0x40u * i; }
    // Cg nodes of type 3 (C00549 only unlinks and frees them), each between its own two link cells.
    inline void initCgPool()
    {
        const uint32_t pool = kData_Pool_CgNodes_t173;
        AxlFixedMemPool_Init(gptr<void>(pool), kCg, 0x40 * 64, 0x40);
        put32(pool + 0xcu, 0u);
        put32(pool + 0x10u, 0u);
        for (uint32_t i = 0; i < 64u; ++i)
        {
            put32(cgNode(i), kCgLinks + 0x20u * i);
            put32(cgNode(i) + 4u, kCgLinks + 0x20u * i + 0x10u);
            put32(cgNode(i) + 8u, 3u);
        }
    }
    // The freed Cg nodes in the order of their release.
    inline std::vector<uint32_t> releasedCg()
    {
        std::vector<uint32_t> out;
        uint32_t node = get32(kData_Pool_CgNodes_t173 + 0x10u);
        for (uint32_t i = 0; i < get32(kData_Pool_CgNodes_t173 + 0xcu); ++i, node = get32(node))
            out.insert(out.begin(), node);
        return out;
    }

    inline void initHeap() { seedHeap(kData_Heap_Default, kHeap, kHeapSize); }
    inline uint32_t block(uint32_t bytes = 0x40u)
    {
        return C00022(gptr<void>(kData_Heap_Default), bytes, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
    }
    // The default heap's object and its block. The C00195 node pool object lies beside the heap object (inside the range), so
    // it is left out of the image and of the restore.
    inline std::vector<uint8_t> heapImage()
    {
        const uint32_t from = kData_Heap_Default - 0x100u, pool = kData_Obj_NodePool_C00038;
        std::vector<uint8_t> image(mem(from), mem(from) + 0x300u);
        for (uint32_t i = 0; i < 0x18u; ++i)
            if (pool + i >= from && pool + i < from + 0x300u)
                image[pool + i - from] = 0u;
        image.insert(image.end(), mem(kHeap), mem(kHeap) + kHeapSize + 0x40u);
        return image;
    }
    inline void restoreHeap(const std::vector<uint8_t> &image)
    {
        const uint32_t from = kData_Heap_Default - 0x100u, pool = kData_Obj_NodePool_C00038;
        for (uint32_t i = 0; i < 0x300u; ++i)
            if (from + i < pool || from + i >= pool + 0x18u)
                mem(from + i)[0] = image[i];
        std::memcpy(mem(kHeap), image.data() + 0x300u, image.size() - 0x300u);
    }
}
GA2_END_DISC_NS
