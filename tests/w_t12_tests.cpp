// Art-free tests of the wave t12 natives (compiled once per disc): the accessors, initialisers and scans of w_t12_small.cpp,
// the decision functions of w_t12_logic.cpp and the Cg-calling functions of w_t12_cg.cpp. Expected values are written from
// each function's instruction listing (per-disc offsets from the listings' "per-disc numbers" lists), not from the natives.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t12.h"
#include "ga2/data_addr_wave_t4.h"
#include "ga2/fpu.h"
#include "test_support.h"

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
        constexpr uint32_t kObj = 0x00900000u;
        constexpr uint32_t kAux = 0x00910000u;
        constexpr uint32_t kBuf = 0x00920000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint8_t R8(uint32_t a) { return *mem(a); }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        void fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }

        // ------------------------------------------------------------------------------------------------ small accessors
        void testSmallAccessors()
        {
            installArena();
            const gptr<void> o(kObj);
            // C03323: bit 5 of the word at +0
            for (uint32_t w : {0x0u, 0x20u, 0xffffffdfu, 0xffffffffu, 0x80000020u, 0x7fffffdfu, 0x1fu, 0x40u})
            {
                W32(kObj, w);
                GA2T_CHECK(Game_GetBit5OfWord0(o) == ((w & 0x20u) ? 1u : 0u));
            }
            // C01248: global word non-zero
            for (uint32_t w : {0u, 1u, 0x80000000u, 0xffffffffu, 0x100u})
            {
                W32(kData_Word_2cca70, w);
                GA2T_CHECK(Game_IsGlobalWord2CCA70NonZero() == (w != 0u ? 1u : 0u));
            }
            // C01690: word idx of the table at +0x30c
            for (uint32_t i = 0; i < 8; ++i)
                W32(kObj + 0x30c + 4 * i, 0xa0000000u + i);
            W32(kObj + 0x308, 0xdead0001u);
            GA2T_CHECK(Game_GetIndexedWord30C(o, 0) == 0xa0000000u);
            GA2T_CHECK(Game_GetIndexedWord30C(o, 5) == 0xa0000005u);
            GA2T_CHECK(Game_GetIndexedWord30C(o, -1) == 0xdead0001u);
            // C01704: table word for 1..7, else the id
            if (kData_WordTable_2fd15c != 0u) // the table exists on mugen-1, eigou-1 and eigou-2 only
            {
                for (uint32_t i = 0; i < 9; ++i)
                    W32(kData_WordTable_2fd15c + 4 * i, 0x80000100u + 3 * i);
                for (int32_t id : {1, 2, 3, 4, 5, 6, 7})
                    GA2T_CHECK(Game_LookupWordTable1To7(id) == static_cast<int32_t>(0x80000100u + 3u * id));
                for (int32_t id : {0, 8, 9, -1, -7, 0x7fffffff, static_cast<int32_t>(0x80000000u), 100})
                    GA2T_CHECK(Game_LookupWordTable1To7(id) == id);
            }
            // C03229: the whole register
            GA2T_CHECK(Game_ReturnArg0(0x123456789abcdef0ull) == 0x123456789abcdef0ull);
            GA2T_CHECK(Game_ReturnArg0(0) == 0 && Game_ReturnArg0(~0ull) == ~0ull);
            // C03294: +0x1a8 (+0x1c0 on eigou-1)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t k1a8 = 0x1c0;
#else
            constexpr uint32_t k1a8 = 0x1a8;
#endif
            W32(kObj + 0x1a8, 0x11111111u);
            W32(kObj + 0x1c0, 0x22222222u);
            GA2T_CHECK(Game_GetWord1A8(o) == (k1a8 == 0x1c0 ? 0x22222222u : 0x11111111u));
            // C03615: store at +0xac
            W32(kObj + 0xb0, 7);
            Game_SetWordAC(o, 0xcafef00du);
            GA2T_CHECK(R32(kObj + 0xac) == 0xcafef00du && R32(kObj + 0xb0) == 7u && R32(kObj + 0xa8) == 0u);
        }

        void testNamedTableTail()
        {
            installArena();
            const uint32_t rec = kData_NamedTables;
            // the argument word is negative: 1 (no table lookup)
            W32(kData_NamedTableArg_2bcf00, 0xfffffff0u);
            GA2T_CHECK(Game_NamedTableHasWord24OfGlobalWord() == 1u);
            // idx 3 with first word and word +0x24 non-zero
            W32(kData_NamedTableArg_2bcf00, 3);
            GA2T_CHECK(Game_NamedTableHasWord24OfGlobalWord() == 0u);
            W32(rec + 3 * 0x28, 1);
            GA2T_CHECK(Game_NamedTableHasWord24OfGlobalWord() == 0u);
            W32(rec + 3 * 0x28 + 0x24, 9);
            GA2T_CHECK(Game_NamedTableHasWord24OfGlobalWord() == 1u);
            W32(rec + 3 * 0x28, 0);
            GA2T_CHECK(Game_NamedTableHasWord24OfGlobalWord() == 0u);
            // idx 8 and above: 0
            W32(kData_NamedTableArg_2bcf00, 8);
            W32(rec + 8 * 0x28, 1);
            W32(rec + 8 * 0x28 + 0x24, 1);
            GA2T_CHECK(Game_NamedTableHasWord24OfGlobalWord() == 0u);
        }

        void testSmallInit()
        {
            installArena();
            const gptr<void> o(kObj);
            // C03310
            fill(kObj, 0x100, 0xaa);
            Game_ClearWords0To1C_Halves40And42(o);
            for (uint32_t off = 0; off < 0x60; ++off)
            {
                const bool cleared = off < 0xc || (off >= 0x1c && off < 0x20) || (off >= 0x40 && off < 0x44);
                // bytes 0x40..0x41 and 0x42..0x43: two halfwords
                GA2T_CHECK(R8(kObj + off) == (cleared ? 0x00 : 0xaa));
            }
            GA2T_CHECK(R8(kObj + 0x60) == 0xaa);
            // C06851
            fill(kObj, 0x100, 0xaa);
            Game_ClearFieldBlock80(o);
            for (uint32_t off = 0; off < 0x90; off += 4)
            {
                const bool cleared = off == 0x80 || off == 0 || off == 4 || off == 8 || off == 0xc || (off >= 0x14 && off <= 0x2c);
                GA2T_CHECK(R32(kObj + off) == (cleared ? 0u : 0xaaaaaaaau));
            }
            // C03404: set / clear bit 0 of +0x48 by the whole 64-bit register
            for (uint32_t w : {0u, 1u, 0xfffffffeu, 0xffffffffu, 0x12345678u})
            {
                W32(kObj + 0x48, w);
                Game_SetBit0OfWord48(o, 1);
                GA2T_CHECK(R32(kObj + 0x48) == (w | 1u));
                W32(kObj + 0x48, w);
                Game_SetBit0OfWord48(o, 0);
                GA2T_CHECK(R32(kObj + 0x48) == (w & 0xfffffffeu));
                W32(kObj + 0x48, w);
                Game_SetBit0OfWord48(o, 0x100000000ll); // the low word is zero but the register is not
                GA2T_CHECK(R32(kObj + 0x48) == (w | 1u));
                W32(kObj + 0x48, w);
                Game_SetBit0OfWord48(o, -1);
                GA2T_CHECK(R32(kObj + 0x48) == (w | 1u));
            }
            // C03457: pairs (-1, 0) 8 bytes apart
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t first = 0xb0, pairs = 6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t first = 0x90, pairs = 4;
#else
            constexpr uint32_t first = 0x80, pairs = 3;
#endif
            fill(kObj, 0x200, 0x77);
            Game_ResetEntryPairs(o);
            for (uint32_t off = 0; off < 0x100; off += 4)
            {
                uint32_t expect = 0x77777777u;
                for (uint32_t p = 0; p < pairs; ++p)
                {
                    if (off == first + 8 * p)
                        expect = 0xffffffffu;
                    if (off == first + 8 * p + 4)
                        expect = 0u;
                }
                GA2T_CHECK(R32(kObj + off) == expect);
            }
        }

        void testSlotObjects()
        {
            installArena();
            const gptr<void> o(kObj);
            auto obj = [](uint32_t i) { return kAux + 0x100u * i; };
            auto reset = [&]() {
                fill(kObj, 0x100, 0x11);
                for (uint32_t i = 0; i < 6; ++i)
                {
                    fill(obj(i), 0x100, 0);
                    W32(kObj + 0x50 + 8 * i, obj(i));
                }
            };
            // C03468: none set
            reset();
            GA2T_CHECK(Game_AnySlotObjectWord70Set(o) == 0u);
            for (uint32_t i = 0; i < 6; ++i)
            {
                reset();
                W32(obj(i) + 0x70, 5);
                GA2T_CHECK(Game_AnySlotObjectWord70Set(o) == 1u);
                // the same with the earlier slots null
                for (uint32_t j = 0; j < i; ++j)
                    W32(kObj + 0x50 + 8 * j, 0);
                GA2T_CHECK(Game_AnySlotObjectWord70Set(o) == 1u);
                // a null slot holding the set object is skipped
                W32(kObj + 0x50 + 8 * i, 0);
                GA2T_CHECK(Game_AnySlotObjectWord70Set(o) == 0u);
            }
            // word +0x74 does not count; the slot pointers only at +0x50 + 8 * i (the words between are not entries)
            reset();
            for (uint32_t i = 0; i < 6; ++i)
            {
                W32(obj(i) + 0x74, 1);
                W32(kObj + 0x54 + 8 * i, obj(i));
            }
            GA2T_CHECK(Game_AnySlotObjectWord70Set(o) == 0u);
            // C03469: clears word +0x70 of every non-null object
            reset();
            for (uint32_t i = 0; i < 6; ++i)
            {
                W32(obj(i) + 0x70, 0x100u + i);
                W32(obj(i) + 0x6c, 0x200u + i);
            }
            W32(kObj + 0x50 + 8 * 2, 0); // slot 2 null: its object keeps the word
            Game_ClearSlotObjectWord70(o);
            for (uint32_t i = 0; i < 6; ++i)
            {
                GA2T_CHECK(R32(obj(i) + 0x70) == (i == 2 ? 0x102u : 0u));
                GA2T_CHECK(R32(obj(i) + 0x6c) == 0x200u + i);
            }
            // an object beyond the sixth entry is not touched
            reset();
            fill(obj(6), 0x100, 0);
            W32(kObj + 0x50 + 8 * 6, obj(6));
            W32(obj(6) + 0x70, 0x66);
            W32(obj(5) + 0x70, 0x55);
            Game_ClearSlotObjectWord70(o);
            GA2T_CHECK(R32(obj(5) + 0x70) == 0u && R32(obj(6) + 0x70) == 0x66u);
        }

        // ------------------------------------------------------------------------------------------------ logic
        void testRemapAndMask()
        {
            installArena();
            const gptr<void> o(kObj);
            // C01370
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0xe40;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kState = 0xbd4;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kState = 0xbd8;
#else
            constexpr uint32_t kState = 0xa98;
#endif
            const uint32_t expectMap[5] = {0, 0, 3, 2, 1};
            for (uint32_t idx = 0; idx < 3; ++idx)
            {
                for (uint32_t v : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 100u, 0xffffffffu, 0x80000000u, 0x80000002u})
                {
                    W32(kObj + idx * 0x30 + kState, v);
                    GA2T_CHECK(Game_RemapEntryState(o, static_cast<int32_t>(idx)) == (v < 5 ? expectMap[v] : 0u));
                }
            }
            // C01717: the mask from the flags
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFlags = 0xd90, kMask = 0xd94;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kFlags = 0xba4, kMask = 0xba8;
#else
            constexpr uint32_t kFlags = 0x700, kMask = 0x704;
#endif
            for (uint32_t flags = 0; flags < 0x200; ++flags)
            {
                W32(kObj + kFlags, flags | 0x80000000u * (flags & 1));
                W32(kObj + kMask, 0x13572468u);
                W32(kObj + kFlags + 8, 0x31415926u);
                Game_BuildMaskFromFlags(o);
                uint32_t m = 0xffffffffu;
                if (flags & 1) m = 0xfffffe01u;
                if (flags & 2) m &= 0xfffffe03u;
                if (flags & 0x40) m &= 0xffffff43u;
                if (flags & 4) m &= 0xffffff0fu;
                if (flags & 8) m &= 0xffffff2fu;
                if (flags & 0x100) m &= 0xffffff01u;
                GA2T_CHECK(R32(kObj + kMask) == m);
                GA2T_CHECK(R32(kObj + kFlags) == (flags | 0x80000000u * (flags & 1)) && R32(kObj + kFlags + 8) == 0x31415926u);
            }
            // C01719
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCounter = 0xda8, kFlag = 0xb90;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kCounter = 0xbbc, kFlag = 0xa84;
#else
            constexpr uint32_t kCounter = 0x718, kFlag = 0x5f8;
#endif
            for (int32_t c : {-2, -1, 0, 1, 2, 5})
            {
                for (int64_t arg : {0ll, 1ll, -1ll, 5ll, 0x100000000ll})
                {
                    W32(kObj + kCounter, static_cast<uint32_t>(c));
                    W32(kObj + kFlag, 0x77u);
                    Game_StepCounterAndSetFlag(o, arg);
                    int32_t nc;
                    uint32_t flag = 0x77u;
                    if (arg == 0)
                    {
                        nc = c - 1;
                        if (nc == 0)
                            flag = 1u;
                    }
                    else
                    {
                        if (c == 0)
                            flag = 0u;
                        nc = c + 1;
                    }
                    GA2T_CHECK(R32(kObj + kCounter) == static_cast<uint32_t>(nc));
                    GA2T_CHECK(R32(kObj + kFlag) == flag);
                }
            }
        }

        void testMatrixBuffers()
        {
            installArena();
            const gptr<void> o(kObj);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kReady = 0x1fc, kDst = 0x1f0, kSrc = 0x19c, kFloats = 0x1f4, kClear1 = 0x234, kClear2 = 0x208;
#else
            constexpr uint32_t kReady = 0x20c, kDst = 0x200, kSrc = 0x1a0, kFloats = 0x204, kClear1 = 0x244, kClear2 = 0x218;
#endif
            const uint32_t src = kAux, dst = kAux + 0x1000, flo = kAux + 0x2000;
            auto prepare = [&](int32_t n, uint32_t srcPtr) {
                fill(kObj, 0x300, 0x5a);
                fill(dst, 0x400, 0xcc);
                fill(flo, 0x40, 0xee);
                for (uint32_t i = 0; i < 0x80; ++i)
                    W8(src + i, static_cast<uint8_t>(i * 7 + 1));
                W32(kObj + 0x17c, static_cast<uint32_t>(n));
                W32(kObj + kReady, 0);
                W32(kObj + kSrc, srcPtr);
                W32(kObj + kDst, dst);
                W32(kObj + kFloats, flo);
            };
            // three slots, an aligned source
            prepare(3, src);
            Game_ResetMatrixBuffers(o);
            for (uint32_t i = 0; i < 3; ++i)
                for (uint32_t b = 0; b < 64; ++b)
                    GA2T_CHECK(R8(dst + 64 * i + b) == static_cast<uint8_t>(b * 7 + 1));
            GA2T_CHECK(R8(dst + 192) == 0xcc);
            for (uint32_t i = 0; i < 4; ++i)
                GA2T_CHECK(R32(flo + 4 * i) == (i < 3 ? 0u : 0xeeeeeeeeu));
            GA2T_CHECK(R32(kObj + kClear1) == 0u && R32(kObj + kReady) == 1u && R32(kObj + kClear2) == 0u);
            GA2T_CHECK(R32(kObj + kReady + 4) == 0x5a5a5a5au && R32(kObj + 0x17c) == 3u);
            // the source address is aligned down (lq)
            prepare(1, src + 4);
            Game_ResetMatrixBuffers(o);
            for (uint32_t b = 0; b < 64; ++b)
                GA2T_CHECK(R8(dst + b) == static_cast<uint8_t>(b * 7 + 1));
            // no slots (count zero and negative): nothing copied, flags still set
            for (int32_t n : {0, -3})
            {
                prepare(n, src);
                Game_ResetMatrixBuffers(o);
                GA2T_CHECK(R8(dst) == 0xcc && R32(flo) == 0xeeeeeeeeu);
                GA2T_CHECK(R32(kObj + kClear1) == 0u && R32(kObj + kReady) == 1u && R32(kObj + kClear2) == 0u);
            }
            // ready word set: nothing changes
            prepare(2, src);
            W32(kObj + kReady, 9);
            std::vector<uint8_t> before(mem(kObj), mem(kObj) + 0x300);
            Game_ResetMatrixBuffers(o);
            GA2T_CHECK(std::memcmp(before.data(), mem(kObj), 0x300) == 0 && R8(dst) == 0xcc && R32(flo) == 0xeeeeeeeeu);
        }

        int32_t expectedRange(int32_t id)
        {
            struct R { int32_t lo, hi, start; };
#if GA2_DISC_IS(EIGOU_1)
            static const R rs[] = {{0, 0, 0}, {1, 13, 1}, {0x14, 0x3b, 0x14}, {0x3c, 0x3c, 0x3c}, {0x3d, 0x42, 0x3d}, {0x46, 0x59, 0x46}, {0x5a, 0x63, 0x5a}};
#else
            static const R rs[] = {{0, 0, 0}, {1, 7, 1}, {10, 0x31, 10}, {0x32, 0x32, 0x32}, {0x33, 0x38, 0x33}, {0x3c, 0x45, 0x3c}, {0x46, 0x4f, 0x46}};
#endif
            for (const R &r : rs)
                if (id >= r.lo && id <= r.hi)
                    return r.start;
            return -1;
        }

        void testIdMaps()
        {
            installArena();
            for (int32_t id = -10; id < 0x90; ++id)
            {
                GA2T_CHECK(Game_MapIdToRangeStart(id) == expectedRange(id));
                const uint32_t cls = id == 0x5a ? 2u : (id == 0 || id == 1 || id == 0x3c || id == 0x3d || id == 0x46) ? 0u : 1u;
                GA2T_CHECK(Game_ClassifyId(id) == cls);
            }
            for (int32_t id : {0x7fffffff, static_cast<int32_t>(0x80000000u), -1, 0x100, 0x101, 0x15a})
            {
                GA2T_CHECK(Game_MapIdToRangeStart(id) == -1);
                GA2T_CHECK(Game_ClassifyId(id) == 1u);
            }
        }

        void testRandomPair()
        {
            installArena();
            const gptr<void> o(kObj);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFirst = 0x3f8;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kFirst = 0x3c8;
#else
            constexpr uint32_t kFirst = 0x36c;
#endif
            const uint32_t st = kData_RngState_7fd890;
            for (uint32_t i = 0; i < 0x210; ++i)
                W32(st + 4 * i, 0x01000000u * (i + 1) + 0x35 * i);
            for (uint32_t pos : {5u, 6u, 9u, 0x20u})
            {
                W32(st, pos);
                const uint32_t draw = R32(st + 4 * (pos + 2)) >> 1; // the generator word of this position (as the original test of C04817)
                for (float base : {0.0f, 1.0f, -2.5f})
                {
                    W32(st, pos);
                    W32(kObj + kFirst, bitsOf(base));
                    W32(kObj + kFirst + 4, 0x11111111u);
                    Game_RandomizeFloatPair(o);
                    const uint32_t after = R32(st);
                    GA2T_CHECK(after == pos + 1u);
                    // random word consumed
                    const float r = static_cast<float>(draw & 0xfu);
                    const float second = r * fromBits(0x3dccccccu) + 1.5f;
                    const float first = base + fromBits(0x358637bdu);
                    GA2T_CHECK(R32(kObj + kFirst) == bitsOf(first));
                    GA2T_CHECK(R32(kObj + kFirst + 4) == bitsOf(second));
                }
            }
        }

        void testAxisScales()
        {
            installArena();
            if (kData_RangeLow_2fa998 == 0u)
                return; // the function exists on mugen-1, eigou-1 and eigou-2 only
            const gptr<void> o(kObj);
            const int32_t lows[6] = {0, -10, 100, 7, -1000, 50};
            const int32_t highs[6] = {80, 30, 300, 7, -200, 51};
            for (uint32_t i = 0; i < 6; ++i)
            {
                W32(kData_RangeLow_2fa998 + 4 * i, static_cast<uint32_t>(lows[i]));
                W32(kData_RangeHigh_2fa9b0 + 4 * i, static_cast<uint32_t>(highs[i]));
            }
            const uint32_t a1 = kAux, a2 = kAux + 0x40;
            const int32_t v1[6] = {40, 0, 200, 7, -600, 50};
            const int32_t v2[6] = {80, 10, 100, 8, -1000, 51};
            for (uint32_t i = 0; i < 6; ++i)
            {
                W32(a1 + 4 * i, static_cast<uint32_t>(v1[i]));
                W32(a2 + 4 * i, static_cast<uint32_t>(v2[i]));
            }
            fill(kObj, 0x200, 0x33);
            for (uint32_t i = 0; i < 12; ++i)
                W32(kObj + 0xc + 4 * i, 0xb0000000u + i);
            Game_SetupAxisScales(o, gptr<int32_t>(a1), gptr<int32_t>(a2));
            for (uint32_t i = 0; i < 6; ++i)
            {
                const uint32_t e = kObj + 0xc + 8 * i;
                GA2T_CHECK(R32(e + 0x60) == 0xb0000000u + 2 * i && R32(e + 0x64) == 0xb0000000u + 2 * i + 1);
                const float d = static_cast<float>(highs[i] - lows[i]);
                const float scale = d == 0.0f ? 3.402823466e+38f : 80.0f / d;
                GA2T_CHECK(R32(e + 0x34) == bitsOf(static_cast<float>(v1[i] - lows[i]) * scale));
                GA2T_CHECK(R32(e + 0x30) == bitsOf(static_cast<float>(v2[i] - lows[i]) * scale));
            }
            GA2T_CHECK(R32(kObj + 0x9c) == 0u);
            // the words copied are the ones before the stores: entry 5 at +0x3c / +0x40 are the sources, +0x9c..
            GA2T_CHECK(R32(kObj + 0xa0) == 0x33333333u && R32(kObj + 0x8) == 0x33333333u);
        }

        // ------------------------------------------------------------------------------------------------ Cg users
        void testRecordSummaries()
        {
            installArena();
            const gptr<void> o(kObj);
            const uint32_t rec0 = kAux, rec1 = kAux + 0x100, rec2 = kAux + 0x200;
            const uint32_t mgr = kAux + 0x300, objA = kAux + 0x400, bitWord = kAux + 0x500, bitWord2 = kAux + 0x510;
            fill(kObj, 0x100, 0);
            fill(kAux, 0x800, 0);
            // entry 0 null, entry 1 and 2 records
            W32(kObj + 0x50, 0);
            W32(kObj + 0x58, rec1);
            W32(kObj + 0x60, rec2);
            W32(rec1 + 4, mgr);
            W32(rec1 + 8, 0x12345678u);
            W32(rec1 + 0xc, 0xfedcba98u);
            W32(rec1 + 0x10, bitWord);
            W32(rec1 + 0x18, objA);
            W32(objA + 0xc, 0x4b0u + 0x23u);
            W32(bitWord, 2); // bit 1 set
            W32(rec2 + 4, mgr);
            W32(rec2 + 8, 0x7fff0001u);
            W32(rec2 + 0xc, 0x8000u);
            W32(rec2 + 0x10, bitWord2);
            W32(rec2 + 0x18, 0); // null object: Cg_GetWord0C gives 0
            W32(bitWord2, 0xfffffffdu); // bit 1 clear
            (void)rec0;
            const uint32_t out = kBuf;
            fill(out - 8, 0x48, 0x55);
            Game_FillThreeRecordSummaries(o, gptr<void>(out));
            GA2T_CHECK(R16(out) == 0xffffu && R16(out + 2) == 0u && R8(out + 4) == 0u && R8(out + 5) == 0u);
            GA2T_CHECK(R16(out + 6) == 0x5678u && R16(out + 8) == 0xba98u && R8(out + 10) == 0x23u && R8(out + 11) == 1u);
            GA2T_CHECK(R16(out + 12) == 0x0001u && R16(out + 14) == 0x8000u && R8(out + 16) == static_cast<uint8_t>(0u - 0x4b0u) && R8(out + 17) == 0u);
            GA2T_CHECK(R8(out + 18) == 0x55 && R8(out - 1) == 0x55);
            // a non-null first record with a set bit, an unaligned byte count
            W32(kObj + 0x50, rec2);
            W32(bitWord2, 0x2);
            Game_FillThreeRecordSummaries(o, gptr<void>(out));
            GA2T_CHECK(R16(out) == 0x0001u && R8(out + 5) == 1u && R8(out + 4) == static_cast<uint8_t>(0u - 0x4b0u));
        }

        // The model of C03288 over a byte image of the object.
        constexpr uint32_t kObjSize = 0x300;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t S = 0x18;
#else
        constexpr uint32_t S = 0;
#endif
        void put64(std::vector<uint8_t> &m, uint32_t off, uint64_t v) { std::memcpy(&m[off], &v, 8); }
        uint64_t get64(const uint8_t *p) { uint64_t v; std::memcpy(&v, p, 8); return v; }
        void put32(std::vector<uint8_t> &m, uint32_t off, uint32_t v) { std::memcpy(&m[off], &v, 4); }
        uint32_t get32(const std::vector<uint8_t> &m, uint32_t off) { uint32_t v; std::memcpy(&v, &m[off], 4); return v; }

        void testStepEffectTimer()
        {
            installArena();
            const gptr<void> o(kObj);
            const uint32_t mgr = kAux, cg = kAux + 0x100;
            Rng rng(12345);
            for (uint32_t i = 0; i < 4 * 36; ++i)
                W8(kData_EffectTable36_2e46a8 + i, static_cast<uint8_t>(rng.next()));
            for (uint32_t i = 0; i < 4 * 28; ++i)
                W8(kData_EffectTable28_2e48c8 + i, static_cast<uint8_t>(rng.next()));
            auto makeObject = [&](int32_t sel, uint32_t flagWord, uint32_t idx) {
                for (uint32_t i = 0; i < kObjSize; ++i)
                    W8(kObj + i, static_cast<uint8_t>(rng.next()));
                W32(kObj + 0x48, mgr);
                for (uint32_t i = 0; i < 4; ++i)
                    W32(kObj + 0x50 + 4 * i, cg + 0x40 * i);
                W32(kObj + 0xe0 + S, static_cast<uint32_t>(sel));
                W32(kObj + 0x1a8 + S, flagWord);
                W32(kObj + 0x1ac + S, idx);
                for (uint32_t i = 0; i < 4; ++i)
                {
                    fill(cg + 0x40 * i, 0x40, 0);
                    W32(cg + 0x40 * i + 8, 1);
                    W32(cg + 0x40 * i + 0x10, 0xffffffffu);
                }
            };
            auto snapshot = [&]() { return std::vector<uint8_t>(mem(kObj), mem(kObj) + kObjSize); };
            // dt <= 0
            for (float dt : {0.0f, -1.0f, -0.0f, -1e30f})
                for (int32_t sel : {-5, -1, 0, 1, 3})
                {
                    makeObject(sel, 0x1234u, 1);
                    std::vector<uint8_t> m = snapshot();
                    std::vector<uint32_t> cgFlags(4);
                    for (uint32_t i = 0; i < 4; ++i)
                        cgFlags[i] = R32(cg + 0x40 * i + 0x10);
                    Game_StepEffectTimer(o, dt);
                    put32(m, 0x164 + S, 0);
                    put32(m, 0x1a8 + S, 0);
                    put32(m, 0x100 + S, 0);
                    put32(m, 0xfc + S, 0);
                    put32(m, 0x1a4 + S, 0xbf800000u);
                    put32(m, 0xe0 + S, 0xffffffffu);
                    GA2T_CHECK(std::memcmp(m.data(), mem(kObj), kObjSize) == 0);
                    for (uint32_t i = 0; i < 4; ++i)
                        GA2T_CHECK(R32(cg + 0x40 * i + 0x10) == ((sel >= 0 && static_cast<uint32_t>(sel) == i) ? (cgFlags[i] & 0xdfffffffu) : cgFlags[i]));
                }
            // dt > 0 and the word at +0x1a8 zero: nothing happens
            makeObject(2, 0, 2);
            {
                std::vector<uint8_t> m = snapshot();
                Game_StepEffectTimer(o, 0.5f);
                GA2T_CHECK(std::memcmp(m.data(), mem(kObj), kObjSize) == 0);
            }
            // dt > 0 with a table entry whose float is 0.0 / not 0.0
            for (uint32_t idx = 0; idx < 4; ++idx)
                for (int zeroMode = 0; zeroMode < 3; ++zeroMode)
                {
                    makeObject(1, 0x40u + idx, idx);
                    const uint32_t e28 = kData_EffectTable28_2e48c8 + idx * 28;
                    if (zeroMode == 1)
                        W32(e28 + 0x18, 0);
                    else if (zeroMode == 2)
                        W32(e28 + 0x18, 0x80000000u); // -0.0 equals 0.0
                    else
                        W32(e28 + 0x18, 0x3f800000u);
                    const uint32_t e36 = kData_EffectTable36_2e46a8 + idx * 36;
                    std::vector<uint8_t> m = snapshot();
                    const float dt = 0.25f + idx;
                    // the listing's steps on the model
                    for (uint32_t k = 0; k < 4; ++k)
                        put64(m, 0x104 + S + 8 * k, get64(&m[0xe0 + S + 8 * k]));
                    put32(m, 0x124 + S, get32(m, 0x100 + S));
                    for (uint32_t k = 0; k < 4; ++k)
                        put64(m, 0x128 + S + 8 * k, R64(e36 + 8 * k));
                    put32(m, 0x148 + S, R32(e36 + 0x20));
                    put32(m, 0x144 + S, 0);
                    put32(m, 0x148 + S, 0);
                    std::vector<uint8_t> old = m;
                    for (uint32_t k = 0; k < 3; ++k)
                        put64(m, 0x168 + S + 8 * k, get64(&old[0x14c + S + 8 * k]));
                    put32(m, 0x180 + S, get32(old, 0x164 + S));
                    std::vector<uint8_t> srcBytes(28);
                    if (zeroMode != 0)
                        std::memcpy(srcBytes.data(), &m[0x14c + S], 28);
                    else
                        std::memcpy(srcBytes.data(), mem(e28), 28);
                    for (uint32_t k = 0; k < 3; ++k)
                        put64(m, 0x184 + S + 8 * k, get64(&srcBytes[8 * k]));
                    put32(m, 0x19c + S, 0);
                    put32(m, 0x1a0 + S, bitsOf(dt));
                    put32(m, 0x1a8 + S, 0);
                    put32(m, 0x1a4 + S, 0);
                    Game_StepEffectTimer(o, dt);
                    GA2T_CHECK(std::memcmp(m.data(), mem(kObj), kObjSize) == 0);
                }
        }

        void testSlotReady()
        {
            installArena();
            const gptr<void> o(kObj);
            const uint32_t slots = kAux + 0x4000;
            const uint32_t blockOf[4] = {kAux, kAux + 0x2000, kAux + 0x8000, kAux + 0xa000};
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSlotBase = 0xd0, kSlotFlags = 0, kSlotId = 8;
#else
            constexpr uint32_t kSlotBase = 0xa0, kSlotFlags = 8, kSlotId = 0x10;
#endif
            for (uint32_t n = 0; n < 4; ++n)
            {
                // variants: 0 ready by last entry; 1 ready by empty count; 2 neither
                for (int mode = 0; mode < 3; ++mode)
                    for (uint32_t wc : {0u, 0x44u, 0x02u})  // word +0xc: zero, a slot id that does not exist, a slot id of slot 2
                        for (uint32_t w14 : {0u, 3u})
                            for (int slotMode = 0; slotMode < 3; ++slotMode)
                                for (float f : {0.0f, 0.5f, 1.0f, 2.5f, -3.0f, 0.99999994f})
                                {
                                    fill(kObj, 0x400, 0);
                                    fill(slots, 0x400, 0);
                                    for (uint32_t i = 0; i < 4; ++i)
                                        fill(blockOf[i], 0x1d00, 0);
                                    const uint32_t b = blockOf[n];
                                    const uint32_t entry = kObj + n * 0xa0 + 0x50;
                                    W32(entry, b);
                                    if (mode == 0)
                                    {
                                        W32(b + 0x1c08, 2);
                                        W32(b + 8 + 4, 0x80ffffffu); // last entry (index 1): second word at +4+8
                                    }
                                    else if (mode == 1)
                                        W32(b + 0x1c08, 0);
                                    else
                                    {
                                        W32(b + 0x1c08, 2);
                                        W32(b + 8 + 4, 0x7f000000u);
                                    }
                                    W32(entry + 0xc, wc);
                                    W32(kObj + n * 0xa0 + 0x60 + 4, w14);
                                    W32(kObj + n * 0xa0 + 0x60, bitsOf(f));
                                    W32(kData_AdvTextSlotFlags_2b68e0, slots);
                                    uint32_t flagSet = 0;
                                    if (slotMode >= 1 && wc != 0 && (wc & 0xff) < 4)
                                    {
                                        const uint32_t slot = slots + (wc & 0xff) * 0x48 + kSlotBase;
                                        W32(slot + kSlotId, wc);
                                        W32(slot + kSlotFlags, slotMode == 2 ? 1u : 2u);
                                        flagSet = slotMode == 2 ? 1u : 0u;
                                    }
                                    uint32_t expect;
                                    if (mode == 2)
                                        expect = 0;
                                    else if (wc == 0)
                                        expect = 1;
                                    else if (w14 == 0)
                                        expect = 1;
                                    else if (flagSet)
                                        expect = 0;
                                    else
                                        expect = (f >= 1.0f) ? 1u : 0u;
                                    GA2T_CHECK(Game_IsSlotReady(o, n) == expect);
                                }
            }
            // out of range slot numbers give 1 (the whole 64-bit register is compared)
            fill(kObj, 0x400, 0);
            for (int64_t n : {4ll, 5ll, 100ll, -1ll, 0x100000000ll, 0x100000001ll, 0x80000000ll})
                GA2T_CHECK(Game_IsSlotReady(o, n) == 1u);
        }
    } // namespace

    int runW12Small()
    {
        installArena();
        const int before = counters().failures;
        testSmallAccessors();
        testNamedTableTail();
        testSmallInit();
        testSlotObjects();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW12Small);

    int runW12Logic()
    {
        installArena();
        const int before = counters().failures;
        testRemapAndMask();
        testMatrixBuffers();
        testIdMaps();
        testRandomPair();
        testAxisScales();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW12Logic);

    int runW12Cg()
    {
        installArena();
        const int before = counters().failures;
        testRecordSummaries();
        testStepEffectTimer();
        testSlotReady();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW12Cg);
} // namespace tests
GA2_END_DISC_NS
