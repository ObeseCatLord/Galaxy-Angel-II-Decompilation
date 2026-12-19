// t135: art-free tests of the game natives C02971 and C02974 (fade nodes of the model-collection resource cache), C03222
// (AdvMode::CResourceDB::vfn_1) and C02684 (owned-object release). Each case runs as a guest entry and as a C++ call; the stubs of
// tests/w_t115_support.h stand for the jalr targets. Expected values are written out from the instruction listings; the heap effects
// of the releases are those of the same C00024 / C00060 calls replayed on a snapshot of the heap (the return values of those two
// read the EE timer and are not compared). The per-disc numbers are checked against the listings' lui / addiu pairs.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t135.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t54.h"
#include "ga2/data_addr_wave_t65.h"
#include "w_t129_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;
    using ::t129test::CtxGuard;

    namespace
    {
        constexpr uint32_t L135g(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_2cca6c_t135 == L135g(0x2D, -0x3594));
        static_assert(kData_Vtable_CResourceDB_2d5bc8_t135 == L135g(0x2D, 0x5BC8) && kData_Object_Heap_2b6420_t135 == L135g(0x2B, 0x6420));
        static_assert(kData_Data_Name_2e43d0_t135 == L135g(0x2E, 0x43D0));
        constexpr uint32_t kLow = 0x320u, kHigh = 0x180u, kTableOffset = 0x174u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_2cca6c_t135 == L135g(0x2F, -0x7044));
        static_assert(kData_Vtable_CResourceDB_2d5bc8_t135 == L135g(0x2F, 0x23E0) && kData_Object_Heap_2b6420_t135 == L135g(0x2D, 0x2920));
        static_assert(kData_Data_Name_2e43d0_t135 == L135g(0x30, 0x1AA0));
        constexpr uint32_t kLow = 0x360u, kHigh = 0x190u, kTableOffset = 0x178u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_2cca6c_t135 == L135g(0x2D, -0x1A74));
        static_assert(kData_Vtable_CResourceDB_2d5bc8_t135 == L135g(0x2D, 0x7710) && kData_Object_Heap_2b6420_t135 == L135g(0x2B, 0x7F20));
        static_assert(kData_Data_Name_2e43d0_t135 == L135g(0x2E, 0x6070));
        constexpr uint32_t kLow = 0x320u, kHigh = 0x180u, kTableOffset = 0x174u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_2cca6c_t135 == L135g(0x2F, 0x7070));
        static_assert(kData_Vtable_CResourceDB_2d5bc8_t135 == L135g(0x30, 0x620) && kData_Object_Heap_2b6420_t135 == L135g(0x2E, 0x9A0));
        static_assert(kData_Data_Name_2e43d0_t135 == L135g(0x31, 0x110));
        constexpr uint32_t kLow = 0x380u, kHigh = 0x190u, kTableOffset = 0x178u;
#else
        static_assert(kData_Ptr_2cca6c_t135 == L135g(0x2F, -0x5F94));
        static_assert(kData_Vtable_CResourceDB_2d5bc8_t135 == L135g(0x2F, 0x34A0) && kData_Object_Heap_2b6420_t135 == L135g(0x2D, 0x39A0));
        static_assert(kData_Data_Name_2e43d0_t135 == L135g(0x30, 0x2ED0));
        constexpr uint32_t kLow = 0x360u, kHigh = 0x190u, kTableOffset = 0x178u;
#endif
        static_assert(kData_Object_Heap_2b6420_t135 == kData_Heap_Default);

        float fbits(uint32_t b) { return floatOf(b); }
        uint32_t bitsf(float f) { return floatBitsOf(f); }

        constexpr uint32_t kMgr = 0x00900000u, kNode = 0x00910000u, kPrev = 0x00920000u, kNext = 0x00930000u, kVt = 0x00940000u,
                           kHolder = 0x00950000u, kTable = 0x00960000u, kFree = 0x00970000u;

        // The chain of nodes (+0x70 previous, +0x74 next) of a manager: the list at manager + 0x60 has the free word +8 and the head +0xC.
        void chainSetup(uint32_t previous, uint32_t next)
        {
            put32(kNode + 0x70u, previous);
            put32(kNode + 0x74u, next);
            put32(kPrev + 0x70u, 0x11111111u);
            put32(kPrev + 0x74u, kNode);
            put32(kNext + 0x70u, kNode);
            put32(kNext + 0x74u, 0x22222222u);
            put32(kMgr + 0x68u, kFree);
            put32(kMgr + 0x6Cu, 0x33333333u);
        }
        // the listing's unlinking, written out per case
        void chainCheck(uint32_t previous, uint32_t next, bool unlinked)
        {
            if (!unlinked)
            {
                GA2T_CHECK(get32(kMgr + 0x68u) == kFree && get32(kMgr + 0x6Cu) == 0x33333333u);
                GA2T_CHECK(get32(kNode + 0x70u) == previous && get32(kNode + 0x74u) == next);
                GA2T_CHECK(get32(kPrev + 0x74u) == kNode && get32(kNext + 0x70u) == kNode);
                return;
            }
            if (next == 0u && previous == 0u)
                GA2T_CHECK(get32(kMgr + 0x6Cu) == 0u);
            else if (next == 0u)
                GA2T_CHECK(get32(previous + 0x74u) == 0u && get32(kMgr + 0x6Cu) == 0x33333333u);
            else if (previous == 0u)
                GA2T_CHECK(get32(kMgr + 0x6Cu) == next && get32(next + 0x70u) == 0u);
            else
                GA2T_CHECK(get32(next + 0x70u) == previous && get32(previous + 0x74u) == next && get32(kMgr + 0x6Cu) == 0x33333333u);
            GA2T_CHECK(get32(kNode + 0x74u) == kFree && get32(kMgr + 0x68u) == kNode);
        }

        // ================================================================ C02971
        struct AnchoredCase
        {
            float fade = 0.5f;
            float dt = 0.03125f;
            uint32_t previous = 0, next = 0;
            int16_t adjust = -0x18;
        };

        void anchoredCase(const AnchoredCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            chainSetup(c.previous, c.next);
            put32(kNode + 0x78u, kVt);
            put16(kVt + 0x18u, static_cast<uint16_t>(c.adjust));
            put32(kVt + 0x1Cu, stubAddress(0));
            put32(kData_Ptr_2cca6c_t135, kHolder);
            put32(kHolder + 12u + kTableOffset, kTable);
            const float pos[3] = {10.1f, -4.2f, 3.3f}, hi[3] = {0.5f, 2.25f, -7.125f}, lo[3] = {0.1f, -3.3f, 1.7f};
            for (unsigned i = 0; i < 3u; ++i)
            {
                put32(kNode + 4u * i, bitsf(pos[i]));
                put32(kTable + kHigh + 4u * i, bitsf(hi[i]));
                put32(kTable + kLow + 4u * i, bitsf(lo[i]));
            }
            put32(kNode + 0x40u, bitsf(c.fade));
            put32(kNode + 0x44u, 0xAAAAAAAAu);
            put32(kNode + 0x48u, 0xBBBBBBBBu);
            const float savedF20 = env.ctx.f[20];
            const float dtArg = c.dt;
            invoke<&Game_UpdateAnchoredNode_C02971>(env, guest, kAddr_Game_UpdateAnchoredNode_C02971, gptr<void>(kMgr), gptr<void>(kNode), dtArg);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const bool moved = !(c.fade == 0.0f);
            for (unsigned i = 0; i < 3u; ++i)
            {
                float expected = pos[i];
                if (moved)
                {
                    float d = hi[i];
                    d = d - lo[i];
                    expected = expected + d;
                }
                GA2T_CHECK(get32(kNode + 4u * i) == bitsf(expected));
            }
            const float remaining = 1.0f - c.fade;
            GA2T_CHECK(get32(kNode + 0x44u) == bitsf(remaining) && get32(kNode + 0x48u) == bitsf(remaining));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (seen.size() == 1u)
            {
                GA2T_CHECK(seen[0].a0 == sx(kNode + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                GA2T_CHECK(seen[0].f12 == bitsf(c.dt) && seen[0].f20 == bitsf(c.dt));
                GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == pattern(17) && seen[0].frame[2] == kReturn);
                GA2T_CHECK(static_cast<uint32_t>(seen[0].frame[3]) == bitsf(savedF20));
            }
            chainCheck(c.previous, c.next, 1.0f <= c.fade);
            GA2T_CHECK(env.preserved());
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // ================================================================ C02974
        struct FadingCase
        {
            float a[4] = {1.0f, 2.0f, 3.0f, 4.0f};
            float b[4] = {0.5f, -0.25f, 1.5f, 6.0f};
            float time = 0.0f;
            uint32_t previous = 0, next = 0;
            int16_t adjust = 0x40;
        };

        void fadingCase(const FadingCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            chainSetup(c.previous, c.next);
            put32(kNode + 0x78u, kVt);
            put16(kVt + 0x18u, static_cast<uint16_t>(c.adjust));
            put32(kVt + 0x1Cu, stubAddress(0));
            for (unsigned i = 0; i < 4u; ++i)
            {
                put32(kNode + 0x10u + 4u * i, bitsf(c.a[i]));
                put32(kNode + 0x20u + 4u * i, bitsf(c.b[i]));
            }
            put32(kNode + 0x40u, bitsf(c.time));
            put32(kNode + 0x44u, 0xAAAAAAAAu);
            put32(kNode + 0x48u, 0xBBBBBBBBu);
            const float scale = 2.5f;
            put32(kNode + 0x4Cu, bitsf(scale));
            invoke<&Game_UpdateFadingNode_C02974>(env, guest, kAddr_Game_UpdateFadingNode_C02974, gptr<void>(kMgr), gptr<void>(kNode));
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            // vmul.xyz, then x += y, then x += z (each rounded to single precision, in the listing's order)
            const float px = c.a[0] * c.b[0], py = c.a[1] * c.b[1], pz = c.a[2] * c.b[2];
            float dot = px;
            dot = dot + py;
            dot = dot + pz;
            const float vf4[4] = {dot, py, pz, c.a[3]};
            GA2T_CHECK(std::memcmp(&env.ctx.vu0_vf[4], vf4, 16) == 0 && std::memcmp(&env.ctx.vu0_vf[5], c.b, 16) == 0);
            const float cleared[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            if (0.0f < dot)
            {
                GA2T_CHECK(std::memcmp(mem(kNode + 0x10u), cleared, 16) == 0 && std::memcmp(mem(kNode + 0x20u), cleared, 16) == 0);
            }
            else
            {
                GA2T_CHECK(std::memcmp(mem(kNode + 0x10u), c.a, 16) == 0 && std::memcmp(mem(kNode + 0x20u), c.b, 16) == 0);
            }
            float fade = 1.0f;
            if (5.0f < c.time)
            {
                float f0 = c.time - 5.0f;
                f0 = f0 / 6.0f;
                fade = 1.0f - f0;
            }
            GA2T_CHECK(get32(kNode + 0x44u) == bitsf(fade));
            GA2T_CHECK(get32(kNode + 0x48u) == bitsf(scale * fade));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (seen.size() == 1u)
            {
                GA2T_CHECK(seen[0].a0 == sx(kNode + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == pattern(17) && seen[0].frame[2] == kReturn);
            }
            chainCheck(c.previous, c.next, 11.0f <= c.time);
            GA2T_CHECK(env.preserved());
        }
#endif
    }

    int runW135FadeNodes()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            // C02971: the fade time zero (also -0.0) leaves the position; below 1.0 and from 1.0 the node leaves the chain
            for (const float fade : {0.0f, -0.0f, 0.5f, 0.999f, 1.0f, 1.75f, -2.5f})
                for (const uint32_t previous : {0u, kPrev})
                    for (const uint32_t next : {0u, kNext})
                    {
                        AnchoredCase c;
                        c.fade = fade;
                        c.previous = previous;
                        c.next = next;
                        anchoredCase(c, guest);
                    }
            {
                AnchoredCase c;
                c.adjust = 0x1230;
                c.dt = -3.5f;
                anchoredCase(c, guest);
            }
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            // C02974: dot products above, at and below zero; the fade time on both sides of 5.0 and 11.0
            const float negative[4] = {-1.0f, 2.0f, 3.0f, 4.0f};
            for (const float time : {0.0f, 3.0f, 5.0f, 5.5f, 8.0f, 10.999f, 11.0f, 12.5f, 20.0f})
                for (const uint32_t previous : {0u, kPrev})
                    for (const uint32_t next : {0u, kNext})
                    {
                        FadingCase c;
                        c.time = time;
                        c.previous = previous;
                        c.next = next;
                        fadingCase(c, guest);
                    }
            {
                FadingCase c;
                std::memcpy(c.a, negative, 16);
                c.time = 6.0f;
                fadingCase(c, guest); // dot = -0.5 - 0.5 + 4.5 = 3.5: positive; flip it below
                c.b[2] = -3.0f;
                fadingCase(c, guest); // negative
                c.b[0] = 0.0f; c.b[1] = 0.0f; c.b[2] = 0.0f;
                fadingCase(c, guest); // zero: not cleared
                c.adjust = -0x10;
                c.time = 11.0f;
                fadingCase(c, guest);
            }
#endif
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135FadeNodes);

    // ==================================================================== heap releases
    namespace
    {
        constexpr uint32_t kHeapBlock = 0x00B00000u, kHeapBlockSize = 0x8000u, kHeapLow = kData_Heap_Default - 0xA0u;
        std::vector<uint8_t> snapMem(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint32_t allocateBlock(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
        }
        struct HeapState
        {
            std::vector<uint8_t> block, object;
        };
        HeapState snapHeap() { return {snapMem(kHeapBlock, kHeapBlockSize), snapMem(kHeapLow, 0x100)}; }
        void restoreHeap(const HeapState &s)
        {
            std::memcpy(mem(kHeapBlock), s.block.data(), s.block.size());
            std::memcpy(mem(kHeapLow), s.object.data(), s.object.size());
        }
        bool sameHeap(const HeapState &a, const HeapState &b) { return a.block == b.block && a.object == b.object; }

        // ================================================================ C03222
        void destructorCase(uint32_t flags, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedHeap(kData_Heap_Default, kHeapBlock, kHeapBlockSize);
            put32(kData_Label_VecAux8, 0u);
            const uint32_t self = allocateBlock(0x200u);
            std::memset(mem(self), 0, 0x200);
            uint32_t ranges[2], strings[5];
            for (unsigned i = 0; i < 2u; ++i)
            {
                ranges[i] = allocateBlock(0x20u);
                const uint32_t member = self + 0x13Cu - 0x10u * i;
                put32(member + 4u, ranges[i]);
                put32(member + 8u, ranges[i]);
            }
            for (unsigned i = 0; i < 5u; ++i)
            {
                strings[i] = allocateBlock(0x20u);
                const uint32_t member = self + 0xF4u - 0x38u * i;
                put32(member + 0x2Cu, strings[i]);
                put32(member + 0x30u, strings[i]);
            }
            const uint32_t header = allocateBlock(0x20u);
            put32(header + 4u, 0u);
            put32(header + 8u, header);
            put32(header + 0xCu, header);
            put32(self + 8u, header);
            put32(self + 0xCu, 0u);
            put32(self, 0x12345678u);
            const HeapState pre = snapHeap();
            const uint64_t got = invoke<&AdvMode_CResourceDB_vfn_1>(env, guest, kAddr_AdvMode_CResourceDB_vfn_1, int64_t{self}, uint64_t{flags});
            (void)got; // the result is a timer reading (C00024) or C00060's: not deterministic
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            if ((flags & 1u) == 0u)
                GA2T_CHECK(get32(self) == kData_Vtable_CResourceDB_2d5bc8_t135);
            std::memset(mem(self), 0, 0x200); // the freed object's payload: its words are the object's, not the heap's
            const HeapState after = snapHeap();
            // the replay: the two ranges, the five strings (last member first), the header block, then the object itself
            restoreHeap(pre);
            for (unsigned i = 0; i < 2u; ++i)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(ranges[i]), kData_Data_Name_2e43d0_t135, 0x86u);
            for (unsigned i = 0; i < 5u; ++i)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(strings[i]), kData_Data_Name_2e43d0_t135, 0x86u);
            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(header), kData_Data_Name_2e43d0_t135, 0x86u);
            if ((flags & 1u) != 0u)
                (void)C00060(gptr<void>(self));
            std::memset(mem(self), 0, 0x200);
            GA2T_CHECK(sameHeap(snapHeap(), after));
            GA2T_CHECK(!sameHeap(pre, after));
            GA2T_CHECK(env.preserved());
        }

    }

    int runW135ResourceDbDestructor()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            destructorCase(0u, guest);
            destructorCase(1u, guest);
            destructorCase(0xFFFFFFFEu, guest); // bit 0 clear
            destructorCase(0xFFFFFFFFu, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135ResourceDbDestructor);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        constexpr uint32_t kSlotOffsets[6] = {0x104u, 0x108u, 0xD0u, 0xD4u, 0xFCu, 0x100u};
        constexpr uint32_t kBufferWords[4] = {0x11Cu, 0x118u, 0x124u, 0x120u};

        // present: bit i set = the object word kSlotOffsets[i] is non-null
        void ownedCase(unsigned present, bool releaseRange, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedHeap(kData_Heap_Default, kHeapBlock, kHeapBlockSize);
            put32(kData_Label_VecAux8, 0u);
            constexpr uint32_t self = 0x00900000u, objects = 0x00910000u, tables = 0x00920000u;
            const uint32_t rangeBlock = allocateBlock(0x40u);
            uint32_t buffers[4];
            for (unsigned i = 0; i < 4u; ++i)
            {
                buffers[i] = allocateBlock(0x20u);
                put32(self + kBufferWords[i], buffers[i]);
            }
            for (unsigned r = 0; r < 4u; ++r)
            {
                const uint32_t range = self + 0x60u + (r == 0 ? 0u : r == 1 ? 0x24u : r == 2 ? 0x4Cu : 0x78u);
                put32(range + 0x1Cu, 2u); // bit 1 set: the range storage is left alone
            }
            if (releaseRange)
            {
                put32(self + 0x60u + 4u, rangeBlock);
                put32(self + 0x60u + 8u, rangeBlock);
                put32(self + 0x60u + 0x1Cu, 0u);
            }
            for (unsigned i = 0; i < 6u; ++i)
            {
                const uint32_t object = objects + 0x100u * i, table = tables + 0x40u * i;
                if ((present >> i) & 1u)
                {
                    put32(self + kSlotOffsets[i], object);
                    put32(object + 0x20u, table);
                    put16(table + 8u, static_cast<uint16_t>(0x10 * static_cast<int>(i) - 0x20));
                    put32(table + 0xCu, stubAddress(i % kStubs));
                }
                else
                    put32(self + kSlotOffsets[i], 0u);
            }
            const HeapState pre = snapHeap();
            invoke<&Game_ReleaseOwnedObjects_C02684>(env, guest, kAddr_Game_ReleaseOwnedObjects_C02684, gptr<void>(self));
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const auto &seen = stubs().seen;
            unsigned n = 0;
            for (unsigned i = 0; i < 6u; ++i)
            {
                GA2T_CHECK(get32(self + kSlotOffsets[i]) == 0u);
                if (!((present >> i) & 1u))
                    continue;
                GA2T_CHECK(seen.size() > n);
                if (seen.size() <= n)
                    break;
                GA2T_CHECK(seen[n].stub == i % kStubs);
                GA2T_CHECK(seen[n].a0 == sx(objects + 0x100u * i + static_cast<uint32_t>(0x10 * static_cast<int>(i) - 0x20)));
                GA2T_CHECK(seen[n].a1 == 3u && seen[n].sp == kStack - 0x20u - kCalloutGap);
                GA2T_CHECK(seen[n].frame[0] == pattern(16) && seen[n].frame[1] == pattern(17) && seen[n].frame[2] == pattern(18) &&
                           seen[n].frame[3] == kReturn);
                ++n;
            }
            GA2T_CHECK(seen.size() == n);
            GA2T_CHECK(get32(self + 0x60u + 0x1Cu) == 2u);
            const HeapState after = snapHeap();
            restoreHeap(pre);
            if (releaseRange)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(rangeBlock), kData_Str_Repalloc_t65, 0x86u);
            for (unsigned i = 0; i < 4u; ++i)
                (void)C00060(gptr<void>(buffers[i]));
            GA2T_CHECK(sameHeap(snapHeap(), after));
            GA2T_CHECK(!sameHeap(pre, after));
            GA2T_CHECK(env.preserved());
        }
    }

    int runW135ReleaseOwnedObjects()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            ownedCase(0x3Fu, false, guest);
            ownedCase(0x00u, false, guest);
            ownedCase(0x2Au, false, guest);
            ownedCase(0x15u, true, guest);
            ownedCase(0x01u, true, guest);
            ownedCase(0x20u, false, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135ReleaseOwnedObjects);
#endif
}
GA2_END_DISC_NS
