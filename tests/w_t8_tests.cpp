// Art-free tests of the wave t8 natives (compiled once per disc): small accessors and searches, the slot index lists, the
// stream seekers and Cg setters, and the grid hit test. Per-disc offsets and immediates are written from the instruction
// listings of each disc (not copied from the sources under test); expected values are worked out here independently.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_wave_t8.h"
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
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kRec = 0x00810000u;
        constexpr uint32_t kGame = 0x00850000u;
        constexpr uint32_t kMgr = 0x00860000u;
        constexpr uint32_t kCg = 0x00870000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint8_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        // A Cg object the Cg_ functions accept: kind word (+8) 0, flag word (+0x10).
        void makeCg(uint32_t o, uint32_t flags)
        {
            W32(o + 8, 0u);
            W32(o + 0x10, flags);
        }

        // ------------------------------------------------------------------------------------------ small functions
        void testSmall()
        {
            installArena();
            Game_EmptyFn1424();
            Game_EmptyFn1886();

            // C01504 (table at +0x3d0 on every disc that has it)
            if constexpr (kOnDisc_Game_GetIndexIfWord3D0)
            {
                for (uint32_t i = 0; i < 6; ++i)
                    W32(kObj + 0x3D0 + i * 4, (i & 1u) ? 0x20u + i : 0u);
                W32(kObj + 0x3D0 - 4, 0x80000000u);
                for (int32_t i = 0; i < 6; ++i)
                    GA2T_CHECK(Game_GetIndexIfWord3D0(gptr<void>(kObj), i) == ((i & 1) ? i : 0));
                GA2T_CHECK(Game_GetIndexIfWord3D0(gptr<void>(kObj), -1) == -1);
            }
            // C01726
            if constexpr (kOnDisc_Game_GetFloatB84)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kOff = 0xD70;
#else
                constexpr uint32_t kOff = 0xB84;
#endif
                WF(kObj + kOff, 3.5f);
                WF(kObj + 0xB84 + 0xD70 - kOff, -9.0f);
                GA2T_CHECK(bitsOf(Game_GetFloatB84(gptr<void>(kObj))) == bitsOf(3.5f));
                WF(kObj + kOff, -0.25f);
                GA2T_CHECK(bitsOf(Game_GetFloatB84(gptr<void>(kObj))) == bitsOf(-0.25f));
            }
            // C02837, C07347
            if constexpr (kOnDisc_Game_ReturnOne2837)
                GA2T_CHECK(Game_ReturnOne2837() == 1u);
            if constexpr (kOnDisc_Game_ReturnOne7347)
                GA2T_CHECK(Game_ReturnOne7347() == 1u);
            // C01783
            if constexpr (kOnDisc_Game_GetCountOfList40)
            {
                GA2T_CHECK(Game_GetCountOfList40(gptr<void>(kObj)) == 0);
                W32(kObj + 4, kRec);
                W32(kRec + 0x40 + 4, 0x2000u);
                W32(kRec + 0x40 + 8, 0x2000u + 20u);
                GA2T_CHECK(Game_GetCountOfList40(gptr<void>(kObj)) == 5);
                W32(kRec + 0x40 + 8, 0x2000u - 12u);
                GA2T_CHECK(Game_GetCountOfList40(gptr<void>(kObj)) == -3);
                W32(kRec + 0x40 + 4, 0x7ffffff0u);
                W32(kRec + 0x40 + 8, 0x80000010u);
                // end - begin wraps: 0x80000010 - 0x7ffffff0 = 0x20 as an unsigned difference
                GA2T_CHECK(Game_GetCountOfList40(gptr<void>(kObj)) == 8);
                W32(kObj + 4, 0u);
                GA2T_CHECK(Game_GetCountOfList40(gptr<void>(kObj)) == 0);
            }
            // C01932
            if constexpr (kOnDisc_Game_IsWord16CZeroOrLimit)
            {
                installArena();
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kLimit = 0x3C, kOther = 0x32;
#else
                constexpr uint32_t kLimit = 0x32, kOther = 0x3C;
#endif
                W32(kObj + 0x16C, 0u);
                GA2T_CHECK(Game_IsWord16CZeroOrLimit(gptr<void>(kObj)) == 1u);
                W32(kObj + 0x16C, kLimit);
                GA2T_CHECK(Game_IsWord16CZeroOrLimit(gptr<void>(kObj)) == 1u);
                W32(kObj + 0x16C, kOther);
                GA2T_CHECK(Game_IsWord16CZeroOrLimit(gptr<void>(kObj)) == 0u);
                W32(kObj + 0x16C, 1u);
                GA2T_CHECK(Game_IsWord16CZeroOrLimit(gptr<void>(kObj)) == 0u);
                W32(kObj + 0x16C, 0xffffffffu);
                GA2T_CHECK(Game_IsWord16CZeroOrLimit(gptr<void>(kObj)) == 0u);
                W32(kObj + 0x16C, 0x80000000u + kLimit);
                GA2T_CHECK(Game_IsWord16CZeroOrLimit(gptr<void>(kObj)) == 0u);
            }
            // C03232: lui / addiu of each disc's listing
            {
#if GA2_DISC_IS(ZETTAI)
                constexpr uint32_t kAddr = (0x2Eu << 16) + 0x43F0u;
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t kAddr = (0x2Eu << 16) + 0x6090u;
#elif GA2_DISC_IS(MUGEN_1)
                constexpr uint32_t kAddr = (0x30u << 16) + 0x1AC0u;
#elif GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kAddr = (0x30u << 16) + 0x2EF0u;
#else
                constexpr uint32_t kAddr = (0x31u << 16) + 0x130u;
#endif
                GA2T_CHECK(Game_AddressOfData3232().addr == kAddr);
            }
            // C03394
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kV = 7u, kOther = 6u;
#else
                constexpr uint32_t kV = 6u, kOther = 7u;
#endif
                W32(kObj + 0xA4, kV);
                GA2T_CHECK(Game_IsWordA4Final(gptr<void>(kObj)) == 1u);
                W32(kObj + 0xA4, kOther);
                GA2T_CHECK(Game_IsWordA4Final(gptr<void>(kObj)) == 0u);
                W32(kObj + 0xA4, 0u);
                GA2T_CHECK(Game_IsWordA4Final(gptr<void>(kObj)) == 0u);
                W32(kObj + 0xA4, kV | 0x80000000u);
                GA2T_CHECK(Game_IsWordA4Final(gptr<void>(kObj)) == 0u);
            }
            // C03458
            {
                installArena();
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kBase = 0xB0, kCount = 6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kBase = 0x90, kCount = 4;
#else
                constexpr uint32_t kBase = 0x80, kCount = 3;
#endif
                for (uint32_t i = 0; i < kCount + 2; ++i)
                {
                    W32(kObj + kBase + i * 8, 0x100u + i);
                    W32(kObj + kBase + i * 8 + 4, 0x500u); // the second word of an entry is not compared
                }
                for (int32_t i = 0; i < static_cast<int32_t>(kCount); ++i)
                    GA2T_CHECK(Game_FindWordInStride8Table(gptr<void>(kObj), 0x100 + i) == i);
                // the entry after the last is not searched, nor the second words
                GA2T_CHECK(Game_FindWordInStride8Table(gptr<void>(kObj), 0x100 + static_cast<int32_t>(kCount)) == -1);
                GA2T_CHECK(Game_FindWordInStride8Table(gptr<void>(kObj), 0x500) == -1);
                GA2T_CHECK(Game_FindWordInStride8Table(gptr<void>(kObj), 0) == -1);
                // the first of equal entries wins
                W32(kObj + kBase + 8, 0x100u);
                GA2T_CHECK(Game_FindWordInStride8Table(gptr<void>(kObj), 0x100) == 0);
                // the entry before the table is not searched
                W32(kObj + kBase - 8, 0x777u);
                GA2T_CHECK(Game_FindWordInStride8Table(gptr<void>(kObj), 0x777) == -1);
                // signed key
                W32(kObj + kBase + 8, 0xfffffffeu);
                GA2T_CHECK(Game_FindWordInStride8Table(gptr<void>(kObj), -2) == 1);
            }
            // C01691 (eigou-1)
            if constexpr (kOnDisc_Game_FindRecordByWord170)
            {
                installArena();
                constexpr uint32_t kRecs = 0x00880000u;
                for (uint32_t i = 0; i < 102; ++i)
                {
                    W32(kObj + 0x178 + i * 4, (i % 3 == 1) ? 0u : kRecs + i * 0x400u);
                    W32(kRecs + i * 0x400u + 0x170, 1000u + i);
                }
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), 1000) == kRecs);
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), 1002) == kRecs + 2u * 0x400u);
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), 1099) == kRecs + 99u * 0x400u);
                // empty entries are skipped even when the record behind them would match
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), 1001) == 0u);
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), 1004) == 0u);
                // entries 100 and 101 are not searched
                W32(kObj + 0x178 + 100 * 4, kRecs + 100u * 0x400u);
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), 1100) == 0u);
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), 5) == 0u);
                // signed key
                W32(kRecs + 0x170, 0xfffffff0u);
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), -16) == kRecs);
                // the first match wins
                W32(kRecs + 5u * 0x400u + 0x170, 0xfffffff0u);
                GA2T_CHECK(Game_FindRecordByWord170(gptr<void>(kObj), -16) == kRecs);
            }
            // C01538
            {
                installArena();
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kIdx = 0x254, kTab = 0x158;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kIdx = 0x1F4, kTab = 0x128;
#else
                constexpr uint32_t kIdx = 0x1F0, kTab = 0x124;
#endif
                makeCg(kCg, 0x20000000u);
                makeCg(kCg + 0x100, 0x00000001u);
                W32(kObj + 0x48, kMgr);
                W32(kObj + kIdx, 2u);
                // the record of index 2 is empty
                W32(kObj + kTab + 2 * 4, 0u);
                GA2T_CHECK(Game_TestVisibleOfSelectedRecord(gptr<void>(kObj)) == 0u);
                W32(kObj + kTab + 2 * 4, kCg);
                W32(kObj + kTab + 3 * 4, kCg + 0x100);
                GA2T_CHECK(Game_TestVisibleOfSelectedRecord(gptr<void>(kObj)) == 1u);
                W32(kObj + kIdx, 3u);
                GA2T_CHECK(Game_TestVisibleOfSelectedRecord(gptr<void>(kObj)) == 0u);
                W32(kObj + kIdx, 0u);
                GA2T_CHECK(Game_TestVisibleOfSelectedRecord(gptr<void>(kObj)) == 0u);
                W32(kObj + kTab + 0, kCg);
                GA2T_CHECK(Game_TestVisibleOfSelectedRecord(gptr<void>(kObj)) == 1u);
            }
        }

        // ------------------------------------------------------------------------------------------------- lists
        struct ListLayout
        {
            uint32_t base, stride, countOff, checkOff, flagsOff;
        };

        // Records: index 0 empty, 1 (check, k 0), 2 (check 0, k 0), 3 (check, k 1), 4 (check, k 2), 5 (check, k 0); count word 5
        // (indices 0 to 5 are examined). Flags: group 0 has k 0 and k 2, group 1 has k 1, group 2 none. The expected lists are
        // worked out by hand: group 0 [1, 4, 5], group 1 [3], group 2 []. The listing stores the entries from the first byte and the
        // -1 terminator one byte after the byte that follows the last entry (a gap byte stays as it was; an empty list reads -1, -1).
        void runListLayout(const ListLayout &L, void (*fn)(gptr<void>))
        {
            installArena();
            constexpr uint32_t kRecs = 0x00880000u;
            for (uint32_t g = 0; g < 3; ++g)
                for (uint32_t i = 0; i < 0x70; ++i)
                    W8(kObj + L.base + L.stride * g + i, 0x55);
            W32(kObj + L.countOff, 5u);
            const uint32_t k[6] = {0, 0, 0, 1, 2, 0};
            const uint32_t chk[6] = {0, 1, 0, 1, 1, 1};
            for (uint32_t i = 0; i < 6; ++i)
            {
                const uint32_t r = kRecs + i * 0x400u;
                W32(kObj + 0x178 + i * 4, i == 0 ? 0u : r);
                W32(r + L.checkOff, chk[i] * 7u);
                W32(r + 0x174, k[i]);
            }
            W32(kObj + L.flagsOff + 4 * (3 * 0 + 0), 1u);
            W32(kObj + L.flagsOff + 4 * (3 * 0 + 2), 0x80000000u);
            W32(kObj + L.flagsOff + 4 * (3 * 1 + 1), 5u);
            fn(gptr<void>(kObj));
            const uint32_t b0 = kObj + L.base, b1 = b0 + L.stride, b2 = b1 + L.stride;
            GA2T_CHECK(R8(b0) == 1 && R8(b0 + 1) == 4 && R8(b0 + 2) == 5 && R8(b0 + 3) == 0x55 && R8(b0 + 4) == 0xFF && R8(b0 + 5) == 0x55);
            GA2T_CHECK(R8(b1) == 3 && R8(b1 + 1) == 0x55 && R8(b1 + 2) == 0xFF && R8(b1 + 3) == 0x55);
            GA2T_CHECK(R8(b2) == 0xFF && R8(b2 + 1) == 0xFF && R8(b2 + 2) == 0x55);

            // count 0: only entry 0 (empty) is examined
            for (uint32_t g = 0; g < 3; ++g)
                for (uint32_t i = 0; i < 8; ++i)
                    W8(kObj + L.base + L.stride * g + i, 0x55);
            W32(kObj + L.countOff, 0u);
            fn(gptr<void>(kObj));
            GA2T_CHECK(R8(b0) == 0xFF && R8(b0 + 1) == 0xFF && R8(b0 + 2) == 0x55);
            GA2T_CHECK(R8(b2) == 0xFF && R8(b2 + 1) == 0xFF && R8(b2 + 2) == 0x55);
            // count 1: entry 1 is listed in group 0 (k 0 flagged)
            W32(kObj + L.countOff, 1u);
            fn(gptr<void>(kObj));
            GA2T_CHECK(R8(b0) == 1 && R8(b0 + 2) == 0xFF && R8(b1) == 0xFF && R8(b1 + 1) == 0xFF);
            // negative count: no entry is examined
            for (uint32_t g = 0; g < 3; ++g)
                for (uint32_t i = 0; i < 8; ++i)
                    W8(kObj + L.base + L.stride * g + i, 0x55);
            W32(kObj + L.countOff, 0xffffffffu);
            fn(gptr<void>(kObj));
            GA2T_CHECK(R8(b0) == 0xFF && R8(b0 + 1) == 0xFF && R8(b0 + 2) == 0x55 && R8(b1) == 0xFF && R8(b1 + 1) == 0xFF &&
                       R8(b2) == 0xFF && R8(b2 + 1) == 0xFF && R8(b2 + 2) == 0x55);
            // an entry whose record has k = 1 in group 2 is listed once the flag is set; all six entries listed in group 0
            W32(kObj + L.countOff, 5u);
            W32(kObj + L.flagsOff + 4 * (3 * 2 + 1), 2u);
            W32(kObj + L.flagsOff + 4 * (3 * 0 + 1), 2u);
            fn(gptr<void>(kObj));
            GA2T_CHECK(R8(b2) == 3 && R8(b2 + 2) == 0xFF);
            GA2T_CHECK(R8(b0) == 1 && R8(b0 + 1) == 3 && R8(b0 + 2) == 4 && R8(b0 + 3) == 5 && R8(b0 + 4) == 0x55 && R8(b0 + 5) == 0xFF);
        }

        void testLists()
        {
            if constexpr (kOnDisc_Game_BuildSlotIndexLists7D8)
                runListLayout({0x7D8, 0x64, 0x308, 0x3EC, 0x76C}, Game_BuildSlotIndexLists7D8);
            if constexpr (kOnDisc_Game_BuildSlotIndexLists904)
                runListLayout({0x904, 0x64, 0x308, 0x3EC, 0x7B4}, Game_BuildSlotIndexLists904);
            if constexpr (kOnDisc_Game_BuildSlotIndexLists714)
                runListLayout({0x714, 0x50, 0x2B8, 0x3BC, 0x6A8}, Game_BuildSlotIndexLists714);
            if constexpr (kOnDisc_Game_BuildSlotIndexLists804)
                runListLayout({0x804, 0x50, 0x2B8, 0x3BC, 0x6F0}, Game_BuildSlotIndexLists804);

            // C01655
            if constexpr (kOnDisc_Game_CountActiveSlots)
            {
                installArena();
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kFlags = 0x76C, kCheck = 0x3EC, kPos = 0x208, kSlots = 100;
#else
                constexpr uint32_t kFlags = 0x6A8, kCheck = 0x3BC, kPos = 0x204, kSlots = 80;
#endif
                constexpr uint32_t kRecs = 0x00880000u;
                W32(kData_GamePtr_2cca6c, kGame);
                auto setRec = [&](uint32_t idx, uint32_t chk, int32_t pos, uint32_t k)
                {
                    const uint32_t r = kRecs + idx * 0x400u;
                    W32(kGame + 0x178 + idx * 4, r);
                    W32(r + kCheck, chk);
                    W32(r + kPos, static_cast<uint32_t>(pos));
                    W32(r + 0x174, k);
                };
                W32(kObj + kFlags + 0, 1u);          // k 0 flagged
                W32(kObj + kFlags + 8, 0x40000000u); // k 2 flagged
                setRec(0, 1, 1, 0);                  // counts
                // index 1 stays an empty entry
                setRec(2, 0, 5, 0);                  // check word 0
                setRec(3, 1, 0, 0);                  // positive word 0
                setRec(4, 1, -1, 0);                 // positive word negative
                setRec(5, 1, 3, 1);                  // flag of k 1 is zero
                setRec(6, 1, 0x7fffffff, 2);         // counts
                setRec(kSlots - 1, 1, 2, 0);         // the last examined entry counts
                setRec(kSlots, 1, 2, 0);             // one past: not examined
                setRec(kSlots + 1, 1, 2, 0);
                GA2T_CHECK(Game_CountActiveSlots(gptr<void>(kObj)) == 3);
                W32(kObj + kFlags + 4, 9u);
                GA2T_CHECK(Game_CountActiveSlots(gptr<void>(kObj)) == 4);
                W32(kObj + kFlags + 0, 0u);
                GA2T_CHECK(Game_CountActiveSlots(gptr<void>(kObj)) == 2);
                // the record's +0x174 selects the flag word: an out-of-table value reads another word of self
                W32(kRecs + 0x174, 40u);
                W32(kObj + kFlags + 40 * 4, 1u);
                GA2T_CHECK(Game_CountActiveSlots(gptr<void>(kObj)) == 3);
            }
        }

        // ------------------------------------------------------------------------------------------------ seekers
        // A stream the seekers can move: *self = S, word S+4 = 0x00100000 (start), S+8 = T (table), T+4 = first element.
        constexpr uint32_t kS = 0x00890000u, kT = 0x00891000u;

        void makeStream(uint32_t first)
        {
            W32(kObj, kS);
            W32(kS + 4, 0x00100000u);
            W32(kS + 8, kT);
            W32(kS + 0x10, 0x1234u);
            W32(kT + 4, first);
        }
        bool seeked(uint32_t first)
        {
            return R32(kS + 8) == 0x00100000u + first && R32(kS + 0x10) == 0u;
        }
        bool untouched()
        {
            return R32(kS + 8) == kT && R32(kS + 0x10) == 0x1234u;
        }

        void testSeekers()
        {
            installArena();
            W32(kData_GamePtr_2cca6c, kGame);
            struct Case
            {
                uint32_t (*fn)(gptr<void>);
                uint32_t off;
                uint32_t value;
            };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kOff1 = 0x160, kOff7 = 0x618;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kOff1 = 0x164, kOff7 = 0xBB4;
#else
            constexpr uint32_t kOff1 = 0x164, kOff7 = 0xAA8;
#endif
            const Case cases[3] = {{Game_SeekStreamIfStateIs1, kOff1, 1u}, {Game_SeekStreamIfStateIs7, kOff7, 7u},
                                   {Game_SeekStreamIfStateIs5, kOff7, 5u}};
            for (const Case &c : cases)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                makeStream(0x40u);
                W32(kGame + c.off, c.value);
                GA2T_CHECK(c.fn(gptr<void>(kObj)) == 0u);
                GA2T_CHECK(seeked(0x40u));
                // another value: nothing happens, not even for a different one of the three
                for (uint32_t v : {0u, 2u, 4u, 6u, 8u, 0x80000000u + c.value, 0xffffffffu})
                {
                    makeStream(0x40u);
                    W32(kGame + c.off, v);
                    GA2T_CHECK(c.fn(gptr<void>(kObj)) == 0u);
                    GA2T_CHECK(untouched());
                }
                // the three states of the shared word (not for the first function: its word is elsewhere)
                if (c.off == kOff7)
                {
                    for (uint32_t v : {1u, 5u, 7u})
                    {
                        if (v == c.value)
                            continue;
                        makeStream(0x40u);
                        W32(kGame + c.off, v);
                        c.fn(gptr<void>(kObj));
                        GA2T_CHECK(untouched());
                    }
                }
                // a negative first element moves back
                makeStream(0xfffffff0u);
                W32(kGame + c.off, c.value);
                c.fn(gptr<void>(kObj));
                GA2T_CHECK(R32(kS + 8) == 0x00100000u - 0x10u && R32(kS + 0x10) == 0u);
            }

            // C07140 (zettai, mugen-2): the slot byte is the byte at +2 of the stream's table (index 0); the record table of
            // the game object is at +0x174, the fallback slot is its word +0x544.
            if constexpr (kOnDisc_Game_SeekStreamUnlessSlotBusy)
            {
                constexpr uint32_t kRecs = 0x008A0000u;
                auto setup = [&](uint32_t slotByte, uint32_t chk, uint32_t busy, uint32_t fallbackSlot)
                {
                    installArena();
                    W32(kData_GamePtr_2cca6c, kGame);
                    makeStream(0x40u);
                    W8(kT + 2, static_cast<uint8_t>(slotByte));
                    W32(kGame + 0x544, fallbackSlot);
                    for (uint32_t i = 0; i < 6; ++i)
                        W32(kGame + 0x174 + i * 4, kRecs + i * 0x400u);
                    for (uint32_t i = 0; i < 6; ++i)
                    {
                        W32(kRecs + i * 0x400u + 0x364, chk);
                        W32(kRecs + i * 0x400u + 0x1D0, busy);
                    }
                };
                // busy: record set, +0x364 non-zero, +0x1d0 positive: no seek
                setup(2, 1, 1, 0);
                GA2T_CHECK(Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj)) == 0u);
                GA2T_CHECK(untouched());
                setup(2, 0x80000000u, 0x7fffffffu, 0);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(untouched());
                // +0x1d0 zero or negative: seek
                setup(2, 1, 0, 0);
                GA2T_CHECK(Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj)) == 0u);
                GA2T_CHECK(seeked(0x40u));
                setup(2, 1, 0xffffffffu, 0);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(seeked(0x40u));
                // +0x364 zero: seek
                setup(2, 0, 5, 0);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(seeked(0x40u));
                // no record: seek
                setup(2, 1, 5, 0);
                W32(kGame + 0x174 + 2 * 4, 0u);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(seeked(0x40u));
                // a negative slot byte takes the fallback slot of the game object (+0x544): slot 4 is idle, slot 3 busy
                setup(0xFF, 1, 5, 3);
                W32(kRecs + 4 * 0x400u + 0x1D0, 0u);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(untouched());
                W32(kGame + 0x544, 4u);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(seeked(0x40u));
                // slot byte 0x7f is positive, 0x80 negative
                setup(0x80, 1, 5, 3);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(untouched());
                setup(0x80, 1, 0, 3);
                Game_SeekStreamUnlessSlotBusy(gptr<void>(kObj));
                GA2T_CHECK(seeked(0x40u));
            }

            // C07011 (zettai, mugen-2)
            if constexpr (kOnDisc_Game_SetVisibleOfWord60)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kGame + 0x458, kMgr);
                makeCg(kCg, 0x00000040u);
                W32(kObj + 0x60, 0u);
                GA2T_CHECK(Game_SetVisibleOfWord60(gptr<void>(kObj), 1) == 0u);
                GA2T_CHECK(R32(kCg + 0x10) == 0x40u);
                W32(kObj + 0x60, kCg);
                GA2T_CHECK(Game_SetVisibleOfWord60(gptr<void>(kObj), 1) == 1u);
                GA2T_CHECK(R32(kCg + 0x10) == 0x20000040u);
                GA2T_CHECK(Game_SetVisibleOfWord60(gptr<void>(kObj), 0) == 1u);
                GA2T_CHECK(R32(kCg + 0x10) == 0x40u);
                GA2T_CHECK(Game_SetVisibleOfWord60(gptr<void>(kObj), -5) == 1u);
                GA2T_CHECK(R32(kCg + 0x10) == 0x20000040u);
            }
            // C07013 (zettai, mugen-2)
            if constexpr (kOnDisc_Game_SetWordD0OfWord60)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                W32(kObj + 0x60, kRec);
                W32(kRec + 0xD0, 0x77u);
                W32(kGame + 0x448, 0u);
                GA2T_CHECK(Game_SetWordD0OfWord60(gptr<void>(kObj)) == 1u);
                GA2T_CHECK(R32(kRec + 0xD0) == 1u);
                W32(kGame + 0x448, 0x80000000u);
                GA2T_CHECK(Game_SetWordD0OfWord60(gptr<void>(kObj)) == kRec);
                GA2T_CHECK(R32(kRec + 0xD0) == 0u);
                W32(kGame + 0x448, 1u);
                W32(kRec + 0xD0, 5u);
                Game_SetWordD0OfWord60(gptr<void>(kObj));
                GA2T_CHECK(R32(kRec + 0xD0) == 0u);
            }
        }

        // -------------------------------------------------------------------------------------------------- grid
        constexpr uint32_t kGridSelf = 0x00900000u;
        constexpr uint32_t kCols = 0x00901000u;
        constexpr uint32_t kCells = 0x00902000u;   // column x: kCells + x * 0x200
        constexpr uint32_t kHeads = 0x00910000u;   // head of cell (x, y): kHeads + (x * 32 + y) * 0x10
        constexpr uint32_t kNodes = 0x00920000u;
        constexpr uint32_t kPay = 0x00930000u;

        uint32_t headOf(uint32_t x, uint32_t y) { return kHeads + (x * 32u + y) * 0x10u; }

        void setTri(uint32_t pay, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t w0, uint32_t w1, uint32_t w2)
        {
            WF(pay + 0x00, x0); WF(pay + 0x08, y0);
            WF(pay + 0x10, x1); WF(pay + 0x18, y1);
            WF(pay + 0x20, x2); WF(pay + 0x28, y2);
            W32(pay + 0x0C, w0);
            W32(pay + 0x1C, w1);
            W32(pay + 0x2C, w2);
        }

        // Cell (x, y) holds the circular list of the given payloads (node n of the cell: kNodes + (x * 32 + y) * 0x100 + n * 0x20).
        void setList(uint32_t x, uint32_t y, const std::vector<uint32_t> &pays)
        {
            const uint32_t head = headOf(x, y);
            W32(kCells + x * 0x200 + y * 8 + 4, head);
            uint32_t prev = head;
            for (uint32_t n = 0; n < pays.size(); ++n)
            {
                const uint32_t node = kNodes + (x * 32u + y) * 0x100u + n * 0x20u;
                W32(prev, node);
                W32(node + 8, pays[n]);
                prev = node;
            }
            W32(prev, head);
        }

        void buildGrid(int32_t w, int32_t h)
        {
            installArena();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kColOff = 0x14;
#else
            constexpr uint32_t kColOff = 0x1C;
#endif
            W32(kGridSelf + 4, static_cast<uint32_t>(w));
            W32(kGridSelf + 8, static_cast<uint32_t>(h));
            W32(kGridSelf + kColOff, kCols);
            for (uint32_t x = 0; x < 32; ++x)
            {
                W32(kCols + x * 4, kCells + x * 0x200);
                for (uint32_t y = 0; y < 32; ++y)
                    setList(x, y, {});
            }
        }

        void testGrid()
        {
            // The grid is 16 x 24 cells: the cell of a coordinate v is (trunc(v) + size / 2) / 8 toward zero.
            buildGrid(16, 24);
            const uint32_t big = kPay, other = kPay + 0x100, far = kPay + 0x200;
            setTri(big, 0, 0, 100, 0, 0, 100, 0x1234u, 0xAu, 0xBu);
            setTri(other, 0, 0, 100, 0, 0, 100, 0x4321u, 0xAu, 0xBu);
            setTri(far, 200, 200, 300, 200, 200, 300, 0x7777u, 0xAu, 0xBu);
            const gptr<void> self(kGridSelf);
            // point (10, 10): cell (2, 2) since (10 + 8) >> 3 = 2 and (10 + 12) >> 3 = 2
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0u); // the cell is empty
            setList(2, 2, {big});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x1234u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.9f, 10.9f) == 0x1234u);
            // the point is outside the triangle: nothing found
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 11.0f + 90.0f) == 0u); // cell (2, 14) is empty
            setList(2, 2, {far});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0u);
            // the second triangle of the list contains it
            setList(2, 2, {far, other});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x4321u);
            // the first one wins
            setList(2, 2, {big, other});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x1234u);
            setList(2, 2, {far, far, far, other});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x4321u);
            // a value of 0 is returned as such
            setTri(other, 0, 0, 100, 0, 0, 100, 0u, 0xAu, 0xBu);
            setList(2, 2, {other});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0u);
            setTri(other, 0, 0, 100, 0, 0, 100, 0xfffffff0u, 0xAu, 0xBu);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0xfffffff0u);

            // cell boundaries: x = 7.9 truncates to 7 (cell 1), x = 8.0 is cell 2; y = 3.9 -> 3 (cell 1), y = 4 -> cell 2
            setTri(big, 0, 0, 100, 0, 0, 100, 0x11u, 0, 0);
            setTri(other, 0, 0, 100, 0, 0, 100, 0x22u, 0, 0);
            setList(2, 2, {});
            setList(1, 2, {big});
            setList(2, 1, {other});
            setList(1, 1, {far});
            GA2T_CHECK(Game_HitTestGridCell(self, 7.9f, 10.0f) == 0x11u);
            GA2T_CHECK(Game_HitTestGridCell(self, 8.0f, 10.0f) == 0u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 3.9f) == 0x22u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 4.0f) == 0u);
            // negative coordinates: (-9.9 -> -9) + 8 = -1, which divides toward zero to cell 0
            setList(0, 2, {big});
            setList(1, 2, {});
            GA2T_CHECK(Game_HitTestGridCell(self, -9.9f, 10.0f) == 0u); // x is outside the triangle (negative)
            setTri(big, -50, 0, 100, 0, -50, 100, 0x33u, 0, 0);
            GA2T_CHECK(Game_HitTestGridCell(self, -9.9f, 10.0f) == 0x33u);
            GA2T_CHECK(Game_HitTestGridCell(self, -8.0f, 10.0f) == 0x33u);  // -8 + 8 = 0
            GA2T_CHECK(Game_HitTestGridCell(self, -16.0f, 10.0f) == 0u);    // -8 -> -1: outside the grid
            GA2T_CHECK(Game_HitTestGridCell(self, -100.0f, 10.0f) == 0u);
            // the top: x cell 15 is the last of 16, cell 16 is outside: x + 8 = 128 is cell 16
            setTri(big, 0, 0, 1000, 0, 0, 1000, 0x44u, 0, 0);
            setList(15, 2, {big});
            GA2T_CHECK(Game_HitTestGridCell(self, 119.0f, 10.0f) == 0x44u);   // 127 >> 3 = 15
            GA2T_CHECK(Game_HitTestGridCell(self, 120.0f, 10.0f) == 0u);      // 128 >> 3 = 16: outside
            setList(2, 23, {big});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 171.0f) == 0u);      // y: 183 >> 3 = 22: empty cell
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 172.0f) == 0x44u);   // 184 >> 3 = 23: the last row
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 180.0f) == 0u);      // 192 >> 3 = 24: outside

            // a value of 0x8000 is refined by the words +0x1c and +0x2c of the payload
            setList(2, 23, {});
            setList(2, 2, {big});
            setTri(big, 0, 0, 100, 0, 0, 100, 0x8000u, 0u, 0u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x8000u);
            setTri(big, 0, 0, 100, 0, 0, 100, 0x8000u, 0x808080u, 0u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x808080u);
            setTri(big, 0, 0, 100, 0, 0, 100, 0x8000u, 0u, 0x808080u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x808080u);
            setTri(big, 0, 0, 100, 0, 0, 100, 0x8000u, 0x808080u, 0x808080u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x808080u);
            setTri(big, 0, 0, 100, 0, 0, 100, 0x8000u, 0x808081u, 0x80808u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x8000u);
            setTri(big, 0, 0, 100, 0, 0, 100, 0x808080u, 0u, 0u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x808080u);
            setTri(big, 0, 0, 100, 0, 0, 100, 0x8001u, 0x808080u, 0x808080u);
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x8001u);
            // a refined value behind a triangle that misses
            setList(2, 2, {far, big});
            GA2T_CHECK(Game_HitTestGridCell(self, 10.0f, 10.0f) == 0x8001u);
        }
    }

    int runWt8Small()
    {
        installArena();
        const int before = counters().failures;
        testSmall();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt8Small);

    int runWt8Lists()
    {
        installArena();
        const int before = counters().failures;
        testLists();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt8Lists);

    int runWt8Seekers()
    {
        installArena();
        const int before = counters().failures;
        testSeekers();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt8Seekers);

    int runWt8Grid()
    {
        installArena();
        const int before = counters().failures;
        testGrid();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt8Grid);
} // namespace tests
GA2_END_DISC_NS
