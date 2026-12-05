// Art-free tests of the wave t1 natives (compiled once per disc): leaf accessors and the float stepper against hand-built
// objects, the Cg list helpers against objects the Cg_ setters accept, and the VU0 matrix helpers against a scalar model.
// Per-disc offsets below are read from the instruction listings of each disc (not from the sources under test). Expected
// values are computed here independently.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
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
        constexpr uint32_t kList = 0x00810000u;
        constexpr uint32_t kObjs = 0x00820000u;
        constexpr uint32_t kGame = 0x00850000u;
        constexpr uint32_t kMgr = 0x00860000u;
        constexpr uint32_t kSrc = 0x00870000u;
        constexpr uint32_t kParent = 0x00880000u;
        constexpr uint32_t kOut = 0x00890000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }

        // ----------------------------------------------------------------------------------------------- accessors
        void testAccessors()
        {
            installArena();
            // C01689: table at +0x174 (+0x178 on eigou-1), index scaled by 4, negative index goes below the table
            if constexpr (kOnDisc_Game_GetTableWord174)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t off = 0x178;
#else
                constexpr uint32_t off = 0x174;
#endif
                for (uint32_t i = 0; i < 8; ++i)
                    W32(kObj + off + i * 4, 0x1000u + i);
                W32(kObj + off - 4, 0xabcd0001u);
                GA2T_CHECK(Game_GetTableWord174(gptr<void>(kObj), 0) == 0x1000u);
                GA2T_CHECK(Game_GetTableWord174(gptr<void>(kObj), 5) == 0x1005u);
                GA2T_CHECK(Game_GetTableWord174(gptr<void>(kObj), -1) == 0xabcd0001u);
            }
            // C07294: table at +0x178
            if constexpr (kOnDisc_Game_GetTableWord178)
            {
                for (uint32_t i = 0; i < 8; ++i)
                    W32(kObj + 0x178 + i * 4, 0x2000u + i);
                GA2T_CHECK(Game_GetTableWord178(gptr<void>(kObj), 0) == 0x2000u);
                GA2T_CHECK(Game_GetTableWord178(gptr<void>(kObj), 7) == 0x2007u);
            }
            // C06846: ranges of the word at +0x168
            if constexpr (kOnDisc_Game_RangeBaseOfWord168)
            {
                struct Range { int32_t lo, hi, val; };
                const Range ranges[] = {{0, 0, 0}, {1, 5, 1}, {10, 49, 10}, {50, 50, 50}, {51, 56, 51}, {60, 69, 60}, {70, 79, 70}};
                for (int32_t v = -5; v < 120; ++v)
                {
                    int32_t expect = -1;
                    for (const Range &r : ranges)
                        if (v >= r.lo && v <= r.hi)
                            expect = r.val;
                    W32(kObj + 0x168, static_cast<uint32_t>(v));
                    GA2T_CHECK(Game_RangeBaseOfWord168(gptr<void>(kObj)) == expect);
                }
                W32(kObj + 0x168, 0x80000000u);
                GA2T_CHECK(Game_RangeBaseOfWord168(gptr<void>(kObj)) == -1);
                W32(kObj + 0x168, 0xffffffffu);
                GA2T_CHECK(Game_RangeBaseOfWord168(gptr<void>(kObj)) == -1);
                W32(kObj + 0x168, 0x80000001u);
                GA2T_CHECK(Game_RangeBaseOfWord168(gptr<void>(kObj)) == -1);
            }
            if constexpr (kOnDisc_Game_GetWord458)
            {
                W32(kObj + 0x458, 0xdeadbeefu);
                GA2T_CHECK(Game_GetWord458(gptr<void>(kObj)) == 0xdeadbeefu);
            }
            if constexpr (kOnDisc_Game_GetWord448)
            {
                W32(kObj + 0x448, 0x8badf00du);
                GA2T_CHECK(Game_GetWord448(gptr<void>(kObj)) == 0x8badf00du);
            }
            // C01737 / C01738: field addresses
            {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t a = 0x510, b = 0x4D0;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t a = 0x5B0, b = 0x570;
#else
                constexpr uint32_t a = 0x500, b = 0x4C0;
#endif
                GA2T_CHECK(Game_FieldAddr500(gptr<void>(kObj)).addr == kObj + a);
                GA2T_CHECK(Game_FieldAddr4C0(gptr<void>(kObj)).addr == kObj + b);
            }
            // C01488: any of the low (n mod 32) bits of the flag word
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t off = 0xAC;
#else
                constexpr uint32_t off = 0x19C;
#endif
                const uint32_t patterns[] = {0u, 1u, 0x80000000u, 0x7fffffffu, 0xffffffffu, 0x00010000u, 0x0000ff00u};
                for (uint32_t pat : patterns)
                    for (uint32_t n = 0; n < 70; ++n)
                    {
                        W32(kObj + 0x50, n);
                        W32(kObj + off, pat);
                        const uint32_t sh = n % 32;
                        uint64_t mask = (uint64_t{1} << sh) - 1;
                        const uint32_t expect = ((uint64_t{pat} & mask) != 0) ? 1u : 0u;
                        GA2T_CHECK(Game_AnyLowFlagBelowIndex(gptr<void>(kObj)) == expect);
                    }
            }
            // C01537 / C03627: a bit of a word
            {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t off = 0x1EC;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t off = 0x24C;
#else
                constexpr uint32_t off = 0x1E8;
#endif
                W32(kObj + off, 0xfffffffeu);
                GA2T_CHECK(Game_GetBit0OfWord1E8(gptr<void>(kObj)) == 0u);
                W32(kObj + off, 0x00000003u);
                GA2T_CHECK(Game_GetBit0OfWord1E8(gptr<void>(kObj)) == 1u);
                W32(kObj + 0x48, 0xfffffffeu);
                GA2T_CHECK(Game_GetBit0OfWord48B(gptr<void>(kObj)) == 0u);
                W32(kObj + 0x48, 0x80000001u);
                GA2T_CHECK(Game_GetBit0OfWord48B(gptr<void>(kObj)) == 1u);
            }
            // C01931
            if constexpr (kOnDisc_Game_IsWord16COneOrConst)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t other = 0x3D;
#else
                constexpr uint32_t other = 0x33;
#endif
                for (uint32_t v = 0; v < 0x80; ++v)
                {
                    W32(kObj + 0x16C, v);
                    GA2T_CHECK(Game_IsWord16COneOrConst(gptr<void>(kObj)) == ((v == 1 || v == other) ? 1u : 0u));
                }
                W32(kObj + 0x16C, 0x80000001u);
                GA2T_CHECK(Game_IsWord16COneOrConst(gptr<void>(kObj)) == 0u);
                W32(kObj + 0x16C, 0xffffffffu);
                GA2T_CHECK(Game_IsWord16COneOrConst(gptr<void>(kObj)) == 0u);
            }
            // C03704: bounded table read
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t limit = 0x11;
#else
                constexpr uint32_t limit = 0x10;
#endif
                for (uint32_t i = 0; i < 0x20; ++i)
                    W32(kObj + i * 4, 0x3000u + i);
                W32(kData_DefaultTableWord_7eb958, 0xd00df00du);
                for (uint32_t i = 0; i < 0x14; ++i)
                {
                    const uint32_t expect = i < limit ? 0x3000u + i + 1 : 0xd00df00du;
                    GA2T_CHECK(Game_GetTableWord4OrDefault(gptr<void>(kObj), i) == expect);
                }
                GA2T_CHECK(Game_GetTableWord4OrDefault(gptr<void>(kObj), 0xffffffffu) == 0xd00df00du);
                GA2T_CHECK(Game_GetTableWord4OrDefault(gptr<void>(kObj), 0x80000000u) == 0xd00df00du);
            }
            // C01912
            if constexpr (kOnDisc_Game_SetWord268To1)
            {
                W32(kObj + 0x268, 0x55u);
                GA2T_CHECK(Game_SetWord268To1(gptr<void>(kObj)) == 1u);
                GA2T_CHECK(R32(kObj + 0x268) == 1u);
            }
            // empty functions change nothing
            {
                W32(kObj, 0x12345678u);
                Game_EmptyFn1460();
                Game_EmptyFn1542();
                Game_EmptyFn1876();
                GA2T_CHECK(R32(kObj) == 0x12345678u);
            }
        }

        void testStepFloat()
        {
            if constexpr (!kOnDisc_Game_StepFloat228)
                return;
            installArena();
            const gptr<void> self(kObj);
            // delta 0.75 / 1.5 = 0.5 exactly
            struct Case { float start, delta; int32_t down; float expect; uint32_t ret; };
            const Case cases[] = {
                {0.25f, 0.75f, 0, 0.75f, 1}, {0.5f, 0.75f, 0, 1.0f, 1}, {0.75f, 0.75f, 0, 1.0f, 1}, {1.0f, 0.75f, 0, 1.0f, 1},
                {-2.0f, 0.75f, 0, -1.5f, 1},
                {0.75f, 0.75f, 1, 0.25f, 1}, {0.5f, 0.75f, 1, 0.0f, 0}, {0.25f, 0.75f, 1, 0.0f, 0}, {0.0f, 0.75f, 1, 0.0f, 0},
                {1.0f, 0.0f, 1, 1.0f, 1}, {1.0f, 3.0f, 1, 0.0f, 0}, {5.0f, 3.0f, 1, 3.0f, 1}, {0.5f, -0.75f, 1, 1.0f, 1},
                {0.5f, -0.75f, 0, 0.0f, 1},
            };
            for (const Case &c : cases)
            {
                WF(kObj + 0x228, c.start);
                const uint32_t r = Game_StepFloat228(c.delta, self, c.down);
                GA2T_CHECK(R32(kObj + 0x228) == bitsOf(c.expect));
                GA2T_CHECK(r == c.ret);
            }
            // a negative zero or negative result is stored as +0.0 on the way down (and returns 0)
            WF(kObj + 0x228, -0.0f);
            GA2T_CHECK(Game_StepFloat228(0.0f, self, 1) == 0u);
            GA2T_CHECK(R32(kObj + 0x228) == 0u);
            // NaN: nothing compares, the value is stored as it is and 1 comes back (both directions)
            const float nan = fromBits(0x7fc00000u);
            WF(kObj + 0x228, nan);
            GA2T_CHECK(Game_StepFloat228(0.75f, self, 1) == 1u);
            GA2T_CHECK(std::isnan(RF(kObj + 0x228)));
            WF(kObj + 0x228, nan);
            GA2T_CHECK(Game_StepFloat228(0.75f, self, 0) == 1u);
            GA2T_CHECK(std::isnan(RF(kObj + 0x228)));
        }

        // ------------------------------------------------------------------------------------------------ Cg lists
        constexpr uint32_t kObjStride = 0x100;

        // A Cg object of a kind the setters accept (0, 1, 2 -> 0 accepted by all), flags zero; its address.
        uint32_t cgObj(uint32_t i, uint32_t kind)
        {
            const uint32_t a = kObjs + i * kObjStride;
            W32(a + 8, kind);
            return a;
        }

        // The global pointer and the manager word of the game object, as the listings of the disc place them.
        void setupGame(uint32_t n, uint32_t idx)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t mgrOff = 0x500;
#else
            constexpr uint32_t mgrOff = 0x460;
#endif
            W32(kData_GamePtr_2cca6c, kGame);
            W32(kGame + mgrOff, kMgr);
            W32(kObj + 4, kList);
            W32(kObj + 8, kList + n * 4);
            W32(kObj + 0x10, idx);
            for (uint32_t i = 0; i < n; ++i)
                W32(kList + i * 4, cgObj(i, 0));
        }

        void testCgList()
        {
            if constexpr (!kOnDisc_Game_SetCgListVisible)
                return;
            // ---- visible: the flag word at +0x1c, and the object the index selects (every pass the same one)
            installArena();
            setupGame(3, 1);
            W32(kObj + 0x1C, 0xf0u);
            Game_SetCgListVisible(gptr<void>(kObj), 5);
            GA2T_CHECK(R32(kObj + 0x1C) == 0xf1u);
            GA2T_CHECK(R32(kObjs + 0 * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x10) == 0x20000000u);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == 0u);
            W32(kObjs + 1 * kObjStride + 0x10, 0xffffffffu);
            Game_SetCgListVisible(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObj + 0x1C) == 0xf0u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x10) == 0xdfffffffu);
            W32(kObj + 0x1C, 0xffffffffu);
            Game_SetCgListVisible(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObj + 0x1C) == 0xfffffffeu);
            // index 2 with a flag clear: only object 2 is touched
            W32(kObj + 0x10, 2);
            W32(kObjs + 2 * kObjStride + 0x10, 0x20000000u);
            W32(kObjs + 1 * kObjStride + 0x10, 0x20000000u);
            Game_SetCgListVisible(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x10) == 0x20000000u);
            // an empty list: only the flag word changes
            W32(kObj + 8, kList);
            W32(kObj + 0x1C, 0u);
            W32(kObjs + 0x10, 0u);
            Game_SetCgListVisible(gptr<void>(kObj), 1);
            GA2T_CHECK(R32(kObj + 0x1C) == 1u);
            GA2T_CHECK(R32(kObjs + 0x10) == 0u && R32(kObjs + 1 * kObjStride + 0x10) == 0x20000000u);

            // ---- positions
            installArena();
            setupGame(3, 0);
            WF(kObj + 0x14, 1.5f);
            WF(kObj + 0x18, -2.0f);
            Game_SetCgListPositions(gptr<void>(kObj), 10.0f, 0.25f);
            for (uint32_t i = 0; i < 3; ++i)
            {
                GA2T_CHECK(RF(kObjs + i * kObjStride + 0x3c) == 8.5f);
                GA2T_CHECK(RF(kObjs + i * kObjStride + 0x40) == 2.25f);
            }
            // a kind 5 object (refused by the setter) is left alone; the others still get the position
            installArena();
            setupGame(3, 0);
            W32(kList + 4, cgObj(1, 5));
            WF(kObj + 0x14, 1.0f);
            WF(kObj + 0x18, 1.0f);
            Game_SetCgListPositions(gptr<void>(kObj), 4.0f, 6.0f);
            GA2T_CHECK(RF(kObjs + 0x3c) == 3.0f && RF(kObjs + 0x40) == 5.0f);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x3c) == 0u && R32(kObjs + 1 * kObjStride + 0x40) == 0u);
            GA2T_CHECK(RF(kObjs + 2 * kObjStride + 0x3c) == 3.0f);
            // a null entry is skipped by the setter, an empty list does nothing
            W32(kList, 0u);
            Game_SetCgListPositions(gptr<void>(kObj), 9.0f, 9.0f);
            GA2T_CHECK(RF(kObjs + 2 * kObjStride + 0x3c) == 8.0f);
            W32(kObj + 8, kList);
            W32(kObjs + 2 * kObjStride + 0x3c, 0u);
            Game_SetCgListPositions(gptr<void>(kObj), 7.0f, 7.0f);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x3c) == 0u);

            // ---- floats at +0x54: (0, 0, value)
            installArena();
            setupGame(2, 0);
            W32(kList, cgObj(0, 1));
            W32(kList + 4, cgObj(1, 2));
            for (uint32_t i = 0; i < 2; ++i)
            {
                WF(kObjs + i * kObjStride + 0x54, 9.0f);
                WF(kObjs + i * kObjStride + 0x58, 9.0f);
            }
            Game_SetCgListFloats54(gptr<void>(kObj), 0.625f);
            for (uint32_t i = 0; i < 2; ++i)
            {
                GA2T_CHECK(R32(kObjs + i * kObjStride + 0x54) == 0u);
                GA2T_CHECK(R32(kObjs + i * kObjStride + 0x58) == 0u);
                GA2T_CHECK(RF(kObjs + i * kObjStride + 0x5c) == 0.625f);
            }
            W32(kObj + 8, kList);
            WF(kObjs + 0x5c, 3.0f);
            Game_SetCgListFloats54(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObjs + 0x5c) == 3.0f);

            // ---- colour: get (the entry the index selects) and set (every entry)
            installArena();
            setupGame(3, 2);
            W32(kObjs + 2 * kObjStride + 0x38, 0x44112233u);
            for (uint32_t i = 0; i < 4; ++i)
                *mem(kOut + i) = 0xee;
            GA2T_CHECK(Game_GetCgListColor(gptr<void>(kObj), gptr<uint8_t>(kOut)) == 1u);
            GA2T_CHECK(*mem(kOut + 3) == 0x44 && *mem(kOut + 0) == 0x11 && *mem(kOut + 1) == 0x22 && *mem(kOut + 2) == 0x33);
            W32(kObj + 0x10, 0);
            W32(kList, 0u);
            GA2T_CHECK(Game_GetCgListColor(gptr<void>(kObj), gptr<uint8_t>(kOut)) == 0u);
            W32(kList, cgObj(0, 5));
            GA2T_CHECK(Game_GetCgListColor(gptr<void>(kObj), gptr<uint8_t>(kOut)) == 0u);
            // index 2 again, now with a valid first entry
            W32(kObj + 0x10, 2);
            GA2T_CHECK(Game_GetCgListColor(gptr<void>(kObj), gptr<uint8_t>(kOut)) == 1u);

            installArena();
            setupGame(3, 0);
            W32(kList + 4, cgObj(1, 5));
            W32(kObjs + 1 * kObjStride + 0x38, 0x01020304u);
            Game_SetCgListColor(gptr<void>(kObj), 0x44332211u);
            GA2T_CHECK(R32(kObjs + 0 * kObjStride + 0x38) == 0x44112233u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x38) == 0x01020304u);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x38) == 0x44112233u);
            Game_SetCgListColor(gptr<void>(kObj), 0x80ff7f01u);
            GA2T_CHECK(R32(kObjs + 0 * kObjStride + 0x38) == 0x80017fffu);
            W32(kObj + 8, kList);
            W32(kObjs + 0x38, 0x0badc0deu);
            Game_SetCgListColor(gptr<void>(kObj), 0x01010101u);
            GA2T_CHECK(R32(kObjs + 0x38) == 0x0badc0deu);
        }

        void testStateFloat()
        {
            if constexpr (!kOnDisc_Game_GetFloatByState16C)
                return;
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t state = 0x14, offA = 0x7C0, offB = 0x76C;
#else
            constexpr uint32_t state = 0xA, offA = 0x6E0, offB = 0x68C;
#endif
            // the other branch: Common_CurrentRecordWord4 (word at +4 of the record named by the entry table). Chain:
            // inner +0x44 -> entries, +0x50 index, +0x24 -> table; entry word 0 = table index; record +4 = object; object +0x20 = x; x + 0x24 = float.
            const uint32_t inner = 0x00830000u, entries = 0x00831000u, entry = 0x00832000u, table = 0x00833000u,
                           record = 0x00834000u, object = 0x00835000u, x = 0x00836000u;
            W32(kObj + offB, inner);
            W32(inner + 0x44, entries);
            W32(inner + 0x50, 2);
            W32(entries + 2 * 4, entry);
            W32(entry, 3);
            W32(inner + 0x24, table);
            W32(table + 3 * 4, record);
            W32(record + 4, object);
            W32(object + 0x20, x);
            WF(x + 0x24, 12.5f);
            WF(kObj + offA, -7.25f);
            for (uint32_t s = 0; s < 0x30; ++s)
            {
                W32(kObj + 0x16C, s);
                GA2T_CHECK(Game_GetFloatByState16C(gptr<void>(kObj)) == (s == state ? -7.25f : 12.5f));
            }
        }

        // --------------------------------------------------------------------------------------------------- VU0
        void vec(uint32_t a, float x, float y, float z, float w)
        {
            WF(a, x);
            WF(a + 4, y);
            WF(a + 8, z);
            WF(a + 12, w);
        }
        void lanes(__m128 v, float out[4]) { _mm_storeu_ps(out, v); }
        bool eq4(__m128 v, float x, float y, float z, float w)
        {
            float l[4];
            lanes(v, l);
            return l[0] == x && l[1] == y && l[2] == z && l[3] == w;
        }
        bool eq4Bits(uint32_t a, float x, float y, float z, float w)
        {
            return R32(a) == bitsOf(x) && R32(a + 4) == bitsOf(y) && R32(a + 8) == bitsOf(z) && R32(a + 12) == bitsOf(w);
        }

        void fillRegs(R5900Context &c)
        {
            for (unsigned n = 0; n < 32; ++n)
                c.vu0_vf[n] = _mm_set_ps(n * 10.0f + 3.5f, n * 10.0f + 2.5f, n * 10.0f + 1.5f, n * 10.0f + 0.5f);
            c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            c.vu0_acc = _mm_set_ps(-1.0f, -2.0f, -3.0f, -4.0f);
        }

        void testWorldPoint()
        {
            installArena();
            R5900Context &c = installContext();
            fillRegs(c);
            const uint32_t rec = 0x00840000u;
            W32(kObj + 0x58, rec);
            vec(kObj + 0x40, 1.0f, 2.0f, 3.0f, 4.0f);
            vec(kOut, 99.0f, 99.0f, 99.0f, 99.0f);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            vec(rec + 0x180, 10.0f, 20.0f, 30.0f, 40.0f);
            Game_ComputeWorldPoint(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(eq4Bits(kOut, 11.0f, 22.0f, 33.0f, 1.0f));
            GA2T_CHECK(eq4(c.vu0_vf[4], 11.0f, 22.0f, 33.0f, 40.0f));
            GA2T_CHECK(eq4(c.vu0_vf[5], 1.0f, 2.0f, 3.0f, 4.0f));
            GA2T_CHECK(eq4(c.vu0_vf[6], 60.5f, 61.5f, 62.5f, 63.5f)); // untouched
            GA2T_CHECK(eq4(c.vu0_vf[9], 90.5f, 91.5f, 92.5f, 93.5f));
            vec(kOut + 0x10, 7.0f, 7.0f, 7.0f, 7.0f);
            Game_ComputeWorldPoint(gptr<void>(kObj), gptr<void>(kOut + 4));
            GA2T_CHECK(eq4Bits(kOut, 11.0f, 22.0f, 33.0f, 40.0f)); // aligned store, w from the record
            GA2T_CHECK(R32(kOut + 0x10) == bitsOf(1.0f));
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t mOff = 0x870;
#else
            constexpr uint32_t mOff = 0x780;
#endif
            // row k of the matrix at rec + mOff, the vector (1,2,3,4): out = 1*row0 + 2*row1 + 3*row2 + 4*row3
            vec(rec + mOff + 0x00, 1.0f, 0.0f, 2.0f, 5.0f);
            vec(rec + mOff + 0x10, 0.0f, 1.0f, 3.0f, 6.0f);
            vec(rec + mOff + 0x20, 4.0f, 5.0f, 1.0f, 7.0f);
            vec(rec + mOff + 0x30, 10.0f, 20.0f, 30.0f, 8.0f);
            vec(rec + 0x190, 100.0f, 200.0f, 300.0f, 400.0f);
            Game_ComputeWorldPoint(gptr<void>(kObj), gptr<void>(kOut));
            const float px = 1 * 1 + 2 * 0 + 3 * 4 + 4 * 10, py = 1 * 0 + 2 * 1 + 3 * 5 + 4 * 20, pz = 1 * 2 + 2 * 3 + 3 * 1 + 4 * 30,
                        pw = 1 * 5 + 2 * 6 + 3 * 7 + 4 * 8;
            GA2T_CHECK(eq4Bits(kOut, px + 100.0f, py + 200.0f, pz + 300.0f, 1.0f));
            GA2T_CHECK(eq4(c.vu0_vf[9], px, py, pz, pw));
            GA2T_CHECK(eq4(c.vu0_vf[8], 1.0f, 2.0f, 3.0f, 4.0f));
            GA2T_CHECK(eq4(c.vu0_vf[4], px + 100.0f, py + 200.0f, pz + 300.0f, 400.0f));
            GA2T_CHECK(eq4(c.vu0_vf[5], px, py, pz, pw));
            GA2T_CHECK(eq4(c.vu0_vf[6], 4.0f, 5.0f, 1.0f, 7.0f));
            GA2T_CHECK(eq4(c.vu0_vf[7], 10.0f, 20.0f, 30.0f, 8.0f));
            GA2T_CHECK(eq4(c.vu0_acc, 1.0f * 1 + 2 * 0 + 3 * 4, 1.0f * 0 + 2 * 1 + 3 * 5, 1.0f * 2 + 2 * 3 + 3 * 1, 1.0f * 5 + 2 * 6 + 3 * 7));
            // an unaligned out: the quadword lands at the aligned address (w = the record's 400), the 1.0 at out + 0xc exactly
            vec(kOut + 0x10, 7.0f, 7.0f, 7.0f, 7.0f);
            Game_ComputeWorldPoint(gptr<void>(kObj), gptr<void>(kOut + 4));
            GA2T_CHECK(eq4Bits(kOut, px + 100.0f, py + 200.0f, pz + 300.0f, 400.0f));
            GA2T_CHECK(R32(kOut + 0x10) == bitsOf(1.0f));
#endif
        }

        void testMatrixWithParent()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t lockA = 0x234, lockB = 0x238, mat = 0x1A0, val = 0x214, par = 0x198, parMat = 0x710, saved = 0x1E0;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t lockA = 0x244, lockB = 0x264, mat = 0x1B0, val = 0x224, par = 0x19C, parMat = 0x870, saved = 0x1F0;
#else
            constexpr uint32_t lockA = 0x244, lockB = 0x264, mat = 0x1B0, val = 0x224, par = 0x19C, parMat = 0x780, saved = 0x1F0;
#endif
            const float s[4][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 16}};
            const float p[4][4] = {{21, 22, 23, 24}, {25, 26, 27, 28}, {29, 30, 31, 32}, {33, 34, 35, 36}};
            const uint32_t sentinel = 0xa5a5a5a5u;
            auto setup = [&](R5900Context &c) {
                installArena();
                c = R5900Context{};
                c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                fillRegs(c);
                for (uint32_t i = 0; i < 0x300; i += 4)
                    W32(kObj + i, sentinel);
                W32(kObj + lockA, 0);
                W32(kObj + lockB, 0);
                for (int i = 0; i < 4; ++i)
                {
                    vec(kSrc + i * 16, s[i][0], s[i][1], s[i][2], s[i][3]);
                    vec(kParent + parMat + i * 16, p[i][0], p[i][1], p[i][2], p[i][3]);
                }
                W32(kObj + par, kParent);
            };
            R5900Context &c = installContext();
            // a lock word set: nothing is written
            setup(c);
            W32(kObj + lockA, 1);
            Game_SetMatrixWithParent(gptr<void>(kObj), gptr<void>(kSrc), 3.5f);
            bool untouched = true;
            for (uint32_t i = 0; i < 0x300; i += 4)
                if (i != lockA && i != lockB && i != par && R32(kObj + i) != sentinel)
                    untouched = false;
            GA2T_CHECK(untouched);
            setup(c);
            W32(kObj + lockB, 7);
            Game_SetMatrixWithParent(gptr<void>(kObj), gptr<void>(kSrc), 3.5f);
            untouched = true;
            for (uint32_t i = 0; i < 0x300; i += 4)
                if (i != lockA && i != lockB && i != par && R32(kObj + i) != sentinel)
                    untouched = false;
            GA2T_CHECK(untouched);

            // no parent: the matrix is copied, the value and the saved translation row stored, the registers untouched
            setup(c);
            W32(kObj + par, 0);
            const __m128 vf4Before = c.vu0_vf[4];
            Game_SetMatrixWithParent(gptr<void>(kObj), gptr<void>(kSrc), 3.5f);
            for (int i = 0; i < 4; ++i)
                GA2T_CHECK(eq4Bits(kObj + mat + i * 16, s[i][0], s[i][1], s[i][2], s[i][3]));
            GA2T_CHECK(RF(kObj + val) == 3.5f);
            GA2T_CHECK(eq4Bits(kObj + saved, 13.0f, 14.0f, 15.0f, 16.0f));
            GA2T_CHECK(std::memcmp(&vf4Before, &c.vu0_vf[4], 16) == 0);

            // with a parent: rows 0..2 become the parent's rows, row 3 keeps the source translation and takes the parent's w
            setup(c);
            Game_SetMatrixWithParent(gptr<void>(kObj), gptr<void>(kSrc), -1.25f);
            for (int i = 0; i < 3; ++i)
                GA2T_CHECK(eq4Bits(kObj + mat + i * 16, p[i][0], p[i][1], p[i][2], p[i][3]));
            GA2T_CHECK(eq4Bits(kObj + mat + 48, 13.0f, 14.0f, 15.0f, 36.0f));
            GA2T_CHECK(RF(kObj + val) == -1.25f);
            GA2T_CHECK(R32(kObj + saved) == bitsOf(13.0f) && R32(kObj + saved + 4) == bitsOf(14.0f) && R32(kObj + saved + 8) == bitsOf(15.0f));
            GA2T_CHECK(eq4(c.vu0_vf[4], 1.0f, 0.0f, 0.0f, 0.0f));
            GA2T_CHECK(eq4(c.vu0_vf[5], 0.0f, 1.0f, 0.0f, 0.0f));
            GA2T_CHECK(eq4(c.vu0_vf[6], 0.0f, 0.0f, 1.0f, 0.0f));
            GA2T_CHECK(eq4(c.vu0_vf[7], 0.0f, 0.0f, 0.0f, 1.0f));
            GA2T_CHECK(eq4(c.vu0_vf[8], 33.0f, 34.0f, 35.0f, 36.0f));
            GA2T_CHECK(eq4(c.vu0_vf[9], 33.0f, 34.0f, 35.0f, 36.0f));
            GA2T_CHECK(eq4(c.vu0_acc, 33.0f, 34.0f, 35.0f, 0.0f));
            GA2T_CHECK(eq4(c.vu0_vf[10], 100.5f, 101.5f, 102.5f, 103.5f)); // untouched
        }
    } // namespace

    int runWt1Accessors()
    {
        installArena();
        const int before = counters().failures;
        testAccessors();
        testStepFloat();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt1Accessors);

    int runWt1CgList()
    {
        installArena();
        const int before = counters().failures;
        installContext();
        testCgList();
        testStateFloat();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt1CgList);

    int runWt1Matrix()
    {
        installArena();
        const int before = counters().failures;
        testWorldPoint();
        testMatrixWithParent();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt1Matrix);
} // namespace tests
GA2_END_DISC_NS
