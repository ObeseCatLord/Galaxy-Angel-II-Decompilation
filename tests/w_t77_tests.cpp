// Art-free tests of the wave t77 natives (compiled once per disc): the entry clearing C06748, the element extent C04194, the
// release wrappers C01294 / C01186 / C02254, the Cg bits by time C01410, the entry float spread C01219, the list entry selection
// C02092, the model object construction C02341, the scene state reset C07300, the large object axis set-up C07295 and the random
// stream seek C02930 (src/game/w_t77_small.cpp, w_t77_calls.cpp). Expected values are worked out from the instruction listings
// (dossiers); callees that do real work (the heap releases, C01138, the large object reset, sin / cos, the rotation, the random
// generator) run for real in the listing's order on the same memory image.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t68.h"
#include "ga2/data_addr_wave_t77.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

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
        struct CtxGuard77
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard77()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        [[maybe_unused]] float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        [[maybe_unused]] std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        [[maybe_unused]] void put(uint32_t a, const std::vector<uint8_t> &s) { std::memcpy(mem(a), s.data(), s.size()); }
        [[maybe_unused]] void beginCtx77()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        constexpr uint32_t kSelf = 0x00800000u;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06748
    int runW77ClearSixEntryWords()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        for (uint32_t self : {kSelf, kSelf + 0x1234u})
        {
            installArena();
            std::memset(mem(self - 0x20), 0xCD, 0x200);
            const auto start = snap(self - 0x20, 0x200);
            const uint32_t r = Game_ClearSixEntryWords_C06748(gptr<void>(self));
            GA2T_CHECK(r == 0xFFFFFFFFu);
            // the words +0 and +0xc of the entries at +8, +0x18 .. +0x58 are zero, every other byte is as it was
            auto expected = start;
            for (uint32_t i = 0; i < 6; ++i)
                for (uint32_t w : {0u, 0xCu})
                    std::memset(&expected[0x20 + 8 + 0x10 * i + w], 0, 4);
            GA2T_CHECK(snap(self - 0x20, 0x200) == expected);
            GA2T_CHECK(R32(self + 8 + 0x50) == 0u && R32(self + 8 + 0x5C) == 0u && R32(self + 8 + 0x60) == 0xCDCDCDCDu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77ClearSixEntryWords);
#endif

    // ------------------------------------------------------------------------------------------------ C04194
    int runW77MaxElementExtent()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00801000u, kVec = 0x00810000u;
        struct Elem { uint8_t byte; int16_t half; };
        // entry `index` of the table holds the vector; the other entries point to a decoy vector of large values
        auto run = [&](const std::vector<Elem> &elems, uint32_t index, uint32_t slack, uint32_t beginOffset) {
            installArena();
            W32(kSelf + 4, kTable);
            for (uint32_t e = 0; e < 4; ++e)
            {
                W32(kTable + 0x10 * e + 4, kVec + 0x8000u);
                W32(kTable + 0x10 * e + 8, kVec + 0x8000u + 0x2A * 3);
            }
            for (uint32_t k = 0; k < 3; ++k)
            {
                W8(kVec + 0x8000u + 0x2A * k + 0x24, 0xFF);
                W16(kVec + 0x8000u + 0x2A * k + 0x28, 0x7FFF);
            }
            const uint32_t begin = kVec + beginOffset;
            W32(kTable + 0x10 * index + 4, begin);
            W32(kTable + 0x10 * index + 8, begin + 0x2A * static_cast<uint32_t>(elems.size()) + slack);
            for (uint32_t k = 0; k < elems.size(); ++k)
            {
                std::memset(mem(begin + 0x2A * k), 0x5A, 0x2A);
                W8(begin + 0x2A * k + 0x24, elems[k].byte);
                W16(begin + 0x2A * k + 0x28, static_cast<uint16_t>(elems[k].half));
            }
            const auto start = snap(0x00800000u, 0x20000u);
            const float r = Game_MaxElementExtent_C04194(gptr<void>(kSelf), index);
            GA2T_CHECK(snap(0x00800000u, 0x20000u) == start);
            // the model: the largest of byte + signed halfword over the elements, starting from 0
            int32_t best = 0;
            for (const Elem &e : elems)
                if (static_cast<int32_t>(e.byte) + e.half > best)
                    best = static_cast<int32_t>(e.byte) + e.half;
            GA2T_CHECK(bitsOf(r) == bitsOf(static_cast<float>(best)));
            return r;
        };
        GA2T_CHECK(run({}, 0, 0, 0) == 0.0f);                              // empty vector: no element is read
        GA2T_CHECK(run({{5, 10}}, 0, 0, 0) == 15.0f);                      // one element
        GA2T_CHECK(run({{5, 10}, {7, 4}, {1, 1}}, 2, 0, 0x100) == 15.0f);  // the first is the largest, index 2
        GA2T_CHECK(run({{1, 1}, {7, 4}, {0, 30}, {20, 5}}, 3, 0, 0) == 30.0f); // a later element wins
        GA2T_CHECK(run({{255, 32767}}, 1, 0, 0) == 33022.0f);              // the largest possible
        GA2T_CHECK(run({{0, -1}, {200, -200}, {3, -3}}, 0, 0, 0) == 0.0f); // every sum negative or zero: the result stays 0
        GA2T_CHECK(run({{255, -32768}, {1, -1}}, 1, 0, 0x40) == 0.0f);
        GA2T_CHECK(run({{10, -5}, {2, 2}, {3, 3}}, 0, 0, 0) == 6.0f);
        GA2T_CHECK(run({{4, 4}, {4, 4}}, 0, 0, 0) == 8.0f);                // equal sums (a tie replaces, same value)
        GA2T_CHECK(run({{1, 2}, {9, 9}, {1, 2}}, 0, 1, 0) == 18.0f);       // end - begin = 42 n + 1: (>> 1) gives the same count
        GA2T_CHECK(run({{1, 2}, {9, 9}, {50, 60}, {1, 2}}, 0, 1, 0) == 110.0f);
        // 64 elements
        std::vector<Elem> many;
        for (uint32_t k = 0; k < 64; ++k)
            many.push_back({static_cast<uint8_t>(k * 7u), static_cast<int16_t>(static_cast<int32_t>((k * 977u) % 400u) - 200)});
        run(many, 1, 0, 0x20);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77MaxElementExtent);

    namespace
    {
        // The state of the default heap and its pool (restoring it takes the heap back to a snapshot).
        struct HeapSnap77
        {
            std::vector<uint8_t> image;
        };
        void restoreHeap77(const std::vector<uint8_t> &img)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300u);
            std::memcpy(mem(t57env::kBlock57), img.data() + 0x300u, img.size() - 0x300u);
        }
    }

    // ------------------------------------------------------------------------------------------------ C01294
    int runW77ReleaseSelfIfFlag()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        using namespace t57env;
        for (uint32_t flags : {0u, 1u, 2u, 3u, 0x80000000u, 0x80000001u, 0xFFFFFFFEu, 0xFFFFFFFFu, 0x100u, 0x101u})
        {
            Env57 env;
            const uint32_t other = allocate57(0x40u).addr;
            const uint32_t self = allocate57(0x30u).addr;
            (void)other;
            const auto start = heapImage57();
            if (flags & 1u)
                (void)C00060(gptr<void>(self)); // the listing's tail call
            const auto expected = heapImage57();
            restoreHeap77(start);
            Game_ReleaseSelfIfFlag_C01294(gptr<void>(self), flags);
            GA2T_CHECK(heapImage57() == expected);
            GA2T_CHECK((heapImage57() == start) == ((flags & 1u) == 0u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77ReleaseSelfIfFlag);

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C01186
    int runW77ReleaseOmakeObjectMembers()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        using namespace t57env;
        GA2T_CHECK(kData_Heap_C01186 == kData_Heap_Default && kData_Heap_C01186 == 0x2e09a0u && kData_File_C01186 == 0x308580u);
        for (uint32_t flags : {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu})
            for (bool block : {false, true})
                for (bool member : {false, true})
                {
                    Env57 env;
                    const uint32_t self = allocate57(0x80u).addr;
                    const uint32_t blockAddr = block ? allocate57(0x40u).addr : 0u;
                    const uint32_t memberAddr = member ? allocate57(0x50u).addr : 0u;
                    std::memset(mem(self), 0x33, 0x80);
                    W32(self + 0x58, blockAddr);
                    W32(self + 0x34, memberAddr);
                    const auto start = heapImage57();
                    const auto selfStart = snap(self, 0x80);
                    // the listing: C00024(heap, [+0x58], file, 0x7d3); C00062([+0x34]) when set; C00060(self) when bit 0 is set
                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(blockAddr), kData_File_C01186, 0x7D3u);
                    if (memberAddr != 0u)
                        (void)C00062(gptr<void>(memberAddr));
                    uint64_t expectedResult = 0u;
                    if (flags & 1u)
                        expectedResult = C00060(gptr<void>(self));
                    const auto expected = heapImage57();
                    const auto selfExpected = snap(self, 0x80);
                    restoreHeap77(start);
                    put(self, selfStart);
                    const uint64_t r = Game_ReleaseOmakeObjectMembers_C01186(gptr<void>(self), flags);
                    GA2T_CHECK(heapImage57() == expected);
                    GA2T_CHECK(snap(self, 0x80) == selfExpected);
                    GA2T_CHECK(r == ((flags & 1u) ? expectedResult : 0u));
                    GA2T_CHECK(!(flags & 1u) || (heapImage57() != start));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77ReleaseOmakeObjectMembers);
#endif

    // ------------------------------------------------------------------------------------------------ C02254
    int runW77CUnitDataDestructor()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        using namespace t57env;
        for (uint32_t flags : {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu})
            for (bool payload : {false, true})
            {
                Env57 env;
                const uint32_t self = allocate57(0x40u).addr;
                const uint32_t blockAddr = payload ? allocate57(0x40u).addr : 0u;
                std::memset(mem(self), 0x44, 0x40);
                W32(self + 4, blockAddr);
                const auto start = heapImage57();
                const auto selfStart = snap(self, 0x40);
                // the listing: [self] = vtable; C00060([self + 4]); C00060(self) when bit 0 of flags is set
                uint64_t expectedResult = C00060(gptr<void>(blockAddr));
                W32(self, kData_VtblCUnitData_C02254);
                if (flags & 1u)
                    expectedResult = C00060(gptr<void>(self));
                const auto expected = heapImage57();
                const auto selfExpected = snap(self, 0x40);
                restoreHeap77(start);
                put(self, selfStart);
                const uint64_t r = CUnitData_vfn_1(gptr<void>(self), flags);
                GA2T_CHECK(heapImage57() == expected);
                GA2T_CHECK(snap(self, 0x40) == selfExpected);
                GA2T_CHECK(r == expectedResult);
                GA2T_CHECK(R32(self) == kData_VtblCUnitData_C02254 || (flags & 1u));
            }
        // the vtable constants of the listing per disc
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_VtblCUnitData_C02254 == 0x2d57a0u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_VtblCUnitData_C02254 == 0x2f1f78u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_VtblCUnitData_C02254 == 0x2d72e8u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_VtblCUnitData_C02254 == 0x3001b8u);
#else
        GA2T_CHECK(kData_VtblCUnitData_C02254 == 0x2f3038u);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77CUnitDataDestructor);

    // ------------------------------------------------------------------------------------------------ C01410
    int runW77SetCgBitsByTime()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        constexpr uint32_t kMgr = 0x00801000u, kObj = 0x00802000u, kDesc = 0x00803000u;
        // object: kind +8, flags +0x10, description pointer +0x28 (halfword +0xc = the duration in 1/60 s), time +0x30
        auto run = [&](int32_t kind, uint32_t objAddr, uint32_t flags, uint32_t timeBits, uint16_t units) {
            installArena();
            W32(kSelf, kMgr);
            W32(kSelf + 4, objAddr);
            W32(kObj + 8, static_cast<uint32_t>(kind));
            W32(kObj + 0x10, flags);
            W32(kObj + 0x28, kDesc);
            W16(kDesc + 0xC, units);
            W32(kObj + 0x30, timeBits);
            const auto start = snap(0x00800000u, 0x4000u);
            const uint32_t r = Game_SetCgBitsByTime_C01410(gptr<void>(kSelf));
            const auto after = snap(0x00800000u, 0x4000u);
            // the model: kind 4: time = word +0x30, duration = (float)units * (1/60 as the program has it); time < duration -> 3 else
            // 2; Cg_SetBits: bit 8 set, bit 9 = bit 0 of the argument, bit 10 = bit 1 of it; returns 1 (0 for another kind or no object)
            const float duration = (kind == 4 && objAddr != 0u) ? static_cast<float>(units) * fromBits(0x3C888888u) : 0.0f;
            const float time = (kind == 4 && objAddr != 0u) ? fromBits(timeBits) : 0.0f;
            const uint32_t bits = time < duration ? 3u : 2u;
            auto expected = start;
            uint32_t expectedResult = 0u;
            if (kind == 4 && objAddr != 0u)
            {
                const uint32_t f = (flags | 0x100u) & ~0x200u & ~0x400u;
                const uint32_t nf = f | ((bits & 1u) ? 0x200u : 0u) | ((bits & 2u) ? 0x400u : 0u);
                std::memcpy(&expected[kObj + 0x10 - 0x00800000u], &nf, 4);
                expectedResult = 1u;
            }
            GA2T_CHECK(after == expected);
            GA2T_CHECK(r == expectedResult);
            return bits;
        };
        const float second = static_cast<float>(60u) * fromBits(0x3C888888u);
        const uint32_t dur60 = bitsOf(second);
        GA2T_CHECK(run(4, kObj, 0u, 0u, 60) == 3u);                                            // time 0 < duration
        GA2T_CHECK(run(4, kObj, 0xFFFFFFFFu, bitsOf(0.25f), 60) == 3u);
        GA2T_CHECK(run(4, kObj, 0x12345678u, dur60 - 1u, 60) == 3u);                           // the float just below the duration
        GA2T_CHECK(run(4, kObj, 0x12345678u, dur60, 60) == 2u);                                // equal: not less
        GA2T_CHECK(run(4, kObj, 0x12345678u, dur60 + 1u, 60) == 2u);
        GA2T_CHECK(run(4, kObj, 0xAAAAAAAAu, bitsOf(100.0f), 60) == 2u);
        GA2T_CHECK(run(4, kObj, 0x00000700u, 0x80000000u, 0) == 2u);                           // duration 0, time -0: equal
        GA2T_CHECK(run(4, kObj, 0x00000000u, bitsOf(-1.0f), 0) == 3u);                         // negative time below duration 0
        GA2T_CHECK(run(4, kObj, 0x00000000u, bitsOf(-1.0f), 0xFFFF) == 3u);
        GA2T_CHECK(run(4, kObj, 0x00000000u, bitsOf(1000.0f), 0xFFFF) == 3u);                  // 65535 / 60 = 1092
        GA2T_CHECK(run(4, kObj, 0x00000000u, bitsOf(1100.0f), 0xFFFF) == 2u);
        // another kind, or no object: time and duration are 0, bits 2, Cg_SetBits does nothing and returns 0
        GA2T_CHECK(run(3, kObj, 0x12345678u, bitsOf(-1.0f), 60) == 2u);
        GA2T_CHECK(run(0, kObj, 0u, bitsOf(5.0f), 60) == 2u);
        GA2T_CHECK(run(4, 0u, 0x12345678u, bitsOf(-1.0f), 60) == 2u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77SetCgBitsByTime);

    // ------------------------------------------------------------------------------------------------ C01219
    int runW77SetEntryFloatAndUpdate()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 0x40u, kBase = 0x58u, kStride = 0x7Cu, kFloat = 0x60u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 0xE0u, kBase = 0xF8u, kStride = 0x8Cu, kFloat = 0x70u;
#else
        constexpr uint32_t kCount = 0xC0u, kBase = 0xD8u, kStride = 0x8Cu, kFloat = 0x70u;
#endif
        constexpr uint32_t kArray = 0x00810000u;
        // the entries start as a pattern of normal floats (the windows the callee computes)
        auto seed = [&](uint32_t count, uint32_t arrayAddr) {
            beginCtx77();
            std::memset(mem(kSelf), 0x11, 0x400);
            for (uint32_t i = 0; i < 6; ++i)
                for (uint32_t o = 0; o < kStride; o += 4)
                    WF(arrayAddr + i * kStride + o, 1.0f + 0.75f * static_cast<float>((o / 4 + i * 5) % 13));
            W32(kSelf + kCount, count);
            W32(kSelf + kBase, arrayAddr);
        };
        auto run = [&](uint32_t count, float value) {
            seed(count, kArray);
            const auto start = snap(0x00800000u, 0x20000u);
            // the listing: for each entry (counter below the count): [entry + kFloat] = value; C01138(entry)
            const int32_t n = static_cast<int32_t>(count);
            for (int32_t i = 0; i < n; ++i)
            {
                const uint32_t entry = kArray + static_cast<uint32_t>(i) * kStride;
                WF(entry + kFloat, value);
                C01138(gptr<void>(entry));
            }
            const auto expected = snap(0x00800000u, 0x20000u);
            put(0x00800000u, start);
            const uint32_t r = Game_SetEntryFloatAndUpdate_C01219(gptr<void>(kSelf), value);
            GA2T_CHECK(snap(0x00800000u, 0x20000u) == expected);
            GA2T_CHECK(r == (n <= 0 ? count : 0u));
            if (n > 0)
                GA2T_CHECK(R32(kArray + static_cast<uint32_t>(n - 1) * kStride + kFloat) == bitsOf(value));
        };
        for (uint32_t count : {0u, 1u, 2u, 5u})
            for (float value : {0.0f, 1.5f, -3.0f, 100.0f, 5.0f})
                run(count, value);
        // a count that is not positive: nothing is touched and the count is returned
        run(0xFFFFFFFFu, 2.0f);
        run(0x80000000u, 2.0f);
        // the count word is read again after every entry: the first entry's float overlaps it, so the value's bits (1) end the loop
        {
            seed(3u, kSelf + kCount - kFloat);
            const auto start = snap(0x00800000u, 0x20000u);
            const float one = fromBits(1u);
            const uint32_t entry0 = kSelf + kCount - kFloat;
            WF(entry0 + kFloat, one);
            C01138(gptr<void>(entry0)); // counter 1, count now 1: the loop ends after the first entry
            const auto expected = snap(0x00800000u, 0x20000u);
            put(0x00800000u, start);
            const uint32_t r = Game_SetEntryFloatAndUpdate_C01219(gptr<void>(kSelf), one);
            GA2T_CHECK(r == 0u);
            GA2T_CHECK(snap(0x00800000u, 0x20000u) == expected);
            GA2T_CHECK(R32(kSelf + kCount) == 1u);
            // the second entry (entry0 + stride) is untouched
            GA2T_CHECK(snap(entry0 + kStride, kStride) == std::vector<uint8_t>(start.begin() + (entry0 + kStride - 0x00800000u),
                                                                              start.begin() + (entry0 + 2 * kStride - 0x00800000u)));
        }
        // the base word is read again too: the first entry's float overlaps it; the value 0x00900000 as float moves the second entry
        {
            const uint32_t entry0 = kSelf + kBase - kFloat;
            seed(2u, entry0);
            const auto start = snap(0x00800000u, 0x20000u);
            const float moved = fromBits(0x00810000u + 0x2000u); // the new base address as float bits
            WF(entry0 + kFloat, moved);
            C01138(gptr<void>(entry0));
            const uint32_t newBase = R32(kSelf + kBase);
            GA2T_CHECK(newBase == 0x00812000u);
            WF(newBase + kStride + kFloat, moved);
            C01138(gptr<void>(newBase + kStride));
            const auto expected = snap(0x00800000u, 0x20000u);
            put(0x00800000u, start);
            const uint32_t r = Game_SetEntryFloatAndUpdate_C01219(gptr<void>(kSelf), moved);
            GA2T_CHECK(r == 0u);
            GA2T_CHECK(snap(0x00800000u, 0x20000u) == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77SetEntryFloatAndUpdate);

    // ------------------------------------------------------------------------------------------------ C02092
    int runW77SelectUsableListEntry()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kIndex = 0x9DCu, kCount = 0x9E0u, kList = 0x9C8u, kW364 = 0x364u, kW1D0 = 0x1D0u, kSel = 0x2FCu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIndex = 0xBCCu, kCount = 0xBD0u, kList = 0xBB8u, kW364 = 0x3ECu, kW1D0 = 0x208u, kSel = 0x360u;
#else
        constexpr uint32_t kIndex = 0xACCu, kCount = 0xAD0u, kList = 0xAB8u, kW364 = 0x3BCu, kW1D0 = 0x204u, kSel = 0x340u;
#endif
        constexpr uint32_t kObjects = 0x00820000u; // entry objects, 0x1000 apart
        struct Obj { uint32_t w364; uint32_t w1d0; bool null; };
        // entries 0 .. n-1; `index` and `count` words; expected result, index after and selected entry (index in the list or -1: none)
        auto run = [&](const std::vector<Obj> &objs, uint32_t index, uint32_t count, uint32_t expectResult, uint32_t expectIndex,
                       int32_t expectSelected) {
            installArena();
            W32(kSelf + kIndex, index);
            W32(kSelf + kCount, count);
            W32(kSelf + kSel, 0xDEADBEEFu);
            for (uint32_t k = 0; k < objs.size(); ++k)
            {
                const uint32_t o = kObjects + 0x1000u * k;
                W32(o + kW364, objs[k].w364);
                W32(o + kW1D0, objs[k].w1d0);
                W32(kSelf + kList + 4 * k, objs[k].null ? 0u : o);
            }
            const auto start = snap(0x00800000u, 0x30000u);
            const uint32_t r = Game_SelectUsableListEntry_C02092(gptr<void>(kSelf));
            GA2T_CHECK(r == expectResult);
            GA2T_CHECK(R32(kSelf + kIndex) == expectIndex);
            if (expectSelected >= 0)
                GA2T_CHECK(R32(kSelf + kSel) == (objs[static_cast<uint32_t>(expectSelected)].null ? 0u : kObjects + 0x1000u * expectSelected));
            else
                GA2T_CHECK(R32(kSelf + kSel) == 0xDEADBEEFu);
            // only the index and the selected words change
            auto expected = start;
            const uint32_t idxNow = R32(kSelf + kIndex), selNow = R32(kSelf + kSel);
            std::memcpy(&expected[kSelf + kIndex - 0x00800000u], &idxNow, 4);
            std::memcpy(&expected[kSelf + kSel - 0x00800000u], &selNow, 4);
            GA2T_CHECK(snap(0x00800000u, 0x30000u) == expected);
        };
        const Obj good{1u, 1u, false}, zero364{0u, 5u, false}, zeroD0{7u, 0u, false}, negD0{7u, 0x80000000u, false}, maxD0{0xFFFFFFFFu, 0x7FFFFFFFu, false};
        const Obj nullObj{0u, 0u, true};
        // the entry at the index is usable: selected, the index stays
        run({good, good, good}, 0, 3, 1, 0, 0);
        run({good, good, good}, 2, 3, 1, 2, 2);
        run({nullObj, maxD0, good}, 1, 3, 1, 1, 1);
        // an index at or above the count: nothing at all
        run({good, good, good}, 3, 3, 0, 3, -1);
        run({good, good, good}, 4, 3, 0, 4, -1);
        run({good, good, good}, 0, 0, 0, 0, -1);
        run({good}, 0xFFFFFFFFu, 1, 0, 0xFFFFFFFFu, -1);
        // a null entry, a zero word +0x364, a zero / negative word +0x1d0: the index moves on and the next entry is selected unchecked
        run({nullObj, good, good}, 0, 3, 1, 1, 1);
        run({nullObj, nullObj, good}, 0, 3, 1, 1, 1);        // the next entry (null here) is selected as it is
        run({nullObj, zero364, good}, 0, 3, 1, 1, 1);        // an unusable next entry is selected as well
        run({zero364, good, good}, 0, 3, 1, 1, 1);
        run({zeroD0, nullObj, good}, 0, 3, 1, 1, 1);
        run({negD0, good, good}, 0, 3, 1, 1, 1);
        run({good, zero364, good}, 1, 3, 1, 2, 2);
        run({good, good, negD0}, 1, 3, 1, 1, 1);            // usable entry in the middle
        // the last entry is unusable: the index becomes the count and nothing is selected
        run({good, good, nullObj}, 2, 3, 0, 3, -1);
        run({good, good, zero364}, 2, 3, 0, 3, -1);
        run({good, good, zeroD0}, 2, 3, 0, 3, -1);
        run({good, good, negD0}, 2, 3, 0, 3, -1);
        run({nullObj}, 0, 1, 0, 1, -1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77SelectUsableListEntry);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02341
    int runW77ConstructLodModelObject()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        for (uint8_t fill : {uint8_t(0x00), uint8_t(0xA5), uint8_t(0xFF)})
        {
            beginCtx77();
            std::memset(mem(kSelf - 0x10), fill, 0x400);
            const auto start = snap(kSelf - 0x10, 0x400);
            // the listing: CLODModel::CLODModel(self + 4); Game_ClearWords0And4(self + 0xa0); the stores; tail call C02343(self)
            CLODModel_CLODModel(gptr<void>(kSelf + 4u));
            Game_ClearWords0And4(gptr<void>(kSelf + 0xA0u));
            for (uint32_t o : {0x24u, 0x28u})
                W32(kSelf + o, 0u);
            W32(kSelf + 0x84, 0xFFFFFFFFu);
            for (uint32_t o : {0x2Cu, 0x30u, 0x88u, 0x90u, 0xB0u, 0xB4u, 0xB8u, 0xECu, 0x114u, 0xF0u, 0x118u, 0xE8u})
                W32(kSelf + o, 0u);
            Game_ResetLodModelElement_C02343(gptr<void>(kSelf));
            const auto expected = snap(kSelf - 0x10, 0x400);
            R5900Context &c = *::ga2::g_env.ctx;
            const auto vfExpected = std::vector<uint8_t>(reinterpret_cast<uint8_t *>(&c.vu0_vf[4]), reinterpret_cast<uint8_t *>(&c.vu0_vf[8]));
            put(kSelf - 0x10, start);
            Game_ConstructLodModelObject_C02341(gptr<void>(kSelf));
            GA2T_CHECK(snap(kSelf - 0x10, 0x400) == expected);
            GA2T_CHECK(std::vector<uint8_t>(reinterpret_cast<uint8_t *>(&c.vu0_vf[4]), reinterpret_cast<uint8_t *>(&c.vu0_vf[8])) == vfExpected);
            // a few plain facts of the listing
            GA2T_CHECK(R32(kSelf + 0x84) == 0xFFFFFFFFu && R32(kSelf + 0x24) == 0u && R32(kSelf + 0x118) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77ConstructLodModelObject);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C07300
    int runW77ResetSceneStateWithVector()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        constexpr uint32_t kHolder = 0x00900000u, kSlotA = 0x00910000u, kSlotB = 0x00911000u;
        auto run = [&](uint32_t phase, int32_t mode, int32_t index, uint32_t slotWord, float x, float y, float z) {
            beginCtx77();
            std::memset(mem(kSelf), 0x6B, 0x800);
            W32(kData_Holder_t68, kHolder);
            W32(kHolder + 0x554, static_cast<uint32_t>(index));
            W32(kHolder + 0x450, 7u);
            W32(kHolder + 0x178 + 4 * 1, kSlotA);
            W32(kHolder + 0x178 + 4 * 2, slotWord);
            W32(kHolder + 0x178 + 4 * 3, kSlotB);
            W32(kSlotA + 0xAA4, 0x1111u);
            W32(kSlotB + 0xAA4, 0x2222u);
            W32(kSelf + 0x170, static_cast<uint32_t>(mode));
            const auto start = snap(kSelf, 0x800);
            Game_ResetSceneStateWithVector_C07300(gptr<void>(kSelf), phase, x, y, z);
            // the listing's stores
            auto expected = start;
            auto set32 = [&](uint32_t off, uint32_t v) { std::memcpy(&expected[off], &v, 4); };
            set32(0x33C, phase);
            set32(0x350, bitsOf(x));
            set32(0x354, bitsOf(y));
            set32(0x358, bitsOf(z));
            for (uint32_t o : {0x648u, 0x234u, 0x348u, 0x340u})
                set32(o, 0u);
            if (phase == 1u)
                set32(0x334, 1u); // Game_StepSceneState_C07298: phase 1 sets the state word to 1
            GA2T_CHECK(snap(kSelf, 0x800) == expected);
            // the record of the holder table entry `index` (slot A for 1, B for 3, the word for 2) loses its word +0xaa4 in mode 3
            if (mode == 3 && index == 1)
                GA2T_CHECK(R32(kSlotA + 0xAA4) == 0u && R32(kSlotB + 0xAA4) == 0x2222u);
            else if (mode == 3 && index == 3)
                GA2T_CHECK(R32(kSlotB + 0xAA4) == 0u && R32(kSlotA + 0xAA4) == 0x1111u);
            else if (mode == 3 && index == 2 && slotWord != 0u)
                GA2T_CHECK(R32(slotWord + 0xAA4) == 0u && R32(kSlotA + 0xAA4) == 0x1111u && R32(kSlotB + 0xAA4) == 0x2222u);
            else
                GA2T_CHECK(R32(kSlotA + 0xAA4) == 0x1111u && R32(kSlotB + 0xAA4) == 0x2222u);
        };
        for (uint32_t phase : {0u, 1u, 0x77u})
        {
            run(phase, 3, 1, 0u, 1.0f, -2.5f, 1e10f);
            run(phase, 3, 3, 0u, 0.0f, 0.5f, -0.0f);
            run(phase, 3, 2, 0u, 3.0f, 4.0f, 5.0f);             // a null record: nothing to clear
            run(phase, 3, 0, 0u, 3.0f, 4.0f, 5.0f);             // index not positive
            run(phase, 3, -1, 0u, 3.0f, 4.0f, 5.0f);
            run(phase, 2, 1, 0u, 3.0f, 4.0f, 5.0f);             // another mode: the record keeps its word
            run(phase, 0x7FFFFFFF, 3, 0u, 3.0f, 4.0f, 5.0f);
            run(phase, static_cast<int32_t>(0x80000003u), 3, 0u, 3.0f, 4.0f, 5.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77ResetSceneStateWithVector);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C07295
    int runW77InitLargeObjectAxis()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        constexpr uint32_t kAxis = 0x00810000u, kFrom = 0x00400000u, kTo = 0x00E00000u;
        auto go = [&](const uint32_t (&axis)[4], float angle, uint32_t axisAddr) {
            beginCtx77();
            for (int i = 0; i < 4; ++i)
                W32(axisAddr + 4 * i, axis[i]);
            W32(kSelf + 0x190, 0xDEAD0001u);
            W32(kSelf + 0x1A4, 0xDEAD0002u);
            W32(kSelf + 0x3BC, 0u);
            W32(kSelf + 0x330, 0u);
            for (uint32_t o = 0; o < 0xC0; o += 4)
                W32(kSelf + 0x780 + o, 0x3F000000u + o);
            const auto start = snap(kFrom, kTo - kFrom);
            // the listing: the 16 bytes at +0x190; C01917(self); +0x1a4 = 0, +0x1a0 = sin; +0x1a8 = cos; RotMatrixY(+0x780, +0x780);
            // +0x3bc = 1; +0x330 = 1; v0 = 1
            for (int i = 0; i < 4; ++i)
                W32(kSelf + 0x190 + 4 * i, axis[i]);
            Game_ResetLargeObject_C01917(gptr<void>(kSelf));
            W32(kSelf + 0x1A4, 0u);
            WF(kSelf + 0x1A0, Libc_sinf(angle));
            WF(kSelf + 0x1A8, Libc_cosf(angle));
            sceVu0RotMatrixY(gptr<float>(kSelf + 0x780), gptr<float>(kSelf + 0x780), angle);
            W32(kSelf + 0x3BC, 1u);
            W32(kSelf + 0x330, 1u);
            const auto expected = snap(kFrom, kTo - kFrom);
            put(kFrom, start);
            const uint32_t r = Game_InitLargeObjectAxis_C07295(gptr<void>(kSelf), gptr<void>(axisAddr), angle);
            GA2T_CHECK(r == 1u);
            GA2T_CHECK(snap(kFrom, kTo - kFrom) == expected);
            GA2T_CHECK(R32(kSelf + 0x3BC) == 1u && R32(kSelf + 0x330) == 1u && R32(kSelf + 0x1A4) == 0u);
            for (int i = 0; i < 4; ++i)
                GA2T_CHECK(R32(kSelf + 0x190 + 4 * i) == axis[i]);
        };
        go({0x3F800000u, 0x40000000u, 0x40400000u, 0x40800000u}, 0.0f, kAxis);
        go({0x3F800000u, 0x40000000u, 0x40400000u, 0x40800000u}, 1.0f, kAxis);
        go({0x00000000u, 0x40000000u, 0x40400000u, 0x40800000u}, -2.5f, kAxis);
        go({0x12345678u, 0xAAAAAAAAu, 0x55555555u, 0xFFFFFFFFu}, 100.0f, kAxis);
        go({0x12345678u, 0xAAAAAAAAu, 0x55555555u, 0xFFFFFFFFu}, 3.14159274f, kAxis);
        // lq ignores the low four address bits: an axis at +4 .. +0xf of a 16 byte block copies the whole block
        {
            const uint32_t block[4] = {0xA0A1A2A3u, 0xB0B1B2B3u, 0xC0C1C2C3u, 0xD0D1D2D3u};
            beginCtx77();
            for (int i = 0; i < 4; ++i)
                W32(kAxis + 4 * i, block[i]);
            Game_InitLargeObjectAxis_C07295(gptr<void>(kSelf), gptr<void>(kAxis + 0xC), 0.5f);
            for (int i = 0; i < 4; ++i)
                GA2T_CHECK(R32(kSelf + 0x190 + 4 * i) == block[i]);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77InitLargeObjectAxis);
#endif

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02930
    int runW77SeekStreamByRandomPercent()
    {
        CtxGuard77 guard;
        const int before = counters().failures;
        constexpr uint32_t kInner = 0x00801000u, kBlock = 0x00802000u, kBuffer = 0x00803000u;
        const uint32_t st = kData_RngState_7fd890;
        auto seedRng = [&](uint32_t stateWord) {
            for (uint32_t i = 0; i < 0x210; ++i)
                W32(st + 4 * i, 0x01000000u * (i + 1) + i);
            W32(st, 5u);
            W32(st + 4 * 7, stateWord);
        };
        for (uint32_t stateWord : {0u, 2u, 0x12345678u, 0x2468ACF0u, 0x7FFFFFFEu, 0xFFFFFFFFu, 0x13579BDFu, 0x0000FFFFu, 0xABCDEF01u, 0x55555555u})
        {
            // the random value the generator gives for this state (a reference run on the same state)
            beginCtx77();
            seedRng(stateWord);
            const int32_t random = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
            const int32_t remainder = random % 100; // the signed remainder (DIV / MFHI)
            for (int32_t percent : {remainder - 1, remainder, remainder + 1, remainder + 100, -128, 127, 0, 100, -1})
            {
                if (percent < -128 || percent > 127)
                    continue;
                beginCtx77();
                seedRng(stateWord);
                // stream: self -> inner; inner +4 start, +8 current (the block with the index bytes), +0x10 a counter
                W32(kSelf, kInner);
                W32(kInner + 4, kBuffer);
                W32(kInner + 8, kBlock);
                W32(kInner + 0x10, 0x55u);
                W8(kBlock + 2, static_cast<uint8_t>(percent));
                W32(kBlock + 4, 0x40u); // the table word 0
                const auto rngStart = snap(st, 0x840);
                const uint32_t r = Game_SeekStreamByRandomPercent_C02930(gptr<void>(kSelf));
                GA2T_CHECK(r == 0u);
                const bool seeks = remainder < percent;
                GA2T_CHECK(R32(kInner + 0x10) == (seeks ? 0u : 0x55u));
                GA2T_CHECK(R32(kInner + 8) == (seeks ? kBuffer + 0x40u : kBlock));
                GA2T_CHECK(R32(kSelf) == kInner && R32(kInner + 4) == kBuffer && R32(kBlock + 4) == 0x40u);
                // the generator state is what exactly one call of it leaves
                const auto rngAfter = snap(st, 0x840);
                seedRng(stateWord);
                (void)Axl_NextRandomFromGlobalState();
                GA2T_CHECK(snap(st, 0x840) == rngAfter);
                GA2T_CHECK(rngAfter != rngStart);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW77SeekStreamByRandomPercent);
#endif
} // namespace tests
GA2_END_DISC_NS
