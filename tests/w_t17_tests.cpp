// Art-free tests of wave t17 (compiled once per disc): the static-initialisation stubs, the small accessors and setters, the
// range resets, the image relocation and the named-block classification, on synthetic guest memory. Expected values are
// written out from the instruction listings (not by calling the function twice); the per-disc data addresses below are the
// lui/addiu sums of each disc's listing, which also checks the generated data headers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t10.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t17.h"
#include "ga2/data_addr_wave_t5.h"
#include "ga2/data_addr_wave_t9.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kAux = 0x00d00000u;
        constexpr uint32_t kBuf = 0x00e00000u;
        constexpr uint32_t kPat = 0x55555555u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void fill(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        void putStr(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }

        constexpr uint32_t hi(uint32_t lui, int32_t off) { return (lui << 16) + static_cast<uint32_t>(off); }

        struct Addr
        {
            uint32_t b650c, w2bcac0, vtbl;                                   // C00181, C00961/C00963, C06691
            uint32_t flags, count, entries, str1, str2, str3, str4, block, ptr, n2; // C00955 (flags +4 = count)
        };

        // The sums of lui + displacement in each disc's listing (C00955: the first name of the named table is entries + 0x10).
#if GA2_DISC_IS(ZETTAI)
        constexpr Addr e = {hi(0x2B, 0x650C), hi(0x2C, -0x3540), hi(0x2D, 0x3FD8), hi(0x2C, -0x3560), hi(0x2C, -0x355C), hi(0x7F, -0x5BE0) - 0x10, hi(0x2C, -0x335F), hi(0x2E, -0x37F0), hi(0x2C, -0x3204), hi(0x2C, -0x3340), hi(0x2C, -0x3360), hi(0x2C, -0x3160), hi(0x2C, -0x3550)};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr Addr e = {hi(0x2D, 0x2A0C), hi(0x2E, -0x7040), 0, hi(0x2E, -0x7060), hi(0x2E, -0x705C), hi(0x50, 0x7F60) - 0x10, hi(0x2E, -0x6E5F), hi(0x30, -0x6FD0), hi(0x2E, -0x6D04), hi(0x2E, -0x6E40), hi(0x2E, -0x6E60), hi(0x2E, -0x6C60), hi(0x2E, -0x7050)};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr Addr e = {hi(0x2C, -0x7FF4), hi(0x2C, -0x1A40), hi(0x2D, 0x5AD8), hi(0x2C, -0x1A60), hi(0x2C, -0x1A5C), hi(0x7F, -0x3F60) - 0x10, hi(0x2C, -0x185F), hi(0x2E, -0x1C70), hi(0x2C, -0x1704), hi(0x2C, -0x1840), hi(0x2C, -0x1860), hi(0x2C, -0x1660), hi(0x2C, -0x1A50)};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Addr e = {hi(0x2E, 0xA8C), hi(0x2E, 0x7040), 0, hi(0x2E, 0x7020), hi(0x2E, 0x7024), hi(0x51, 0x67E0) - 0x10, hi(0x2E, 0x7221), hi(0x30, 0x72B0), hi(0x2E, 0x737C), hi(0x2E, 0x7240), hi(0x2E, 0x7220), hi(0x2E, 0x7420), hi(0x2E, 0x7030)};
#else // EIGOU_2
        constexpr Addr e = {hi(0x2D, 0x3A8C), hi(0x2E, -0x5FC0), 0, hi(0x2E, -0x5FE0), hi(0x2E, -0x5FDC), hi(0x51, -0x6C20) - 0x10, hi(0x2E, -0x5DB7), hi(0x30, -0x5D80), hi(0x2E, -0x5C5C), hi(0x2E, -0x5D98), hi(0x2E, -0x5DB8), hi(0x2E, -0x5BB8), hi(0x2E, -0x5FD0)};
#endif

        void testAddresses()
        {
            GA2T_CHECK(kData_Block_2b650c == e.b650c && kData_Word_2bcac0 == e.w2bcac0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Vtbl_CPadVibrateManager == e.vtbl);
#endif
            // C00955's names (the headers of waves t5, t9 and t14 hold them)
            GA2T_CHECK(kData_Word_2bcaa0 == e.flags && kData_NamedTableCount_2bcaa4 == e.count);
            GA2T_CHECK(kData_NamedTableEntries_7ea410 == e.entries);
            GA2T_CHECK(kData_Str_2bcca1 == e.str1 && kData_Str_2dc810 == e.str2 && kData_Str_2bcdfc == e.str3 && kData_Str_2bccc0 == e.str4);
            GA2T_CHECK(kData_Word_2bce60 == e.block + 0x1c0u && kData_Word_2bce74 == e.block + 0x1d4u);
            GA2T_CHECK(kData_Word_2bce78 == e.block + 0x1d8u && kData_Word_2bce7c == e.block + 0x1dcu);
            GA2T_CHECK(kData_Ptr_2bcea0 == e.ptr && kData_State_2bcab0 == e.n2);
#if GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Block_2be580 == hi(0x2C, -0x1A80) && kData_Block_7ec9c4 == hi(0x7F, -0x363C));
            GA2T_CHECK(kData_Word_7ec5c0 == hi(0x7F, -0x3A40) && kData_Block_2be7a0 == hi(0x2C, -0x1860));
            GA2T_CHECK(kData_Block_2be580 + 0x1cu == hi(0x2C, -0x1A64) && kData_Block_2be580 + 0x3cu == hi(0x2C, -0x1A44));
            GA2T_CHECK(kData_Block_7ec9c4 + 8u == hi(0x7F, -0x3634) && kData_Block_2be580 + 8u == hi(0x2C, -0x1A78));
#elif GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(kData_Block_2be580 == hi(0x2E, -0x6000) && kData_Block_7ec9c4 == hi(0x51, -0x62F8));
            GA2T_CHECK(kData_Word_7ec5c0 == hi(0x51, -0x6700) && kData_Block_2be7a0 == hi(0x2E, -0x5DB8));
            GA2T_CHECK(kData_Block_2be580 + 0x1cu == hi(0x2E, -0x5FE4) && kData_Block_2be580 + 0x3cu == hi(0x2E, -0x5FC4));
            GA2T_CHECK(kData_Block_7ec9c4 + 8u == hi(0x51, -0x62F0) && kData_Block_2be580 + 8u == hi(0x2E, -0x5FF8));
#endif
            // the five words of C00181 are consecutive on every disc
            GA2T_CHECK(kData_Block_2b650c + 0x10u == e.b650c + 0x10u);
        }

        // ------------------------------------------------------------------------------------ static-initialisation stubs

        void testCtors()
        {
            const uint32_t words[3] = {kData_Word_4e67c8, kData_Word_4e67d0, kData_Word_7e92c0};
            for (uint32_t w : words)
                fill(w - 8, 0x14, 0x55);
            for (uint32_t w : words)
                W32(w, 0x8badf00du);
            Common_GlobalCtor_ClearWord4e67c8();
            GA2T_CHECK(R32(words[0]) == 0u && R32(words[1]) == 0x8badf00du && R32(words[2]) == 0x8badf00du);
            Common_GlobalCtor_ClearWord4e67d0();
            GA2T_CHECK(R32(words[1]) == 0u && R32(words[2]) == 0x8badf00du);
            Common_GlobalCtor_ClearWord7e92c0();
            GA2T_CHECK(R32(words[2]) == 0u);
            GA2T_CHECK(R32(words[0] - 4) == kPat && R32(words[0] + 4) == kPat);

            const uint32_t pairs[6] = {kData_PairA_2b6618, kData_PairA_2b6618 + 4, kData_PairB_2b6620, kData_PairB_2b6620 + 4,
                                       kData_PairC_2b6628, kData_PairC_2b6628 + 4};
            for (uint32_t p : pairs)
                W32(p, 0x8badf00du);
            Common_GlobalCtor_ClearWordPairs();
            for (uint32_t p : pairs)
                GA2T_CHECK(R32(p) == 0u);

            fill(kData_Matrix_2b6900 - 0x10, 0x70, 0x77);
            Common_GlobalCtor_IdentityMatrix();
            for (uint32_t i = 0; i < 16; ++i)
                GA2T_CHECK(R32(kData_Matrix_2b6900 + 4 * i) == ((i % 5 == 0) ? 0x3f800000u : 0u));
            GA2T_CHECK(R32(kData_Matrix_2b6900 - 4) == 0x77777777u && R32(kData_Matrix_2b6900 + 0x40) == 0x77777777u);

            W32(kData_ItemTable_2b6958 + 0x10, 0u);
            W32(kData_ItemTable_2b6958 + 0x2c * 255 + 0x10, 0u);
            W32(kData_ItemTable_2b6958 + 0x14, 0x12345678u);
            Common_GlobalCtor_InitPools();
            GA2T_CHECK(R32(kData_ItemTable_2b6958 + 0x10) == 0xffffffffu && R32(kData_ItemTable_2b6958 + 0x2c * 255 + 0x10) == 0xffffffffu);
            GA2T_CHECK(R32(kData_ItemTable_2b6958 + 0x14) == 0u);

            fill(kObj, 0x40, 0x55);
            Common_GlobalCtor_EmptyFn862();
            GA2T_CHECK(R32(kObj) == kPat);
        }

        // ------------------------------------------------------------------------------------------ small functions

        void testSmall()
        {
            // C00310
            fill(kObj, 0x40, 0x55);
            W32(kObj + 0x20, 0x11223344u);
            W32(kData_Word_2cf774, 0u);
            GA2T_CHECK(Common_ExchangeWord20AndSetAxlWord(gptr<void>(kObj), 0xdeadbeefu) == 0x11223344);
            GA2T_CHECK(R32(kObj + 0x20) == 0xdeadbeefu && R32(kData_Word_2cf774) == 0xdeadbeefu);
            GA2T_CHECK(R32(kObj + 0x1c) == kPat && R32(kObj + 0x24) == kPat);
            GA2T_CHECK(Common_ExchangeWord20AndSetAxlWord(gptr<void>(kObj), 7u) == static_cast<int32_t>(0xdeadbeefu));
            GA2T_CHECK(R32(kObj + 0x20) == 7u && R32(kData_Word_2cf774) == 7u);

            // C00456: Common_InitFloatBlock80 stores the pointer kData_Obj_2d3f80 at +0x80
            fill(kObj, 0xa0, 0x55);
            Common_InitFloatBlock80AndResetIndex90(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x90) == 0xffffffffu && R32(kObj + 0x80) == kData_Obj_2d3f80 && R32(kObj + 0x94) == kPat);

            // C00459: record number `index` of 0x90 bytes; the four words from src land at +0x70
            const uint32_t src[4] = {0x01020304u, 0x05060708u, 0x090a0b0cu, 0x0d0e0f10u};
            for (int i = 0; i < 4; ++i)
                W32(kAux + 4 * i, src[i]);
            struct Case
            {
                int64_t index;
                int32_t field;
                uint32_t recordOffset; // (index * 9) << 4 in 32 bits
                bool reset;
            };
            const Case cases[] = {{5, 5, 0x2d0u, true},
                                  {5, 6, 0x2d0u, false},
                                  {0, 0, 0u, true},
                                  {7, 7, 0x3f0u, true},
                                  {0x100000007ll, 7, 0x3f0u, false},
                                  {-2, -2, static_cast<uint32_t>(-0x120), true},
                                  {-2, 0x7ffffffe, static_cast<uint32_t>(-0x120), false},
                                  {0xfffffffell, -2, static_cast<uint32_t>(-0x120), false}};
            for (const Case &c : cases)
            {
                const uint32_t self = kObj + 0x4000u;
                fill(self - 0x400, 0x1000, 0x55);
                W32(self + 0x90, static_cast<uint32_t>(c.field));
                Common_CopyFloatsToRecord90(gptr<void>(self), c.index, gptr<const void>(kAux));
                const uint32_t rec = self + c.recordOffset;
                for (int i = 0; i < 4; ++i)
                    GA2T_CHECK(R32(rec + 0x70 + 4 * i) == src[i]);
                GA2T_CHECK(R32(self + 0x90) == (c.reset ? 0xffffffffu : static_cast<uint32_t>(c.field)));
            }

            // C00498
            fill(kObj, 0x40, 0x55);
            fill(kAux, 0x40, 0x66);
            W32(kObj, kAux);
            W32(kAux + 4, 0u);
            Common_SetFlagWordCIfWord4(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 0xc) == 0x66666666u && R32(kObj) == kAux);
            W32(kAux + 4, 1u);
            Common_SetFlagWordCIfWord4(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 0xc) == 1u && R32(kAux + 8) == 0x66666666u && R32(kAux + 0x10) == 0x66666666u);
            W32(kAux + 0xc, 0u);
            W32(kAux + 4, 0x80000000u);
            Common_SetFlagWordCIfWord4(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 0xc) == 1u);

#if GA2_DISC_IS(EIGOU_1)
            // C00504: the byte at word(word(self) + 8) + index + 2
            fill(kObj, 0x40, 0x55);
            fill(kAux, 0x40, 0x66);
            fill(kBuf, 0x40, 0x77);
            W32(kObj, kAux);
            W32(kAux + 8, kBuf);
            *mem(kBuf + 0x12) = 0x9c;
            GA2T_CHECK(Common_GetByte2OfTableAtWord8(gptr<void>(kObj), 0x10) == 0x9c);
            GA2T_CHECK(Common_GetByte2OfTableAtWord8(gptr<void>(kObj), 0x11) == 0x77);
            *mem(kBuf - 0x10 + 2) = 0xee;
            GA2T_CHECK(Common_GetByte2OfTableAtWord8(gptr<void>(kObj), -0x10) == 0xee);

            // C00665: +0xb0 .. +0xbc
            fill(kObj, 0x100, 0x55);
            Common_SetWordsB0ToBC(gptr<void>(kObj), 0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u);
            GA2T_CHECK(R32(kObj + 0xb0) == 0x11111111u && R32(kObj + 0xb4) == 0x22222222u);
            GA2T_CHECK(R32(kObj + 0xb8) == 0x33333333u && R32(kObj + 0xbc) == 0x44444444u);
            GA2T_CHECK(R32(kObj + 0xac) == kPat && R32(kObj + 0xc0) == kPat);
#endif

            // C00961, C00963
            fill(kData_Word_2bcac0 - 8, 0x14, 0x55);
            GA2T_CHECK(Common_SetWord2bcac0(0xfeedf00du) == 1);
            GA2T_CHECK(R32(kData_Word_2bcac0) == 0xfeedf00du && R32(kData_Word_2bcac0 + 4) == kPat && R32(kData_Word_2bcac0 - 4) == kPat);
            GA2T_CHECK(Common_SetWord2bcac0To6() == 1);
            GA2T_CHECK(R32(kData_Word_2bcac0) == 6u && R32(kData_Word_2bcac0 + 4) == kPat && R32(kData_Word_2bcac0 - 4) == kPat);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // C06691
            fill(kObj, 0x40, 0x55);
            Common_InitObjectWithTable18(gptr<void>(kObj));
            for (uint32_t o = 0; o <= 0x1c; o += 4)
                GA2T_CHECK(R32(kObj + o) == (o == 0 ? e.vtbl : (o == 0x1c ? kPat : 0u)));
#endif

#if GA2_DISC_IS(ZETTAI)
            // C06710
            fill(kObj + 0x7800, 0x80, 0x55);
            W32(kObj + 0x7844, 0x80000001u);
            GA2T_CHECK(Common_GetWord7844(gptr<void>(kObj)) == 0x80000001u);
#endif
        }

#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
        // C07342: the state words and the table entries.
        void testStateWords()
        {
            const uint32_t b = kData_Block_2be580, c = kData_Block_7ec9c4, tbl = kData_Block_2be7a0, w = kData_Word_7ec5c0;
#if GA2_DISC_IS(MUGEN_2)
            const uint32_t v0 = 0x43u, t3 = 2u;
#else
            const uint32_t v0 = 0x45u, t3 = 3u;
#endif
            const int32_t counts[] = {3, 1, 0, -5};
            for (int32_t n : counts)
            {
                fill(b, 0x40, 0x55);
                fill(c, 0x10, 0x55);
                W32(w, 0x55555555u);
                W32(w + 4, 0x55555555u);
                W32(tbl + 0x1f0, static_cast<uint32_t>(n));
                W32(tbl + 0x1f4, kBuf);
                fill(kBuf, 0x200, 0x44);
                GA2T_CHECK(Common_InitStateWordsAndClearEntries() == 1);
                // map[i] is the word at b + 4 * i: +0 = t3, +4 = 7, +8 = 0x31, +0x18 = -1, +0x1c = -1, +0x30 = 0, +0x3c = 0
                const uint32_t map[0x10] = {t3, 7u, 0x31u, kPat, kPat, kPat, 0xffffffffu, 0xffffffffu, kPat, kPat, kPat, kPat, 0u, kPat, kPat, 0u};
                for (uint32_t i = 0; i < 0x10; ++i)
                    GA2T_CHECK(R32(b + 4 * i) == map[i]);
                GA2T_CHECK(R32(c) == v0 && R32(c + 4) == 1u && R32(c + 8) == 0u && R32(c + 0xc) == kPat);
                GA2T_CHECK(R32(w) == 0u && R32(w + 4) == kPat);
                const int32_t cleared = n > 0 ? n : 0;
                for (int32_t i = 0; i < 0x200 / 0x24 - 1; ++i)
                {
                    const uint32_t entry = kBuf + 0x24u * static_cast<uint32_t>(i);
                    GA2T_CHECK(R32(entry + 0x20) == (i < cleared ? 0u : 0x44444444u));
                    GA2T_CHECK(R32(entry + 0x1c) == 0x44444444u);
                }
            }
        }
#endif

        // ----------------------------------------------------------------------------------------- ranges and relocation

        void testRanges(void (*fn)(gptr<void>), uint32_t stride1)
        {
            struct Case
            {
                uint32_t n1, n2;
            };
            const Case cases[] = {{0, 0}, {3, 0}, {0, 4}, {5, 7}, {1, 1}};
            for (const Case &c : cases)
            {
                fill(kObj, 0x100, 0x55);
                const uint32_t b1 = kAux, e1 = kAux + stride1 * c.n1, b2 = kBuf, e2 = kBuf + 8 * c.n2;
                W32(kObj + 0x84, b1);
                W32(kObj + 0x88, e1);
                W32(kObj + 0x94, b2);
                W32(kObj + 0x98, e2);
                fn(gptr<void>(kObj));
                GA2T_CHECK(R32(kObj + 0x84) == b1 && R32(kObj + 0x88) == b1);
                GA2T_CHECK(R32(kObj + 0x94) == b2 && R32(kObj + 0x98) == b2);
                GA2T_CHECK(R8(kObj) == 0 && R8(kObj + 1) == 0x55 && R32(kObj + 0x80) == kPat && R32(kObj + 0x8c) == kPat);
                GA2T_CHECK(R32(kObj + 0x90) == kPat && R32(kObj + 0x9c) == kPat);
            }
        }

        void testRelocate()
        {
            struct Layout
            {
                uint32_t count1, countA, count2;
            };
            const Layout layouts[] = {{2, 3, 2}, {0, 0, 0}, {1, 2, 3}, {0, 1, 0}};
            for (const Layout &L : layouts)
            {
                const uint32_t B = kObj;
                fill(B, 0x1000, 0x00);
                const uint32_t bias = B + 0x1000u;
                W32(kData_Block_2b650c, B);
                for (uint32_t i = 1; i < 5; ++i)
                    W32(kData_Block_2b650c + 4 * i, 0x99999999u);
                W32(B + 0x04, 0x100);
                W32(B + 0x08, L.count1);
                W32(B + 0x0c, 0x200);
                W32(B + 0x10, L.countA);
                W32(B + 0x14, 0xabcdu);
                W32(B + 0x18, 0x300);
                W32(B + 0x20, 0x1000);
                // sections of 0x20 bytes at +0x100: first word = 0x10 + i
                for (uint32_t i = 0; i < L.count1; ++i)
                {
                    W32(B + 0x100 + 0x20 * i, 0x10 + i);
                    W32(B + 0x100 + 0x20 * i + 4, 0xaaaa0000u + i);
                }
                // entries of 0x18 bytes at +0x200: kind (0 for the even ones), words +4 and +8
                for (uint32_t i = 0; i < L.countA; ++i)
                {
                    W32(B + 0x200 + 0x18 * i, i % 2 == 0 ? 0u : 1u);
                    W32(B + 0x200 + 0x18 * i + 4, 0x100 + i);
                    W32(B + 0x200 + 0x18 * i + 8, 0x200 + i);
                    W32(B + 0x200 + 0x18 * i + 0x10, 0xbbbb0000u + i);
                }
                // pointer table at +0x300: count, then offsets of records (relative to the table) at +0x400 + 0x10 * i
                W32(B + 0x300, L.count2);
                for (uint32_t i = 0; i < L.count2; ++i)
                {
                    W32(B + 0x304 + 4 * i, 0x400 + 0x10 * i);
                    W32(B + 0x700 + 0x10 * i, 0x1000 + i);
                    W32(B + 0x700 + 0x10 * i + 4, 0x2000 + i);
                    W32(B + 0x700 + 0x10 * i + 8, 0xcccc0000u + i);
                }
                Common_RelocateImage();

                GA2T_CHECK(R32(kData_Block_2b650c) == B);
                GA2T_CHECK(R32(kData_Block_2b650c + 8) == 0xabcdu && R32(kData_Block_2b650c + 4) == B + 0x200u);
                for (uint32_t i = 0; i < L.count1; ++i)
                {
                    GA2T_CHECK(R32(B + 0x100 + 0x20 * i) == 0x10 + i + bias);
                    GA2T_CHECK(R32(B + 0x100 + 0x20 * i + 4) == 0xaaaa0000u + i);
                }
                for (uint32_t i = 0; i < L.countA; ++i)
                {
                    GA2T_CHECK(R32(B + 0x200 + 0x18 * i) == (i % 2 == 0 ? 0u : 1u));
                    GA2T_CHECK(R32(B + 0x200 + 0x18 * i + 4) == 0x100 + i + bias);
                    GA2T_CHECK(R32(B + 0x200 + 0x18 * i + 8) == (i % 2 == 0 ? 0x200 + i + bias : 0x200 + i));
                    GA2T_CHECK(R32(B + 0x200 + 0x18 * i + 0x10) == 0xbbbb0000u + i);
                }
                GA2T_CHECK(R32(kData_Block_2b650c + 0x10) == L.count2);
                if (L.count2 == 0)
                {
                    GA2T_CHECK(R32(kData_Block_2b650c + 0xc) == 0u);
                }
                else
                {
                    GA2T_CHECK(R32(kData_Block_2b650c + 0xc) == B + 0x304u);
                    for (uint32_t i = 0; i < L.count2; ++i)
                    {
                        GA2T_CHECK(R32(B + 0x304 + 4 * i) == 0x400 + 0x10 * i + B + 0x300u);
                        GA2T_CHECK(R32(B + 0x700 + 0x10 * i) == 0x1000 + i + bias);
                        GA2T_CHECK(R32(B + 0x700 + 0x10 * i + 4) == 0x2000 + i + bias);
                        GA2T_CHECK(R32(B + 0x700 + 0x10 * i + 8) == 0xcccc0000u + i);
                    }
                }
            }
        }

        // ------------------------------------------------------------------------------------------------- C00955

        constexpr uint32_t kList = 0x00e10000u; // the 0x30-byte name list
        constexpr uint32_t kNoLimit = 0x7fffffffu;
        constexpr uint32_t kTightLimit = 0x80000000u; // Common_NamedBlocksFit then returns 0

        void setEntry(uint32_t i, int32_t word, const char *name)
        {
            const uint32_t at = kData_NamedTableEntries_7ea410 + 0x40u * i;
            fill(at, 0x40, 0);
            W32(at, static_cast<uint32_t>(word));
            putStr(at + 0x10, name);
        }

        // The table with the four names (words 0, 0x3c4, W60 = 7, W74 = 9) and the list names n0, n1 (words W78 = 0x55).
        void baseScene(uint32_t limit)
        {
            fill(kData_NamedTableEntries_7ea410, 0x400, 0);
            W32(kData_Word_2bcaa0, 0u);
            W32(kData_NamedTableCount_2bcaa4, 8u);
            putStr(kData_Str_2bcca1, "alpha");
            putStr(kData_Str_2dc810, "beta");
            putStr(kData_Str_2bcdfc, "gamma");
            putStr(kData_Str_2bccc0, "delta");
            setEntry(0, 0, "alpha");
            setEntry(1, 0x3c4, "beta");
            setEntry(2, 7, "gamma");
            setEntry(3, 9, "delta");
            setEntry(4, 0x55, "n0");
            setEntry(5, 0x55, "n1");
            W32(kData_Word_2bce60, 7u);
            W32(kData_Word_2bce74, 9u);
            W32(kData_Word_2bce78, 0x55u);
            W32(kData_Word_2bce7c, 0u);
            W32(kData_Ptr_2bcea0, kList);
            W32(kData_State_2bcab0, 2u);
            W32(kData_Word_2bca94, limit);
            fill(kList, 0x100, 0);
            putStr(kList, "n0");
            putStr(kList + 0x30, "n1");
            W32(kList + 0x2c, 3u);
            W32(kList + 0x30 + 0x2c, 3u);
        }

        void testNamed()
        {
            // bit 0: 0, whatever else is set
            baseScene(kNoLimit);
            W32(kData_Word_2bcaa0, 1u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 0);
            W32(kData_Word_2bcaa0, 0xfffffffdu | 1u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 0);
            // bit 1: whether Common_NamedBlocksFit returns 0
            baseScene(kNoLimit);
            W32(kData_Word_2bcaa0, 2u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 0); // fit == 1
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 1); // fit == 0

            // nothing wrong: 2 (fit 1) or 1 (fit 0)
            baseScene(kNoLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 2);
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 1);

            // the first word above 0: 3; exactly 0: fine
            baseScene(kNoLimit);
            setEntry(0, 1, "alpha");
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            setEntry(0, -5, "alpha"); // a negative word cannot be told from "not found"
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 4);
            W32(kData_Word_2bca94, kNoLimit);
            setEntry(0, 0, "alpha");
            GA2T_CHECK(Common_NamedBlocksStatus() == 2);
            // the second word is not 0x3c4: 3
            baseScene(kNoLimit);
            setEntry(1, 0x3c5, "beta");
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            setEntry(1, 0, "beta");
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            // the third word differs from W60, the fourth from W74
            baseScene(kNoLimit);
            setEntry(2, 8, "gamma");
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            baseScene(kNoLimit);
            setEntry(3, 10, "delta");
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            // bit 3 of the flags: 3
            baseScene(kNoLimit);
            W32(kData_Word_2bcaa0, 8u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kData_Word_2bcaa0, 4u); // bit 2 alone changes nothing
            GA2T_CHECK(Common_NamedBlocksStatus() == 2);

            // a name missing from the table: 'missing' (fit 1 -> 3, fit 0 -> 4); the other checks of that word are skipped
            for (int which = 0; which < 4; ++which)
            {
                baseScene(kNoLimit);
                setEntry(which, 0x3c4, "zzz"); // renamed: not found (its word is irrelevant then)
                GA2T_CHECK(Common_NamedBlocksStatus() == 3);
                W32(kData_Word_2bca94, kTightLimit);
                GA2T_CHECK(Common_NamedBlocksStatus() == 4);
            }
            // an empty table: all four missing
            baseScene(kNoLimit);
            W32(kData_NamedTableCount_2bcaa4, 0u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 4);
            // a table that ends before the entry: the search stops at the count
            baseScene(kNoLimit);
            W32(kData_NamedTableCount_2bcaa4, 3u); // "delta" is entry 3
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 4);

            // the list: two names
            baseScene(kNoLimit);
            W32(kData_Word_2bce7c, 2u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 2); // both found with W78, neither flagged 4
            W32(kList + 0x2c, 4u);                       // n0's flag is 4: found in the second search -> differs
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kList + 0x2c, 3u);
            W32(kList + 0x30 + 0x2c, 4u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kData_State_2bcab0, 1u); // only the first name is looked at; n1 matches itself only at index 1
            GA2T_CHECK(Common_NamedBlocksStatus() == 2);
            W32(kData_State_2bcab0, 0u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 2);
            // the list's second name equal to the first: n1's search finds index 0 first
            baseScene(kNoLimit);
            W32(kData_Word_2bce7c, 2u);
            putStr(kList + 0x30, "n0");
            W32(kList + 0x2c, 4u);
            W32(kList + 0x30 + 0x2c, 3u);
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kList + 0x2c, 3u);
            W32(kList + 0x30 + 0x2c, 4u); // both names find index 0 (flag 3)
            GA2T_CHECK(Common_NamedBlocksStatus() == 2);
            // a list name that is not in the table: missing
            baseScene(kNoLimit);
            W32(kData_Word_2bce7c, 2u);
            putStr(kList + 0x30, "nx");
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 4);
            // a list name with another word than W78: differs (and the later names are still searched)
            baseScene(kNoLimit);
            W32(kData_Word_2bce7c, 2u);
            setEntry(4, 0x56, "n0");
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            // a negative word in the table is "not found"
            baseScene(kNoLimit);
            W32(kData_Word_2bce7c, 2u);
            setEntry(5, -1, "n1");
            GA2T_CHECK(Common_NamedBlocksStatus() == 3);
            W32(kData_Word_2bca94, kTightLimit);
            GA2T_CHECK(Common_NamedBlocksStatus() == 4);
        }
    } // namespace

    int runWt17Small()
    {
        installArena();
        const int before = counters().failures;
        testAddresses();
        testCtors();
        testSmall();
#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
        testStateWords();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt17Small);

    int runWt17Vectors()
    {
        installArena();
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testRanges(Common_ResetRanges84And94Elem14, 0x14u);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testRanges(Common_ResetRanges84And94Elem10, 0x10u);
#endif
        testRelocate();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt17Vectors);

    int runWt17Named()
    {
        installArena();
        const int before = counters().failures;
        testNamed();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt17Named);
} // namespace tests
GA2_END_DISC_NS
