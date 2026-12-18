// Art-free synthetic tests for wave t74 (common): the generated addresses against the listings' lui/addiu pairs, a strided word
// sum (C00118), a vector length (C00761), a link chain clear (C00391), the random unit double (C00146), the fcache release
// (C00208), the heap-backed buffer routines (C00247, C00273, C00659), the two deleting destructors (C00517, C00773) and the
// pair of entry angle acquisitions (C00883). Plain facts are written out by hand from the listings; the heap routines are
// also compared with the listing's callee calls in the listing's order on the restored heap.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t74.h"
#include "ga2/vu0.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        uint32_t fbits74(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void restoreHeap74(const std::vector<uint8_t> &image)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300);
            std::memcpy(mem(kBlock57), image.data() + 0x300, kBlockSize57 + 0x40u);
        }
        std::vector<uint8_t> region74(uint32_t from, uint32_t bytes) { return std::vector<uint8_t>(mem(from), mem(from) + bytes); }
        void putRegion74(uint32_t to, const std::vector<uint8_t> &bytes) { std::memcpy(mem(to), bytes.data(), bytes.size()); }
        uint64_t sext74(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    }

    // The lui / addiu (lw) pairs of each listing against the generated addresses, in the order zettai, mugen-1, mugen-2, eigou-1,
    // eigou-2 (the immediates are the listings' numbers, sign extended).
    int runW74Addresses()
    {
        const int before = counters().failures;
        constexpr uint32_t d = GA2_DISC;
        // C00208: lui v0 / addiu s1 (the state block), lui s2 / addiu a2 (the file)
        constexpr uint32_t base208[]{0x4F0000u - 0x6F18u, 0x500000u + 0x6C68u, 0x4F0000u - 0x5298u, 0x510000u + 0x54E8u, 0x510000u - 0x7F18u};
        constexpr uint32_t file208[]{0x2E0000u - 0x6C50u, 0x2F0000u + 0x5BC0u, 0x2E0000u - 0x50D0u, 0x300000u + 0x3E40u, 0x2F0000u + 0x6CC0u};
        // C00247: the heap (a0) and the file (t0)
        constexpr uint32_t heap[]{0x2B0000u + 0x6420u, 0x2D0000u + 0x2920u, 0x2B0000u + 0x7F20u, 0x2E0000u + 0x9A0u, 0x2D0000u + 0x39A0u};
        constexpr uint32_t file247[]{0x2E0000u - 0x69A8u, 0x2F0000u + 0x5E68u, 0x2E0000u - 0x4E28u, 0x300000u + 0x40E8u, 0x2F0000u + 0x6F68u};
        // C00273: the heap (s1) and the file (s2)
        constexpr uint32_t file273[]{0x2E0000u - 0x6960u, 0x2F0000u + 0x5EB0u, 0x2E0000u - 0x4DE0u, 0x300000u + 0x4130u, 0x2F0000u + 0x6FB0u};
        // C00517: the vtable (v0)
        constexpr uint32_t vtbl517[]{0x2D0000u + 0x4020u, 0x2F0000u + 0x620u, 0x2D0000u + 0x5B20u, 0x300000u - 0x18E0u, 0x2F0000u + 0x16E0u};
        // C00659: the name (a3) and the file (t0)
        constexpr uint32_t name659[]{0x2E0000u - 0x4420u, 0x300000u - 0x7C10u, 0x2E0000u - 0x28A0u, 0x300000u + 0x6670u, 0x300000u - 0x6B10u};
        constexpr uint32_t file659[]{0x2E0000u - 0x4410u, 0x300000u - 0x7C00u, 0x2E0000u - 0x2890u, 0x300000u + 0x6680u, 0x300000u - 0x6B00u};
        GA2T_CHECK(kData_Base_C00208 == base208[d] && kData_File_C00208 == file208[d]);
        GA2T_CHECK(kData_Heap_C00247 == heap[d] && kData_File_C00247 == file247[d]);
        GA2T_CHECK(kData_Heap_C00273 == heap[d] && kData_File_C00273 == file273[d]);
        GA2T_CHECK(kData_Vtbl_CAmt_C00517 == vtbl517[d]);
        GA2T_CHECK(kData_Heap_C00659 == heap[d] && kData_Name_C00659 == name659[d] && kData_File_C00659 == file659[d]);
        GA2T_CHECK(kData_Heap_Default == heap[d]);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74Addresses);

    // C00118: the sum of the 0x100 words at base + 0x38 + 12 * i (32 bit wrapping); the words between them are not read.
    int runW74SumWords()
    {
        Env57 env;
        const int before = counters().failures;
        const uint32_t bases[] = {0x00c00000u, 0x00c01004u, 0x00c02008u};
        for (const uint32_t base : bases)
            for (int variant = 0; variant < 5; ++variant)
            {
                std::memset(mem(base - 0x10u), 0xA5, 0x1000);
                uint32_t expected = 0u;
                for (uint32_t i = 0; i < 0x100u; ++i)
                {
                    uint32_t v = 0u;
                    switch (variant)
                    {
                    case 0: v = i * 0x9E3779B1u + 7u; break;
                    case 1: v = 0xFFFFFFFFu; break;
                    case 2: v = 0x7FFFFFFFu; break;
                    case 3: v = (i & 1u) ? 0x80000000u : 1u; break;
                    default: v = i; break;
                    }
                    put32(base + 0x38u + 12u * i, v);
                    expected += v;
                }
                const auto untouched = region74(base - 0x10u, 0x1000);
                const int32_t result = Common_SumWordsStride12_C00118(gptr<void>(base));
                GA2T_CHECK(result == static_cast<int32_t>(expected));
                GA2T_CHECK(region74(base - 0x10u, 0x1000) == untouched);
                if (variant == 1)
                    GA2T_CHECK(result == -0x100);
                if (variant == 4)
                    GA2T_CHECK(result == 0x7F80);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74SumWords);

    namespace
    {
        // the listing's order: d = a - b per lane, the squares, x*x + y*y, + z*z, + w*w, sqrt.s
        float distanceReference(const float a[4], const float b[4])
        {
            float d[4];
            for (int i = 0; i < 4; ++i)
                d[i] = a[i] - b[i];
            float f0 = d[0] * d[0];
            float f3 = d[1] * d[1];
            float f2 = d[2] * d[2];
            float f1 = d[3] * d[3];
            f0 = f0 + f3;
            f0 = f0 + f2;
            f0 = f0 + f1;
            return std::sqrt(std::fabs(f0));
        }
    }

    // C00761
    int runW74Distance()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t pa = 0x00c10000u, pb = 0x00c10100u;
        const float as[][4] = {{1.0f, 2.0f, 3.0f, 4.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {1.0e4f, 0.001f, -3.5f, 12.25f},
                               {-7.0f, 8.5f, 0.1f, 100.0f}, {3.0f, 4.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f},
                               {123456.0f, -0.25f, 77.0f, 0.5f}, {-0.0f, 5.0f, -5.0f, 1.0e-3f}};
        const float bs[][4] = {{4.0f, 6.0f, 3.0f, 4.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {-1.0e4f, 0.002f, 0.5f, 0.0f},
                               {7.0f, 8.5f, 0.3f, -100.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 2.0f},
                               {0.0f, 0.75f, 77.5f, -0.5f}, {0.0f, -5.0f, 5.0f, 1.0e-3f}};
        for (size_t i = 0; i < sizeof(as) / sizeof(as[0]); ++i)
            for (size_t j = 0; j < sizeof(bs) / sizeof(bs[0]); ++j)
            {
                env.reseed();
                for (int l = 0; l < 4; ++l)
                {
                    put32(pa + 4u * l, fbits74(as[i][l]));
                    put32(pb + 4u * l, fbits74(bs[j][l]));
                }
                const float result = Common_DistanceVec4_C00761(gptr<const void>(pa), gptr<const void>(pb));
                GA2T_CHECK(fbits74(result) == fbits74(distanceReference(as[i], bs[j])));
                for (int l = 0; l < 4; ++l)
                {
                    GA2T_CHECK(get32(pa + 4u * l) == fbits74(as[i][l]));
                    GA2T_CHECK(get32(pb + 4u * l) == fbits74(bs[j][l]));
                }
                float vf4[4], vf5[4];
                _mm_storeu_ps(vf4, ::ga2::vu0::reg(4));
                _mm_storeu_ps(vf5, ::ga2::vu0::reg(5));
                for (int l = 0; l < 4; ++l)
                {
                    GA2T_CHECK(fbits74(vf4[l]) == fbits74(as[i][l] - bs[j][l]));
                    GA2T_CHECK(fbits74(vf5[l]) == fbits74(bs[j][l]));
                }
            }
        // a hand worked case: (3, 4, 0, 0) - 0 has length 5
        env.reseed();
        for (int l = 0; l < 4; ++l)
        {
            put32(pa + 4u * l, fbits74(as[4][l]));
            put32(pb + 4u * l, fbits74(0.0f));
        }
        GA2T_CHECK(fbits74(Common_DistanceVec4_C00761(gptr<const void>(pa), gptr<const void>(pb))) == fbits74(5.0f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74Distance);

    // C00391
    int runW74ClearChain()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t node = 0x00c20000u, stride = 0x80u;
        const uint64_t flags[] = {0u, 1u, 2u, 0xFFFFFFFFu, 0x100000000ull, 0x8000000000000000ull, 0xFFFFFFFF00000000ull};
        for (const uint64_t flag : flags)
            for (uint32_t length = 1; length <= 4; ++length)
            {
                std::memset(mem(node - 0x10u), 0xA5, stride * 6u);
                for (uint32_t i = 0; i < length; ++i)
                    put32(node + i * stride + 0x34u, i + 1 < length ? node + (i + 1) * stride : 0u);
                const auto start = region74(node - 0x10u, stride * 6u);
                Common_ClearChainLink34_C00391(gptr<void>(node), flag);
                // the node 0 is always cleared; each following node has +0x38 cleared and, while the chain went on with flag 1
                // (the first flag non-zero), its 0x1c, 0x14 and 0x34 words too
                auto expected = start;
                auto setWord = [&](uint32_t address, uint32_t value) { std::memcpy(&expected[address - (node - 0x10u)], &value, 4); };
                setWord(node + 0x1cu, 0u);
                setWord(node + 0x14u, 0u);
                setWord(node + 0x34u, 0u);
                for (uint32_t i = 1; i < length; ++i)
                {
                    setWord(node + i * stride + 0x38u, 0u);
                    if (flag == 0u)
                        break; // the chain stops after the first link
                    setWord(node + i * stride + 0x1cu, 0u);
                    setWord(node + i * stride + 0x14u, 0u);
                    setWord(node + i * stride + 0x34u, 0u);
                }
                GA2T_CHECK(region74(node - 0x10u, stride * 6u) == expected);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74ClearChain);

    // C00146: the word at the next index of the generator, as an unsigned fraction of 2^32 (exact in a double: the conversion,
    // the addition of 2^32 and the scaling by 2^-32 lose no bit).
    int runW74RandomUnit()
    {
        Env57 env;
        const int before = counters().failures;
        const uint32_t words[] = {0u, 1u, 0x7FFFFFFFu, 0x80000000u, 0x80000001u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0x12345678u, 0xDEADBEEFu, 0x40000000u, 0x00FF00FFu, 0xC0000000u};
        for (const uint32_t word : words)
            for (const uint32_t slot : {8u, 0x100u, 0x207u})
            {
                env.reseed();
                for (uint32_t i = 0; i < 0x209u; ++i)
                    put32(kData_RandomState + 4u * i, 0x5A5A5A5Au + i);
                put32(kData_RandomIndex, slot - 1u);
                put32(kData_RandomState + 4u * slot, word);
                const uint64_t result = Common_RandomUnitDouble_C00146();
                const double expected = static_cast<double>(word) / 4294967296.0;
                uint64_t expectedBits;
                std::memcpy(&expectedBits, &expected, 8);
                GA2T_CHECK(result == expectedBits);
                GA2T_CHECK(get32(kData_RandomIndex) == slot);
            }
        // known values: 0x80000000 is 0.5 (0x3fe0000000000000), 0xC0000000 is 0.75, 0 is +0
        env.reseed();
        put32(kData_RandomIndex, 3u);
        put32(kData_RandomState + 16u, 0x80000000u);
        GA2T_CHECK(Common_RandomUnitDouble_C00146() == 0x3FE0000000000000ull);
        put32(kData_RandomState + 20u, 0xC0000000u);
        GA2T_CHECK(Common_RandomUnitDouble_C00146() == 0x3FE8000000000000ull);
        put32(kData_RandomState + 24u, 0u);
        GA2T_CHECK(Common_RandomUnitDouble_C00146() == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74RandomUnit);

    // C00208
    int runW74FcacheRelease()
    {
        Env57 env;
        const int before = counters().failures;
        const uint32_t base = kData_Base_C00208;
        for (int nodes = 0; nodes <= 3; ++nodes)
            for (int heapSet = 0; heapSet < 2; ++heapSet)
            {
                env.reseed();
                uint32_t addrs[3] = {0, 0, 0};
                for (int i = 0; i < nodes; ++i)
                {
                    addrs[i] = allocate57(0xA0u).addr;
                    std::memset(mem(addrs[i]), 0x5A, 0xA0);
                }
                for (int i = 0; i < nodes; ++i)
                    put32(addrs[i] + 0x88u, i + 1 < nodes ? addrs[i + 1] : 0u);
                put32(base, heapSet ? kData_Heap_Default : 0u);
                put32(base + 4u, nodes ? addrs[0] : 0u);
                put32(base + 8u, 0x12345678u);
                const auto start = heapImage57();
                Common_FcacheReleaseAll_C00208();
                const auto mine = heapImage57();
                GA2T_CHECK(get32(base) == 0u && get32(base + 4u) == 0u && get32(base + 8u) == 0u);
                restoreHeap74(start);
                if (heapSet)
                    for (int i = 0; i < nodes; ++i)
                        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(addrs[i]), kData_File_C00208, 0xA1u);
                GA2T_CHECK(mine == heapImage57());
                if (!heapSet || nodes == 0)
                    GA2T_CHECK(mine == start); // nothing was released
                else
                    GA2T_CHECK(mine != start);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74FcacheRelease);

    // C00247
    int runW74AllocBlock4()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00b20000u, nameText = 0x00b21000u;
        const uint64_t flags[] = {0u, 1u, 2u, 0x100000000ull, 0x8000000000000000ull, 0xFFFFFFFF00000000ull};
        const uint64_t sizes[] = {0x20u, 0x41u, 0x100u, 0x2000u, 0x20000u};
        for (const uint64_t flag : flags)
            for (const uint64_t size : sizes)
            {
                env.reseed();
                std::memcpy(mem(nameText), "voice\0", 6);
                std::memset(mem(self), 0xAA, 0x20);
                put32(self + 4u, 0x11111111u);
                const auto start = heapImage57();
                const uint32_t result = CIdxRead_AllocBlock4_C00247(gptr<void>(self), size, flag, gptr<const char>(nameText));
                const auto mine = heapImage57();
                const uint32_t stored = get32(self + 4u);
                restoreHeap74(start);
                const gptr<void> expected = flag != 0u
                    ? C00023(gptr<void>(kData_Heap_Default), size, 0x40u, gptr<const char>(nameText), gptr<const char>(kData_File_C00247), 0xFFu)
                    : C00022(gptr<void>(kData_Heap_Default), size, 0x40u, gptr<const char>(nameText), gptr<const char>(kData_File_C00247), 0x101u);
                GA2T_CHECK(stored == expected.addr);
                GA2T_CHECK(mine == heapImage57());
                GA2T_CHECK(result == (stored != 0u ? 1u : 0u));
                GA2T_CHECK(get32(self) == 0xAAAAAAAAu && get32(self + 8u) == 0xAAAAAAAAu);
                if (size <= 0x2000u)
                    GA2T_CHECK(stored != 0u && (stored & 0x3Fu) == 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74AllocBlock4);

    // C00273
    int runW74StrReadRelease()
    {
        Env57 env;
        const int before = counters().failures;
        for (int variant = 0; variant < 2; ++variant)
        {
            env.reseed();
            const uint32_t self = allocate57(0x40u).addr;
            const uint32_t first = allocate57(0x30u).addr;
            const uint32_t second = allocate57(0x50u).addr;
            std::memset(mem(self), 0x5A, 0x40);
            put32(self, variant ? second : first);
            put32(self + 4u, variant ? first : second);
            put32(self + 8u, 0x99999999u);
            const uint32_t atZero = get32(self), atFour = get32(self + 4u);
            const auto start = heapImage57();
            Common_StrReadRelease_C00273(gptr<void>(self));
            const auto mine = heapImage57();
            GA2T_CHECK(get32(self) == 0u && get32(self + 4u) == 0u && get32(self + 8u) == 0u);
            GA2T_CHECK(get32(self + 0xCu) == 0x5A5A5A5Au);
            restoreHeap74(start);
            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(atFour), kData_File_C00273, 0x54u);
            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(atZero), kData_File_C00273, 0x55u);
            put32(self, 0u); // the object lies in the heap image: the three cleared words
            put32(self + 4u, 0u);
            put32(self + 8u, 0u);
            GA2T_CHECK(mine == heapImage57());
            GA2T_CHECK(mine != start);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74StrReadRelease);

    // C00517
    int runW74CAmtDtor()
    {
        Env57 env;
        const int before = counters().failures;
        const uint64_t flagsList[] = {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu, 0x100000000ull, 0x100000001ull, 0xFFFFFFFF00000000ull};
        for (const uint64_t flags : flagsList)
            for (int hasBlock = 0; hasBlock < 2; ++hasBlock)
            {
                env.reseed();
                const uint32_t self = allocate57(0x40u).addr;
                const uint32_t block = allocate57(0x30u).addr;
                std::memset(mem(self), 0x5A, 0x40);
                put32(self, hasBlock ? block : 0u);
                put32(self + 4u, 0x11111111u);
                const auto start = heapImage57();
                const uint64_t result = CAmt_vfn_1(gptr<void>(self), flags);
                const auto mine = heapImage57();
                restoreHeap74(start);
                put32(self + 4u, kData_Vtbl_CAmt_C00517);
                if (hasBlock)
                    (void)C00060(gptr<void>(block));
                uint64_t expected = 0u;
                if (flags & 1u)
                    expected = C00060(gptr<void>(self));
                GA2T_CHECK(result == expected);
                GA2T_CHECK(mine == heapImage57());
                if (!(flags & 1u))
                {
                    GA2T_CHECK(get32(self + 4u) == kData_Vtbl_CAmt_C00517);
                    GA2T_CHECK(get32(self) == (hasBlock ? block : 0u));
                    GA2T_CHECK(result == 0u);
                }
                if (hasBlock || (flags & 1u))
                    GA2T_CHECK(mine != start);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74CAmtDtor);

    // C00659
    int runW74VoiceMgrAlloc()
    {
        Env57 env;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t line = 0xC9u;
#else
        constexpr uint32_t line = 0xBCu;
#endif
        constexpr uint32_t self = 0x00b30000u;
        // 0xFFFFFFC1 and 0xFFFFFFF0 round (32 bit) to 0; the others are rounded up to a multiple of 0x40
        const uint32_t sizes[] = {0u, 1u, 0x3Fu, 0x40u, 0x41u, 0x7Fu, 0x80u, 0x1000u, 0x1234u, 0x2000u - 1u, 0xFFFFFFC1u, 0xFFFFFFF0u, 0x20001u};
        for (const uint32_t size : sizes)
        {
            env.reseed();
            std::memset(mem(self), 0x77, 0xC0);
            const auto start = heapImage57();
            Common_VoiceMgrAllocBuffer_C00659(gptr<void>(self), size);
            const auto mine = heapImage57();
            const uint32_t block = get32(self + 4u);
            restoreHeap74(start);
            const uint32_t rounded = (size + 0x3Fu) & 0xFFFFFFC0u; // 32 bit arithmetic
            const gptr<void> expected = C00022(gptr<void>(kData_Heap_Default), sext74(rounded), 0x40u, gptr<const char>(kData_Name_C00659),
                                               gptr<const char>(kData_File_C00659), line);
            GA2T_CHECK(block == expected.addr);
            GA2T_CHECK(mine == heapImage57());
            // Common_SetFields94 at self + 8: +0x94 = block, +0x98 = the unrounded size, +0x9c = 0
            GA2T_CHECK(get32(self + 8u + 0x94u) == block);
            GA2T_CHECK(get32(self + 8u + 0x98u) == size);
            GA2T_CHECK(get32(self + 8u + 0x9Cu) == 0u);
            GA2T_CHECK(get32(self) == 0x77777777u && get32(self + 8u) == 0x77777777u && get32(self + 8u + 0x90u) == 0x77777777u);
            GA2T_CHECK(get32(self + 8u + 0xA0u) == 0x77777777u);
            if (size > 0u && size < 0x20000u)
                GA2T_CHECK(block != 0u && (block & 0x3Fu) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74VoiceMgrAlloc);

    // C00773
    int runW74DeletingDtorLinked()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t linked = 0x00b40000u, curA = 0x00b41000u, curB = 0x00b42000u, curC = 0x00b43000u;
        constexpr uint32_t span = 0x4000u;
        // the model of C00775 (object, 0): when +0x80 is not 0, that object's +0x88 takes the word +0x84, +0x84 and +0x80 are cleared;
        // +0x8c is cleared then; with +0x80 = 0 nothing is written
        auto unlinkModel = [](uint32_t object) {
            const uint32_t current = get32(object + 0x80u);
            if (current != 0u)
            {
                const uint32_t v = get32(object + 0x84u);
                put32(current + 0x88u, v);
                put32(object + 0x84u, 0u);
                put32(object + 0x80u, 0u);
                put32(object + 0x8Cu, 0u);
            }
        };
        const uint64_t flagsList[] = {0u, 1u, 2u, 3u, 0xFFFFFFFFu, 0x100000000ull, 0x100000001ull, 0xFFFFFFFF00000000ull};
        for (const uint64_t flags : flagsList)
            for (int selfCur = 0; selfCur < 3; ++selfCur)       // 0: none, 1: curA, 2: the object itself
                for (int hasLinked = 0; hasLinked < 2; ++hasLinked)
                    for (int linkedCur = 0; linkedCur < 2; ++linkedCur)
                    {
                        env.reseed();
                        const uint32_t self = allocate57(0xA0u).addr;
                        std::memset(mem(linked - 0x10u), 0x3C, span);
                        std::memset(mem(self), 0x5A, 0xA0);
                        put32(self + 0x80u, selfCur == 0 ? 0u : (selfCur == 1 ? curA : self));
                        put32(self + 0x84u, selfCur == 2 ? linked : 0x01020304u);
                        put32(self + 0x88u, hasLinked ? linked : 0u);
                        put32(linked + 0x80u, linkedCur ? curB : 0u);
                        put32(linked + 0x84u, curC);
                        const auto startHeap = heapImage57();
                        const auto startRegion = region74(linked - 0x10u, span);
                        const auto startSelf = region74(self, 0xA0);
                        const uint64_t result = Common_DeletingDtorLinked88_C00773(gptr<void>(self), flags);
                        const auto mineHeap = heapImage57();
                        const auto mineRegion = region74(linked - 0x10u, span);
                        const auto mineSelf = region74(self, 0xA0);
                        // the listing's order on the restored state: unlink self, read +0x88 again, unlink that, then C00060
                        restoreHeap74(startHeap);
                        putRegion74(linked - 0x10u, startRegion);
                        putRegion74(self, startSelf);
                        unlinkModel(self);
                        const uint32_t second = get32(self + 0x88u);
                        if (second != 0u)
                            unlinkModel(second);
                        const auto modelSelf = region74(self, 0xA0);
                        const uint32_t modelSelf84 = get32(self + 0x84u), modelCurA88 = get32(curA + 0x88u);
                        const auto modelRegion = region74(linked - 0x10u, span);
                        uint64_t expected = 0u;
                        if (flags & 1u)
                            expected = C00060(gptr<void>(self));
                        GA2T_CHECK(result == expected);
                        GA2T_CHECK(mineRegion == modelRegion);
                        GA2T_CHECK(mineHeap == heapImage57());
                        if (!(flags & 1u))
                            GA2T_CHECK(mineSelf == modelSelf);
                        if (selfCur == 2)
                            GA2T_CHECK(second == linked); // +0x88 is read after the first unlink
                        if (selfCur == 1)
                            GA2T_CHECK(modelCurA88 == 0x01020304u && modelSelf84 == 0u);
                        (void)startSelf;
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74DeletingDtorLinked);

    // C00883
    int runW74AcquireAnglePair()
    {
        Env57 env;
        const int before = counters().failures;
        const uint32_t t5 = kData_PoolLists_2ba178;
        constexpr uint32_t area = 0x00b50000u;
        const uint32_t mgr = area, self = area + 0x40u, n1 = area + 0x200u, n2 = area + 0x300u, r1 = area + 0x400u, r2 = area + 0x500u;
        auto setup = [&]() {
            std::memset(mem(area), 0, 0x600);
            put32(mgr + 4u, 1u);
            put32(t5 + 0u, n1);
            put32(t5 + 4u, n2);
            put32(n1 + 0u, n2);
            put32(n1 + 4u, t5);
            put32(n1 + 8u, r1);
            put32(n2 + 0u, t5);
            put32(n2 + 4u, n1);
            put32(n2 + 8u, r2);
            put32(t5 + 0x18u, 2u);
            put32(t5 + 0xCu, t5 + 0xCu);
            put32(t5 + 0x10u, t5 + 0xCu);
            put32(self, 0x1234u);
            put32(self + 4u, 0x5678u);
            put32(kData_VectorPtr_2b6950, mgr);
            for (uint32_t i = 0; i < 0x28u; i += 4u)
            {
                put32(r1 + i, 0x99999999u);
                put32(r2 + i, 0x88888888u);
            }
        };
        const int32_t pairs[][2] = {{9, 0x1234}, {5, -2}, {0, 7}, {-1, 3}, {4, -1}, {-1, -1}};
        for (const auto &p : pairs)
        {
            setup();
            const int32_t result = Common_AcquireEntryAnglePair_C00883(gptr<void>(self), p[0], p[1]);
            const auto mine = region74(area, 0x600);
            const auto mineT5 = region74(t5, 0x20);
            // the listing's two calls on the restored state
            setup();
            (void)Common_AcquireEntryAngle(gptr<void>(self), p[0], 0x400u, 0, 0u, 0u);
            const int32_t expected = Common_AcquireEntryAngle(gptr<void>(self + 4u), p[1], 0x400u, 0, 0u, 0u);
            GA2T_CHECK(result == expected);
            GA2T_CHECK(mine == region74(area, 0x600));
            GA2T_CHECK(mineT5 == region74(t5, 0x20));
            // by hand: a -1 clears its word; a second -1 gives -1
            if (p[0] == -1)
                GA2T_CHECK(get32(self) == 0u);
            if (p[1] == -1)
                GA2T_CHECK(result == -1 && get32(self + 4u) == 0u);
        }
        // both acquired: the first word is the first entry, the second word the second entry
        setup();
        GA2T_CHECK(Common_AcquireEntryAnglePair_C00883(gptr<void>(self), 9, 0x1234) == 1);
        GA2T_CHECK(get32(self) == r1 && get32(self + 4u) == r2);
        GA2T_CHECK(get32(r1 + 0x10u) == 9u && get32(r1 + 0x14u) == 0x400u && get32(r1 + 0x18u) == 0u && get32(r1 + 0x1Cu) == 0u && get32(r1 + 0x20u) == 0u);
        GA2T_CHECK(get32(r2 + 0x10u) == 0x1234u && get32(r2 + 0x14u) == 0x400u && get32(r2 + 0x18u) == 0u && get32(r2 + 0x1Cu) == 0u && get32(r2 + 0x20u) == 0u);
        GA2T_CHECK(get32(t5 + 0x18u) == 0u);
        // the second call fails when the list has one node: the result is 0 and the second word is cleared
        setup();
        put32(t5 + 0x18u, 1u);
        put32(n1 + 0u, t5);
        put32(t5 + 0u, n1);
        GA2T_CHECK(Common_AcquireEntryAnglePair_C00883(gptr<void>(self), 3, 4) == 0);
        GA2T_CHECK(get32(self) == r1 && get32(self + 4u) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW74AcquireAnglePair);
}
GA2_END_DISC_NS
