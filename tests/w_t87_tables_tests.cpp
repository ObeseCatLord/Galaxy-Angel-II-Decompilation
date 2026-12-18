// Art-free test of the wave t87 table release C01764 (src/game/w_t87_tables.cpp), compiled once per disc. The two table forms (zettai
// and mugen-2: bucket count from the word +4, tables at +0x24 / +0x14; the other discs: the word +0xc, tables at +0x2c / +0x1c)
// are built on the seeded default heap with real C00062 / C00024 / C06382; the expected heap and object images are made by running
// the listing's sequence of calls by hand on an identical build.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t87.h"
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
        uint32_t R32t(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32t(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void restoreHeap87(const std::vector<uint8_t> &img)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300u);
            std::memcpy(mem(kBlock57), img.data() + 0x300u, img.size() - 0x300u);
        }
    }

    int runW87ReleaseBucketTables()
    {
        const int before = counters().failures;
        // the heap and the file string of the listing are the repalloc objects of the per-disc tables
        GA2T_CHECK(kData_Heap_2b6420 == kData_Heap_Default);
        constexpr uint32_t kSelf = 0x00800000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCountOff = 4u, kFirst = 0x24u, kSecond = 0x14u;
        // ((n + 7, or n + 14 when negative) >> 3) + 1 with floor division
        auto buckets = [](int32_t n) {
            const int32_t s = n + 7 < 0 ? n + 14 : n + 7;
            const int32_t floorDiv = s >= 0 ? s / 8 : -((-s + 7) / 8);
            return floorDiv + 1;
        };
        const int32_t counts[] = {-20, -15, -9, -1, 0, 9, 17, 25};
#else
        constexpr uint32_t kCountOff = 0xCu, kFirst = 0x2Cu, kSecond = 0x1Cu;
        auto buckets = [](int32_t n) { return n; };
        const int32_t counts[] = {-3, 0, 1, 2, 3, 4};
#endif
        Env57 env;
        for (const int32_t n : counts)
        {
            const int32_t nb = buckets(n);
            const uint32_t all = nb > 0 ? (1u << nb) - 1u : 0u;
            const uint32_t maskPairs[][2] = {{all, all}, {0u, all}, {all, 0u}, {0x5u & all, 0xAu & all}, {0xAu & all, 0x5u & all}, {0u, 0u}};
            for (const auto &masks : maskPairs)
                for (const uint32_t variant : {0u, 1u, 2u})
                    for (const uint32_t flags : {0u, 1u, 0xFFFFFFFEu, 0x80000001u})
                        for (const bool objectWord : {false, true})
                        {
                            env.reseed();
                            std::memset(mem(kSelf), 0x33, 0x80);
                            const uint32_t slots = nb > 0 ? static_cast<uint32_t>(nb) : 1u;
                            W32t(kSelf + kCountOff, static_cast<uint32_t>(n));
                            // the first table: one 0x20 byte block per set bit
                            const uint32_t first = allocate57(4u * slots).addr;
                            for (uint32_t i = 0; i < slots; ++i)
                                W32t(first + 4 * i, (masks[0] >> i & 1u) ? allocate57(0x20u).addr : 0u);
                            // the second table: bucket arrays of (i + variant) % 3 elements, each element's payload a list header with
                            // (i + e + variant) % 3 nodes
                            const uint32_t second = allocate57(4u * slots).addr;
                            for (uint32_t i = 0; i < slots; ++i)
                            {
                                if (!(masks[1] >> i & 1u))
                                {
                                    W32t(second + 4 * i, 0u);
                                    continue;
                                }
                                const uint32_t k = (i + variant) % 3u;
                                const uint32_t block = allocate57(8u + 8u * k).addr;
                                W32t(block, k);
                                W32t(block + 4, 0x7000u + i);
                                for (uint32_t e = 0; e < k; ++e)
                                {
                                    const uint32_t element = block + 8u + 8u * e;
                                    const uint32_t header = allocate57(0x20u).addr;
                                    const uint32_t nodes = (i + e + variant) % 3u;
                                    uint32_t at = header;
                                    for (uint32_t m = 0; m < nodes; ++m)
                                    {
                                        const uint32_t node = allocate57(0x40u + 0x10u * m).addr;
                                        W32t(at, node);
                                        W32t(node + 4, at);
                                        at = node;
                                    }
                                    W32t(at, header);
                                    W32t(header + 4, at);
                                    W32t(element, 0x9000u + e);
                                    W32t(element + 4, header);
                                }
                                W32t(second + 4 * i, block + 8u);
                            }
                            W32t(kSelf + kFirst, first);
                            W32t(kSelf + kSecond, second);
                            W32t(kSelf + 0, objectWord ? allocate57(0x30u).addr : 0u);
                            const auto startHeap = heapImage57();
                            const auto startSelf = snapshot57(kSelf, 0x80);
                            const uint64_t result = Game_ReleaseBucketTables_C01764(gptr<void>(kSelf), flags);
                            const auto mineHeap = heapImage57();
                            const auto mineSelf = snapshot57(kSelf, 0x80);
                            // the listing's sequence of calls on an identical state
                            restoreHeap87(startHeap);
                            std::memcpy(mem(kSelf), startSelf.data(), 0x80);
                            uint64_t want = 0;
                            for (int32_t i = 0; i < nb; ++i)
                                if (const uint32_t block = R32t(first + 4u * static_cast<uint32_t>(i)))
                                    (void)C00062(gptr<void>(block));
                            (void)C00062(gptr<void>(first));
                            for (int32_t i = 0; i < nb; ++i)
                            {
                                const uint32_t array = R32t(second + 4u * static_cast<uint32_t>(i));
                                if (array == 0u)
                                    continue;
                                const uint32_t count = R32t(array - 8u);
                                for (uint32_t e = count; e-- > 0;)
                                {
                                    const uint32_t element = array + 8u * e;
                                    Game_ReleaseListNodes_C06382(gptr<void>(element));
                                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(R32t(element + 4)), kData_File_2e0140, 0x86u);
                                }
                                (void)C00062(gptr<void>(array - 8u));
                            }
                            (void)C00062(gptr<void>(second));
                            if (const uint32_t object = R32t(kSelf))
                                (void)C00062(gptr<void>(object));
                            if (flags & 1u)
                                want = C00060(gptr<void>(kSelf));
                            GA2T_CHECK(result == want);
                            GA2T_CHECK(mineHeap == heapImage57());
                            GA2T_CHECK(mineSelf == snapshot57(kSelf, 0x80));
                            if (nb > 0 || flags != 0u)
                                GA2T_CHECK(mineHeap != startHeap);
                            if ((flags & 1u) == 0u)
                                GA2T_CHECK(result == 0u);
                        }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87ReleaseBucketTables);
}
GA2_END_DISC_NS
