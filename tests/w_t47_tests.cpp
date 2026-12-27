// Art-free synthetic tests for wave t47; expected values are worked out from the instruction listings (the objects of
// C00416 and C00078 are checked against the real default-heap allocator and the callees' own effects).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t47.h"
#include "ga2/fpu.h"
#include "w_t36_support.h"

#include <algorithm>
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

    namespace
    {
        constexpr uint32_t kBlock47 = 0x00a00000u;
        constexpr uint32_t kBlockSize47 = 0x10000u;
        constexpr uint32_t kStack47 = 0x01fc0000u;

        // A live scheduler context and a heap seeded with one free block, as the t36 tests do.
        struct Env47
        {
            R5900Context &ctx;
            RuntimeScope scope;
            static R5900Context &boot()
            {
                installArena();
                return installContext();
            }
            Env47() : ctx(boot()), scope(ctx)
            {
                reseed();
            }
            void reseed()
            {
                installArena();
                seedHeap(kData_Heap_Default, kBlock47, kBlockSize47);
                ctx = R5900Context{};
                ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // vf0 = (0, 0, 0, 1), Q = 1 as the runtime's main thread has them
                ctx.vu0_q = 1.0f;
                set(ctx, 29u, kStack47);
                set(ctx, 31u, 0x12345678u);
                ctx.pc = 0u;
                ::ga2::g_env.ctx = &ctx;
            }
        };

        gptr<void> allocate47(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u);
        }

        std::vector<uint8_t> snapshot47(uint32_t from, uint32_t bytes)
        {
            return std::vector<uint8_t>(mem(from), mem(from) + bytes);
        }
        // the heap object, its statistics and the pool the seed made
        std::vector<uint8_t> heapImage47()
        {
            std::vector<uint8_t> image = snapshot47(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = snapshot47(kBlock47, kBlockSize47 + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
    }

    // The lui/addiu arithmetic of each listing against the generated addresses.
    int runWT47Addresses()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Vtbl_CModelManager == 0x2D0000u + 0x3EE0u && kData_Ptr_RA_DrawObj_Name == 0x2B0000u + 0x6668u);
        GA2T_CHECK(kData_Str_C00078_file == 0x2E0000u - 0x7AE8u && kData_File_Repalloc_2d9ed0 == 0x2E0000u - 0x6130u);
        GA2T_CHECK(kData_Heap_Default == 0x2B0000u + 0x6420u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Vtbl_CModelManager == 0x2F0000u + 0x4E0u && kData_Ptr_RA_DrawObj_Name == 0x2D0000u + 0x2B68u);
        GA2T_CHECK(kData_Str_C00078_file == 0x2F0000u + 0x4D28u && kData_File_Repalloc_2d9ed0 == 0x2F0000u + 0x66E0u);
        GA2T_CHECK(kData_Heap_Default == 0x2D0000u + 0x2920u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Vtbl_CModelManager == 0x2D0000u + 0x59E0u && kData_Ptr_RA_DrawObj_Name == 0x2C0000u - 0x7E98u);
        GA2T_CHECK(kData_Str_C00078_file == 0x2E0000u - 0x5F60u && kData_File_Repalloc_2d9ed0 == 0x2E0000u - 0x45B0u);
        GA2T_CHECK(kData_Heap_Default == 0x2B0000u + 0x7F20u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Vtbl_CModelManager == 0x300000u - 0x1A20u && kData_Ptr_RA_DrawObj_Name == 0x2E0000u + 0xBE8u);
        GA2T_CHECK(kData_Str_C00078_file == 0x300000u + 0x2FA8u && kData_File_Repalloc_2d9ed0 == 0x300000u + 0x4960u);
        GA2T_CHECK(kData_Heap_Default == 0x2E0000u + 0x9A0u);
#else
        GA2T_CHECK(kData_Vtbl_CModelManager == 0x2F0000u + 0x15A0u && kData_Ptr_RA_DrawObj_Name == 0x2D0000u + 0x3BE8u);
        GA2T_CHECK(kData_Str_C00078_file == 0x2F0000u + 0x5E28u && kData_File_Repalloc_2d9ed0 == 0x2F0000u + 0x77E0u);
        GA2T_CHECK(kData_Heap_Default == 0x2D0000u + 0x39A0u);
#endif
        // C00926 file, C00573 pool, C00859 global, C00030 prefix and default suffix: the listings' lui / addiu pairs
        constexpr uint32_t file926[]{0x2E0000u - 0x3F78u, 0x300000u - 0x7768u, 0x2E0000u - 0x23F8u, 0x300000u + 0x6B18u, 0x300000u - 0x6668u};
        constexpr uint32_t pool573[]{0x2B0000u + 0x6690u, 0x2D0000u + 0x2B90u, 0x2C0000u - 0x7E70u, 0x2E0000u + 0xC10u, 0x2D0000u + 0x3C10u};
        constexpr uint32_t holder859[]{0x2C0000u - 0x5210u, 0x2D0000u + 0x72F0u, 0x2C0000u - 0x3710u, 0x2E0000u + 0x5370u, 0x2E0000u - 0x7C90u};
        constexpr uint32_t prefix30[]{0x2D0000u + 0x7430u, 0x2F0000u + 0x3C40u, 0x2E0000u - 0x7048u, 0x300000u + 0x1EC0u, 0x2F0000u + 0x4D40u};
        constexpr uint32_t suffix30[]{0x2D0000u + 0x7418u, 0x2F0000u + 0x3C28u, 0x2E0000u - 0x7060u, 0x300000u + 0x1EA8u, 0x2F0000u + 0x4D28u};
        GA2T_CHECK(kData_Str_C00926_file == file926[GA2_DISC] && kData_Pool_C00573 == pool573[GA2_DISC]);
        GA2T_CHECK(kData_Ptr_C00859_Holder == holder859[GA2_DISC]);
        GA2T_CHECK(kData_Str_C00030_prefix == prefix30[GA2_DISC] && kData_Str_C00030_default == suffix30[GA2_DISC]);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47Addresses);

    // C00416: CModelManager constructor.
    int runWT47ModelManager()
    {
        const int before = counters().failures;
        Env47 env;
        constexpr uint32_t self = 0x00900000u, nameStr = 0x00a80000u;
        put32(kData_Ptr_RA_DrawObj_Name, nameStr);
        put32(kData_Label_ReferManager, nameStr);
        for (uint32_t off = 0; off < 0x100u; off += 4u)
            put32(self + off, 0x5a5a5a5au);
        set(env.ctx,16u,0x13682579u);
        set(env.ctx,17u,0x24793681u);
        Common_ModelManager_Construct_C00416(gptr<void>(self));
        GA2T_CHECK(get32(kStack47-0x20u)==0x13682579u);
        GA2T_CHECK(get32(kStack47-0x18u)==0x24793681u);
        GA2T_CHECK(get32(kStack47-0x70u)==self);
        GA2T_CHECK(get32(kStack47-0x68u)==self+0x28u);
        // the callees' objects: CReferManager<CAxo> at +0, CReferManager<CAmt> at +0x14 (word +8 is the node)
        GA2T_CHECK(get32(self) == kData_Vtbl_ReferManager_CAxo);
        GA2T_CHECK(get32(self + 0x14u) == kData_Vtbl_ReferManager_CAmt);
        const uint32_t nodeA = get32(self + 8u), nodeB = get32(self + 0x1cu), node = get32(self + 0x2cu);
        GA2T_CHECK(nodeA >= kBlock47 && nodeA < kBlock47 + kBlockSize47);
        GA2T_CHECK(nodeB >= kBlock47 && nodeB < kBlock47 + kBlockSize47);
        GA2T_CHECK(node >= kBlock47 && node < kBlock47 + kBlockSize47);
        GA2T_CHECK(node != nodeA && node != nodeB && nodeA != nodeB);
        // +0x2c: a 0xc byte node that points to itself in both words; the word between (+0x28) is not written
        GA2T_CHECK(get32(node) == node && get32(node + 4u) == node);
        GA2T_CHECK(get32(self + 0x28u) == 0x5a5a5a5au);
        GA2T_CHECK(get32(self + 0x44u) == kData_Vtbl_CModelManager);
        // two empty rings and the count
        GA2T_CHECK(get32(self + 0x30u) == self + 0x30u && get32(self + 0x34u) == self + 0x30u);
        GA2T_CHECK(get32(self + 0x38u) == self + 0x38u && get32(self + 0x3cu) == self + 0x38u);
        GA2T_CHECK(get32(self + 0x40u) == 0u);
        GA2T_CHECK(get32(self + 0x48u) == 0x5a5a5a5au);
        // the node is the third allocation of the seeded heap: it lies behind the two of the base constructors
        GA2T_CHECK(node > nodeA && node > nodeB);
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47ModelManager);

    // C00078: destructor with delete flag; compared with the callees run directly in the listing's order.
    int runWT47DestroyTableObject()
    {
        const int before = counters().failures;
        Env47 env;
        constexpr uint32_t plainObject = 0x00b00000u, stackAddr = 0x00b10000u;
        (void)stackAddr;
        struct Case
        {
            uint64_t flags;
            bool heapObject;
            bool has24, has14, has04;
        };
        const Case cases[] = {
            {0u, false, true, true, true},   {0u, false, false, true, true},  {0u, false, true, false, true},
            {0u, false, true, true, false},  {0u, false, false, false, false}, {2u, false, true, true, true},
            {0xfffffffeull, false, true, true, true}, {0x100000000ull, false, true, true, true},
            {1u, true, true, true, true},    {0xffffffffull, true, false, true, false}, {0x100000001ull, true, true, true, true},
            {3u, true, false, false, false},
        };
        auto setup = [&](const Case &c, uint32_t &object, uint32_t &a, uint32_t &b, uint32_t &d) {
            env.reseed();
            a = c.has24 ? allocate47(0x40u).addr : 0u;
            b = c.has14 ? allocate47(0x50u).addr : 0u;
            d = c.has04 ? allocate47(0x60u).addr : 0u;
            object = c.heapObject ? allocate47(0x1500u).addr : plainObject;
            for (uint32_t off = 0; off < 0x1500u; off += 4u)
                put32(object + off, 0u);
            put32(object + 0x24u, a);
            put32(object + 0x14u, b);
            put32(object + 0x04u, d);
        };
        for (const Case &c : cases)
        {
            uint32_t object, a, b, d;
            setup(c, object, a, b, d);
            GA2T_CHECK(object != 0u);
            const uint64_t result = Common_DestroyTableObject_C00078(gptr<void>(object), c.flags);
            const std::vector<uint8_t> got = heapImage47();
            const std::vector<uint8_t> gotObject = snapshot47(plainObject, 0x1500u);

            // the same effects from the callees, in the listing's order
            setup(c, object, a, b, d);
            const gptr<void> heap(kData_Heap_Default);
            const gptr<const char> file(kData_Str_C00078_file);
            Common_ReleaseRecordTable_C00130(gptr<void>(object + 0x143cu), 2u);
            if (a != 0u)
                C00024(heap, gptr<void>(a), file.addr, 0x86u);
            if (b != 0u)
                C00024(heap, gptr<void>(b), file.addr, 0x86u);
            if (d != 0u)
                C00024(heap, gptr<void>(d), file.addr, 0x86u);
            // the result of a flagged call is C00060's, the timer word that C00024 reads back: it moves with the cycles
            if ((c.flags & 1u) != 0u)
                C00060(gptr<void>(object));
            else
                GA2T_CHECK(result == 0u);
            GA2T_CHECK(got == heapImage47());
            GA2T_CHECK(gotObject == snapshot47(plainObject, 0x1500u));
        }
        // the unflagged result is 0
        {
            uint32_t object, a, b, d;
            setup({0u, false, true, true, true}, object, a, b, d);
            GA2T_CHECK(Common_DestroyTableObject_C00078(gptr<void>(object), 0u) == 0u);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47DestroyTableObject);

    namespace
    {
        uint32_t f2u47(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        float u2f47(uint32_t b)
        {
            float f;
            std::memcpy(&f, &b, 4);
            return f;
        }
        void putString47(uint32_t at, const char *text) { std::memcpy(mem(at), text, std::strlen(text) + 1); }
    }

    // C00926: destructor with delete flag over two vectors; compared with the callees run directly in the listing's order.
    int runWT47DestroyTwoVectorObject()
    {
        const int before = counters().failures;
        Env47 env;
        constexpr uint32_t plainObject = 0x00b00000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t stride = 0x10u;
#else
        constexpr uint32_t stride = 0x14u;
#endif
        struct Case
        {
            uint64_t flags;
            bool heapObject, has94, has84;
            uint32_t count94, count84;
        };
        const Case cases[] = {
            {0u, false, true, true, 3, 2},   {0u, false, false, true, 0, 2},  {0u, false, true, false, 2, 0},
            {0u, false, false, false, 2, 1}, {0u, false, true, true, 0, 0},   {2u, false, true, true, 1, 1},
            {0xfffffffeull, false, true, true, 4, 3}, {0x100000000ull, false, true, true, 1, 5},
            {1u, true, true, true, 3, 2},    {0xffffffffull, true, false, true, 0, 1}, {0x100000001ull, true, true, true, 2, 2},
            {3u, true, false, false, 0, 0},
        };
        auto setup = [&](const Case &c, uint32_t &object, uint32_t &a, uint32_t &b) {
            env.reseed();
            a = c.has94 ? allocate47(0x80u).addr : 0u;
            b = c.has84 ? allocate47(0x100u).addr : 0u;
            object = c.heapObject ? allocate47(0x100u).addr : plainObject;
            for (uint32_t off = 0; off < 0x100u; off += 4u)
                put32(object + off, 0u);
            put32(object + 0x94u, a);
            put32(object + 0x98u, a + 8u * c.count94);
            put32(object + 0x84u, b);
            put32(object + 0x88u, b + stride * c.count84);
        };
        for (const Case &c : cases)
        {
            uint32_t object, a, b;
            setup(c, object, a, b);
            GA2T_CHECK(object != 0u);
            const uint64_t result = Common_DestroyTwoVectorObject_C00926(gptr<void>(object), c.flags);
            const std::vector<uint8_t> got = heapImage47();
            const std::vector<uint8_t> gotObject = snapshot47(plainObject, 0x100u);

            setup(c, object, a, b);
            const gptr<void> heap(kData_Heap_Default);
            const gptr<const char> file(kData_Str_C00926_file);
            if (a != 0u)
                C00024(heap, gptr<void>(a), file.addr, 0x86u);
            if (b != 0u)
                C00024(heap, gptr<void>(b), file.addr, 0x86u);
            // the result of a flagged call is C00060's, the timer word that C00024 reads back: it moves with the cycles
            if ((c.flags & 1u) != 0u)
                C00060(gptr<void>(object));
            else
                GA2T_CHECK(result == 0u);
            GA2T_CHECK(got == heapImage47());
            GA2T_CHECK(gotObject == snapshot47(plainObject, 0x100u));
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47DestroyTwoVectorObject);

    // C00573: entry of the fixed pool.
    int runWT47InitPoolEntry()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t pool = kData_Pool_C00573, e0 = 0x00b00000u, e1 = 0x00b00100u;
        const uint64_t flagCases[] = {0u, 1u, 0x100000000ull, 0x80000000ull, 0xffffffffffffffffull};
        for (const uint64_t a2 : flagCases)
        {
            installArena();
            for (uint32_t off = 0; off < 0x90u; off += 4u)
            {
                put32(e0 + off, 0x5a5a5a5au);
                put32(e1 + off, 0x5a5a5a5au);
            }
            put32(e0, e1); // the free list link
            put32(pool + 0xcu, 2u);
            put32(pool + 0x10u, e0);
            const gptr<void> entry = Common_InitPoolEntry_C00573(0x11111111u, 0x22222222u, a2, 0x33333333u);
            GA2T_CHECK(entry.addr == e0);
            GA2T_CHECK(get32(pool + 0xcu) == 1u && get32(pool + 0x10u) == e1);
            // every word of the listing's stores (the others keep the fill; +0 keeps the free list link)
            uint32_t expect[0x90 / 4];
            for (uint32_t &w : expect)
                w = 0x5a5a5a5au;
            expect[0] = e1;
            const struct { uint32_t off, value; } stores[] = {
                {0x10, a2 != 0u ? 0x60000000u : 0x40000000u}, {0x08, 3u}, {0x0c, 0x33333333u}, {0x38, 0xffffffffu},
                {0x64, 0x3f800000u}, {0x78, 0x11111111u}, {0x7c, 0x22222222u}, {0x14, 0u}, {0x28, 0u}, {0x2c, 0u},
                {0x30, 0u}, {0x34, 0xffffffffu}, {0x3c, 0u}, {0x40, 0u}, {0x4c, 0u}, {0x50, 0u}, {0x44, 0u}, {0x48, 0u},
                {0x54, 0u}, {0x58, 0u}, {0x5c, 0u}, {0x60, 0x3f800000u}, {0x68, 0u}, {0x6c, 0u},
            };
            for (const auto &st : stores)
                expect[st.off / 4u] = st.value;
            expect[0x18 / 4u] = 0x5a5a5a00u; // a byte store of zero at +0x18
            for (uint32_t off = 0; off < 0x90u; off += 4u)
                GA2T_CHECK(get32(e0 + off) == expect[off / 4u]);
            GA2T_CHECK(get32(e1) == 0x5a5a5a5au); // the next block is untouched
        }
        // an empty pool: nothing is written, the result is 0
        installArena();
        put32(e0, 0x5a5a5a5au);
        put32(pool + 0xcu, 0u);
        put32(pool + 0x10u, e0);
        GA2T_CHECK(Common_InitPoolEntry_C00573(1u, 2u, 3u, 4u).addr == 0u);
        GA2T_CHECK(get32(e0) == 0x5a5a5a5au && get32(e0 + 8u) == 0u && get32(pool + 0xcu) == 0u && get32(pool + 0x10u) == e0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47InitPoolEntry);

    // C04500: the VM state.
    int runWT47AsnInitVm()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t base[]{0x220000u + 0xB00u, 0x220000u + 0xB38u, 0x220000u + 0xBF8u, 0x220000u + 0xC98u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t base[]{0x240000u - 0x5AD8u, 0x240000u - 0x5AA0u, 0x240000u - 0x59E0u, 0x240000u - 0x5940u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t base[]{0x220000u + 0x25B0u, 0x220000u + 0x25E8u, 0x220000u + 0x26A8u, 0x220000u + 0x2748u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t base[]{0x240000u + 0x7228u, 0x240000u + 0x7260u, 0x240000u + 0x7320u, 0x240000u + 0x73C0u};
#else
        constexpr uint32_t base[]{0x240000u - 0x4A68u, 0x240000u - 0x4A30u, 0x240000u - 0x4970u, 0x240000u - 0x48D0u};
#endif
        Env47 env;
        constexpr uint32_t self = 0x00900000u;
        for (const uint32_t t0 : {0x00044000u, 0xfffff000u})
        {
            env.reseed();
            for (uint32_t off = 0; off < 0x100u; off += 4u)
                put32(self + off, 0x5a5a5a5au);
            const uint32_t a1 = 0x1100u, a2 = 0x2200u, a3 = 0x3300u, t1 = 0x5500u, t2 = 0x6600u, t3 = 0x7700u;
            GA2T_CHECK(Asn_InitVm_C04500(gptr<void>(self), a1, a2, a3, t0, t1, t2, t3) == 1u);
            const uint32_t table = get32(self + 0x68u);
            GA2T_CHECK(table >= kBlock47 && table < kBlock47 + kBlockSize47);
            uint32_t expect[0x100 / 4];
            for (uint32_t &w : expect)
                w = 0x5a5a5a5au;
            const struct { uint32_t off, value; } stores[] = {
                {0x00, 0u}, {0x04, t0}, {0x08, a1}, {0x0c, t0}, {0x10, t0 + a1}, {0x14, t0}, {0x18, t0}, {0x1c, 0u},
                {0x20, 0xffffffffu}, {0x28, t3}, {0x2c, 0u}, {0x30, 0u}, {0x34, self + 0x34u}, {0x38, self + 0x34u},
                {0x3c, 0x5a5a5a00u}, {0x5c, 0xffffffffu}, {0x60, 0u}, {0x64, 0u}, {0x68, table}, {0x6c, a2},
                {0x70, a3}, {0x74, t1}, {0x78, t2}, {0x7c, 0u}, {0x80, 0u}, {0x84, base[0]}, {0x88, base[1]},
                {0x8c, base[2]}, {0x90, base[3]},
            };
            for (const auto &st : stores)
                expect[st.off / 4u] = st.value;
            for (uint32_t off = 0; off < 0x100u; off += 4u)
                GA2T_CHECK(get32(self + off) == expect[off / 4u]);
        }
        // UNVERIFIED: the failed allocation (the prime table callees never return 0 on the seeded heap)
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47AsnInitVm);

    namespace
    {
        constexpr uint32_t kSelf47 = 0x00900000u, kOld47 = 0x00920000u, kText47 = 0x00930000u;

        // A vector object with one old node whose key text is 20 characters long: begin/end/capacity as given.
        void vectorSetup47(uint32_t begin, uint32_t end, uint32_t capacity)
        {
            for (uint32_t off = 0; off < 0x40u; off += 4u)
                put32(kSelf47 + off, 0x5a5a5a5au);
            put32(kSelf47 + 4u, begin);
            put32(kSelf47 + 8u, end);
            put32(kSelf47 + 0xcu, capacity);
            put32(kSelf47 + 0x10u, 0xffffffffu);
            put32(kOld47 + 4u, kText47 + 0x100u);
            putString47(kText47 + 0x100u, "twenty characters!!!");
            putString47(kText47, "key");
            putString47(kText47 + 0x20u, "a key of twelve"); // 15 characters
        }

        // After a node was appended: where the vector now ends and the node pointer it holds.
        struct Appended47
        {
            uint32_t begin, end, node;
        };
        Appended47 appended47(uint32_t expectedCount)
        {
            Appended47 a{get32(kSelf47 + 4u), get32(kSelf47 + 8u), 0u};
            GA2T_CHECK(a.end - a.begin == 4u * expectedCount);
            a.node = get32(a.end - 4u);
            return a;
        }
    }

    // C00378 / C00381 / C00382: the three node builders and their appends.
    int runWT47Nodes()
    {
        const int before = counters().failures;
        Env47 env;
        // --- C00378 (type 1, whole-register compares)
        struct IntCase
        {
            int64_t t1, t2, t3;
        };
        const IntCase intCases[] = {
            {5, 3, 9},   {-5, 3, 9},  {5, 9, 3},  {20, 3, 9},   {0x100000005ll, 3, 9}, {-0x100000000ll + 5, 3, 9},
            {5, 0x100000003ll, 7},    {5, 7, 0x100000003ll},    {-1, -2, -3},          {0x7fffffffffffffffll, -4, 4},
            {5, 5, 5},   {static_cast<int64_t>(0x8000000000000000ull), 1, 2},
        };
        for (int mode = 0; mode < 3; ++mode)
        {
            for (const IntCase &c : intCases)
            {
                env.reseed();
                const uint32_t array = mode == 2 ? 0u : allocate47(0x10u).addr; // from the heap: C06133 releases it
                if (mode == 0) // room in the vector, one old node
                {
                    put32(array, kOld47);
                    vectorSetup47(array, array + 4u, array + 0x10u);
                }
                else if (mode == 1) // full: C06133 grows the vector
                {
                    put32(array, kOld47);
                    vectorSetup47(array, array + 4u, array + 4u);
                }
                else // empty and full
                    vectorSetup47(0u, 0u, 0u);
                Common_PushIntRangeNode_C00378(gptr<void>(kSelf47), kText47, 0xa2a2a2a2u, 0xa3a3a3a3u, 0xa4a4a4a4u, c.t1, c.t2,
                                               c.t3, 0xe9e9e9e9u);
                const Appended47 a = appended47(mode == 2 ? 1u : 2u);
                GA2T_CHECK(a.node >= kBlock47 && a.node < kBlock47 + kBlockSize47);
                if (mode != 2)
                    GA2T_CHECK(get32(a.begin) == kOld47);
                const int64_t high = std::max(c.t2, c.t3);
                const int64_t low = std::max(std::min(c.t1, high), c.t2);
                GA2T_CHECK(get32(a.node) == 1u && get32(a.node + 4u) == kText47);
                GA2T_CHECK(get32(a.node + 8u) == static_cast<uint32_t>(low));
                GA2T_CHECK(get32(a.node + 0xcu) == static_cast<uint32_t>(c.t2));
                GA2T_CHECK(get32(a.node + 0x10u) == static_cast<uint32_t>(high));
                GA2T_CHECK(get32(a.node + 0x14u) == 0xe9e9e9e9u);
                GA2T_CHECK(get32(a.node + 0x18u) == 0xa2a2a2a2u && get32(a.node + 0x1cu) == 0xa3a3a3a3u);
                GA2T_CHECK(get32(a.node + 0x20u) == 0xa4a4a4a4u && get32(a.node + 0x24u) == 0u && get32(a.node + 0x28u) == 0u);
                // C00388 ran: the cursor is clamped to 0 and the width is the longest key text (at least 8)
                GA2T_CHECK(get32(kSelf47 + 0x10u) == 0u);
                GA2T_CHECK(get32(kSelf47 + 0x20u) == (mode == 2 ? 8u : 20u));
            }
        }

        // --- C00381 (type 1, index range)
        struct IndexCase
        {
            int64_t t1;
            int32_t t2;
        };
        const IndexCase indexCases[] = {
            {3, 10}, {-3, 10}, {50, 10}, {0, 0}, {5, 1}, {5, 0x7fffffff}, {5, static_cast<int32_t>(0x80000000u)},
            {0x100000003ll, 10}, {-0x100000000ll + 3, 10}, {9, 10}, {static_cast<int64_t>(0x8000000000000000ull), 4},
        };
        for (int mode = 0; mode < 3; ++mode)
        {
            for (const IndexCase &c : indexCases)
            {
                env.reseed();
                const uint32_t array = mode == 2 ? 0u : allocate47(0x10u).addr;
                if (mode == 0)
                {
                    put32(array, kOld47);
                    vectorSetup47(array, array + 4u, array + 0x10u);
                }
                else if (mode == 1)
                {
                    put32(array, kOld47);
                    vectorSetup47(array, array + 4u, array + 4u);
                }
                else
                    vectorSetup47(0u, 0u, 0u);
                Common_PushClampedIndexNode_C00381(gptr<void>(kSelf47), kText47 + 0x20u, 0xb2b2b2b2u, 0xb3b3b3b3u, 0xb4b4b4b4u,
                                                   c.t1, c.t2, 0xb5b5b5b5u);
                const Appended47 a = appended47(mode == 2 ? 1u : 2u);
                const int32_t decremented = static_cast<int32_t>(static_cast<uint32_t>(c.t2) - 1u);
                const int64_t high = decremented < 0 ? 0 : decremented;
                const int64_t low = std::max<int64_t>(std::min<int64_t>(c.t1, high), 0);
                GA2T_CHECK(get32(a.node) == 1u && get32(a.node + 4u) == kText47 + 0x20u);
                GA2T_CHECK(get32(a.node + 8u) == static_cast<uint32_t>(low));
                GA2T_CHECK(get32(a.node + 0xcu) == 0u);
                GA2T_CHECK(get32(a.node + 0x10u) == static_cast<uint32_t>(high));
                GA2T_CHECK(get32(a.node + 0x14u) == 1u);
                GA2T_CHECK(get32(a.node + 0x18u) == 0xb2b2b2b2u && get32(a.node + 0x1cu) == 0xb3b3b3b3u);
                GA2T_CHECK(get32(a.node + 0x20u) == 0xb4b4b4b4u && get32(a.node + 0x24u) == 0u && get32(a.node + 0x28u) == 0xb5b5b5b5u);
                GA2T_CHECK(get32(kSelf47 + 0x20u) == (mode == 2 ? 15u : 20u));
            }
        }

        // --- C00382 (type 2, floats)
        struct FloatCase
        {
            float x0, x1, x2, x3;
        };
        const float nan = u2f47(0x7fc00000u);
        // the value the compares pick for +8 follows in expectedFixed (worked out from the listing's branches)
        const FloatCase floatCases[] = {
            {1.0f, 2.0f, 3.0f, 9.0f},     // x0 < x2, x0 < x1: x1
            {1.0f, 0.0f, 3.0f, 8.0f},     // x0 < x2, not x0 < x1: x0
            {5.0f, 2.0f, 3.0f, 7.0f},     // not x0 < x2, not x2 < x1: x2
            {5.0f, 4.0f, 3.0f, 6.0f},     // not x0 < x2, x2 < x1: x1
            {3.0f, 3.0f, 3.0f, 5.0f},     {-2.5f, -1.5f, -0.5f, 4.0f}, {1.0e10f, -1.0e10f, 2.0e10f, 3.0f},
            {nan, 4.0f, 3.0f, 2.0f},      // x0 NaN: second branch, 3 < 4 is true -> x1
            {1.0f, nan, 3.0f, 2.0f},      // x1 NaN: x0 < x2 and not x0 < x1: x0
            {5.0f, nan, 3.0f, 2.0f},      // x1 NaN: not x0 < x2 and not x2 < x1: x2
            {1.0f, 2.0f, nan, 2.0f},      // x2 NaN: x2
        };
        const float expectedFixed[] = {2.0f, 1.0f, 3.0f, 4.0f, 3.0f, -1.5f, 1.0e10f, 4.0f, 1.0f, 3.0f, nan};
        for (int mode = 0; mode < 3; ++mode)
        {
            for (size_t i = 0; i < sizeof floatCases / sizeof floatCases[0]; ++i)
            {
                const FloatCase &c = floatCases[i];
                env.reseed();
                const uint32_t array = mode == 2 ? 0u : allocate47(0x10u).addr;
                if (mode == 0)
                {
                    put32(array, kOld47);
                    vectorSetup47(array, array + 4u, array + 0x10u);
                }
                else if (mode == 1)
                {
                    put32(array, kOld47);
                    vectorSetup47(array, array + 4u, array + 4u);
                }
                else
                    vectorSetup47(0u, 0u, 0u);
                Common_PushFloatRangeNode_C00382(gptr<void>(kSelf47), kText47, c.x0, c.x1, c.x2, c.x3, 0xc2c2c2c2u, 0xc3c3c3c3u,
                                                 0xc4c4c4c4u);
                const Appended47 a = appended47(mode == 2 ? 1u : 2u);
                GA2T_CHECK(get32(a.node) == 2u && get32(a.node + 4u) == kText47);
                // the value picked by the compares, from the listing's branches (hand-worked in the table above)
                GA2T_CHECK(get32(a.node + 8u) == f2u47(expectedFixed[i]));
                GA2T_CHECK(get32(a.node + 0xcu) == f2u47(c.x1) && get32(a.node + 0x10u) == f2u47(c.x2));
                GA2T_CHECK(get32(a.node + 0x14u) == f2u47(c.x3));
                GA2T_CHECK(get32(a.node + 0x18u) == 0xc2c2c2c2u && get32(a.node + 0x1cu) == 0xc3c3c3c3u);
                GA2T_CHECK(get32(a.node + 0x20u) == 0xc4c4c4c4u && get32(a.node + 0x24u) == 0u);
                GA2T_CHECK(get32(kSelf47 + 0x20u) == (mode == 2 ? 8u : 20u));
            }
        }

        // the vector with an end that is not its capacity but is 0: nothing is stored, the end becomes 4
        env.reseed();
        vectorSetup47(0u, 0u, 0x100u);
        Common_PushFloatRangeNode_C00382(gptr<void>(kSelf47), kText47, 1.0f, 2.0f, 3.0f, 4.0f, 5u, 6u, 7u);
        GA2T_CHECK(get32(kSelf47 + 8u) == 4u && get32(0u) == 0u && get32(kSelf47 + 4u) == 0u);
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47Nodes);

    // C00030: the sub-heap constructor.
    int runWT47CreateSubHeap()
    {
        const int before = counters().failures;
        Env47 env;
        constexpr uint32_t node = 0x00930000u, tagText = 0x00940000u, labelText = 0x00940100u, fileText = 0x00940200u;
        constexpr uint32_t frameBase = kStack47 - 0x70u; // the name buffer at the new sp + 0
        struct Case
        {
            uint64_t size, tag, label;
        };
        const Case cases[] = {
            {0x100u, 0u, 0u},                     {0x100u, tagText, 0u},       {0x100u, 0u, labelText},
            {0x100u, tagText, labelText},         {0u, 0u, 0u},                {0u, tagText, 0u},
            {0u, 0u, labelText},                  {0x100u, 0x100000000ull, 0u}, {0x100u, 0u, 0x100000000ull},
            {0x100u, 0x100000000ull + tagText, 0u},
        };
        for (const Case &c : cases)
        {
            auto setup = [&]() {
                env.reseed();
                putString47(kData_Str_C00030_prefix, "Sub:");
                putString47(kData_Str_C00030_default, "dflt");
                putString47(tagText, "abcdefghijklmnopqrstuvwxyz");
                putString47(labelText, "given label");
                putString47(fileText, "file.cpp");
                for (uint32_t off = 0; off < 0x40u; off += 4u)
                    put32(node + off, 0x5a5a5a5au);
                put32(kStack47 - 0x70u + 0u, 0x5a5a5a5au); // the name buffer
                for (uint32_t off = 0; off < 0x14u; off += 4u)
                    put32(frameBase + off, 0x5a5a5a5au);
                put32(kData_Heap_Default + 4u, 0x00941000u);
            };
            setup();
            const uint32_t result = Common_CreateSubHeap_C00030(gptr<void>(kData_Heap_Default), gptr<void>(node), c.size, c.tag,
                                                                gptr<const char>(fileText), 0x77u, c.label);
            const std::vector<uint8_t> got = heapImage47();
            const std::vector<uint8_t> gotNode = snapshot47(node, 0x40u);
            const std::vector<uint8_t> gotName = snapshot47(frameBase, 0x14u);

            // the same effects from the callees, in the listing's order
            setup();
            const gptr<void> heap(kData_Heap_Default);
            std::string name;
            const bool named = c.label == 0u;
            if (named)
            {
                const uint32_t tagAddress = static_cast<uint32_t>(c.tag);
                std::string suffix = c.tag != 0u ? std::string(reinterpret_cast<const char *>(mem(tagAddress))) : "dflt";
                name = "Sub:" + suffix;
                if (name.size() > 16u)
                    name.resize(16u);
                name.resize(17u, '\0');
                name[16] = '\0';
                std::memcpy(mem(frameBase), name.data(), 17u);
            }
            gptr<void> block(0u);
            if (c.size != 0u)
                block = C00013(heap, static_cast<uint32_t>(c.size), 0x10u,
                               gptr<const char>(named ? frameBase : static_cast<uint32_t>(c.label)),
                               gptr<const char>(fileText), 0x77u, 0u, 0u);
            uint32_t expected = 0u;
            if (block.addr != 0u)
            {
                Common_HeapInit_C00012(gptr<void>(node), block.addr, static_cast<uint32_t>(c.size), static_cast<uint32_t>(c.tag));
                put32(node, kData_Heap_Default);
                put32(node + 8u, get32(kData_Heap_Default + 4u));
                put32(kData_Heap_Default + 4u, node);
                expected = 1u;
            }
            GA2T_CHECK(result == expected);
            GA2T_CHECK(got == heapImage47());
            GA2T_CHECK(gotNode == snapshot47(node, 0x40u));
            GA2T_CHECK(gotName == snapshot47(frameBase, 0x14u));
            if (named)
            {
                // the name buffer: prefix, then the tag text (or "dflt") cut to 16 bytes in all, a zero at +0x10
                GA2T_CHECK(std::memcmp(gotName.data(), name.data(), 17u) == 0);
                GA2T_CHECK(gotName[0] == 'S');
            }
            else
            {
                GA2T_CHECK(get32(frameBase) == 0x5a5a5a5au); // a label given: the buffer is not used
            }
            if (expected != 0u)
            {
                GA2T_CHECK(get32(node) == kData_Heap_Default && get32(kData_Heap_Default + 4u) == node);
                GA2T_CHECK(get32(node + 8u) == 0x00941000u);
            }
            else
            {
                GA2T_CHECK(get32(node) == 0x5a5a5a5au && get32(kData_Heap_Default + 4u) == 0x00941000u);
            }
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47CreateSubHeap);

    // C00552: nearest entry by rectangle anchor.
    int runWT47SelectNearestEntry()
    {
        const int before = counters().failures;
        Env47 env;
        constexpr uint32_t obj = 0x00c00000u, table = 0x00c01000u, array = 0x00c02000u, entryBase = 0x00c10000u;
        struct Rect
        {
            float x, y, w, h;
        };
        struct Entry
        {
            Rect rect;
            int32_t key;
            uint32_t flags;
        };
        // order in the pointer array: null, E1, F (flagged, bit 24), E2, E3, E4, E5, E6, E7, E8, E9
        const Entry entries[] = {
            {{0, 0, 0, 0}, 0, 0}, // slot 0 is a null pointer
            {{100, 100, 40, 50}, 11, 0x08000011u},
            {{100, 200, 40, 20}, 5, 0x010000ffu},
            {{130, 120, 20, 60}, 22, 0x08000022u},
            {{0, 190, 10, 20}, 33, 0x08000033u},
            {{118, 170, 4, 30}, -1, 0x08000044u},
            {{118, 170, 4, 30}, 55, 0x01000055u},
            {{130, 120, 20, 60}, 66, 0x08000066u},
            {{130, 300, 20, 40}, 77, 0x08000077u},
            {{20, 150, 70, 40}, 88, 0x08000088u},
            {{200, 150, 50, 40}, 99, 0x08000099u},
        };
        constexpr unsigned count = sizeof entries / sizeof entries[0];
        auto entryAddress = [&](unsigned i) { return entryBase + i * 0x100u; };
        auto setup = [&](bool flagged) {
            env.reseed();
            put32(obj + 8u, 4u);
            put32(obj + 0x28u, table);
            put32(obj + 0x2cu, array);
            put32(table + 0x14u, count);
            for (unsigned i = 0; i < count; ++i)
            {
                put32(array + 4u * i, i == 0 ? 0u : entryAddress(i));
                // the table of C00553: 0x40 byte records from +0x18 with flag bit 1 at +0x28 and the key at +0x2c
                put32(table + 0x18u + (i << 6) + 0x28u, 2u);
                put32(table + 0x18u + (i << 6) + 0x2cu, static_cast<uint32_t>(100 - 7 * static_cast<int32_t>(i)));
                if (i == 0)
                    continue;
                const uint32_t e = entryAddress(i);
                put32(e + 0x3cu, f2u47(entries[i].rect.x));
                put32(e + 0x40u, f2u47(entries[i].rect.y));
                put32(e + 0x4cu, f2u47(entries[i].rect.w));
                put32(e + 0x50u, f2u47(entries[i].rect.h));
                put32(e + 0x34u, static_cast<uint32_t>(entries[i].key));
                uint32_t flags = entries[i].flags;
                if (!flagged)
                    flags &= 0xfeffffffu;
                put32(e + 0x10u, flags);
            }
        };
        // the listing's anchors (C00526): the point of the flagged rectangle and the anchor of a candidate per mode
        auto pointOf = [&](const Rect &r, int mode, float &px, float &py) {
            const float half = 0.5f;
            switch (mode)
            {
            case 0: px = r.x + r.w * half; py = r.y; break;
            case 1: px = r.x + r.w * half; py = r.y + r.h; break;
            case 2: px = r.x; py = r.y + r.h * half; break;
            default: px = r.x + r.w; py = r.y + r.h * half; break;
            }
        };
        auto distance = [&](const Rect &r, int mode, float px, float py, float &d) {
            const float half = 0.5f;
            float ax, ay;
            bool beyond;
            switch (mode)
            {
            case 0: ax = r.x + r.w * half; ay = r.y + r.h; beyond = py < ay; break;
            case 1: ax = r.x + r.w * half; ay = r.y; beyond = r.y < py; break;
            case 2: ax = r.x + r.w; ay = r.y + r.h * half; beyond = px < ax; break;
            default: ax = r.x; ay = r.y + r.h * half; beyond = r.x < px; break;
            }
            if (beyond)
                return false;
            const float dx = px - ax, dy = py - ay;
            d = dx * dx + dy * dy;
            return true;
        };
        for (int mode = 0; mode < 4; ++mode)
        {
            for (const uint64_t objBits : {uint64_t{obj}, uint64_t{obj} | uint64_t{0x100000000ull}})
            {
                setup(true);
                float px, py;
                pointOf(entries[2].rect, mode, px, py);
                unsigned winner = 0;
                float best = 1.0e8f;
                for (unsigned i = 1; i < count; ++i)
                {
                    if (i == 2 || (entries[i].flags & 0x08000000u) == 0u || entries[i].key < 0)
                        continue;
                    float d;
                    if (distance(entries[i].rect, mode, px, py, d) && d < best)
                    {
                        best = d;
                        winner = i;
                    }
                }
                GA2T_CHECK(winner != 0u);
                const int32_t result = Common_SelectNearestEntry_C00552(0x1234u, objBits, mode);
                GA2T_CHECK(result == entries[winner].key);
                for (unsigned i = 1; i < count; ++i)
                {
                    const uint32_t expectFlags = i == winner ? (entries[i].flags | 0x01000000u) : (entries[i].flags & 0xfeffffffu);
                    GA2T_CHECK(get32(entryAddress(i) + 0x10u) == expectFlags);
                }
            }
        }
        // no candidate: -1 and the flags stay (modes outside 0..3, also with bits above the low word)
        for (const int64_t mode : {int64_t{4}, int64_t{-1}, int64_t{0x100000000ll}, int64_t{0x100000001ll}, int64_t{0x7fffffffffffffffll}})
        {
            setup(true);
            GA2T_CHECK(Common_SelectNearestEntry_C00552(0u, obj, mode) == -1);
            for (unsigned i = 1; i < count; ++i)
                GA2T_CHECK(get32(entryAddress(i) + 0x10u) == entries[i].flags);
        }
        // obj is a whole register: 0 gives -1 without a look at memory, a value with only upper bits set is not 0
        setup(true);
        GA2T_CHECK(Common_SelectNearestEntry_C00552(0u, 0u, 0) == -1);
        GA2T_CHECK(Common_SelectNearestEntry_C00552(0u, 0x100000000ull, 0) == -1);
        GA2T_CHECK(get32(entryAddress(2) + 0x10u) == entries[2].flags);
        // no flagged entry: the call is C00553's (compared with it on an identical state)
        for (const uint64_t a0 : {uint64_t{0}, uint64_t{0x55555555ull}})
        {
            setup(false);
            const int32_t result = Common_SelectNearestEntry_C00552(a0, obj, 2);
            std::vector<uint32_t> flags;
            for (unsigned i = 1; i < count; ++i)
                flags.push_back(get32(entryAddress(i) + 0x10u));
            setup(false);
            const int32_t expected = Common_SelectLowestKey_C00553(gptr<void>(static_cast<uint32_t>(a0)), obj);
            GA2T_CHECK(result == expected);
            for (unsigned i = 1; i < count; ++i)
                GA2T_CHECK(get32(entryAddress(i) + 0x10u) == flags[i - 1]);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47SelectNearestEntry);

    // C00859: length of B - R, or its inner product with the normalised A - Q.
    int runWT47VectorLengthOrProjection()
    {
        const int before = counters().failures;
        Env47 env;
        constexpr uint32_t object = 0x00d00000u, holder = 0x00d01000u, rVector2 = 0x00d02000u, self = 0x00d03000u,
                           aVector = 0x00d04000u, bVector2 = 0x00d05000u, scratch = 0x00d06000u;
        struct V4
        {
            float v[4];
        };
        auto putVec = [&](uint32_t at, const V4 &v) {
            for (int i = 0; i < 4; ++i)
                put32(at + 4u * i, f2u47(v.v[i]));
        };
        auto build = [&](const V4 &a, const V4 &q, const V4 &b, const V4 &r, bool bThroughPointer, bool rThroughPointer) {
            env.reseed();
            put32(kData_Ptr_C00859_Holder, object);
            put32(object + 4u, holder);
            putVec(holder, q);
            put32(holder + 0x24u, 0u);
            if (rThroughPointer)
            {
                putVec(rVector2, r);
                put32(holder + 0x24u, rVector2);
                putVec(holder + 0x10u, V4{{123.0f, 456.0f, 789.0f, 1.0f}});
            }
            else
                putVec(holder + 0x10u, r);
            putVec(aVector, a);
            put32(self + 0x10u, aVector);
            put32(self + 0x24u, 0u);
            if (bThroughPointer)
            {
                putVec(bVector2, b);
                put32(self + 0x24u, bVector2);
                putVec(self + 0x40u, V4{{-1.0f, -2.0f, -3.0f, -4.0f}});
            }
            else
                putVec(self + 0x40u, b);
        };
        // all three components equal: the length of B - R over four lanes (the squares are added x, y, z, w)
        const V4 equalA[] = {{{1, 2, 3, 10}}, {{0.0f, 0.0f, 0.0f, 5}}, {{-1.5f, 2.25f, 7, 0}}};
        const V4 equalQ[] = {{{1, 2, 3, 20}}, {{-0.0f, -0.0f, -0.0f, 6}}, {{-1.5f, 2.25f, 7, 9}}};
        const V4 bs[] = {{{4, 6, 15, 7}}, {{0.1f, 0.2f, 0.3f, 0.4f}}, {{-3, 8, 1.5f, 100}}};
        const V4 rs[] = {{{1, 2, 3, 3}}, {{0.7f, -0.3f, 0.35f, 0.9f}}, {{5, -2, 1.25f, -3}}};
        for (int i = 0; i < 3; ++i)
        {
            for (int pointers = 0; pointers < 4; ++pointers)
            {
                build(equalA[i], equalQ[i], bs[i], rs[i], (pointers & 1) != 0, (pointers & 2) != 0);
                const float dx = bs[i].v[0] - rs[i].v[0], dy = bs[i].v[1] - rs[i].v[1], dz = bs[i].v[2] - rs[i].v[2],
                            dw = bs[i].v[3] - rs[i].v[3];
                float sum = dx * dx;
                sum = sum + dy * dy;
                sum = sum + dz * dz;
                sum = sum + dw * dw;
                const float expected = std::sqrt(sum);
                GA2T_CHECK(f2u47(Common_VectorLengthOrProjection_C00859(gptr<void>(self))) == f2u47(expected));
            }
        }
        // one component differs (x, y or z in turn, so each of the three compares fails once): the projection
        const V4 differentA[] = {{{4, 3, 0, 5}}, {{1, 5, 3, 0}}, {{1, 2, 7, 1}}, {{-2.5f, 4.5f, 1.25f, 2}}};
        const V4 differentQ[] = {{{1, -1, 0, 2}}, {{1, 2, 3, 0}}, {{1, 2, 3, 1}}, {{0.5f, 1.5f, -2.0f, 3}}};
        for (int i = 0; i < 4; ++i)
        {
            for (int pointers = 0; pointers < 4; ++pointers)
            {
                const V4 &b = bs[i % 3];
                const V4 &r = rs[i % 3];
                build(differentA[i], differentQ[i], b, r, (pointers & 1) != 0, (pointers & 2) != 0);
                // A - Q over all lanes, then the xyz magnitude, its reciprocal, and the direction (w = 0)
                float diff[4], dir[4], d[4];
                for (int k = 0; k < 4; ++k)
                {
                    diff[k] = differentA[i].v[k] - differentQ[i].v[k];
                    d[k] = b.v[k] - r.v[k];
                }
                float sum = diff[0] * diff[0];
                sum = sum + diff[1] * diff[1];
                sum = sum + diff[2] * diff[2];
                const float magnitude = std::sqrt(sum);
                const float inverse = 1.0f / magnitude;
                for (int k = 0; k < 3; ++k)
                    dir[k] = diff[k] * inverse;
                dir[3] = 0.0f;
                // the inner product is C00760's (its own test covers the lanes it adds)
                for (int k = 0; k < 4; ++k)
                {
                    put32(scratch + 4u * k, f2u47(d[k]));
                    put32(scratch + 0x10u + 4u * k, f2u47(dir[k]));
                }
                const float expected = Common_InnerProduct_C00760(gptr<float>(scratch), gptr<float>(scratch + 0x10u));
                const float got = Common_VectorLengthOrProjection_C00859(gptr<void>(self));
                GA2T_CHECK(f2u47(got) == f2u47(expected));
            }
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47VectorLengthOrProjection);

    // C00451: view parameter copy and focal scale.
    int runWT47SetViewParams()
    {
        const int before = counters().failures;
        Env47 env;
        constexpr uint32_t self = 0x00e00000u, srcBase = 0x00e10000u;
        env.reseed();
        const uint32_t state = Axl_GetStateMember().addr;
        GA2T_CHECK(state != 0u);
        struct Case
        {
            float angle;
            uint32_t word;
            uint32_t srcOffset; // unaligned sources
        };
        const Case cases[] = {
            {1.0471976f, 640u, 0u},          {1.0471976f, 0x80000001u, 3u}, {0.5f, 0xffffffffu, 1u},
            {-0.5f, 0u, 5u},                 {0.0f, 480u, 0u},              {2.0f, 0x80000000u, 7u},
            {0.25f, 0x7fffffffu, 2u},
        };
        for (const Case &c : cases)
        {
            env.reseed();
            for (uint32_t off = 0; off < 0x100u; off += 4u)
                put32(self + off, 0x5a5a5a5au);
            uint8_t src[0x1c];
            for (unsigned i = 0; i < 0x1c; ++i)
                src[i] = static_cast<uint8_t>(0x30u + 7u * i);
            const uint32_t angleBits = f2u47(c.angle);
            std::memcpy(src, &angleBits, 4);
            std::memcpy(mem(srcBase + c.srcOffset), src, 0x1c);
            put32(state + 0x1cu, c.word);
            Common_SetViewParams_C00451(gptr<void>(self), gptr<const void>(srcBase + c.srcOffset));
            GA2T_CHECK(std::memcmp(mem(self + 0xa0u), src, 0x1c) == 0);
            // the neighbours of the copy are untouched
            GA2T_CHECK(get32(self + 0x9cu) == 0x5a5a5a5au && get32(self + 0xc0u) == 0x5a5a5a5au);
            // +0xbc = (unsigned word as float * 0.5) / tanf(angle * 0.5), the division as DIV.S
            float asFloat;
            if ((c.word & 0x80000000u) != 0u)
            {
                const float half = static_cast<float>(static_cast<int32_t>((c.word >> 1) | (c.word & 1u)));
                asFloat = half + half;
            }
            else
                asFloat = static_cast<float>(static_cast<int32_t>(c.word));
            const float tangent = Libc_tanf(c.angle * 0.5f);
            const float expected = ::ga2::fdivS(asFloat * 0.5f, tangent);
            GA2T_CHECK(get32(self + 0xbcu) == f2u47(expected));
        }
        // overlapping source: everything is loaded before it is stored
        env.reseed();
        for (uint32_t off = 0; off < 0x100u; off += 1u)
            *mem(self + off) = static_cast<uint8_t>(off * 3u + 1u);
        uint8_t original[0x1c];
        std::memcpy(original, mem(self + 0x90u), 0x1c);
        put32(state + 0x1cu, 640u);
        Common_SetViewParams_C00451(gptr<void>(self), gptr<const void>(self + 0x90u));
        GA2T_CHECK(std::memcmp(mem(self + 0xa0u), original, 0x1c) == 0);
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT47SetViewParams);
}
GA2_END_DISC_NS
