// Art-free tests of the wave t16 natives (compiled once per disc): small setters and accessors, the record flag functions,
// the bit array, the save-state reset, the two-level lookup and the Cg driving functions. Per-disc offsets below are read
// from the instruction listings of each disc (not from the sources under test); expected values are computed here
// independently. Index and flag registers the listings test whole are exercised with non-zero upper 32 bits.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t16.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kMgr = 0x00860000u;
        constexpr uint32_t kCg = 0x00870000u;
        constexpr uint32_t kOut = 0x00880000u;
        constexpr uint32_t kTab = 0x00890000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint8_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        float FB(uint32_t bits) { float f; std::memcpy(&f, &bits, 4); return f; }

        // ------------------------------------------------------------------------------------------ small functions
        void testSmall()
        {
            installArena();
            // C01383: the vtable address of CScene_SaveLoad at +4 (lui/addiu in each listing)
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kVt = (0x2Du << 16) + 0x4A50u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kVt = (0x2Fu << 16) + 0x10A0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kVt = (0x2Du << 16) + 0x6550u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kVt = (0x30u << 16) - 0xDD0u;
#else
            constexpr uint32_t kVt = (0x2Fu << 16) + 0x2160u;
#endif
            W32(kObj, 0x11111111u);
            W32(kObj + 8, 0x22222222u);
            Game_SetVtblCScene_SaveLoadAt4(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 4) == kVt && R32(kObj) == 0x11111111u && R32(kObj + 8) == 0x22222222u);

            // C01448: Game_TestVisibleOfSelectedRecord(word +8): the record table / index word of its listing per family
            if constexpr (kOnDisc_Game_TestVisibleOfWord8)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kIdxOff = 0x254, kTabOff = 0x158;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kIdxOff = 0x1F4, kTabOff = 0x128;
#else
                constexpr uint32_t kIdxOff = 0x1F0, kTabOff = 0x124;
#endif
                installArena();
                const uint32_t inner = kObj + 0x4000;
                W32(kObj + 8, inner);
                W32(inner + 0x48, kMgr);
                W32(inner + kTabOff + 4, kCg);       // table entry 1
                W32(inner + kTabOff + 8, kCg + 0x100); // table entry 2
                W32(kCg + 0x10, 0x20000000u);
                W32(kCg + 0x100 + 0x10, 0u);
                W32(inner + kIdxOff, 1);
                GA2T_CHECK(Game_TestVisibleOfWord8(gptr<void>(kObj)) == 1u);
                W32(inner + kIdxOff, 2);
                GA2T_CHECK(Game_TestVisibleOfWord8(gptr<void>(kObj)) == 0u);
                W32(inner + kIdxOff, 0); // empty record
                GA2T_CHECK(Game_TestVisibleOfWord8(gptr<void>(kObj)) == 0u);
                // the object itself is not the selector (decoy index at its own offsets)
                W32(kObj + kIdxOff, 1);
                W32(kObj + kTabOff + 4, kCg);
                GA2T_CHECK(Game_TestVisibleOfWord8(gptr<void>(kObj)) == 0u);
            }

            // C01523: +0x7c = b, +0x78 = a
            installArena();
            Game_SetWords78And7C(gptr<void>(kObj), 0xAAAA0001u, 0xBBBB0002u);
            GA2T_CHECK(R32(kObj + 0x78) == 0xAAAA0001u && R32(kObj + 0x7C) == 0xBBBB0002u && R32(kObj + 0x74) == 0u && R32(kObj + 0x80) == 0u);

            // C01580: halfwords at +0x5c40/+0x5c42 (+0x5c80/+0x5c82 on eigou-1), low 16 bits of each argument
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kHalf = 0x5C80;
#else
            constexpr uint32_t kHalf = 0x5C40;
#endif
            installArena();
            Game_SetHalves5C40And5C42(gptr<void>(kObj), 0x1234u, 0xFEDCu);
            GA2T_CHECK(R16(kObj + kHalf) == 0x1234u && R16(kObj + kHalf + 2) == 0xFEDCu && R16(kObj + kHalf + 4) == 0u && R16(kObj + kHalf - 2) == 0u);
            Game_SetHalves5C40And5C42(gptr<void>(kObj), static_cast<uint16_t>(0xABCD), static_cast<uint16_t>(0x0001));
            GA2T_CHECK(R16(kObj + kHalf) == 0xABCDu && R16(kObj + kHalf + 2) == 1u);

            // C02619, C02620, C04063
            installArena();
            Game_SetWord78(gptr<void>(kObj), 0xDEADBEEFu);
            GA2T_CHECK(R32(kObj + 0x78) == 0xDEADBEEFu && R32(kObj + 0x7C) == 0u && R32(kObj + 0x74) == 0u);
            Game_SetWord7C(gptr<void>(kObj), 0x01020304u);
            GA2T_CHECK(R32(kObj + 0x7C) == 0x01020304u && R32(kObj + 0x78) == 0xDEADBEEFu && R32(kObj + 0x80) == 0u);
            Game_SetWord50(gptr<void>(kObj), 0xCAFEF00Du);
            GA2T_CHECK(R32(kObj + 0x50) == 0xCAFEF00Du && R32(kObj + 0x4C) == 0u && R32(kObj + 0x54) == 0u);

            // C03723: clears the word at +0xf0 (+0x114 on eigou-1)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kClr = 0x114;
#else
            constexpr uint32_t kClr = 0xF0;
#endif
            for (uint32_t off : {0xECu, 0xF0u, 0xF4u, 0x110u, 0x114u, 0x118u})
                W32(kObj + off, 0x77777777u);
            Game_ClearWordF0(gptr<void>(kObj));
            for (uint32_t off : {0xECu, 0xF0u, 0xF4u, 0x110u, 0x114u, 0x118u})
                GA2T_CHECK(R32(kObj + off) == (off == kClr ? 0u : 0x77777777u));

            // C03626: bit 0 of the word at +0x48 by the whole 64-bit flag register
            installArena();
            W32(kObj + 0x48, 0xFFFFFFFEu);
            Game_SetBit0OfWord48_C03626(gptr<void>(kObj), 1);
            GA2T_CHECK(R32(kObj + 0x48) == 0xFFFFFFFFu);
            Game_SetBit0OfWord48_C03626(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObj + 0x48) == 0xFFFFFFFEu);
            Game_SetBit0OfWord48_C03626(gptr<void>(kObj), static_cast<int64_t>(0x100000000ll)); // upper half only: still non-zero
            GA2T_CHECK(R32(kObj + 0x48) == 0xFFFFFFFFu);
            Game_SetBit0OfWord48_C03626(gptr<void>(kObj), 0);
            Game_SetBit0OfWord48_C03626(gptr<void>(kObj), -1);
            GA2T_CHECK(R32(kObj + 0x48) == 0xFFFFFFFFu);
            W32(kObj + 0x48, 0u);
            Game_SetBit0OfWord48_C03626(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObj + 0x48) == 0u && R32(kObj + 0x44) == 0u && R32(kObj + 0x4C) == 0u);
            Game_SetBit0OfWord48_C03626(gptr<void>(kObj), 5);
            GA2T_CHECK(R32(kObj + 0x48) == 1u);
        }

        // eigou-1 only: the seconds conversion
        void testMillis()
        {
            if constexpr (kOnDisc_Game_ReadMillisToSeconds128)
            {
                installArena();
                W32(kOut, 2500u);
                W32(kObj + 0x128, 0x55555555u);
                GA2T_CHECK(Game_ReadMillisToSeconds128(gptr<void>(kObj), 1, 2, 1, gptr<int32_t>(kOut)) == 0u);
                GA2T_CHECK(RF(kObj + 0x128) == 2.5f);
                W32(kOut, static_cast<uint32_t>(-1500));
                GA2T_CHECK(Game_ReadMillisToSeconds128(gptr<void>(kObj), 0, 0, 1, gptr<int32_t>(kOut)) == 0u && RF(kObj + 0x128) == -1.5f);
                W32(kOut, 123456u);
                GA2T_CHECK(Game_ReadMillisToSeconds128(gptr<void>(kObj), 0, 0, 1, gptr<int32_t>(kOut)) == 0u && RF(kObj + 0x128) == 123456.0f / 1000.0f);
                W32(kOut, 0u);
                GA2T_CHECK(Game_ReadMillisToSeconds128(gptr<void>(kObj), 0, 0, 1, gptr<int32_t>(kOut)) == 0u && RF(kObj + 0x128) == 0.0f);
                // any other mode (the whole register) returns 4 and stores nothing
                W32(kObj + 0x128, 0x55555555u);
                W32(kOut, 4000u);
                for (int64_t m : {int64_t(0), int64_t(2), int64_t(-1), int64_t(0x100000001ll), int64_t(0x100000000ll), int64_t(0x7FFFFFFF00000001ll)})
                {
                    GA2T_CHECK(Game_ReadMillisToSeconds128(gptr<void>(kObj), 1, 1, m, gptr<int32_t>(kOut)) == 4u);
                    GA2T_CHECK(R32(kObj + 0x128) == 0x55555555u);
                }
            }
        }

        // C03456: the (id, value) pair clear
        void testPairs()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kB = 0x90, kN = 4;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kB = 0xB0, kN = 6;
#else
            constexpr uint32_t kB = 0x80, kN = 3;
#endif
            auto fill = [&] {
                installArena();
                for (uint32_t i = 0; i < kN + 1; ++i)
                {
                    W32(kObj + kB + i * 8, 0x100u + i);
                    W32(kObj + kB + i * 8 + 4, 0x900u + i);
                }
            };
            for (uint32_t hit = 0; hit < kN; ++hit)
            {
                fill();
                Game_ClearPairById(gptr<void>(kObj), 0x100 + hit);
                for (uint32_t i = 0; i < kN + 1; ++i)
                {
                    const bool cleared = i == hit;
                    GA2T_CHECK(R32(kObj + kB + i * 8) == (cleared ? 0xFFFFFFFFu : 0x100u + i));
                    GA2T_CHECK(R32(kObj + kB + i * 8 + 4) == (cleared ? 0u : 0x900u + i));
                }
            }
            // an id past the table (the entry after the last one) and an unknown id change nothing
            for (int64_t id : {int64_t(0x100 + kN), int64_t(0x5555), int64_t(-1)})
            {
                fill();
                Game_ClearPairById(gptr<void>(kObj), id);
                for (uint32_t i = 0; i < kN + 1; ++i)
                    GA2T_CHECK(R32(kObj + kB + i * 8) == 0x100u + i && R32(kObj + kB + i * 8 + 4) == 0x900u + i);
            }
            // only the first match is cleared; the word compares sign-extended with the whole register
            fill();
            W32(kObj + kB + 8, 0x100u);
            Game_ClearPairById(gptr<void>(kObj), 0x100);
            GA2T_CHECK(R32(kObj + kB) == 0xFFFFFFFFu && R32(kObj + kB + 8) == 0x100u && R32(kObj + kB + 12) == 0x901u);
            fill();
            W32(kObj + kB + 8, 0x80000000u);
            Game_ClearPairById(gptr<void>(kObj), static_cast<int64_t>(static_cast<int32_t>(0x80000000u)));
            GA2T_CHECK(R32(kObj + kB + 8) == 0xFFFFFFFFu && R32(kObj + kB + 12) == 0u && R32(kObj + kB) == 0x100u);
            fill();
            W32(kObj + kB + 8, 0x80000000u);
            Game_ClearPairById(gptr<void>(kObj), static_cast<int64_t>(0x80000000u)); // zero-extended: no word matches
            GA2T_CHECK(R32(kObj + kB + 8) == 0x80000000u && R32(kObj + kB + 12) == 0x901u);
            fill();
            Game_ClearPairById(gptr<void>(kObj), static_cast<int64_t>(0x100000000ll + 0x100)); // upper bits set: no match
            GA2T_CHECK(R32(kObj + kB) == 0x100u && R32(kObj + kB + 4) == 0x900u);
        }

        // ------------------------------------------------------------------------------------------ record flags
        void testEigouRecords()
        {
            if constexpr (kOnDisc_Game_IsRecordIndexValid8)
            {
                // C01585
                GA2T_CHECK(Game_IsRecordIndexValid8(0) == 1u && Game_IsRecordIndexValid8(7) == 1u && Game_IsRecordIndexValid8(8) == 0u);
                GA2T_CHECK(Game_IsRecordIndexValid8(-1) == 0u && Game_IsRecordIndexValid8(-2) == 1u && Game_IsRecordIndexValid8(100) == 0u);
                GA2T_CHECK(Game_IsRecordIndexValid8(0x100000000ll) == 0u && Game_IsRecordIndexValid8(0x100000003ll) == 0u);
                GA2T_CHECK(Game_IsRecordIndexValid8(static_cast<int64_t>(0xFFFFFFFF00000003ull)) == 1u);
                GA2T_CHECK(Game_IsRecordIndexValid8(0xFFFFFFFFll) == 0u); // 4294967295 is not below 8

                using Setter = void (*)(gptr<void>, int64_t, int64_t);
                const Setter setters[4] = {Game_SetRecordFlag1_C01586, Game_SetRecordFlag2_C01587, Game_SetRecordFlag4_C01588, Game_SetRecordFlag8_C01589};
                for (uint32_t bit = 0; bit < 4; ++bit)
                {
                    const uint8_t m = static_cast<uint8_t>(1u << bit);
                    for (int64_t idx = 0; idx < 8; ++idx)
                    {
                        // set on a zero byte, clear on a full byte; the neighbouring bytes and bits stay
                        installArena();
                        for (uint32_t i = 0; i < 40; ++i)
                            W8(kObj + 0x9344 - 6 + i, 0x20);
                        setters[bit](gptr<void>(kObj), idx, 1);
                        for (uint32_t i = 0; i < 40; ++i)
                        {
                            const uint32_t a = 0x9344 - 6 + i;
                            const bool target = a == 0x9344 + 3 * static_cast<uint32_t>(idx);
                            GA2T_CHECK(R8(kObj + a) == (target ? (0x20 | m) : 0x20));
                        }
                        for (uint32_t i = 0; i < 40; ++i)
                            W8(kObj + 0x9344 - 6 + i, 0xFF);
                        setters[bit](gptr<void>(kObj), idx, 0);
                        for (uint32_t i = 0; i < 40; ++i)
                        {
                            const uint32_t a = 0x9344 - 6 + i;
                            const bool target = a == 0x9344 + 3 * static_cast<uint32_t>(idx);
                            GA2T_CHECK(R8(kObj + a) == (target ? (0xFF & ~m) : 0xFF));
                        }
                    }
                    // `on` is the whole 64-bit register
                    installArena();
                    setters[bit](gptr<void>(kObj), 2, 0x100000000ll);
                    GA2T_CHECK(R8(kObj + 0x9344 + 6) == m);
                    setters[bit](gptr<void>(kObj), 2, -1);
                    GA2T_CHECK(R8(kObj + 0x9344 + 6) == m);
                    setters[bit](gptr<void>(kObj), 2, 0);
                    GA2T_CHECK(R8(kObj + 0x9344 + 6) == 0);
                    // an index with upper bits uses its signed 64-bit value for the limit and its low half for the address
                    installArena();
                    setters[bit](gptr<void>(kObj), static_cast<int64_t>(0xFFFFFFFF00000003ull), 1);
                    GA2T_CHECK(R8(kObj + 0x9344 + 9) == m);
                    setters[bit](gptr<void>(kObj), -2, 1); // below 8 and not -1: the byte 6 below the base
                    GA2T_CHECK(R8(kObj + 0x9344 - 6) == m);
                    // not below 8, -1, or large positive: nothing changes anywhere
                    installArena();
                    for (int64_t idx : {int64_t(8), int64_t(9), int64_t(-1), int64_t(0x100000000ll), int64_t(0x100000003ll), int64_t(0xFFFFFFFFll), int64_t(0x7FFFFFFFFFFFFFFFll)})
                    {
                        setters[bit](gptr<void>(kObj), idx, 1);
                        for (uint32_t a = 0x9344 - 8; a < 0x9344 + 40; ++a)
                            GA2T_CHECK(R8(kObj + a) == 0);
                    }
                }
                // C01593: bit 0 of the record byte
                installArena();
                for (uint32_t r = 0; r < 8; ++r)
                    W8(kObj + 0x9344 + 3 * r, static_cast<uint8_t>(0xF0 | ((0xA6u >> r) & 1u)));
                for (uint32_t r = 0; r < 8; ++r)
                    GA2T_CHECK(Game_GetRecordFlag1_C01593(gptr<void>(kObj), r) == ((0xA6u >> r) & 1u));
                W8(kObj + 0x9344 + 24, 1);
                W8(kObj + 0x9344 - 3, 1);
                GA2T_CHECK(Game_GetRecordFlag1_C01593(gptr<void>(kObj), 8) == 0u && Game_GetRecordFlag1_C01593(gptr<void>(kObj), -1) == 0u);
                GA2T_CHECK(Game_GetRecordFlag1_C01593(gptr<void>(kObj), -2) == 0u); // the byte 6 below the base is clear
                W8(kObj + 0x9344 - 6, 3);
                GA2T_CHECK(Game_GetRecordFlag1_C01593(gptr<void>(kObj), -2) == 1u);
                W8(kObj + 0x9344 + 9, 0x81);
                GA2T_CHECK(Game_GetRecordFlag1_C01593(gptr<void>(kObj), static_cast<int64_t>(0xFFFFFFFF00000003ull)) == 1u);
                GA2T_CHECK(Game_GetRecordFlag1_C01593(gptr<void>(kObj), 0x100000003ll) == 0u);
                GA2T_CHECK(Game_GetRecordFlag1_C01593(gptr<void>(kObj), 0x100000001ll) == 0u);
            }
        }

        // C06796 (not eigou-1)
        void testGetRecordFlag1()
        {
            if constexpr (kOnDisc_Game_GetRecordFlag1)
            {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kBase = 0x8554;
                constexpr int64_t kLim = 8, kBias = 0x2B;
#else
                constexpr uint32_t kBase = 0x89E4;
                constexpr int64_t kLim = 6, kBias = 0x2D;
#endif
                installArena();
                constexpr uint32_t kPat = 0x2B5D3u; // bit 0 of record r is bit r of the pattern
                for (uint32_t r = 0; r < 16; ++r)
                    W8(kObj + kBase + 3 * r, static_cast<uint8_t>(0xF0 | ((kPat >> r) & 1u)));
                auto rec = [&](int64_t r) { return static_cast<uint32_t>((kPat >> r) & 1u); };
                for (int64_t i = 0; i < kLim; ++i)
                    GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), i) == rec(i));
                for (int64_t i = 0x33; i <= 0x38; ++i)
                    GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), i) == rec(i - kBias));
                // between the ranges, past them and negative: 0 (records 0..15 hold 0xF0 | bit, so a stray hit would show only
                // when the pattern bit is 1: make every record's bit 1 for the "no record" checks)
                for (uint32_t r = 0; r < 16; ++r)
                    W8(kObj + kBase + 3 * r, 0xF1);
                W8(kObj + kBase - 3, 0xF1);
                for (int64_t i : {kLim, kLim + 1, int64_t(0x32), int64_t(0x39), int64_t(0x100), int64_t(-1), int64_t(0xFFFFFFFFll)})
                    GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), i) == 0u);
                // the 64-bit register: a negative value below the limit keeps its low half as the index
                for (uint32_t r = 0; r < 16; ++r)
                    W8(kObj + kBase + 3 * r, static_cast<uint8_t>(0xF0 | ((kPat >> r) & 1u)));
                GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), static_cast<int64_t>(0xFFFFFFFF00000003ull)) == ((kPat >> 3) & 1u));
                GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), static_cast<int64_t>(0xFFFFFFFF00000001ull)) == ((kPat >> 1) & 1u));
                // the 0x33..0x38 test is on the low half; an index below the limit skips it
                GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), 0x100000034ll) == ((kPat >> (0x34 - kBias)) & 1u));
                for (const uint32_t flag : {0u, 1u})
                {
                    W8(kObj + kBase + 3 * 0x35, static_cast<uint8_t>(0xF0u | flag));
                    GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), static_cast<int64_t>(0xFFFFFFFF00000035ull)) == flag);
                }
                // large positive values with a low half in 0..limit-1 are not below the limit: 0
                for (uint32_t r = 0; r < 16; ++r)
                    W8(kObj + kBase + 3 * r, 0xF1);
                GA2T_CHECK(Game_GetRecordFlag1(gptr<void>(kObj), 0x100000001ll) == 0u && Game_GetRecordFlag1(gptr<void>(kObj), 0x100000000ll) == 0u);
            }
        }

        // C01577: the bit array
        void testBitArray()
        {
            if constexpr (kOnDisc_Game_SetBitInFlagArray)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kBase = 0x98, kBits = 0xB4;
#else
                constexpr uint32_t kBase = 0x54, kBits = 0xA0;
#endif
                for (uint32_t idx = 0; idx < kBits; ++idx)
                {
                    installArena();
                    for (uint32_t w = 0; w < 8; ++w)
                        W32(kObj + kBase - 4 + w * 4, 0x01010101u * (w + 1));
                    const uint32_t before[8] = {R32(kObj + kBase - 4), R32(kObj + kBase), R32(kObj + kBase + 4), R32(kObj + kBase + 8),
                                                R32(kObj + kBase + 12), R32(kObj + kBase + 16), R32(kObj + kBase + 20), R32(kObj + kBase + 24)};
                    GA2T_CHECK(Game_SetBitInFlagArray(gptr<void>(kObj), idx, 1) == 1u);
                    for (uint32_t w = 0; w < 8; ++w)
                    {
                        uint32_t e = before[w];
                        if (w == 1 + idx / 32)
                            e |= 1u << (idx % 32);
                        GA2T_CHECK(R32(kObj + kBase - 4 + w * 4) == e);
                    }
                    for (uint32_t w = 0; w < 8; ++w)
                        W32(kObj + kBase - 4 + w * 4, 0xFFFFFFFFu);
                    GA2T_CHECK(Game_SetBitInFlagArray(gptr<void>(kObj), idx, 0) == 1u);
                    for (uint32_t w = 0; w < 8; ++w)
                    {
                        uint32_t e = 0xFFFFFFFFu;
                        if (w == 1 + idx / 32)
                            e &= ~(1u << (idx % 32));
                        GA2T_CHECK(R32(kObj + kBase - 4 + w * 4) == e);
                    }
                }
                // `on` is the whole register
                installArena();
                GA2T_CHECK(Game_SetBitInFlagArray(gptr<void>(kObj), 5, 0x100000000ll) == 1u && R32(kObj + kBase) == 0x20u);
                GA2T_CHECK(Game_SetBitInFlagArray(gptr<void>(kObj), 5, 0) == 1u && R32(kObj + kBase) == 0u);
                // out of range: 0 and nothing changes (the whole 64-bit index counts)
                installArena();
                for (uint64_t idx : std::initializer_list<uint64_t>{kBits, kBits + 1, 0xFF, 0x100000000ull, 0x100000001ull, ~0ull, 0x80000000ull})
                {
                    GA2T_CHECK(Game_SetBitInFlagArray(gptr<void>(kObj), idx, 1) == 0u);
                    for (uint32_t a = kBase - 8; a < kBase + 40; a += 4)
                        GA2T_CHECK(R32(kObj + a) == 0u);
                }
            }
        }

        // C01562: the save-state reset
        void testReset()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFirst = 0x5B60, kHalf = 0x5C80, kRecs = 48, kFlag = 0x9344, kFlags = 8;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kFirst = 0x5B20, kHalf = 0x5C40, kRecs = 36, kFlag = 0x8554, kFlags = 15;
#else
            constexpr uint32_t kFirst = 0x5B20, kHalf = 0x5C40, kRecs = 40, kFlag = 0x89E4, kFlags = 12;
#endif
            installArena();
            constexpr uint32_t kSize = 0xA000;
            std::memset(mem(kObj), 0xAB, kSize);
            std::vector<uint8_t> exp(kSize, 0xAB);
            Game_ResetSaveLoadState(gptr<void>(kObj));
            // expected image, built independently from the listing's layout
            exp[0] = 1; exp[1] = exp[2] = exp[3] = 0;
            for (uint32_t i = 0; i < 0x120; ++i)
                exp[kFirst + i] = 0;
            exp[kHalf] = 1; exp[kHalf + 1] = 0; exp[kHalf + 2] = 1; exp[kHalf + 3] = 0;
            for (uint32_t r = 0; r < kRecs; ++r)
            {
                const uint32_t rb = kHalf + 4 + r * 0x124;
                for (uint32_t i = 0; i < 0x120; ++i)
                    exp[rb + i] = 0;
                for (uint32_t i = 0x120; i < 0x124; ++i)
                    exp[rb + i] = 0xFF;
            }
            for (uint32_t i = 0; i < kFlags * 3; ++i)
                exp[kFlag + i] = 0;
            GA2T_CHECK(std::memcmp(mem(kObj), exp.data(), kSize) == 0);
            // the first difference, if any, to the log
            for (uint32_t i = 0; i < kSize; ++i)
                if (*mem(kObj + i) != exp[i])
                {
                    std::fprintf(stderr, "reset mismatch at +0x%x: got %02x want %02x\n", i, *mem(kObj + i), exp[i]);
                    break;
                }
        }

        // C01804 (eigou-1): the two-level lookup
        void testItems()
        {
            if constexpr (kOnDisc_Game_GetItemOfEntry)
            {
                installArena();
                const uint32_t ent = kTab, items = kTab + 0x1000;
                W32(kObj + 8, ent);
                W32(kObj + 0xC, ent + 3 * 24);
                // entry 0: 2 items, entry 1: none, entry 2: 3 items
                const uint32_t counts[3] = {2, 0, 3};
                uint32_t at = items;
                for (uint32_t e = 0; e < 3; ++e)
                {
                    W32(ent + e * 24, 0xE0000000u + e);
                    W32(ent + e * 24 + 0xC, at);
                    at += counts[e] * 0x24;
                    W32(ent + e * 24 + 0x10, at);
                }
                uint32_t itemBase[3] = {items, items + 2 * 0x24, items + 2 * 0x24};
                for (uint32_t e = 0; e < 3; ++e)
                    for (uint32_t s = 0; s < counts[e]; ++s)
                    {
                        W32(kOut, 0x12345678u);
                        const gptr<void> r = Game_GetItemOfEntry(gptr<void>(kObj), e, s, gptr<uint32_t>(kOut));
                        GA2T_CHECK(r.addr == itemBase[e] + s * 0x24 && R32(kOut) == 0xE0000000u + e);
                    }
                auto fails = [&](int64_t idx, int64_t sub) {
                    W32(kOut, 0x12345678u);
                    const gptr<void> r = Game_GetItemOfEntry(gptr<void>(kObj), idx, sub, gptr<uint32_t>(kOut));
                    return r.addr == 0u && R32(kOut) == 0x12345678u;
                };
                GA2T_CHECK(fails(3, 0) && fails(0, 2) && fails(1, 0) && fails(2, 3) && fails(-1, 0) && fails(0, -1) && fails(100, 0) && fails(0, 100));
                // the whole registers count: upper bits make the index negative or too large
                GA2T_CHECK(fails(0x100000000ll, 0) && fails(0x100000001ll, 0) && fails(static_cast<int64_t>(0xFFFFFFFF00000001ull), 0));
                GA2T_CHECK(fails(0, 0x100000000ll) && fails(0, 0x100000001ll) && fails(0, static_cast<int64_t>(0xFFFFFFFF00000000ull)));
                // an item table whose end is below its beginning has a negative count that compares as a huge unsigned value
                W32(ent + 0x10, items - 0x24);
                W32(ent + 0xC, items);
                {
                    W32(kOut, 0x12345678u);
                    const gptr<void> r = Game_GetItemOfEntry(gptr<void>(kObj), 0, 5, gptr<uint32_t>(kOut));
                    GA2T_CHECK(r.addr == items + 5 * 0x24 && R32(kOut) == 0xE0000000u);
                }
                // an entry table whose end is below its beginning has a negative count: nothing is in range
                W32(kObj + 0xC, ent - 24);
                GA2T_CHECK(fails(0, 0));
                // an empty entry table
                W32(kObj + 0xC, ent);
                GA2T_CHECK(fails(0, 0));
            }
        }

        // ------------------------------------------------------------------------------------------ Cg functions
        // The object kCg is a kind 1 image object (flags +0x10, colour +0x38); the list links at +0/+4, the key at +0xc.
        void resetCg(uint32_t key)
        {
            installArena();
            W32(kObj + 0, kMgr);
            W32(kObj + 4, kCg);
            W32(kMgr + 0, kCg);
            W32(kMgr + 4, kCg);
            W32(kCg + 0, kMgr);
            W32(kCg + 4, kMgr);
            W32(kCg + 8, 1);
            W32(kCg + 0xC, key);
        }

        void testFadeTimed()
        {
            constexpr uint32_t kColour = 0xC4332211u;     // alpha 0xC4, bytes 0x11, 0x22, 0x33 (low to high)
            constexpr uint32_t kPacked = (0xC4u << 24) | (0x11u << 16) | (0x22u << 8) | 0x33u;
            constexpr uint32_t kPackedA0 = (0x11u << 16) | (0x22u << 8) | 0x33u;
            // t == 0.0 and mode 1: only the hide (tail call)
            for (float t : {0.0f, -0.0f})
            {
                resetCg(5);
                W32(kObj + 0xC, 1);
                W32(kObj + 0x18, 0x55555555u);
                W32(kObj + 0x14, 0x66666666u);
                W32(kCg + 0x10, 0x20000000u);
                GA2T_CHECK(Game_StartCgFadeTimed(t, gptr<void>(kObj), kColour, 9, 1) == 1u);
                GA2T_CHECK(R32(kCg + 0x10) == 0u && R32(kObj + 0xC) == 0u && R32(kObj + 0x18) == 0x55555555u && R32(kObj + 0x14) == 0x66666666u);
                GA2T_CHECK(R32(kObj + 8) == 0u && R32(kObj + 0x10) == 0u && R32(kCg + 0x38) == 0u && R32(kCg + 0xC) == 5u);
            }
            // t == 0.0, mode other than 1, flag 0: mode 2, both floats 1.0, alpha kept, key equal to the node's: no re-link
            for (uint32_t mode : {0u, 2u, 3u})
            {
                resetCg(9);
                W32(kObj + 0xC, mode);
                W32(kObj + 0x18, 0x55555555u);
                GA2T_CHECK(Game_StartCgFadeTimed(0.0f, gptr<void>(kObj), kColour, 9, 0) == 1u);
                GA2T_CHECK(R32(kObj + 8) == kColour && R32(kObj + 0x10) == 9u && R32(kObj + 0xC) == 2u);
                GA2T_CHECK(RF(kObj + 0x14) == 1.0f && RF(kObj + 0x18) == 1.0f);
                GA2T_CHECK(R32(kCg + 0x38) == kPacked && R32(kCg + 0x10) == 0x20000000u);
                GA2T_CHECK(R32(kCg + 0) == kMgr && R32(kCg + 4) == kMgr && R32(kCg + 0xC) == 9u);
            }
            // t == 0.0, flag non-zero (including upper bits only): mode 1, alpha kept
            for (int64_t flag : {int64_t(1), int64_t(-1), int64_t(0x100000000ll)})
            {
                resetCg(9);
                GA2T_CHECK(Game_StartCgFadeTimed(0.0f, gptr<void>(kObj), kColour, 9, flag) == 1u);
                GA2T_CHECK(R32(kObj + 0xC) == 1u && RF(kObj + 0x14) == 1.0f && RF(kObj + 0x18) == 1.0f && R32(kCg + 0x38) == kPacked);
            }
            // t != 0.0, flag 0: mode 2, elapsed time 0.0, alpha 0
            resetCg(9);
            W32(kObj + 0x18, 0x55555555u);
            GA2T_CHECK(Game_StartCgFadeTimed(2.5f, gptr<void>(kObj), kColour, 9, 0) == 1u);
            GA2T_CHECK(RF(kObj + 0x14) == 2.5f && R32(kObj + 0x18) == 0u && R32(kObj + 0xC) == 2u && R32(kObj + 8) == kColour);
            GA2T_CHECK(R32(kCg + 0x38) == kPackedA0 && R32(kCg + 0x10) == 0x20000000u);
            // t != 0.0, flag non-zero: mode 1, alpha kept
            for (int64_t flag : {int64_t(1), int64_t(0x100000000ll), int64_t(-5)})
            {
                resetCg(9);
                GA2T_CHECK(Game_StartCgFadeTimed(-0.75f, gptr<void>(kObj), kColour, 9, flag) == 1u);
                GA2T_CHECK(RF(kObj + 0x14) == -0.75f && R32(kObj + 0x18) == 0u && R32(kObj + 0xC) == 1u && R32(kCg + 0x38) == kPacked);
            }
            // the key goes to Common_ReinsertSortedNodeIfAny (the node's own key at +0xc is replaced by it)
            resetCg(5);
            GA2T_CHECK(Game_StartCgFadeTimed(1.0f, gptr<void>(kObj), kColour, 9, 1) == 1u);
            GA2T_CHECK(R32(kObj + 0x10) == 9u && R32(kCg + 0xC) == 9u);
            resetCg(50);
            GA2T_CHECK(Game_StartCgFadeTimed(1.0f, gptr<void>(kObj), kColour, 7, 1) == 1u && R32(kCg + 0xC) == 7u);
            // the colour bytes: low byte first (the order Cg_SetColor takes), alpha top byte
            resetCg(9);
            Game_StartCgFadeTimed(0.0f, gptr<void>(kObj), 0x01020304u, 9, 1);
            GA2T_CHECK(R32(kCg + 0x38) == ((1u << 24) | (4u << 16) | (3u << 8) | 2u));
            // no object: the colour and visible calls report 0 (the result is the Cg_SetVisible one)
            resetCg(9);
            W32(kObj + 4, 0);
            GA2T_CHECK(Game_StartCgFadeTimed(1.0f, gptr<void>(kObj), kColour, 9, 1) == 0u && R32(kObj + 0xC) == 1u);
        }

        void testStartOrBits()
        {
            for (uint64_t idx = 0; idx < 8; ++idx)
            {
                const uint32_t off = 0x40 + 16 * static_cast<uint32_t>(idx);
                auto setup = [&](uint32_t kind, uint32_t flags, uint32_t state) {
                    installArena();
                    W32(kObj + 0x48, kMgr);
                    W32(kObj + off + 0x18, kCg);
                    W32(kObj + off + 0x10, state);
                    W32(kObj + off + 0xC, flags);
                    W32(kCg + 8, kind);
                    W32(kCg + 0x10, 0u);
                    W32(kCg + 0x38, 0x00345678u);
                    WF(kCg + 0x74, 7.0f);
                };
                // flag 0: bit 0 cleared, bit 1 set, Cg_SetBits(.., 0) on a kind 4 object (flags 0x100)
                setup(4, 0x00000101u, 0);
                Game_StartCgOrSetBitsOfSlot(gptr<void>(kObj), idx, 0);
                GA2T_CHECK(R32(kObj + off + 0xC) == 0x102u && R32(kCg + 0x10) == 0x100u && R32(kCg + 0x38) == 0x00345678u && RF(kCg + 0x74) == 7.0f);
                // flag non-zero (also upper bits only): bit 0 cleared only; Cg_Start(0.0, .., 2) on a kind 0 object that is shown
                for (int64_t flag : {int64_t(1), int64_t(-1), int64_t(0x100000000ll)})
                {
                    setup(0, 0x00000101u, 0x7FFFFFFFu);
                    W32(kCg + 0x10, 0x20000000u);
                    Game_StartCgOrSetBitsOfSlot(gptr<void>(kObj), idx, flag);
                    GA2T_CHECK(R32(kObj + off + 0xC) == 0x100u);
                    GA2T_CHECK(R32(kCg + 0x10) == 0x20000002u && R32(kCg + 0x38) == 0xFF345678u && RF(kCg + 0x74) == 0.0f);
                }
                // a negative state word: nothing at all
                setup(4, 0x101u, 0x80000000u);
                Game_StartCgOrSetBitsOfSlot(gptr<void>(kObj), idx, 0);
                GA2T_CHECK(R32(kObj + off + 0xC) == 0x101u && R32(kCg + 0x10) == 0u);
                setup(0, 0x101u, 0xFFFFFFFFu);
                W32(kCg + 0x10, 0x20000000u);
                Game_StartCgOrSetBitsOfSlot(gptr<void>(kObj), idx, 1);
                GA2T_CHECK(R32(kObj + off + 0xC) == 0x101u && R32(kCg + 0x10) == 0x20000000u && RF(kCg + 0x74) == 7.0f);
            }
            // the index is the whole unsigned register: 8 and above do nothing, also with a zero low half
            for (uint64_t idx : std::initializer_list<uint64_t>{8, 9, 0x100000000ull, 0x100000001ull, ~0ull, 0x80000000ull})
            {
                installArena();
                W32(kObj + 0x48, kMgr);
                for (uint32_t i = 0; i < 9; ++i)
                {
                    W32(kObj + 0x40 + 16 * i + 0xC, 0x101u);
                    W32(kObj + 0x40 + 16 * i + 0x10, 0u);
                    W32(kObj + 0x40 + 16 * i + 0x18, kCg);
                }
                W32(kCg + 8, 4);
                Game_StartCgOrSetBitsOfSlot(gptr<void>(kObj), idx, 0);
                Game_StartCgOrSetBitsOfSlot(gptr<void>(kObj), idx, 1);
                GA2T_CHECK(R32(kCg + 0x10) == 0u);
                for (uint32_t i = 0; i < 9; ++i)
                    GA2T_CHECK(R32(kObj + 0x40 + 16 * i + 0xC) == 0x101u);
            }
        }

        // C03315 / C03317: a bit with a timer float
        void testBitTimer(bool four)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kT = 0x98;
#else
            constexpr uint32_t kT = 0xA4;
#endif
            const uint32_t mask = four ? 0x10u : 0x02u;
            const uint32_t fresh = four ? 0x3D088888u : 0x3DCCCCCCu;
            auto run = [&](int64_t on, int64_t fast) {
                if (four)
                    Game_SetBit4OfWord0AndTimer(gptr<void>(kObj), on, fast);
                else
                    Game_SetBit1OfWord0AndTimer(gptr<void>(kObj), on, fast);
            };
            auto setup = [&](uint32_t word, uint32_t timerBits) {
                installArena();
                W32(kObj, word);
                W32(kObj + kT, timerBits);
                W32(kObj + kT - 4, 0x13579BDFu);
                W32(kObj + kT + 4, 0x2468ACE0u);
            };
            auto others = [&] { return R32(kObj + kT - 4) == 0x13579BDFu && R32(kObj + kT + 4) == 0x2468ACE0u; };
            // already in the requested state: nothing changes (on is the whole register: upper bits make it non-zero)
            for (int64_t on : {int64_t(1), int64_t(-1), int64_t(0x100000000ll)})
                for (int64_t fast : {int64_t(0), int64_t(1)})
                {
                    setup(0xF0F0F0F0u | mask, 0x40490FDBu);
                    run(on, fast);
                    GA2T_CHECK(R32(kObj) == (0xF0F0F0F0u | mask) && R32(kObj + kT) == 0x40490FDBu && others());
                }
            for (int64_t fast : {int64_t(0), int64_t(1), int64_t(0x100000000ll)})
            {
                setup(0x0F0F0F0Fu & ~mask, 0x40490FDBu);
                run(0, fast);
                GA2T_CHECK(R32(kObj) == (0x0F0F0F0Fu & ~mask) && R32(kObj + kT) == 0x40490FDBu && others());
            }
            // clearing: the bit goes, the timer is untouched
            for (int64_t fast : {int64_t(0), int64_t(1)})
            {
                setup(0xFFFFFFFFu, 0x40490FDBu);
                run(0, fast);
                GA2T_CHECK(R32(kObj) == (0xFFFFFFFFu & ~mask) && R32(kObj + kT) == 0x40490FDBu && others());
            }
            // setting with fast (the whole register): the fresh value goes to the timer
            for (int64_t fast : {int64_t(1), int64_t(-3), int64_t(0x100000000ll)})
                for (int64_t on : {int64_t(1), int64_t(0x100000000ll)})
                {
                    setup(0x0A0A0A0Au & ~mask, 0x40490FDBu);
                    run(on, fast);
                    GA2T_CHECK(R32(kObj) == ((0x0A0A0A0Au & ~mask) | mask) && R32(kObj + kT) == fresh && others());
                }
            // setting without fast: the timer is reset to 0.0 when negative or above the fresh value, else kept
            struct Case { uint32_t timer; bool reset; };
            const Case cases[] = {
                {0xBF800000u, true},        // -1.0
                {0x3F000000u, true},        // 0.5
                {fresh + 1u, true},         // just above
                {fresh, false},             // equal
                {fresh - 1u, false},
                {0x00000000u, false},       // 0.0
                {0x80000000u, false},       // -0.0
                {0x7F7FFFFFu, true},        // largest float
                {0xFF7FFFFFu, true},        // most negative float
            };
            for (const Case &c : cases)
            {
                setup(0u, c.timer);
                run(1, 0);
                GA2T_CHECK(R32(kObj) == mask && R32(kObj + kT) == (c.reset ? 0u : c.timer) && others());
                setup(0u, c.timer);
                run(0x100000000ll, 0); // the upper half only is still "on"; fast is zero
                GA2T_CHECK(R32(kObj) == mask && R32(kObj + kT) == (c.reset ? 0u : c.timer) && others());
            }
            // the bit of another position does not count as the state
            setup(mask << 1, 0x40490FDBu);
            run(1, 1);
            GA2T_CHECK(R32(kObj) == ((mask << 1) | mask) && R32(kObj + kT) == fresh);
        }

        int runW16Small()
        {
            const int before = counters().failures;
            testSmall();
            testMillis();
            testPairs();
            return counters().failures - before;
        }
        int runW16Flags()
        {
            const int before = counters().failures;
            testEigouRecords();
            testGetRecordFlag1();
            testBitArray();
            testReset();
            testItems();
            return counters().failures - before;
        }
        int runW16Cg()
        {
            const int before = counters().failures;
            testFadeTimed();
            testStartOrBits();
            testBitTimer(false);
            if constexpr (kOnDisc_Game_SetBit4OfWord0AndTimer)
                testBitTimer(true);
            return counters().failures - before;
        }
    } // namespace

    int runW16SmallTests() { return runW16Small(); }
    int runW16FlagTests() { return runW16Flags(); }
    int runW16CgTests() { return runW16Cg(); }
    GA2T_REGISTER(runW16SmallTests);
    GA2T_REGISTER(runW16FlagTests);
    GA2T_REGISTER(runW16CgTests);
} // namespace tests
GA2_END_DISC_NS
