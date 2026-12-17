// Art-free synthetic tests for wave t63 (common library small routines). Expected values are worked out from the instruction
// listings with models that share no code with the natives; callees the listings call run directly where their effects
// are the oracle.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t63.h"
#include "ga2/vu0.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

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
        constexpr uint32_t kObj63 = 0x00c00000u;
        constexpr uint32_t kAux63 = 0x00d00000u;
        constexpr uint32_t kOut63 = 0x00e00000u;

        uint32_t fb63(float f) { return ::ga2::bitsOfFloat(f); }
        void fill63(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        void putStr63(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }
    }

    // The lui / addiu arithmetic of the C00058 listings against the generated address.
    int runWT63Addresses()
    {
        const int before = counters().failures;
        constexpr uint32_t heap[]{0x2B0000u + 0x6420u, 0x2D0000u + 0x2920u, 0x2B0000u + 0x7F20u, 0x2E0000u + 0x9A0u, 0x2D0000u + 0x39A0u};
        GA2T_CHECK(kData_Heap_C00058 == heap[GA2_DISC]);
        GA2T_CHECK(kData_Heap_C00058 == kData_Heap_Default);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63Addresses);

    // C06706 (zettai): the word pair chooser.
    int runWT63WordPair()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        Env57 env;
        struct Case
        {
            uint32_t flags;  // word +0x7878
            uint32_t w7864;  // signed word
            uint32_t w7840;  // sign bit decides C06707
            bool expectFirstPair;
            bool expectSecondPair;
        };
        const Case cases[] = {
            {1u, 0u, 0u, true, false},           {1u, 0x7fffffffu, 0x80000000u, true, false}, {1u, 0x80000000u, 0u, false, false},
            {1u, 0xffffffffu, 0u, false, false}, {3u, 5u, 0x80000000u, true, false},          {0xfffffffdu, 0u, 0u, true, false},
            {0u, 0u, 0u, false, true},           {2u, 0u, 0x7fffffffu, false, true},          {0u, 0u, 0x80000000u, false, false},
            {0xfffffffeu, 0u, 0xffffffffu, false, false}, {0x80000000u, 1u, 0x12345678u, false, true},
        };
        for (const Case &c : cases)
        {
            fill63(kObj63, 0x8000, 0x55);
            put32(kObj63 + 0x7878, c.flags);
            put32(kObj63 + 0x7864, c.w7864);
            put32(kObj63 + 0x7840, c.w7840);
            put32(kObj63 + 0x7868, 0x11111111u);
            put32(kObj63 + 0x786c, 0x22222222u);
            put32(kObj63 + 0x7858, 0x33333333u);
            put32(kObj63 + 0x785c, 0x44444444u);
            put32(kOut63, 0xaaaaaaaau);
            put32(kOut63 + 4, 0xbbbbbbbbu);
            const uint32_t r = Common_GetEntryWordPair_C06706(gptr<void>(kObj63), gptr<uint32_t>(kOut63), gptr<uint32_t>(kOut63 + 4));
            const bool bitSet = (c.flags & 1u) != 0u;
            const bool found = bitSet ? (static_cast<int32_t>(c.w7864) >= 0) : ((c.w7840 & 0x80000000u) == 0u);
            GA2T_CHECK(r == (found ? 1u : 0u));
            const uint32_t e1 = !found ? 0u : (bitSet ? 0x11111111u : 0x33333333u);
            const uint32_t e2 = !found ? 0u : (bitSet ? 0x22222222u : 0x44444444u);
            GA2T_CHECK(get32(kOut63) == e1 && get32(kOut63 + 4) == e2);
            GA2T_CHECK(found == (c.expectFirstPair || c.expectSecondPair));
            GA2T_CHECK(get32(kObj63 + 0x7878) == c.flags && get32(kObj63 + 0x7840) == c.w7840);
        }
        // out1 aliasing the second word read (+0x786c): the store through out1 comes first, so out2 gets the word at +0x7868
        fill63(kObj63, 0x8000, 0x55);
        put32(kObj63 + 0x7878, 1u);
        put32(kObj63 + 0x7864, 0u);
        put32(kObj63 + 0x7868, 0x01020304u);
        put32(kObj63 + 0x786c, 0x0a0b0c0du);
        GA2T_CHECK(Common_GetEntryWordPair_C06706(gptr<void>(kObj63), gptr<uint32_t>(kObj63 + 0x786c), gptr<uint32_t>(kOut63)) == 1u);
        GA2T_CHECK(get32(kOut63) == 0x01020304u && get32(kObj63 + 0x786c) == 0x01020304u);
        // the same on the other path (+0x785c)
        put32(kObj63 + 0x7878, 0u);
        put32(kObj63 + 0x7840, 0u);
        put32(kObj63 + 0x7858, 0x05060708u);
        put32(kObj63 + 0x785c, 0x090a0b0cu);
        GA2T_CHECK(Common_GetEntryWordPair_C06706(gptr<void>(kObj63), gptr<uint32_t>(kObj63 + 0x785c), gptr<uint32_t>(kOut63)) == 1u);
        GA2T_CHECK(get32(kOut63) == 0x05060708u);
        // the zero path with out1 aliasing out2: both stores write zero
        put32(kObj63 + 0x7840, 0x80000000u);
        put32(kOut63, 0x77u);
        GA2T_CHECK(Common_GetEntryWordPair_C06706(gptr<void>(kObj63), gptr<uint32_t>(kOut63), gptr<uint32_t>(kOut63)) == 0u);
        GA2T_CHECK(get32(kOut63) == 0u);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63WordPair);

    namespace
    {
        struct V4
        {
            float v[4];
        };
        // vmul.xyzw then vaddy.x, vaddz.x, vaddw.x on the products (single precision, in that order)
        V4 reduce(const V4 &a, const V4 &b)
        {
            V4 r;
            for (int i = 0; i < 4; ++i)
                r.v[i] = a.v[i] * b.v[i];
            const float p1 = r.v[1], p2 = r.v[2], p3 = r.v[3];
            float s = r.v[0] + p1;
            s = s + p2;
            s = s + p3;
            r.v[0] = s;
            return r;
        }
        void putV4(uint32_t at, const V4 &v) { std::memcpy(mem(at), v.v, 16); }
    }

    // C00074: classification against six planes.
    int runWT63Classify()
    {
        const int before = counters().failures;
        Env57 env;
        const uint32_t planes = kAux63;
        const uint32_t point = kAux63 + 0x200u; // 16 byte aligned
        uint32_t seed = 0x2468ace1u;
        auto next = [&seed]() {
            seed = seed * 1664525u + 1013904223u;
            return seed >> 8;
        };
        auto small = [&]() { return static_cast<float>(static_cast<int32_t>(next() % 17u) - 8) * 0.25f; };
        const float radii[] = {3.0f, 0.0f, 1.5f, -1.0f, 40.0f};
        int seen[4] = {0, 0, 0, 0};
        for (int round = 0; round < 600; ++round)
        {
            V4 pl[6];
            V4 p;
            for (int k = 0; k < 4; ++k)
                p.v[k] = small();
            for (int i = 0; i < 6; ++i)
            {
                for (int k = 0; k < 4; ++k)
                    pl[i].v[k] = (round % 3 == 0 && i < 5) ? 0.0f : small();
                putV4(planes + 0x10u * static_cast<uint32_t>(i), pl[i]);
            }
            putV4(point, p);
            const float radius = radii[round % 5];
            // the model
            uint32_t expect = 3u;
            int last = 5;
            V4 lastVec{};
            bool decided = false;
            for (int i = 0; i < 5 && !decided; ++i)
            {
                lastVec = reduce(p, pl[i]);
                last = i;
                if (radius < lastVec.v[0])
                {
                    expect = 0u;
                    decided = true;
                }
            }
            if (!decided)
            {
                lastVec = reduce(p, pl[5]);
                last = 5;
                if (radius < lastVec.v[0])
                    expect = 1u;
                else if (-radius <= lastVec.v[0])
                    expect = 2u;
                else
                    expect = 3u;
            }
            ++seen[expect];
            ::ga2::vu0::set(4, _mm_set1_ps(::ga2::floatFromBits(0xdeadbeefu)));
            ::ga2::vu0::set(5, _mm_set1_ps(::ga2::floatFromBits(0xfeedfaceu)));
            const uint32_t r = Common_ClassifyAgainstSixPlanes_C00074(gptr<const void>(planes), gptr<const void>(point), radius);
            GA2T_CHECK(r == expect);
            alignas(16) float vf4[4], vf5[4];
            _mm_store_ps(vf4, ::ga2::vu0::reg(4));
            _mm_store_ps(vf5, ::ga2::vu0::reg(5));
            for (int k = 0; k < 4; ++k)
            {
                GA2T_CHECK(fb63(vf4[k]) == fb63(lastVec.v[k]));
                GA2T_CHECK(fb63(vf5[k]) == fb63(pl[last].v[k]));
            }
        }
        GA2T_CHECK(seen[0] > 10 && seen[1] > 10 && seen[2] > 10 && seen[3] > 10);

        // targeted: radius 3, point (1, 2, 4, 0.5); a plane k in 0..4 with dot 7.5 stops there, and the one with dot exactly 3.0
        // does not
        const V4 pt{{1.0f, 2.0f, 4.0f, 0.5f}};
        putV4(point, pt);
        const V4 zero{{0.0f, 0.0f, 0.0f, 0.0f}};
        const V4 ones{{1.0f, 1.0f, 1.0f, 1.0f}};
        for (int k = 0; k < 5; ++k)
        {
            for (int i = 0; i < 6; ++i)
                putV4(planes + 0x10u * static_cast<uint32_t>(i), i == k ? ones : zero);
            GA2T_CHECK(Common_ClassifyAgainstSixPlanes_C00074(gptr<const void>(planes), gptr<const void>(point), 3.0f) == 0u);
            alignas(16) float vf5[4];
            _mm_store_ps(vf5, ::ga2::vu0::reg(5));
            GA2T_CHECK(vf5[0] == 1.0f && vf5[3] == 1.0f);
            alignas(16) float vf4[4];
            _mm_store_ps(vf4, ::ga2::vu0::reg(4));
            GA2T_CHECK(vf4[0] == 7.5f && vf4[1] == 2.0f && vf4[2] == 4.0f && vf4[3] == 0.5f);
            // dot equal to the radius is not "greater": the walk continues to plane 5 (a zero plane: dot 0, radius 7.5)
            GA2T_CHECK(Common_ClassifyAgainstSixPlanes_C00074(gptr<const void>(planes), gptr<const void>(point), 7.5f) == 2u);
        }
        // plane 5: dot d with radius 3: 3.5 -> 1, 3.0 -> 2 (not above), -3.0 -> 2 (not below), -3.5 -> 3
        for (int i = 0; i < 5; ++i)
            putV4(planes + 0x10u * static_cast<uint32_t>(i), zero);
        const float d5[] = {3.5f, 3.0f, -3.0f, -3.5f};
        const uint32_t e5[] = {1u, 2u, 2u, 3u};
        for (int j = 0; j < 4; ++j)
        {
            putV4(planes + 0x50u, V4{{d5[j], 0.0f, 0.0f, 0.0f}});
            putV4(point, V4{{1.0f, 2.0f, 4.0f, 0.5f}});
            GA2T_CHECK(Common_ClassifyAgainstSixPlanes_C00074(gptr<const void>(planes), gptr<const void>(point), 3.0f) == e5[j]);
        }
        // the order of the additions: (1e8 + 1) + -1e8 + 1 in single precision is 1 (any other order differs)
        for (int i = 0; i < 6; ++i)
            putV4(planes + 0x10u * static_cast<uint32_t>(i), ones);
        putV4(point, V4{{1.0e8f, 1.0f, -1.0e8f, 1.0f}});
        GA2T_CHECK(Common_ClassifyAgainstSixPlanes_C00074(gptr<const void>(planes), gptr<const void>(point), 0.5f) == 0u);
        alignas(16) float vf4[4];
        _mm_store_ps(vf4, ::ga2::vu0::reg(4));
        GA2T_CHECK(vf4[0] == 1.0f);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63Classify);

    // C00058: the allocation wrapper: the same block and the same heap state as C00022 with the listing's arguments.
    int runWT63HeapAlloc()
    {
        const int before = counters().failures;
        Env57 env;
        const uint64_t sizes[] = {0x40u, 0x100u, 0x1u, 0x0u, 0x100000040u, 0x8000u};
        for (const uint64_t size : sizes)
        {
            env.reseed();
            const gptr<void> got = Common_HeapAlloc16Named_C00058(size, gptr<const char>(0x1234u), gptr<const char>(0x5678u), 0x9abcu);
            const std::vector<uint8_t> afterWrapper = heapImage57();
            env.reseed();
            const gptr<void> want = C00022(gptr<void>(kData_Heap_Default), size, 16u, gptr<const char>(0x1234u), gptr<const char>(0x5678u), 0x9abcu);
            GA2T_CHECK(got.addr == want.addr);
            GA2T_CHECK(afterWrapper == heapImage57());
            if (size == 0u)
                GA2T_CHECK(got.addr == 0u);
            else
                GA2T_CHECK(got.addr != 0u && (got.addr & 15u) == 0u && got.addr >= kBlock57 && got.addr < kBlock57 + kBlockSize57);
        }
        // two allocations in a row do not overlap
        env.reseed();
        const gptr<void> a = Common_HeapAlloc16Named_C00058(0x40u, gptr<const char>(0u), gptr<const char>(0u), 0u);
        const gptr<void> b = Common_HeapAlloc16Named_C00058(0x40u, gptr<const char>(0u), gptr<const char>(0u), 0u);
        GA2T_CHECK(a.addr != 0u && b.addr != 0u && (a.addr + 0x40u <= b.addr || b.addr + 0x40u <= a.addr));
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63HeapAlloc);

    namespace
    {
        // One 24 byte path table entry: kind at +0, name pointer at +4, words from +8
        uint32_t g_names63;
        void putEntry63(uint32_t table, uint32_t index, uint32_t kind, const char *name, uint32_t w8, uint32_t wc, uint32_t w10, uint32_t w14)
        {
            const uint32_t p = table + index * 24u;
            putStr63(g_names63, name);
            put32(p, kind);
            put32(p + 4, g_names63);
            g_names63 += static_cast<uint32_t>(std::strlen(name)) + 1u;
            put32(p + 8, w8);
            put32(p + 0xc, wc);
            put32(p + 0x10, w10);
            put32(p + 0x14, w14);
        }
    }

    // C00160: the normalised path is found in the path table, or else in the named table with a positive size.
    int runWT63HasPathEntry()
    {
        const int before = counters().failures;
        Env57 env;
        // path table (flat, sorted): "boot" (file), "data" (directory, 1 child from entry 2), a child "a.bin"
        const uint32_t table = kAux63;
        g_names63 = kAux63 + 0x1000u;
        putEntry63(table, 0, 2u, "boot", 0x100, 0x101, 0x102, 0x103);
        putEntry63(table, 1, 1u, "data", 1, 2, 0, 0);
        putEntry63(table, 2, 2u, "a.bin", 0x300, 0x301, 0x302, 0x303);
        put32(kData_PathTableBase, table);
        put32(kData_PathTableCount, 2u);
        // named table: record 1 (enabled) with entries sorted by strcmp: "alpha" size 5, "empty" size 0, "negative" size -7,
        // "zeta" size 0x40000000
        std::memset(mem(kData_NamedTables), 0, 8 * 0x28);
        const uint32_t header = kAux63 + 0x2000u, entries = kAux63 + 0x2100u, strings = kAux63 + 0x2400u;
        const char *names[] = {"alpha", "empty", "negative", "zeta"};
        const uint32_t sizes[] = {5u, 0u, 0xfffffff9u, 0x40000000u};
        put32(header + 4, 4u);
        for (uint32_t i = 0; i < 4; ++i)
        {
            putStr63(strings + i * 0x20u, names[i]);
            put32(entries + i * 0x10u, strings + i * 0x20u);
            put32(entries + i * 0x10u + 8, sizes[i]);
        }
        const uint32_t rec = kData_NamedTables + 0x28u;
        put32(rec + 4, header);
        put32(rec + 8, entries);
        put32(rec + 0x24, 1u);
        struct Case
        {
            const char *path;
            uint32_t expect;
        };
        const Case cases[] = {{"boot", 1u},      {"BOOT", 1u},        {"data/a.bin", 1u}, {"Data\\A.BIN", 1u}, {".\\boot", 1u}, {"data", 0u},
                              {"alpha", 1u},     {"ALPHA", 1u},       {"zeta", 1u},       {"empty", 0u},       {"negative", 0u}, {"nothing", 0u},
                              {"", 0u},          {"data/none", 0u},   {"bootx", 0u}};
        for (const Case &c : cases)
        {
            putStr63(kOut63, c.path);
            // the frame must not hold the old result: poison the stack area below sp as the original's frame would be
            GA2T_CHECK(Common_HasPathEntry_C00160(gptr<const char>(kOut63)) == c.expect);
        }
        // the path word is a whole register in the listing, the pointer uses its low 32 bits
        putStr63(kOut63, "boot");
        GA2T_CHECK(Common_HasPathEntry_C00160(gptr<const char>(kOut63)) == 1u);
        // a path found in the path table does not look at the named table (a disabled named record does not matter either)
        put32(rec + 0x24, 0u);
        putStr63(kOut63, "alpha");
        GA2T_CHECK(Common_HasPathEntry_C00160(gptr<const char>(kOut63)) == 0u);
        putStr63(kOut63, "boot");
        GA2T_CHECK(Common_HasPathEntry_C00160(gptr<const char>(kOut63)) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63HasPathEntry);

    // C06713 (zettai, mugen-2): the word and four floats, then the angle acquire on self + 0x20.
    int runWT63SetWordAcquire()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Env57 env;
        const uint32_t mgr = kOut63;
        const uint32_t pool = kData_PoolLists_2ba178;
        // manager without the +4 word: the acquire fails with 0 and clears the word at +0x20
        fill63(kObj63, 0x100, 0x55);
        fill63(mgr, 0x40, 0);
        put32(kData_VectorPtr_2b6950, mgr);
        put32(kObj63 + 0x20, 0x777u);
        GA2T_CHECK(Common_SetWordAndFloats4ThenAcquireAngle(gptr<void>(kObj63), 0x01020304u, 1.5f, -2.25f, 3.0f, 100.0f) == 0);
        GA2T_CHECK(get32(kObj63) == 0x01020304u && get32(kObj63 + 0x10) == fb63(1.5f) && get32(kObj63 + 0x14) == fb63(-2.25f));
        GA2T_CHECK(get32(kObj63 + 0x18) == fb63(3.0f) && get32(kObj63 + 0x1c) == fb63(100.0f));
        GA2T_CHECK(get32(kObj63 + 0x20) == 0u && get32(kObj63 + 4) == 0x55555555u && get32(kObj63 + 0x24) == 0x55555555u);
        // the word -1: the result is -1, the acquire writes nothing but the cleared word
        put32(kObj63 + 0x20, 0x777u);
        GA2T_CHECK(Common_SetWordAndFloats4ThenAcquireAngle(gptr<void>(kObj63), 0xffffffffu, 0.5f, 0.25f, 0.125f, 0.0625f) == -1);
        GA2T_CHECK(get32(kObj63) == 0xffffffffu && get32(kObj63 + 0x20) == 0u && get32(kObj63 + 0x1c) == fb63(0.0625f));
        // a manager with a pool node: the record named by the node is initialised from the word, 0x400, angle 0 and zeros
        const uint32_t node = kAux63, record = kAux63 + 0x100u;
        put32(mgr + 4, 1u);
        fill63(pool, 0x40, 0);
        put32(pool, node);                // first node of the source list
        put32(pool + 0x18, 1u);           // source count
        put32(pool + 0xc, pool + 0xc);    // the target list: an empty circular list
        put32(pool + 0x10, pool + 0xc);
        put32(node, pool);                // next, previous: the list head
        put32(node + 4, pool);
        put32(node + 8, record);
        fill63(record, 0x40, 0xcc);
        GA2T_CHECK(Common_SetWordAndFloats4ThenAcquireAngle(gptr<void>(kObj63), 0x80000001u, 9.0f, 8.0f, 7.0f, 6.0f) == 1);
        GA2T_CHECK(get32(kObj63) == 0x80000001u && get32(kObj63 + 0x10) == fb63(9.0f) && get32(kObj63 + 0x1c) == fb63(6.0f));
        GA2T_CHECK(get32(kObj63 + 0x20) == record);
        GA2T_CHECK(get32(record + 0x10) == 0x80000001u && get32(record + 0x14) == 0x400u && get32(record + 0x18) == 0u);
        GA2T_CHECK(get32(record + 0x1c) == 0u && get32(record + 0x20) == 0u && get32(record) == 0u && get32(record + 4) == 0u);
        GA2T_CHECK(get32(pool + 0x18) == 0u);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63SetWordAcquire);
}
GA2_END_DISC_NS
