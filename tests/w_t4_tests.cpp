// Art-free tests of the wave t4 natives (compiled once per disc): accessors, selector tables and a table search against
// hand-built objects, the screen projection and the map segment test against independent models, the unit float steppers
// and set-up against models written from the decompiler's structure of each function, the VU0 distance accumulator, the
// plane test of a unit point and the text display manager update. Per-disc offsets are read from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t4.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kObj2 = 0x00810000u;
        constexpr uint32_t kGame = 0x00850000u;
        constexpr uint32_t kStack = 0x00f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        bool same(float a, float b) { return bitsOf(a) == bitsOf(b); }

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }

        // ------------------------------------------------------------------------------------------------ accessors
        void testAccessors()
        {
            installArena();
            const gptr<void> o(kObj);
            for (uint32_t off = 0; off < 0x800; off += 4)
                W32(kObj + off, 0x10000000u + off * 0x101u);
            GA2T_CHECK(Game_GetWord8(o) == R32(kObj + 8));
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kO1AC = 0x1C4, kO1B0 = 0x1C8, kO1A8 = 0x1C0, kO1A4 = 0x1BC, kO700 = 0xD90;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kO1AC = 0x1AC, kO1B0 = 0x1B0, kO1A8 = 0x1A8, kO1A4 = 0x1A4, kO700 = 0xBA4;
#else
            constexpr uint32_t kO1AC = 0x1AC, kO1B0 = 0x1B0, kO1A8 = 0x1A8, kO1A4 = 0x1A4, kO700 = 0x700;
#endif
            GA2T_CHECK(Game_GetWord1AC(o) == R32(kObj + kO1AC));
            GA2T_CHECK(Game_GetWord1B0(o) == R32(kObj + kO1B0));
            GA2T_CHECK(Game_GetWord50(o) == R32(kObj + 0x50));
            // C01546: the offset per disc, from each disc's own listing (addiu v0, a0, imm)
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t k5c54 = 0x5C54u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t k5c54 = 0x7324u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t k5c54 = 0x5C5Cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t k5c54 = 0x769Cu;
#else
            constexpr uint32_t k5c54 = 0x7328u;
#endif
            GA2T_CHECK(Game_AddressOf5C54(o).addr == kObj + k5c54);
            GA2T_CHECK(Game_AddressOf5C54(gptr<void>(0x1000u)).addr == 0x1000u + k5c54);
            // C01499: bit 1 of the word (+0xa8 on zettai and mugen-2, +0x198 on the others)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBitOff = 0xA8;
#else
            constexpr uint32_t kBitOff = 0x198;
#endif
            const uint32_t pats[] = {0u, 1u, 2u, 3u, 4u, 0x80000000u, 0x80000002u, 0xfffffffdu, 0xffffffffu, 0x7ffffffeu};
            for (uint32_t p : pats)
            {
                W32(kObj + kBitOff, p);
                GA2T_CHECK(Game_GetBit1OfWordA8(o) == ((p >> 1) & 1u));
            }
            // C03314: bit 0 of the word at +0
            for (uint32_t p : pats)
            {
                W32(kObj, p);
                GA2T_CHECK(Game_GetBit0OfWord0(o) == (p & 1u));
            }
            // C03361: the word at +0x5c is not 0
            W32(kObj + 0x5C, 0);
            GA2T_CHECK(Game_IsWord5CNonZero(o) == 0u);
            W32(kObj + 0x5C, 0x80000000u);
            GA2T_CHECK(Game_IsWord5CNonZero(o) == 1u);
            W32(kObj + 0x5C, 1);
            GA2T_CHECK(Game_IsWord5CNonZero(o) == 1u);
            // C01606: indexed word, the index scaled by 4 (negative index goes below the object)
            for (uint32_t i = 0; i < 16; ++i)
                W32(kObj + 0x100 + i * 4, 0x2000u + i);
            GA2T_CHECK(Game_GetIndexedWord(gptr<void>(kObj + 0x100), 0) == 0x2000u);
            GA2T_CHECK(Game_GetIndexedWord(gptr<void>(kObj + 0x100), 15) == 0x200Fu);
            W32(kObj + 0xFC, 0xabcd0001u);
            GA2T_CHECK(Game_GetIndexedWord(gptr<void>(kObj + 0x100), -1) == 0xabcd0001u);
            // C01716: any bit of the mask in the word at +0x700
            const uint32_t words[] = {0u, 1u, 0x80000000u, 0xf0f0f0f0u, 0xffffffffu};
            const uint32_t masks[] = {0u, 1u, 0x80000000u, 0x0f0f0f0fu, 0xffffffffu, 0x00000030u};
            for (uint32_t w : words)
                for (uint32_t m : masks)
                {
                    W32(kObj + kO700, w);
                    GA2T_CHECK(Game_TestWord700Mask(o, m) == (((w & m) != 0u) ? 1u : 0u));
                }
            // C03295: word +0x1a8 set and float +0x1a4 below 0
            const float fl[] = {-1.0f, -0.0f, 0.0f, 1.0f, -1e-30f, -3.5e8f, fromBits(0xff7fffffu)};
            for (float f : fl)
                for (uint32_t w : {0u, 1u, 0xffffffffu})
                {
                    WF(kObj + kO1A4, f);
                    W32(kObj + kO1A8, w);
                    GA2T_CHECK(Game_IsWord1A8SetAndFloat1A4Negative(o) == ((w != 0u && f < 0.0f) ? 1u : 0u));
                }
            Game_EmptyFn3577();
        }

        void testSelectors()
        {
            installArena();
            const gptr<void> o(kObj);
            // per-disc offsets of the words (dossier lines): selectors 6, 7, 4, 5 and 0x10, 0x12, 0x11, 0x13
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t o6 = 0xE48, o7 = 0xE4C, o4 = 0xE50, o5 = 0xE54, o10 = 0xE58, o12 = 0xE5C, o11 = 0xE60, o13 = 0xE64;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t o6 = 0xC5C, o7 = 0xC60, o4 = 0xC64, o5 = 0xC68, o10 = 0xC6C, o12 = 0xC70, o11 = 0xC74, o13 = 0xC78;
#else
            constexpr uint32_t o6 = 0x7A4, o7 = 0x7A8, o4 = 0x7AC, o5 = 0x7B0, o10 = 0x7B4, o12 = 0x7B8, o11 = 0x7BC, o13 = 0x7C0;
#endif
            for (uint32_t off = 0x7A0; off < 0xE80; off += 4)
                W32(kObj + off, 0x30000000u + off);
            // C01746: 4 -> +0x7ac, 5 -> +0x7b0, 6 -> +0x7a4, 7 -> +0x7a8
            for (int32_t s = -20; s < 40; ++s)
            {
                uint32_t e = 0;
                if (s == 4) e = R32(kObj + o4);
                if (s == 5) e = R32(kObj + o5);
                if (s == 6) e = R32(kObj + o6);
                if (s == 7) e = R32(kObj + o7);
                GA2T_CHECK(Game_GetWord7A4ByIndex4To7(o, s) == e);
            }
            GA2T_CHECK(Game_GetWord7A4ByIndex4To7(o, INT32_MIN) == 0u);
            GA2T_CHECK(Game_GetWord7A4ByIndex4To7(o, INT32_MAX) == 0u);
            // C01750: 0x10 -> +0x7b4, 0x11 -> +0x7bc, 0x12 -> +0x7b8, 0x13 -> +0x7c0
            for (int32_t s = -20; s < 60; ++s)
            {
                uint32_t e = 0;
                if (s == 0x10) e = R32(kObj + o10);
                if (s == 0x11) e = R32(kObj + o11);
                if (s == 0x12) e = R32(kObj + o12);
                if (s == 0x13) e = R32(kObj + o13);
                GA2T_CHECK(Game_GetWord7B4ByIndex10To13(o, s) == e);
            }
            GA2T_CHECK(Game_GetWord7B4ByIndex10To13(o, INT32_MIN) == 0u);
            GA2T_CHECK(Game_GetWord7B4ByIndex10To13(o, INT32_MAX) == 0u);
        }

        void testTable()
        {
            installArena();
            // C06817: first nonzero word of the 0x50 from +0x174 whose object has +0x16c == key
            if constexpr (kOnDisc_Game_FindObjectByWord16C)
            {
                const uint32_t objs = 0x00820000u;
                for (uint32_t i = 0; i < 0x60; ++i)
                {
                    W32(kObj + 0x174 + i * 4, (i % 3 == 0) ? 0u : objs + i * 0x400u);
                    W32(objs + i * 0x400u + 0x16C, 1000u + i);
                }
                GA2T_CHECK(Game_FindObjectByWord16C(gptr<void>(kObj), 1001u) == objs + 1 * 0x400u);
                GA2T_CHECK(Game_FindObjectByWord16C(gptr<void>(kObj), 1000u) == 0u);       // entry 0 is null
                GA2T_CHECK(Game_FindObjectByWord16C(gptr<void>(kObj), 1000u + 79) == objs + 79 * 0x400u);
                GA2T_CHECK(Game_FindObjectByWord16C(gptr<void>(kObj), 1000u + 80) == 0u);  // entry 80 is not searched
                GA2T_CHECK(Game_FindObjectByWord16C(gptr<void>(kObj), 5u) == 0u);
                // a duplicate key: the first one wins
                W32(objs + 5 * 0x400u + 0x16C, 7u);
                W32(objs + 4 * 0x400u + 0x16C, 7u);
                GA2T_CHECK(Game_FindObjectByWord16C(gptr<void>(kObj), 7u) == objs + 4 * 0x400u);
                // key 0 matches an object with a zero word (the null entries are skipped, not matched)
                W32(objs + 2 * 0x400u + 0x16C, 0u);
                GA2T_CHECK(Game_FindObjectByWord16C(gptr<void>(kObj), 0u) == objs + 2 * 0x400u);
            }
            // C06819
            if constexpr (kOnDisc_Game_GetWord2FCOfCurrentObject)
            {
                const uint32_t objA = 0x00830000u, objB = 0x00831000u;
                for (uint32_t idx = 0; idx < 4; ++idx)
                    W32(kObj + 0x174 + idx * 4, 0);
                W32(kObj + 0x174 + 1 * 4, objA);
                W32(kObj + 0x174 + 2 * 4, objB);
                W32(objA + 0x364, 5);
                W32(objA + 0xAAC, 6);
                W32(objA + 0x2FC, 0x1234u);
                W32(objB + 0x364, 0);
                W32(objB + 0xAAC, 6);
                W32(objB + 0x2FC, 0x5678u);
                W32(kObj + 0x544, 0);
                GA2T_CHECK(Game_GetWord2FCOfCurrentObject(gptr<void>(kObj)) == 0u); // null entry
                W32(kObj + 0x544, 1);
                GA2T_CHECK(Game_GetWord2FCOfCurrentObject(gptr<void>(kObj)) == 0x1234u);
                W32(objA + 0xAAC, 0);
                GA2T_CHECK(Game_GetWord2FCOfCurrentObject(gptr<void>(kObj)) == 0u);
                W32(objA + 0xAAC, 1);
                W32(objA + 0x364, 0);
                GA2T_CHECK(Game_GetWord2FCOfCurrentObject(gptr<void>(kObj)) == 0u);
                W32(kObj + 0x544, 2);
                GA2T_CHECK(Game_GetWord2FCOfCurrentObject(gptr<void>(kObj)) == 0u); // +0x364 of B is 0
                W32(objB + 0x364, 0x80000000u);
                GA2T_CHECK(Game_GetWord2FCOfCurrentObject(gptr<void>(kObj)) == 0x5678u);
            }
        }

        // ------------------------------------------------------------------------------------------------ geometry
        void testProject()
        {
            installArena();
            beginCtx();
            W32(kData_GamePtr_2cca6c, kGame);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kMat = 0x4D0;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMat = 0x570;
#else
            constexpr uint32_t kMat = 0x4C0;
#endif
            // rows used as columns: out = x*r0 + y*r1 + z*r2 + w*r3 = (x, y, 0, z)
            const float rows[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0};
            for (int i = 0; i < 16; ++i)
                WF(kGame + kMat + i * 4, rows[i]);
            const uint32_t vin = kObj + 0x100, out = kObj + 0x200;
            struct Case { float x, y, z; };
            const Case cases[] = {{8, 6, 2}, {8, 6, -4}, {1, 1, 3}, {0, 0, 1}, {-5, 7, 0.25f}, {8, 6, 0}, {1e30f, 1, 1e-5f}};
            for (const Case &c : cases)
            {
                WF(vin, c.x); WF(vin + 4, c.y); WF(vin + 8, c.z); WF(vin + 12, 1.0f);
                WF(out, 99.0f); WF(out + 4, 98.0f); WF(out + 8, 97.0f);
                Game_ProjectPointToScreen(gptr<void>(0x1234u), gptr<float>(vin), gptr<float>(out));
                const float w = c.z;
                float ex, ey;
                if (w == 0.0f)
                {
                    ex = 0.0f;
                    ey = 0.0f;
                }
                else
                {
                    const volatile float qx = c.x / w, qy = c.y / w;
                    ex = (qx - 2048.0f) + 320.0f;
                    ey = (qy - 2048.0f) + 240.0f;
                }
                GA2T_CHECK(same(RF(out), ex));
                GA2T_CHECK(same(RF(out + 4), ey));
                GA2T_CHECK(RF(out + 8) == 97.0f); // third float untouched
            }
        }

        // 2D cross product of (b - a) and (c - a)
        float cross(float ax, float ay, float bx, float by, float cx, float cy) { return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax); }

        void testSegments()
        {
            installArena();
            beginCtx();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kArr = 0x18, kCnt = 0x1C;
#else
            constexpr uint32_t kArr = 0x20, kCnt = 0x24;
#endif
            const uint32_t recs = 0x00840000u, out = 0x00841000u;
            struct Rec { float x1, y1, x2, y2, o0, o1; };
            const Rec rs[] = {{0, 0, 10, 0, 11, 12}, {0, 5, 10, 5, 21, 22}, {20, 20, 30, 30, 31, 32}, {-4, -4, -4, 4, 41, 42}};
            for (int i = 0; i < 4; ++i)
            {
                const uint32_t a = recs + i * 0x20u;
                WF(a, rs[i].x1); WF(a + 4, rs[i].y1); WF(a + 8, rs[i].x2); WF(a + 12, rs[i].y2); WF(a + 16, rs[i].o0); WF(a + 20, rs[i].o1);
                W32(a + 24, 0xdeadu); W32(a + 28, 0xbeefu);
            }
            W32(kObj + kArr, recs);
            struct Q { float ax, ay, bx, by; };
            const Q qs[] = {{5, -5, 5, 5},   {5, 1, 5, 5},  {5, 6, 5, 9},   {5, 0, 5, 3}, {-10, 0, 0, 0}, {-10, 0, -5, 0}, {-4, 4, -4, 9},
                            {25, 25, 26, 20}, {-1, -1, 12, 1}, {3, 3, 3, 3}, {0, 0, 10, 0}, {2, -3, 4, -1}, {-6, -6, -2, -2}, {12, 4, 12, 6}};
            for (uint32_t count = 0; count <= 4; ++count)
                for (const Q &q : qs)
                {
                    W32(kObj + kCnt, count);
                    WF(out, -1.0f); WF(out + 4, -2.0f);
                    // expected: the first of the records that the segment crosses (both end point pairs on opposite sides or on a line)
                    int hit = -1;
                    for (uint32_t i = 0; i < count && hit < 0; ++i)
                    {
                        const Rec &r = rs[i];
                        const float s1 = cross(r.x1, r.y1, r.x2, r.y2, q.ax, q.ay) * cross(r.x1, r.y1, r.x2, r.y2, q.bx, q.by);
                        const float s2 = cross(q.ax, q.ay, q.bx, q.by, r.x1, r.y1) * cross(q.ax, q.ay, q.bx, q.by, r.x2, r.y2);
                        if (s1 <= 0.0f && s2 <= 0.0f)
                            hit = static_cast<int>(i);
                    }
                    const int32_t r = Game_FindCrossingMapSegment(q.ax, q.ay, q.bx, q.by, gptr<void>(kObj), gptr<float>(out));
                    GA2T_CHECK(r == (hit >= 0 ? 1 : 0));
                    GA2T_CHECK(RF(out) == (hit >= 0 ? rs[hit].o0 : -1.0f));
                    GA2T_CHECK(RF(out + 4) == (hit >= 0 ? rs[hit].o1 : -2.0f));
                    // out == 0: no write, the same result
                    const int32_t r0 = Game_FindCrossingMapSegment(q.ax, q.ay, q.bx, q.by, gptr<void>(kObj), gptr<float>(0u));
                    GA2T_CHECK(r0 == r);
                }
            // a negative count searches nothing
            W32(kObj + kCnt, 0xfffffff0u);
            GA2T_CHECK(Game_FindCrossingMapSegment(5, -5, 5, 5, gptr<void>(kObj), gptr<float>(out)) == 0);
        }

        // ------------------------------------------------------------------------------------------------ unit objects
        void testCrest()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t oF1A8 = 0x1A8, oA = 0x320, oB = 0x180, oF330 = 0x330, oW1DC = 0x1DC, oW334 = 0x334;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t oF1A8 = 0x1B8, oA = 0x380, oB = 0x190, oF330 = 0x390, oW1DC = 0x21C, oW334 = 0x394;
#else
            constexpr uint32_t oF1A8 = 0x1B8, oA = 0x360, oB = 0x190, oF330 = 0x370, oW1DC = 0x210, oW334 = 0x374;
#endif
            const gptr<void> o(kObj);
            auto sentinels = [&]() {
                for (unsigned n = 4; n <= 5; ++n)
                    c.vu0_vf[n] = _mm_set_ps(1.5f, 2.5f, 3.5f, 4.5f);
                c.vu0_q = 77.0f;
            };
            struct Case { float a[4], b[4]; float f330; int32_t w1dc, w334; };
            const Case cases[] = {{{3, 4, 0, 9}, {0, 0, 0, 8}, 10.0f, 100, 7},
                                  {{3, 4, 0, 9}, {0, 0, 0, 8}, 998.0f, 100, 7},   // 998 + 5 = 1003 >= 1000
                                  {{3, 4, 0, 9}, {0, 0, 0, 8}, 998.0f, 0, 7},     // word +0x1dc not above 0
                                  {{3, 4, 0, 9}, {0, 0, 0, 8}, 998.0f, -5, 7},
                                  {{30, 40, 0, 1}, {0, 0, 0, 2}, 1000.0f, 50, 9}, // distance 50: not added, 1000 reached
                                  {{300, 400, 0, 1}, {0, 0, 0, 2}, 10.0f, 50, 9}, // far: not added
                                  {{1, 2, 3, 1}, {-1, -2, -3, 2}, 990.0f, 7, 100}, // 14 -> 1004
                                  {{0, 0, 0, 1}, {0, 0, 0, 1}, 5.0f, 7, 100}};
            for (const Case &k : cases)
            {
                for (int i = 0; i < 4; ++i) { WF(kObj + oA + i * 4, k.a[i]); WF(kObj + oB + i * 4, k.b[i]); }
                WF(kObj + oF330, k.f330);
                W32(kObj + oW1DC, static_cast<uint32_t>(k.w1dc));
                W32(kObj + oW334, static_cast<uint32_t>(k.w334));
                WF(kObj + oF1A8, 2.0f);
                sentinels();
                CUnitCrest_vfn_7(o);
                // expected
                const float dx = k.a[0] - k.b[0], dy = k.a[1] - k.b[1], dz = k.a[2] - k.b[2];
                const float sx = dx * dx, sy = dy * dy, sz = dz * dz;
                const float sum = (sx + sy) + sz;
                const float d = std::sqrt(sum);
                float f = k.f330;
                if (d < 50.0f)
                    f = f + d;
                int32_t w = k.w1dc;
                if (1000.0f <= f)
                {
                    if (w > 0)
                        w = w - k.w334;
                    f = f - 1000.0f;
                }
                GA2T_CHECK(same(RF(kObj + oF330), f));
                GA2T_CHECK(R32(kObj + oW1DC) == static_cast<uint32_t>(w));
                GA2T_CHECK(same(c.vu0_q, d));
                float l4[4], l5[4];
                _mm_storeu_ps(l4, c.vu0_vf[4]);
                _mm_storeu_ps(l5, c.vu0_vf[5]);
                GA2T_CHECK(l4[0] == k.a[0] && l4[1] == k.a[1] && l4[2] == k.a[2] && l4[3] == k.a[3]);
                GA2T_CHECK(l5[0] == sum && l5[1] == sy && l5[2] == sz && l5[3] == k.b[3]);
            }
            // float at +0x1a8 equal to 0 (also -0.0): nothing changes
            for (float z : {0.0f, -0.0f})
            {
                WF(kObj + oF1A8, z);
                WF(kObj + oF330, 1234.0f);
                W32(kObj + oW1DC, 9);
                sentinels();
                CUnitCrest_vfn_7(o);
                GA2T_CHECK(RF(kObj + oF330) == 1234.0f && R32(kObj + oW1DC) == 9u && c.vu0_q == 77.0f);
                float l4[4];
                _mm_storeu_ps(l4, c.vu0_vf[4]);
                GA2T_CHECK(l4[0] == 4.5f && l4[3] == 1.5f);
            }
        }

        void testEnemy()
        {
            installArena();
            if constexpr (!kOnDisc_CUnitEnemy_vfn_7)
                return;
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSub = 0x790, kSecond = 0x208;
#else
            constexpr uint32_t kSub = 0x6B0, kSecond = 0x204;
#endif
            const uint32_t link = 0x00860000u;
            W32(kObj + kSub + 0x14, link);
            W32(link + 0x90, 0x11112222u);
            W32(link + 0x8C, 0x33334444u);
            W32(kObj + 0x200, 0xaaaaaaaau);
            W32(kObj + kSecond, 0xbbbbbbbbu);
            W32(kObj + 0x204, 0xccccccccu); // eigou-1: not written (its second slot is +0x208)
            CUnitEnemy_vfn_7(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x200) == 0x11112222u);
            GA2T_CHECK(R32(kObj + kSecond) == 0x33334444u);
            if (kSecond == 0x208)
                GA2T_CHECK(R32(kObj + 0x204) == 0xccccccccu);
        }

        // Models of the steppers, written from the structure the decompiler gives (not from the listing order).
        struct StepState
        {
            uint32_t w210, w204, w168, gword, wC74, g450, w384, w334, w648;
            float f248, f1B8, f258, f250;
            uint32_t partner;
        };

        void modelStep1B8(const StepState &s, float dt, float &res, float &partnerRes)
        {
            partnerRes = 99.0f;
            if (s.w210 == 0 || s.w204 == 0)
            {
                res = 0.0f;
                return;
            }
            float cur = s.f1B8 + s.f248 * dt;
            bool b = false;
            if (s.w168 == s.gword && s.wC74 != 0 && s.g450 != 0)
                b = s.g450 != 3;
            float v2, v3;
            if (b)
            {
                partnerRes = 0.0f;
                v2 = 0.0f;
                v3 = s.f250;
            }
            else
            {
                v2 = cur;
                v3 = s.f258;
                if (v3 < v2)
                {
                    v3 = s.f250;
                }
                else if (0.0f <= s.f248)
                {
                    v3 = s.f250;
                }
                else
                {
                    v2 = v3;
                    if (s.w384 == 0)
                    {
                        if (s.w334 == 0)
                            v2 = 0.0f;
                    }
                    else if (s.w334 == 0 && (v2 = 0.0f, s.w648 != 3))
                        v2 = v3;
                    v3 = s.f250;
                }
            }
            if (v2 <= v3)
                v3 = v2;
            res = v3;
        }

        void testStep1B8()
        {
            installArena();
            if constexpr (!kOnDisc_Game_StepFloat1B8)
                return;
            beginCtx();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t oW210 = 0x21C, oW204 = 0x208, oF248 = 0x254, oG554 = 0x5FC, oWC74 = 0xD74, oG450 = 0x4F0, oW340 = 0x360,
                               oF258 = 0x264, oF250 = 0x25C, oW384 = 0x3A4, oW334 = 0x354, oW648 = 0x720;
#else
            constexpr uint32_t oW210 = 0x210, oW204 = 0x204, oF248 = 0x248, oG554 = 0x554, oWC74 = 0xC74, oG450 = 0x450, oW340 = 0x340,
                               oF258 = 0x258, oF250 = 0x250, oW384 = 0x384, oW334 = 0x334, oW648 = 0x648;
#endif
            W32(kData_GamePtr_2cca6c, kGame);
            Rng rng(11);
            const float fv[] = {-2.0f, -1.0f, 0.0f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f};
            const float dts[] = {0.5f, 1.0f, 2.0f};
            for (int it = 0; it < 6000; ++it)
            {
                StepState s{};
                s.w210 = rng.below(5) == 0 ? 0u : 1u + rng.below(3);
                s.w204 = rng.below(5) == 0 ? 0u : 1u + rng.below(3);
                s.w168 = rng.below(3);
                s.gword = rng.below(3);
                s.wC74 = rng.below(3) == 0 ? 0u : 1u;
                s.g450 = rng.below(4) == 0 ? 0u : (rng.below(2) ? 3u : 1u + rng.below(5));
                s.w384 = rng.below(2);
                s.w334 = rng.below(2);
                s.w648 = rng.below(2) ? 3u : rng.below(5);
                s.f248 = fv[rng.below(8)];
                s.f1B8 = fv[rng.below(8)];
                s.f258 = fv[rng.below(8)];
                s.f250 = fv[rng.below(8)];
                const float dt = dts[rng.below(3)];
                for (uint32_t off = 0; off < 0x900; off += 4) { W32(kObj + off, 0); W32(kObj2 + off, 0); }
                W32(kObj + oW210, s.w210); W32(kObj + oW204, s.w204); W32(kObj + 0x168, s.w168); W32(kGame + oG554, s.gword);
                W32(kObj + oWC74, s.wC74); W32(kGame + oG450, s.g450); W32(kObj + oW384, s.w384); W32(kObj + oW334, s.w334);
                W32(kObj + oW648, s.w648); WF(kObj + oF248, s.f248); WF(kObj + 0x1B8, s.f1B8); WF(kObj + oF258, s.f258);
                WF(kObj + oF250, s.f250); W32(kObj + oW340, kObj2); WF(kObj2 + 0x1B8, 99.0f);
                Game_StepFloat1B8(dt, gptr<void>(kObj));
                float res, partner;
                modelStep1B8(s, dt, res, partner);
                GA2T_CHECK(same(RF(kObj + 0x1B8), res));
                GA2T_CHECK(same(RF(kObj2 + 0x1B8), partner));
            }
        }

        void modelStep1A8(const StepState &s, uint32_t w1dc, uint32_t w1d0, uint32_t wAAC, float f20c, float f21c, float f214,
                          uint32_t w2f4, uint32_t w5ec, uint32_t g448, float dt, float &res, float &partnerRes)
        {
            partnerRes = 99.0f;
            if (w1dc == 0 || w1d0 == 0)
            {
                res = 0.0f;
                return;
            }
            bool b = false;
            float cur = s.f1B8 + f20c * dt;
            res = cur;
            if (s.w168 == s.gword && wAAC != 0 && g448 != 0)
                b = g448 != 3;
            float v4, v5;
            if (b)
            {
                partnerRes = 0.0f;
                res = 0.0f;
                v4 = 0.0f;
                v5 = f214;
            }
            else
            {
                v4 = cur;
                v5 = f21c;
                if (v5 < v4)
                {
                    v5 = f214;
                }
                else if (0.0f <= f20c)
                {
                    v5 = f214;
                }
                else
                {
                    v4 = v5;
                    if (s.w168 == 4)
                    {
                        if (w2f4 == 0 && (v4 = 0.0f, w5ec != 3))
                            v4 = v5;
                    }
                    else if (w2f4 == 0)
                        v4 = 0.0f;
                    res = v4;
                    v5 = f214;
                }
            }
            if (v5 <= v4)
                res = v5;
        }

        void testStep1A8()
        {
            installArena();
            if constexpr (!kOnDisc_Game_StepFloat1A8)
                return;
            beginCtx();
            W32(kData_GamePtr_2cca6c, kGame);
            Rng rng(12);
            const float fv[] = {-2.0f, -1.0f, 0.0f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f};
            const float dts[] = {0.5f, 1.0f, 2.0f};
            for (int it = 0; it < 6000; ++it)
            {
                StepState s{};
                const uint32_t w1dc = rng.below(5) == 0 ? 0u : 1u + rng.below(3);
                const uint32_t w1d0 = rng.below(5) == 0 ? 0u : 1u + rng.below(3);
                const uint32_t wAAC = rng.below(3) == 0 ? 0u : 1u;
                const uint32_t g448 = rng.below(4) == 0 ? 0u : (rng.below(2) ? 3u : 1u + rng.below(5));
                const uint32_t w2f4 = rng.below(2), w5ec = rng.below(2) ? 3u : rng.below(5);
                s.w168 = rng.below(2) ? 4u : rng.below(3);
                s.gword = rng.below(3);
                if (rng.below(2))
                    s.gword = s.w168;
                s.f1B8 = fv[rng.below(8)];
                const float f20c = fv[rng.below(8)], f21c = fv[rng.below(8)], f214 = fv[rng.below(8)];
                const float dt = dts[rng.below(3)];
                for (uint32_t off = 0; off < 0xB00; off += 4) { W32(kObj + off, 0); W32(kObj2 + off, 0); }
                W32(kObj + 0x1DC, w1dc); W32(kObj + 0x1D0, w1d0); W32(kObj + 0x168, s.w168); W32(kGame + 0x544, s.gword);
                W32(kObj + 0xAAC, wAAC); W32(kGame + 0x448, g448); W32(kObj + 0x2F4, w2f4); W32(kObj + 0x5EC, w5ec);
                WF(kObj + 0x20C, f20c); WF(kObj + 0x1A8, s.f1B8); WF(kObj + 0x21C, f21c); WF(kObj + 0x214, f214);
                W32(kObj + 0x2FC, kObj2); WF(kObj2 + 0x1A8, 99.0f);
                Game_StepFloat1A8(dt, gptr<void>(kObj));
                float res, partner;
                modelStep1A8(s, w1dc, w1d0, wAAC, f20c, f21c, f214, w2f4, w5ec, g448, dt, res, partner);
                GA2T_CHECK(same(RF(kObj + 0x1A8), res));
                GA2T_CHECK(same(RF(kObj2 + 0x1A8), partner));
            }
        }

        void testUpdateFloats()
        {
            installArena();
            if constexpr (!kOnDisc_Game_UpdateFloats244From16C)
                return;
            const gptr<void> o(kObj);
            // eigou-1 moved the members (dossier lines of C02168): floats +0xc, flag words +0x20, the word at +0xa50 to +0xb50
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t dF = 0xC, dW = 0x20, dS = 0x100;
#else
            constexpr uint32_t dF = 0, dW = 0, dS = 0;
#endif
            Rng rng(13);
            for (int it = 0; it < 4000; ++it)
            {
                const uint32_t w16c = rng.below(4) == 0 ? 1u : rng.below(4);
                const int32_t wA50 = static_cast<int32_t>(rng.below(7)) - 2;
                const uint32_t w384 = rng.below(2), w378 = rng.below(2), w170 = rng.below(3) == 0 ? 7u : rng.below(9), w37c = rng.below(2);
                for (uint32_t off = 0; off < 0xC00; off += 4)
                    W32(kObj + off, 0x40000000u + off);
                W32(kObj + 0x16C, w16c); W32(kObj + 0xA50 + dS, static_cast<uint32_t>(wA50)); W32(kObj + 0x384 + dW, w384);
                W32(kObj + 0x378 + dW, w378); W32(kObj + 0x170, w170); W32(kObj + 0x37C + dW, w37c);
                WF(kObj + 0x244 + dF, 1.5f);
                W32(kObj + 0x380 + dW, 0x5555u);
                Game_UpdateFloats244From16C(o);
                // model (decompiler structure): the three results are source offsets, -1 keeps the word
                uint32_t e244, e250, e258, e380 = 0x5555u;
                // the expectation from the inputs (every word at +off was filled with 0x40000000 + off)
                const uint32_t in240 = 0x40000000u + 0x240 + dF, in24c = 0x40000000u + 0x24c + dF, in254 = 0x40000000u + 0x254 + dF, in264 = 0x40000000u + 0x264 + dF, in268 = 0x40000000u + 0x268 + dF;
                const uint32_t orig250 = 0x40000000u + 0x250 + dF, orig258 = 0x40000000u + 0x258 + dF;
                e250 = orig250; e258 = orig258; e244 = bitsOf(1.5f);
                if (w16c != 1)
                {
                    e244 = in240; e250 = in24c; e258 = in254; e380 = 0;
                }
                else if (wA50 == 1 || wA50 == 3)
                {
                    e250 = in264; e258 = in268;
                }
                else if (wA50 == 0)
                {
                    e250 = in24c; e258 = in254;
                }
                else if (wA50 == 2)
                {
                    if (w384 != 0 && w378 != 0)
                    {
                        e250 = in264; e258 = in268;
                        e244 = bitsOf(1.5f * 10.0f);
                    }
                    else if (!(w170 == 7 && w37c == 0))
                    {
                        e250 = in264; e258 = in268;
                    }
                }
                GA2T_CHECK(R32(kObj + 0x244 + dF) == e244);
                GA2T_CHECK(R32(kObj + 0x250 + dF) == e250);
                GA2T_CHECK(R32(kObj + 0x258 + dF) == e258);
                GA2T_CHECK(R32(kObj + 0x380 + dW) == e380);
            }
        }

        void testPlanes()
        {
            installArena();
            if constexpr (!kOnDisc_Game_TestUnitPointAgainstPlanes)
                return;
            beginCtx();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0x14, kFloatA = 0x7C0, kRecord = 0x76C, kSub = 0x790, kPlanes = 0x510;
#else
            constexpr uint32_t kState = 0xA, kFloatA = 0x6E0, kRecord = 0x68C, kSub = 0x6B0, kPlanes = 0x470;
#endif
            W32(kData_GamePtr_2cca6c, kGame);
            // six planes: plane k has normal e_axis and offset; point p is inside when dot < limit for all
            const float planes[6][4] = {{1, 0, 0, 0}, {-1, 0, 0, 0}, {0, 1, 0, 0}, {0, -1, 0, 0}, {0, 0, 1, 0}, {0, 0, -1, 0}};
            for (int k = 0; k < 6; ++k)
                for (int j = 0; j < 4; ++j)
                    WF(kGame + kPlanes + k * 16 + j * 4, planes[k][j]);
            // the record chain of Common_CurrentRecordWord4
            const uint32_t inner = 0x00830000u, entries = 0x00831000u, entry = 0x00832000u, table = 0x00833000u, record = 0x00834000u,
                           object = 0x00835000u, x = 0x00836000u;
            W32(kObj + kRecord, inner);
            W32(inner + 0x44, entries);
            W32(inner + 0x50, 2);
            W32(entries + 2 * 4, entry);
            W32(entry, 3);
            W32(inner + 0x24, table);
            W32(table + 3 * 4, record);
            W32(record + 4, object);
            W32(object + 0x20, x);
            WF(x + 0x24, 4.0f);   // limit when the state is not the special one
            WF(x + 0x18, 1.0f); WF(x + 0x1C, 2.0f); WF(x + 0x20, -1.0f);
            WF(kObj + kFloatA, 2.5f); // limit in the special state
            WF(kObj + 0x190, 0.5f); WF(kObj + 0x194, 0.25f); WF(kObj + 0x198, 3.0f);
            // the special state needs Game_ComputeWorldPoint of the sub object: zettai/mugen-2 add the record's +0x180 xyz to +0x40
            // of the sub object; the others use a matrix: use a unit matrix there (identity rows) and +0x190 translation
            const uint32_t sub = kObj + kSub;
            const uint32_t wrec = 0x00837000u;
            W32(sub + 0x58, wrec);
            WF(sub + 0x40, 1.0f); WF(sub + 0x44, 1.0f); WF(sub + 0x48, 1.0f); WF(sub + 0x4C, 1.0f);
            float ptSpecial[3];
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            WF(wrec + 0x180, 1.5f); WF(wrec + 0x184, -4.0f); WF(wrec + 0x188, 0.5f); WF(wrec + 0x18C, 1.0f);
            ptSpecial[0] = 1.0f + 1.5f; ptSpecial[1] = 1.0f - 4.0f; ptSpecial[2] = 1.0f + 0.5f;
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMatrix = 0x870;
#else
            constexpr uint32_t kMatrix = 0x780;
#endif
            for (int i = 0; i < 16; ++i)
                WF(wrec + kMatrix + i * 4, (i % 5 == 0) ? 1.0f : 0.0f);
            WF(wrec + 0x190, 1.5f); WF(wrec + 0x194, -4.0f); WF(wrec + 0x198, 0.5f);
            ptSpecial[0] = 1.0f + 1.5f; ptSpecial[1] = 1.0f - 4.0f; ptSpecial[2] = 1.0f + 0.5f;
#endif
            const float ptOther[3] = {0.5f + 1.0f, 0.25f + 2.0f, 3.0f + -1.0f};
            for (uint32_t state = 0; state < 0x30; ++state)
            {
                W32(kObj + 0x16C, state);
                const bool special = state == kState;
                const float *pt = special ? ptSpecial : ptOther;
                const float limit = special ? 2.5f : 4.0f;
                // expected: 1 when no plane has dot > limit
                int32_t expect = 1;
                for (int k = 0; k < 6; ++k)
                {
                    const float d = ((pt[0] * planes[k][0] + pt[1] * planes[k][1]) + pt[2] * planes[k][2]) + 1.0f * planes[k][3];
                    if (limit < d)
                    {
                        expect = 0;
                        break;
                    }
                }
                GA2T_CHECK(Game_TestUnitPointAgainstPlanes(gptr<void>(kObj)) == expect);
            }
            // tighten the limits so that the result flips
            WF(x + 0x24, 1.0f);
            W32(kObj + 0x16C, 0);
            GA2T_CHECK(Game_TestUnitPointAgainstPlanes(gptr<void>(kObj)) == 0); // x = 1.5 > 1.0
            WF(x + 0x24, 100.0f);
            GA2T_CHECK(Game_TestUnitPointAgainstPlanes(gptr<void>(kObj)) == 1);
            WF(kObj + kFloatA, 0.1f);
            W32(kObj + 0x16C, kState);
            GA2T_CHECK(Game_TestUnitPointAgainstPlanes(gptr<void>(kObj)) == 0);
        }

        // ------------------------------------------------------------------------------------------------ text manager
        void testText()
        {
            installArena();
            beginCtx();
            const uint32_t slots = 0x00870000u, fades = 0x00880000u, fadesRef = 0x00890000u;
            W32(kData_AdvTextSlotFlags_2b68e0, slots);
            // slot layout of Common_IsSlotFlagSet (four slots of 0x48 bytes from +0xa0; flags +8, id +0x10; eigou-1: +0xd0, +0, +8)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBase = 0xD0, kFlags = 0, kId = 8;
#else
            constexpr uint32_t kBase = 0xA0, kFlags = 8, kId = 0x10;
#endif
            for (uint32_t n = 0; n < 4; ++n)
            {
                W32(slots + kBase + n * 0x48 + kId, 0x100u + n);
                W32(slots + kBase + n * 0x48 + kFlags, n % 2 == 0 ? 1u : 2u); // slots 0 and 2: flag set
            }
            // fade objects: mode 0, two layers, remaining 1.0
            for (uint32_t k = 0; k < 4; ++k)
                for (uint32_t base : {fades, fadesRef})
                {
                    const uint32_t f = base + k * 0x2000u;
                    W32(f + 0x1c08, 2);
                    W32(f + 0x1c04, 0);
                    W32(f + 0x1c0c, 0);
                    WF(f + 0x1c14, 1.0f + k);
                    WF(f + 0x1c18, 2.0f);
                }
            const uint32_t ids[4] = {0x100u, 0x101u, 0u, 0x102u}; // set, flag clear, none, set
            const float f60[4] = {10.0f, 20.0f, 30.0f, 40.0f};
            for (uint32_t k = 0; k < 4; ++k)
            {
                W32(kObj + 0x50 + 0xA0 * k, fades + k * 0x2000u);
                W32(kObj + 0x5C + 0xA0 * k, ids[k]);
                WF(kObj + 0x60 + 0xA0 * k, f60[k]);
            }
            const float dt = 0.25f;
            // the expected state of each fade object: Game_StepStagedFade run directly on the reference copy
            for (uint32_t k = 0; k < 4; ++k)
                Game_StepStagedFade(dt, gptr<void>(fadesRef + k * 0x2000u));
            AdvMode_CAdvTextDispMgr_vfn_2(dt, gptr<void>(kObj));
            for (uint32_t k = 0; k < 4; ++k)
            {
                bool fadesEqual = true;
                for (uint32_t off = 0; off < 0x1d00; off += 4)
                    fadesEqual = fadesEqual && R32(fades + k * 0x2000u + off) == R32(fadesRef + k * 0x2000u + off);
                GA2T_CHECK(fadesEqual);
                // the time was really stepped (remaining 1+k minus dt)
                GA2T_CHECK(same(RF(fades + k * 0x2000u + 0x1c14), 1.0f + k - 0.25f));
                // +0x60 gets dt when the id is nonzero and its slot flag is not set: only record 1
                const float e = (ids[k] != 0 && !(k == 0 || k == 3)) ? f60[k] + dt : f60[k];
                GA2T_CHECK(same(RF(kObj + 0x60 + 0xA0 * k), e));
            }
            // an id whose slot number is 4 or more is not set: the float is stepped
            W32(kObj + 0x5C, 0x104u);
            WF(kObj + 0x60, 1.0f);
            AdvMode_CAdvTextDispMgr_vfn_2(dt, gptr<void>(kObj));
            GA2T_CHECK(same(RF(kObj + 0x60), 1.25f));
        }
    } // namespace

    int runWt4Accessors()
    {
        installArena();
        const int before = counters().failures;
        testAccessors();
        testSelectors();
        testTable();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt4Accessors);

    int runWt4Geometry()
    {
        installArena();
        const int before = counters().failures;
        testProject();
        testSegments();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt4Geometry);

    int runWt4Units()
    {
        installArena();
        const int before = counters().failures;
        testCrest();
        testEnemy();
        testStep1B8();
        testStep1A8();
        testUpdateFloats();
        testPlanes();
        testText();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt4Units);
} // namespace tests
GA2_END_DISC_NS
