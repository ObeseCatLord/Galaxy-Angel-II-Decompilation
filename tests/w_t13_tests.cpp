// Art-free tests of the wave t13 natives (compiled once per disc): word accessors, a keyed pair lookup, empty and tail-call
// functions, the record flag setters, the threshold search, the slot and ring functions, the Cg state step and the
// slot-object scans. Per-disc offsets below are read from the instruction listings of each disc (not from the sources under
// test); expected values are computed here independently.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t13.h"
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
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kGame = 0x00850000u;
        constexpr uint32_t kMgr = 0x00860000u;
        constexpr uint32_t kRec = 0x00870000u;
        constexpr uint32_t kObjs = 0x00880000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }

        // ------------------------------------------------------------------------------------------------ accessors
        void testAccessors()
        {
            installArena();
            // C01539: the word at +0x1f0 (0x1f8 mugen-1 / eigou-2, 0x258 eigou-1)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kW = 0x1F8;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kW = 0x258;
#else
            constexpr uint32_t kW = 0x1F0;
#endif
            for (uint32_t off : {0x1F0u, 0x1F8u, 0x258u})
                W32(kObj + off, 0x1000u + off);
            GA2T_CHECK(Game_GetWord1F0(gptr<void>(kObj)) == 0x1000u + kW);
            W32(kObj + kW, 0x80000001u);
            GA2T_CHECK(Game_GetWord1F0(gptr<void>(kObj)) == 0x80000001u);

            // C01754: global word non-zero
            installArena();
            GA2T_CHECK(Game_IsWord2CCA74Set() == 0u);
            W32(kData_GameWord_2cca74, 5u);
            GA2T_CHECK(Game_IsWord2CCA74Set() == 1u);
            W32(kData_GameWord_2cca74, 0x80000000u);
            GA2T_CHECK(Game_IsWord2CCA74Set() == 1u);
            W32(kData_GameWord_2cca74, 0u);
            W32(kData_GameWord_2cca74 - 8, 7u); // the neighbouring global is not the one tested
            W32(kData_GameWord_2cca74 + 4, 7u);
            GA2T_CHECK(Game_IsWord2CCA74Set() == 0u);

            // C02226 / C02227
            if constexpr (kOnDisc_Game_GetWordByState16C)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kState = 0x14, kPtr = 0x764, kDirect = 0x3F0;
#else
                constexpr uint32_t kState = 0xA, kPtr = 0x684, kDirect = 0x3C0;
#endif
                installArena();
                W32(kRec + 0x6C, 0x11111111u);
                W32(kObj + kPtr, kRec);
                W32(kObj + kDirect, 0x22222222u);
                W32(kObj + 0x16C, kState);
                GA2T_CHECK(Game_GetWordByState16C(gptr<void>(kObj)) == 0x11111111u);
                W32(kObj + 0x16C, kState ^ 1u);
                GA2T_CHECK(Game_GetWordByState16C(gptr<void>(kObj)) == 0x22222222u);
                W32(kObj + 0x16C, 0u);
                GA2T_CHECK(Game_GetWordByState16C(gptr<void>(kObj)) == 0x22222222u);

                W32(kObj + 0x16C, kState);
                Game_SetWordByState16C(gptr<void>(kObj), 0xCAFEF00Du);
                GA2T_CHECK(R32(kRec + 0x6C) == 0xCAFEF00Du && R32(kObj + kDirect) == 0x22222222u);
                W32(kObj + 0x16C, 3u);
                Game_SetWordByState16C(gptr<void>(kObj), 0x0BADBEEFu);
                GA2T_CHECK(R32(kRec + 0x6C) == 0xCAFEF00Du && R32(kObj + kDirect) == 0x0BADBEEFu);
            }

            // C03274 / C03275
            installArena();
            W32(kObj + 0x1C08, 9u);
            W32(kObj + 0x1C0C, 9u);
            Game_ClearWords1C08And1C0C(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x1C08) == 0u && R32(kObj + 0x1C0C) == 0u);
            auto fill = [&] {
                W32(kObj + 0x1C04, 7u);
                W32(kObj + 0x1C08, 9u);
                W32(kObj + 0x1C0C, 9u);
                WF(kObj + 0x1C1C, -1.0f);
                WF(kObj + 0x1C20, -2.0f);
            };
            fill();
            Game_SetRateOrClear1C08(2.5f, gptr<void>(kObj));
            GA2T_CHECK(RF(kObj + 0x1C1C) == 2.5f && RF(kObj + 0x1C20) == 2.5f && R32(kObj + 0x1C04) == 2u);
            GA2T_CHECK(R32(kObj + 0x1C08) == 9u && R32(kObj + 0x1C0C) == 9u);
            for (float t : {0.0f, -0.0f, -3.0f})
            {
                fill();
                Game_SetRateOrClear1C08(t, gptr<void>(kObj));
                GA2T_CHECK(R32(kObj + 0x1C08) == 0u && R32(kObj + 0x1C0C) == 0u);
                GA2T_CHECK(R32(kObj + 0x1C04) == 7u && RF(kObj + 0x1C1C) == -1.0f && RF(kObj + 0x1C20) == -2.0f);
            }
            fill();
            Game_SetRateOrClear1C08(1.0e-30f, gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x1C04) == 2u && R32(kObj + 0x1C08) == 9u);

            // C03235: address for idx 0 and 1, 0 otherwise (unsigned 64-bit)
            GA2T_CHECK(Game_GetPairAddr12C(gptr<void>(kObj), 0).addr == kObj + 0x12Cu);
            GA2T_CHECK(Game_GetPairAddr12C(gptr<void>(kObj), 1).addr == kObj + 0x13Cu);
            GA2T_CHECK(Game_GetPairAddr12C(gptr<void>(kObj), 2).addr == 0u);
            GA2T_CHECK(Game_GetPairAddr12C(gptr<void>(kObj), 0x100000000ull).addr == 0u);
            GA2T_CHECK(Game_GetPairAddr12C(gptr<void>(kObj), ~0ull).addr == 0u);
            GA2T_CHECK(Game_GetPairAddr12C(gptr<void>(kObj), 0x80000000ull).addr == 0u);

            // C06434 / C07276: empty
            if constexpr (kOnDisc_CUnit_vfn_6)
            {
                installArena();
                W32(kObj, 0x1234u);
                CUnit_vfn_6(gptr<void>(kObj));
                GA2T_CHECK(R32(kObj) == 0x1234u);
            }
            if constexpr (kOnDisc_Game_EmptyFn7276)
            {
                W32(kObj, 0x1234u);
                Game_EmptyFn7276();
                GA2T_CHECK(R32(kObj) == 0x1234u);
            }

            // C06384: Common_CurrentRecordWord4 of the object at +4: array at +0x44 [index at +0x50] -> entry -> table at +0x24
            installArena();
            W32(kObj + 4, kRec);
            W32(kRec + 0x44, kRec + 0x200u);
            W32(kRec + 0x50, 2u);
            W32(kRec + 0x200u + 8u, kRec + 0x300u);   // entry for index 2
            W32(kRec + 0x300u, 3u);                    // its table index
            W32(kRec + 0x24, kRec + 0x400u);
            W32(kRec + 0x400u + 12u, kRec + 0x500u);   // record 3
            W32(kRec + 0x504u, 0xABCD1234u);
            GA2T_CHECK(CLODModel_vfn_21(gptr<void>(kObj)) == 0xABCD1234u);
            W32(kRec + 0x400u + 12u, 0u);
            GA2T_CHECK(CLODModel_vfn_21(gptr<void>(kObj)) == 0u);
        }

        // ---------------------------------------------------------------------------------------------- pair lookup
        void testPairLookup()
        {
            installArena();
            const uint32_t v = kRec;
            W32(kObj + 4, v);
            W32(kObj + 8, v + 24u); // three pairs
            W32(v + 0, 5u);   W32(v + 4, 50u);
            W32(v + 8, 0xFFFFFFFFu); W32(v + 12, 0x80000000u);
            W32(v + 16, 7u);  W32(v + 20, 70u);
            W32(v + 24, 9u);  W32(v + 28, 90u); // past the end
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), 5, -1) == 50);
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), -1, 123) == static_cast<int32_t>(0x80000000u));
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), 7, -1) == 70);
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), 9, -77) == -77);
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), 0, 0x7FFFFFFF) == 0x7FFFFFFF);
            // odd byte span: (end - begin) >> 3 truncates (20 bytes -> 2 pairs)
            W32(kObj + 8, v + 20u);
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), 7, -1) == -1);
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), -1, 4) == static_cast<int32_t>(0x80000000u));
            // empty and reversed vectors
            W32(kObj + 8, v);
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), 5, 31) == 31);
            W32(kObj + 8, v - 16u);
            GA2T_CHECK(Game_FindPairValue(gptr<void>(kObj), 5, 32) == 32);
        }

        // ------------------------------------------------------------------------------------ record flag setters
        // Per-disc numbers from the listings: indices below kLow are used as given, 0x33..0x38 map to idx - kBias, the
        // records are three bytes each at self + kBase.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr int32_t kLow = 8, kBias = 0x2B;
        constexpr uint32_t kBase = 0x8554;
#else
        constexpr int32_t kLow = 6, kBias = 0x2D;
        constexpr uint32_t kBase = 0x89E4;
#endif
        using FlagFn = void (*)(gptr<void>, int64_t, int64_t);

        void checkFlagFn(FlagFn fn, uint8_t bit)
        {
            struct Case { int64_t idx; int64_t on; int32_t rec; }; // rec = record written, -99 = none
            const Case cases[] = {
                {0, 1, 0}, {0, 0, 0}, {3, 5, 3}, {kLow - 1, -1, kLow - 1}, {kLow - 1, 0x100000000ll, kLow - 1},
                {kLow - 1, 0x80000000ll, kLow - 1}, {2, 0x100000000ll, 2},
                {kLow, 1, -99}, {0x32, 1, -99}, {0x33, 1, 0x33 - kBias}, {0x35, 0, 0x35 - kBias}, {0x38, 1, 0x38 - kBias},
                {0x38, 0, 0x38 - kBias}, {0x39, 1, -99}, {0x7FFFFFFF, 1, -99},
                {-1, 1, -99}, {-2, 1, -2}, {-2, 0, -2},
                // whole-register cases: negative with a non-all-ones top half is below the limit and not -1, so the low
                // word is the record (-1 here); positive with a top half uses the low word for the 0x33..0x38 test
                {static_cast<int64_t>(0x80000000FFFFFFFFull), 1, -1}, {static_cast<int64_t>(0xFFFFFFFF00000002ull), 1, 2},
                {0x100000033ll, 1, 0x33 - kBias}, {0x100000002ll, 1, -99}, {0xFFFFFFFFll, 1, -99},
            };
            for (const Case &c : cases)
            {
                for (int pass = 0; pass < 2; ++pass)
                {
                    installArena();
                    constexpr uint32_t kSpan = 0x200;
                    // the object sits so that the (possibly negative) record offsets stay inside the arena
                    const uint32_t self = kObj;
                    const uint32_t lo = self + kBase - 0x100u;
                    uint8_t before[kSpan];
                    for (uint32_t i = 0; i < kSpan; ++i)
                        before[i] = static_cast<uint8_t>((i * 37u + 11u + pass * 0xFFu) & 0xFFu);
                    std::memcpy(mem(lo), before, kSpan);
                    fn(gptr<void>(self), c.idx, c.on);
                    uint8_t expect[kSpan];
                    std::memcpy(expect, before, kSpan);
                    if (c.rec != -99)
                    {
                        const uint32_t at = self + kBase + static_cast<uint32_t>(c.rec * 3) - lo;
                        if (c.on != 0)
                            expect[at] = static_cast<uint8_t>(expect[at] | bit);
                        else
                            expect[at] = static_cast<uint8_t>(expect[at] & ~bit);
                    }
                    GA2T_CHECK(std::memcmp(mem(lo), expect, kSpan) == 0);
                }
            }
        }

        void testRecordFlags()
        {
            if constexpr (kOnDisc_Game_SetRecordFlag1)
            {
                checkFlagFn(&Game_SetRecordFlag1, 0x01);
                checkFlagFn(&Game_SetRecordFlag2, 0x02);
                checkFlagFn(&Game_SetRecordFlag4, 0x04);
                checkFlagFn(&Game_SetRecordFlag8, 0x08);
            }
        }

        // ------------------------------------------------------------------------------------- threshold, slot, ring
        void testThreshold()
        {
            installArena();
            const int32_t table[5] = {-10, 5, 5, 100, 0x7FFFFFFF};
            for (int i = 0; i < 5; ++i)
                W32(kData_ThresholdTable5_2decf0 + i * 4, static_cast<uint32_t>(table[i]));
            W32(kData_ThresholdTable5_2decf0 + 20, 0u); // the word after the table is not a sixth threshold
            GA2T_CHECK(Game_FindThresholdIndex5(-11) == 0);
            GA2T_CHECK(Game_FindThresholdIndex5(-10) == 1);
            GA2T_CHECK(Game_FindThresholdIndex5(0) == 1);
            GA2T_CHECK(Game_FindThresholdIndex5(4) == 1);
            GA2T_CHECK(Game_FindThresholdIndex5(5) == 3);
            GA2T_CHECK(Game_FindThresholdIndex5(99) == 3);
            GA2T_CHECK(Game_FindThresholdIndex5(100) == 4);
            GA2T_CHECK(Game_FindThresholdIndex5(0x7FFFFFFE) == 4);
            GA2T_CHECK(Game_FindThresholdIndex5(0x7FFFFFFF) == 5);
            GA2T_CHECK(Game_FindThresholdIndex5(static_cast<int32_t>(0x80000000u)) == 0);
        }

        void testSlotState()
        {
            // slot n: word +0x1c = id, word +0x14 = state (self + n * 0x38)
            auto setup = [&](uint32_t n, uint32_t id, uint32_t state) {
                installArena();
                for (uint32_t s = 0; s < 4; ++s)
                {
                    W32(kObj + s * 0x38 + 0x1C, 0x100u + s);
                    W32(kObj + s * 0x38 + 0x14, 1u);
                }
                W32(kObj + n * 0x38 + 0x1C, id);
                W32(kObj + n * 0x38 + 0x14, state);
            };
            setup(1, 0x101u, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x101u);
            GA2T_CHECK(R32(kObj + 0x38 + 0x14) == 3u);
            GA2T_CHECK(R32(kObj + 0x14) == 1u && R32(kObj + 0x70 + 0x14) == 1u && R32(kObj + 0xA8 + 0x14) == 1u);
            setup(0, 0x100u, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x100u);
            GA2T_CHECK(R32(kObj + 0x14) == 3u);
            setup(2, 0x102u, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x102u);
            GA2T_CHECK(R32(kObj + 0x70 + 0x14) == 3u);
            // state not 2
            for (uint32_t st : {0u, 1u, 3u, 0x80000002u})
            {
                setup(1, 0x101u, st);
                Game_PromoteSlotState2To3(gptr<void>(kObj), 0x101u);
                GA2T_CHECK(R32(kObj + 0x38 + 0x14) == st);
            }
            // id word differs (also in the upper bits)
            setup(1, 0x100001u, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x101u);
            GA2T_CHECK(R32(kObj + 0x38 + 0x14) == 2u);
            setup(1, 0x101u, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x80000101u);
            GA2T_CHECK(R32(kObj + 0x38 + 0x14) == 2u);
            // slot index 3 or more by the low byte: nothing, even when slot 3 matches
            setup(3, 0x103u, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x103u);
            GA2T_CHECK(R32(kObj + 0xA8 + 0x14) == 2u);
            setup(2, 0x1FFu, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x1FFu);
            GA2T_CHECK(R32(kObj + 0x70 + 0x14) == 2u);
            // id 0x102 with the id bytes 0x2 but the high bits set matches only the word itself: slot 2, word 0x102
            setup(2, 0x00000102u, 2u);
            Game_PromoteSlotState2To3(gptr<void>(kObj), 0x00000102u);
            GA2T_CHECK(R32(kObj + 0x70 + 0x14) == 3u);
        }

        void testRing()
        {
            auto pairs = [&](uint32_t i) { return kObj + i * 8u; };
            installArena();
            for (uint32_t i = 0; i < 16; ++i)
            {
                W32(pairs(i), 0x1000u + i);
                W32(pairs(i) + 4, 0x2000u + i);
            }
            W32(kObj + 0x80, 3u);
            // id not present: stored at the position 3, position becomes 4
            Game_PushIdPairRing(gptr<void>(kObj), 0x55, 0x66);
            GA2T_CHECK(R32(pairs(3)) == 0x55u && R32(pairs(3) + 4) == 0x66u && R32(kObj + 0x80) == 4u);
            GA2T_CHECK(R32(pairs(0)) == 0x1000u && R32(pairs(4)) == 0x1004u);
            // id present in pair 0: that id becomes -2 (value kept), then the new pair is written
            Game_PushIdPairRing(gptr<void>(kObj), 0x1000, 0x77);
            GA2T_CHECK(R32(pairs(0)) == 0xFFFFFFFEu && R32(pairs(0) + 4) == 0x2000u);
            GA2T_CHECK(R32(pairs(4)) == 0x1000u && R32(pairs(4) + 4) == 0x77u && R32(kObj + 0x80) == 5u);
            // id present in pair 9 (found by the loop, which starts at 1): marked -2
            Game_PushIdPairRing(gptr<void>(kObj), 0x1009, 0x88);
            GA2T_CHECK(R32(pairs(9)) == 0xFFFFFFFEu && R32(pairs(5)) == 0x1009u && R32(pairs(5) + 4) == 0x88u);
            GA2T_CHECK(R32(kObj + 0x80) == 6u);
            // only the first match is marked: duplicate ids at pairs 7 and 8
            W32(pairs(7), 0x4242u);
            W32(pairs(8), 0x4242u);
            Game_PushIdPairRing(gptr<void>(kObj), 0x4242, 0x99);
            GA2T_CHECK(R32(pairs(7)) == 0xFFFFFFFEu && R32(pairs(8)) == 0x4242u && R32(pairs(6)) == 0x4242u);
            // the id -2 itself, with pair 0 equal: pair 0 stays -2 and the new pair is -2 too
            W32(pairs(0), 0xFFFFFFFEu);
            Game_PushIdPairRing(gptr<void>(kObj), -2, 0x31);
            GA2T_CHECK(R32(pairs(0)) == 0xFFFFFFFEu && R32(pairs(7)) == 0xFFFFFFFEu && R32(pairs(7) + 4) == 0x31u);
            GA2T_CHECK(R32(kObj + 0x80) == 8u);
            // wrap: position 15 -> 0
            W32(kObj + 0x80, 15u);
            Game_PushIdPairRing(gptr<void>(kObj), 0x7777, 0x8888);
            GA2T_CHECK(R32(pairs(15)) == 0x7777u && R32(pairs(15) + 4) == 0x8888u && R32(kObj + 0x80) == 0u);
            // position 0 and the id equal to pair 0's: pair 0 is marked then overwritten with the new pair
            W32(pairs(0), 0x1234u);
            W32(kObj + 0x80, 0u);
            Game_PushIdPairRing(gptr<void>(kObj), 0x1234, 0x4321);
            GA2T_CHECK(R32(pairs(0)) == 0x1234u && R32(pairs(0) + 4) == 0x4321u && R32(kObj + 0x80) == 1u);
        }

        void testStateCode()
        {
            if constexpr (kOnDisc_Game_StateCode2184)
            {
                struct C { uint64_t a; int32_t b; uint32_t r; };
                const C cs[] = {
                    {0, 1, 1}, {5, 1, 1}, {~0ull, 1, 1}, {0, 2, 3}, {9, 2, 3},
                    {0, 0, 0}, {1, 0, 0}, {2, 0, 2}, {3, 0, 2}, {0x100000000ull, 0, 2}, {~0ull, 0, 2},
                    {0, -1, 0}, {1, -1, 0}, {2, -1, 2}, {1, static_cast<int32_t>(0x80000000u), 0}, {2, static_cast<int32_t>(0x80000000u), 2},
                    {0, 3, 0}, {1, 3, 0}, {2, 3, 2}, {0x80000000ull, 7, 2},
                };
                for (const C &c : cs)
                    GA2T_CHECK(Game_StateCode2184(c.a, c.b) == c.r);
            }
        }

        // ------------------------------------------------------------------------------------- game object and Cg
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kTab = 0x178, kOffA = 0x3BC, kOffB = 0x204, kOffDst = 0x340;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTab = 0x178, kOffA = 0x3EC, kOffB = 0x208, kOffDst = 0x360;
#else
        constexpr uint32_t kTab = 0x174, kOffA = 0x364, kOffB = 0x1D0, kOffDst = 0x2FC;
#endif

        void testTableWord()
        {
            auto setup = [&](uint32_t word, uint32_t a, uint32_t b) {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + kTab + 3 * 4, word);
                W32(kRec + kOffA, a);
                W32(kRec + kOffB, b);
                W32(kObj + kOffDst, 0x5A5A5A5Au);
            };
            setup(kRec, 1u, 1u);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 3);
            GA2T_CHECK(R32(kObj + kOffDst) == kRec);
            setup(kRec, 0x80000000u, 0x7FFFFFFFu);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 3);
            GA2T_CHECK(R32(kObj + kOffDst) == kRec);
            setup(0u, 1u, 1u);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 3);
            GA2T_CHECK(R32(kObj + kOffDst) == 0x5A5A5A5Au);
            setup(kRec, 0u, 1u);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 3);
            GA2T_CHECK(R32(kObj + kOffDst) == 0x5A5A5A5Au);
            setup(kRec, 1u, 0u);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 3);
            GA2T_CHECK(R32(kObj + kOffDst) == 0x5A5A5A5Au);
            setup(kRec, 1u, 0xFFFFFFFFu);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 3);
            GA2T_CHECK(R32(kObj + kOffDst) == 0x5A5A5A5Au);
            // another index reads another table word
            setup(kRec, 1u, 1u);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 4);
            GA2T_CHECK(R32(kObj + kOffDst) == 0x5A5A5A5Au);
            // the destination offset only: nothing else of self changes
            setup(kRec, 1u, 1u);
            Game_StoreTableWordIfRecordActive(gptr<void>(kObj), 3);
            GA2T_CHECK(R32(kObj + kOffDst - 4) == 0u && R32(kObj + kOffDst + 4) == 0u);
        }

        // A Cg object with kind 0 in the objects area; i-th object at kObjs + i * 0x100.
        uint32_t cg(uint32_t i, uint32_t flags)
        {
            const uint32_t a = kObjs + i * 0x100u;
            W32(a + 8, 0u);
            W32(a + 0x10, flags);
            W32(a + 0x38, 0x12345678u);
            W32(a + 0x70, 0xAAAAAAAAu);
            W32(a + 0x74, 0x3F800000u);
            return a;
        }

        void testCgState()
        {
            auto setup = [&](int32_t state) {
                installArena();
                W32(kObj + 0x48, kMgr);
                W32(kObj + 0x4C, cg(0, 0x20000000u));
                W32(kObj + 0x50, cg(1, 0x20000011u));
                W32(kObj + 0x70, static_cast<uint32_t>(state));
            };
            for (int32_t st : {-1, -5, static_cast<int32_t>(0x80000000u)})
            {
                setup(st);
                Game_RunCgStateAt70(gptr<void>(kObj));
                GA2T_CHECK(R32(kObj + 0x70) == static_cast<uint32_t>(st));
                GA2T_CHECK(R32(kObjs + 0x10) == 0x20000000u && R32(kObjs + 0x110) == 0x20000011u);
            }
            // state 0: Cg_Start(0.0, mgr, obj0, 2) then Cg_SetVisible(mgr, obj1, 0)
            setup(0);
            Game_RunCgStateAt70(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x70) == 0xFFFFFFFFu);
            GA2T_CHECK(R32(kObjs + 0x10) == 0x20000002u && R32(kObjs + 0x38) == 0xFF345678u && R32(kObjs + 0x70) == 0u && RF(kObjs + 0x74) == 0.0f);
            GA2T_CHECK(R32(kObjs + 0x110) == 0x00000011u);
            // state 1: only the visibility change
            setup(1);
            Game_RunCgStateAt70(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x70) == 0xFFFFFFFFu);
            GA2T_CHECK(R32(kObjs + 0x10) == 0x20000000u && R32(kObjs + 0x38) == 0x12345678u && R32(kObjs + 0x70) == 0xAAAAAAAAu);
            GA2T_CHECK(R32(kObjs + 0x110) == 0x00000011u);
            // other non-negative states: only the state word changes
            for (int32_t st : {2, 3, 0x7FFFFFFF})
            {
                setup(st);
                Game_RunCgStateAt70(gptr<void>(kObj));
                GA2T_CHECK(R32(kObj + 0x70) == 0xFFFFFFFFu);
                GA2T_CHECK(R32(kObjs + 0x10) == 0x20000000u && R32(kObjs + 0x110) == 0x20000011u && R32(kObjs + 0x38) == 0x12345678u);
            }
            // a null start object (state 0) is refused by Cg_Start, the other object is still hidden
            setup(0);
            W32(kObj + 0x4C, 0u);
            Game_RunCgStateAt70(gptr<void>(kObj));
            GA2T_CHECK(R32(kObjs + 0x110) == 0x00000011u && R32(kObj + 0x70) == 0xFFFFFFFFu);
        }

        void testPairStep()
        {
            if constexpr (!kOnDisc_Game_StepCgPairAnim)
                return;
            installArena();
            W32(kData_GamePtr_2cca6c, kGame);
            WF(kObj + 0x84, 0.0f);
            WF(kObj + 0x80, 2.0f);
            WF(kObj + 0x70, 10.0f);
            WF(kObj + 0x74, 20.0f);
            WF(kObj + 0x78, 30.0f);
            WF(kObj + 0x7C, 60.0f);
            W32(kObj + 0x9C, 1u);
            W32(kObj + 0x4C, kMgr);
            WF(kObj + 0x88, 7.0f);
            WF(kObj + 0x8C, 8.0f);
            W32(kObj + 0xA4, 0u);
            W32(kObj + 0x50, kObjs);
            W32(kObj + 0x54, kObjs + 0x100);
            W32(kObjs + 8, 0u);
            W32(kObjs + 0x108, 0u);
            WF(kObj + 0x58, 1.0f);
            WF(kObj + 0x5C, 2.0f);
            WF(kObj + 0x60, 3.0f);
            WF(kObj + 0x64, 4.0f);
            Game_SetCgPairAndStep(gptr<void>(kObj), 100.0f, 200.0f);
            GA2T_CHECK(RF(kObj + 0x88) == 100.0f && RF(kObj + 0x8C) == 200.0f);
            GA2T_CHECK(RF(kObj + 0x84) == 0.0f);                       // delta 0.0: time unchanged
            GA2T_CHECK(RF(kObj + 0x60) == 3.0f && RF(kObj + 0x64) == 4.0f); // delta 0 is not positive: slots untouched
            GA2T_CHECK(RF(kObjs + 0x3c) == 101.0f && RF(kObjs + 0x40) == 202.0f);
            GA2T_CHECK(RF(kObjs + 0x100 + 0x3c) == 103.0f && RF(kObjs + 0x100 + 0x40) == 204.0f);
        }

        // ----------------------------------------------------------------------------------------- slot-object scans
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kPairs = 4, kWordOff = 0x3C, kOtherOff = 0x40;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPairs = 6, kWordOff = 0x40, kOtherOff = 0x3C;
#else
        constexpr uint32_t kPairs = 3, kWordOff = 0x3C, kOtherOff = 0x40;
#endif

        void testBusyScan()
        {
            // 16 slot pointers (8 pairs) from +0x50, each its own object at kObjs + n * 0x100
            auto setup = [&](int busySlot, uint32_t off) {
                installArena();
                for (uint32_t n = 0; n < 16; ++n)
                {
                    W32(kObj + 0x50 + n * 4, kObjs + n * 0x100u);
                }
                if (busySlot >= 0)
                    W32(kObjs + static_cast<uint32_t>(busySlot) * 0x100u + off, 1u);
            };
            setup(-1, 0);
            GA2T_CHECK(Game_NoSlotObjectBusy(gptr<void>(kObj)) == 1u);
            for (uint32_t n = 0; n < kPairs * 2; ++n)
            {
                setup(static_cast<int>(n), kWordOff);
                GA2T_CHECK(Game_NoSlotObjectBusy(gptr<void>(kObj)) == 0u);
                setup(static_cast<int>(n), kOtherOff); // the word of the other disc family does not count
                GA2T_CHECK(Game_NoSlotObjectBusy(gptr<void>(kObj)) == 1u);
            }
            // slots beyond the pairs scanned are not looked at
            setup(static_cast<int>(kPairs * 2), kWordOff);
            GA2T_CHECK(Game_NoSlotObjectBusy(gptr<void>(kObj)) == 1u);
            setup(static_cast<int>(kPairs * 2 + 3), kWordOff);
            GA2T_CHECK(Game_NoSlotObjectBusy(gptr<void>(kObj)) == 1u);
            // null pointers are skipped (the scan goes on), also when the first of a pair is null
            setup(static_cast<int>(kPairs * 2 - 1), kWordOff);
            W32(kObj + 0x50, 0u);
            W32(kObj + 0x54, 0u);
            GA2T_CHECK(Game_NoSlotObjectBusy(gptr<void>(kObj)) == 0u);
            // a non-zero word of any value counts
            setup(1, kWordOff);
            W32(kObjs + 0x100 + kWordOff, 0x80000000u);
            GA2T_CHECK(Game_NoSlotObjectBusy(gptr<void>(kObj)) == 0u);
        }

        void testFloatPair()
        {
            // pair indices (of 8-byte pairs from +0x50) the listing visits, per disc
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            const bool visited[12] = {1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0};
#elif GA2_DISC_IS(EIGOU_1)
            const bool visited[12] = {1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0};
#else
            const bool visited[12] = {1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0};
#endif
            auto setup = [&] {
                installArena();
                for (uint32_t n = 0; n < 24; ++n)
                {
                    const uint32_t o = kObjs + n * 0x40u;
                    W32(kObj + 0x50 + n * 4, o);
                    W32(o + 0x24, 0x11111111u);
                    W32(o + 0x28, 0x22222222u);
                    W32(o + 0x20, 0x33333333u);
                    W32(o + 0x2C, 0x44444444u);
                }
            };
            setup();
            Game_SetSlotObjectFloatPair(gptr<void>(kObj), 1.5f, -2.5f);
            for (uint32_t n = 0; n < 24; ++n)
            {
                const uint32_t o = kObjs + n * 0x40u;
                const bool v = visited[n / 2];
                GA2T_CHECK(R32(o + 0x24) == (v ? 0x3FC00000u : 0x11111111u));
                GA2T_CHECK(R32(o + 0x28) == (v ? 0xC0200000u : 0x22222222u));
                GA2T_CHECK(R32(o + 0x20) == 0x33333333u && R32(o + 0x2C) == 0x44444444u);
            }
            // null slots are skipped, the others are still written
            setup();
            W32(kObj + 0x50, 0u);
            W32(kObj + 0x58, 0u);
            W32(kObj + 0x5C, 0u);
            Game_SetSlotObjectFloatPair(gptr<void>(kObj), 3.0f, 4.0f);
            GA2T_CHECK(R32(kObjs + 0x1 * 0x40 + 0x24) == 0x40400000u && R32(kObjs + 0x1 * 0x40 + 0x28) == 0x40800000u);
            GA2T_CHECK(R32(kObjs + 0x2 * 0x40 + 0x24) == 0x11111111u && R32(kObjs + 0x4 * 0x40 + 0x24) == 0x40400000u);
            GA2T_CHECK(R32(kObj + 0x50) == 0u);
        }

        void testEnemyModelInit()
        {
            if constexpr (!kOnDisc_Game_InitEnemyUnitModelFields)
                return;
            installArena();
            for (uint32_t o = 0; o < 0xD0; o += 4)
                W32(kObj + o, 0xAAAAAAAAu);
            W32(kData_Word_2cd36c, 0x77u);
            W32(kData_Word_2cd36c + 4, 0x88u);
            Game_InitEnemyUnitModelFields(gptr<void>(kObj));
            struct E { uint32_t off, val; };
            const E expect[] = {
                {0x00, kData_VtblCEnemyUnitModel_2d57b8}, {0x08, 0}, {0x0C, 0}, {0x10, 0}, {0x14, 0}, {0x18, 0}, {0x1C, 0},
                {0x20, 0}, {0x24, 0}, {0x28, 0}, {0x2C, 0}, {0x30, 0}, {0x50, 0}, {0x54, 0}, {0x58, 0}, {0x5C, 1}, {0x60, 1},
                {0x64, 0xFFFFFFFFu}, {0x68, 1}, {0x6C, 0}, {0x70, 0}, {0x74, 0}, {0x78, 0}, {0x7C, 0}, {0x80, 0}, {0x84, 0},
                {0xBC, 0x40000000u},
            };
            bool touched[0xD0 / 4] = {};
            for (const E &e : expect)
            {
                GA2T_CHECK(R32(kObj + e.off) == e.val);
                touched[e.off / 4] = true;
            }
            for (uint32_t o = 0; o < 0xD0; o += 4)
                if (!touched[o / 4])
                    GA2T_CHECK(R32(kObj + o) == 0xAAAAAAAAu);
            GA2T_CHECK(R32(kData_Word_2cd36c) == 0u && R32(kData_Word_2cd36c + 4) == 0x88u);
            GA2T_CHECK(RF(kObj + 0xBC) == 2.0f);
        }
    } // namespace

    int runWt13Small()
    {
        installArena();
        const int before = counters().failures;
        testAccessors();
        testPairLookup();
        testThreshold();
        testStateCode();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt13Small);

    int runWt13Flags()
    {
        installArena();
        const int before = counters().failures;
        testRecordFlags();
        testSlotState();
        testRing();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt13Flags);

    int runWt13Obj()
    {
        installArena();
        const int before = counters().failures;
        testTableWord();
        testCgState();
        testPairStep();
        testBusyScan();
        testFloatPair();
        testEnemyModelInit();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt13Obj);
} // namespace tests
GA2_END_DISC_NS
