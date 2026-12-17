// Art-free tests of the wave t46 small natives (C06353, C04219, C04221), compiled once per disc. Expected values are worked out
// from the instruction listings: the callees' documented effects are Game_SetFloat90And94_C02282 (+0x90 and +0x94 take the float
// bits, +0x98 is cleared) and the node pool push of C00038 (the node at the free head gets +0 0, +4 the owner tag, +8 the released
// node, +0xc 2, +0x10 the old used head; free head, used head, count and high-water mark follow).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_t36_support.h"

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
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kChild = 0x00808000u;
        constexpr uint32_t kSlot = 0x00809000u;
        constexpr uint32_t kNodes = 0x00c02000u; // free pool entries, 0x100 apart
        constexpr uint32_t kReleased = 0x00c03000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t entry(uint32_t i) { return kNodes + 0x100u * i; }

        // The owner tag the release routine passes to the pool (the address 0x20 before C00195 on that disc).
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag = 0x10b888u;
        constexpr uint32_t kStride = 0x14u, kChildOffset = 0x80Cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag = 0x10b908u;
        constexpr uint32_t kStride = 0x14u, kChildOffset = 0x80Cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTag = 0x10b8f0u;
        constexpr uint32_t kStride = 0x1Cu, kChildOffset = 0xCC4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTag = 0x10b8f0u;
        constexpr uint32_t kStride = 0x1Cu, kChildOffset = 0xEB0u;
#else
        constexpr uint32_t kTag = 0x10b8f0u;
        constexpr uint32_t kStride = 0x1Cu, kChildOffset = 0xCC4u;
#endif
        constexpr uint32_t kPool = kData_Obj_NodePool_C00038;

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00f00000));
        }
        // Free list of 4 entries, empty used list, count 1 with high-water mark 1.
        void seedPool()
        {
            for (uint32_t i = 0; i < 4; ++i)
                W32(entry(i) + 0x10, i < 3 ? entry(i + 1) : 0u);
            W32(kPool + 8, entry(0));
            W32(kPool + 0xC, 0x5555u);
            W32(kPool + 0x10, 1u);
            W32(kPool + 0x14, 1u);
        }
        // `k` nodes have been released in order (node i = kReleased + 0x10 * i).
        bool poolAfter(uint32_t k, uint32_t firstNode)
        {
            bool ok = R32(kPool + 8) == entry(k) && R32(kPool + 0x10) == 1u + k && R32(kPool + 0x14) == 1u + k;
            ok = ok && R32(kPool + 0xC) == (k ? entry(k - 1) : 0x5555u);
            for (uint32_t i = 0; i < k; ++i)
                ok = ok && R32(entry(i)) == 0u && R32(entry(i) + 4) == kTag && R32(entry(i) + 8) == firstNode + 0x10u * i &&
                     R32(entry(i) + 0xC) == 2u && R32(entry(i) + 0x10) == (i ? entry(i - 1) : 0x5555u);
            return ok;
        }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
    }

    int runWT46SmallTests()
    {
        const int before = counters().failures;

        // C06353: the child at the per-disc offset gets +0x90/+0x94 = bits of t and +0x98 = 0; nothing else changes.
        {
            const uint32_t patterns[] = {0x3fc00000u, 0xbf800000u, 0x80000000u, 0x7f7fffffu, 0x00000000u, 0x7fc00001u, 0xdeadbeefu};
            for (uint32_t bits : patterns)
            {
                begin();
                std::memset(mem(kChild), 0xa5, 0x100);
                W32(kSelf + kChildOffset, kChild);
                W32(kSelf + 0x80C, kChildOffset == 0x80Cu ? kChild : 0x1234u);
                W32(kSelf + 0xCC4, kChildOffset == 0xCC4u ? kChild : 0x1234u);
                W32(kSelf + 0xEB0, kChildOffset == 0xEB0u ? kChild : 0x1234u);
                const auto childBefore = snap(kChild, 0x100);
                float t;
                std::memcpy(&t, &bits, 4);
                Game_SetChildFloat90And94_C06353(gptr<void>(kSelf), t);
                auto expected = childBefore;
                std::memcpy(&expected[0x90], &bits, 4);
                std::memcpy(&expected[0x94], &bits, 4);
                std::memset(&expected[0x98], 0, 4);
                GA2T_CHECK(snap(kChild, 0x100) == expected);
                GA2T_CHECK(R32(kSelf + kChildOffset) == kChild);
            }
        }

        // C04219: a zero slot is left alone (no pool access); a node is released through the pool and the slot is cleared.
        {
            begin();
            seedPool();
            W32(kSlot, 0u);
            const auto poolBefore = snap(kPool, 0x20);
            const auto nodesBefore = snap(kNodes, 0x400);
            Game_ReleasePoolNodeInSlot_C04219(gptr<void>(kSelf), gptr<void>(kSlot));
            GA2T_CHECK(snap(kPool, 0x20) == poolBefore && snap(kNodes, 0x400) == nodesBefore && R32(kSlot) == 0u);
            W32(kSlot, kReleased);
            Game_ReleasePoolNodeInSlot_C04219(gptr<void>(0), gptr<void>(kSlot));
            GA2T_CHECK(R32(kSlot) == 0u && poolAfter(1, kReleased));
            // a second call with the slot now cleared changes nothing
            Game_ReleasePoolNodeInSlot_C04219(gptr<void>(0), gptr<void>(kSlot));
            GA2T_CHECK(poolAfter(1, kReleased));
        }

        // C04221: the members at +0x74 and +0x74 + stride go to the pool in order; +0x60 and +0x48 are cleared; +0x54 zero
        // leaves the nested vector alone; neighbouring words stay.
        {
            for (unsigned mask = 0; mask < 4; ++mask)
            {
                begin();
                seedPool();
                std::memset(mem(kSelf), 0x11, 0x200);
                W32(kSelf + 0x54, 0u);
                W32(kSelf + 0x60, 0x6060u);
                W32(kSelf + 0x48, 0x4848u);
                const uint32_t a = kSelf + 0x74u, b = kSelf + 0x74u + kStride;
                W32(a, (mask & 1u) ? kReleased : 0u);
                W32(b, (mask & 2u) ? kReleased + 0x10u : 0u);
                // the first node released is the first nonzero member
                const uint32_t first = (mask & 1u) ? kReleased : kReleased + 0x10u;
                const auto selfBefore = snap(kSelf, 0x200);
                Game_ReleaseMembers_C04221(gptr<void>(kSelf));
                auto expected = selfBefore;
                for (uint32_t off : {0x60u, 0x48u, 0x74u, 0x74u + kStride})
                    std::memset(&expected[off], 0, 4);
                GA2T_CHECK(snap(kSelf, 0x200) == expected);
                const uint32_t released = ((mask & 1u) ? 1u : 0u) + ((mask & 2u) ? 1u : 0u);
                if (mask == 3)
                {
                    // the second node follows the first in the used list
                    GA2T_CHECK(R32(entry(0) + 8) == kReleased && R32(entry(1) + 8) == kReleased + 0x10u);
                    GA2T_CHECK(R32(kPool + 0xC) == entry(1) && R32(kPool + 0x10) == 3u && R32(entry(1) + 0x10) == entry(0));
                }
                else if (released == 1)
                {
                    GA2T_CHECK(R32(entry(0) + 8) == first && R32(entry(0) + 4) == kTag && R32(kPool + 0x10) == 2u &&
                               R32(kPool + 8) == entry(1) && R32(kPool + 0xC) == entry(0));
                }
                else
                {
                    GA2T_CHECK(R32(kPool + 8) == entry(0) && R32(kPool + 0x10) == 1u && R32(kPool + 0xC) == 0x5555u);
                }
            }
            // a negative (sign-extended) pool node pointer: the node word has bit 31 set, the whole register is nonzero
            begin();
            seedPool();
            W32(kSelf + 0x74, 0x80001000u);
            Game_ReleaseMembers_C04221(gptr<void>(kSelf));
            GA2T_CHECK(R32(kSelf + 0x74) == 0u && R32(entry(0) + 8) == 0x80001000u);
        }

        // C04221, +0x54 nonzero: the nested vector object is destroyed with flags 3 (Game_DestroyNestedVector_C04191: the empty
        // vector releases nothing, bit 0 releases the object itself through C00060 on the default heap), then the word is cleared.
        {
            begin();
            ::t36test::RuntimeScope scope(installContext());
            GA2T_CHECK(scope.ready);
            installContext().r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00f00000));
            ::t36test::seedHeap(kData_Heap_Default, 0x00a00000u, 0x2000u);
            seedPool();
            const uint32_t obj = C00022(gptr<void>(kData_Heap_Default), 0x40u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
            GA2T_CHECK(obj != 0u);
            std::memset(mem(obj), 0, 0x40);
            std::memset(mem(kSelf), 0, 0x200);
            W32(kSelf + 0x54, obj);
            W32(kSelf + 0x60, 7u);
            W32(kSelf + 0x48, 9u);
            const auto heapBefore = snap(0x00a00000u, 0x2000u);
            const auto heapObjBefore = snap(kData_Heap_Default - 0xa0u, 0x100);
            C00060(gptr<void>(obj));
            const auto heapExpected = snap(0x00a00000u, 0x2000u);
            const auto heapObjExpected = snap(kData_Heap_Default - 0xa0u, 0x100);
            GA2T_CHECK(heapExpected != heapBefore || heapObjExpected != heapObjBefore); // the release is observable
            std::memcpy(mem(0x00a00000u), heapBefore.data(), heapBefore.size());
            std::memcpy(mem(kData_Heap_Default - 0xa0u), heapObjBefore.data(), heapObjBefore.size());
            Game_ReleaseMembers_C04221(gptr<void>(kSelf));
            GA2T_CHECK(snap(0x00a00000u, 0x2000u) == heapExpected && snap(kData_Heap_Default - 0xa0u, 0x100) == heapObjExpected);
            GA2T_CHECK(R32(kSelf + 0x54) == 0u && R32(kSelf + 0x60) == 0u && R32(kSelf + 0x48) == 0u);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT46SmallTests);
}
GA2_END_DISC_NS
