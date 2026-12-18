// Art-free tests of the wave t101 wrappers (compiled once per disc). Each wrapper is run on synthetic guest memory with its native
// callee, and the expected bytes are worked out from the callee's listing for the chosen state (not by calling anything twice):
//  - the reader loaders (C02052 .. C02110) get a reader whose flags word is 1 (a table, no section open): the section is not found,
//    every key falls back to its default 0 and CloseSection clears the first word and the section word of the reader. The reader
//    is the a1 register; a decoy reader in a0 (upper bits set too) must stay untouched.
//  - the range release (C02322, C02592): the object at self + 0x60 with an empty range and no block to free.
//  - C01195, C01181, C01205: states in which only a few object words are live (see the cases).
#include "w_t40_env.h"

#include "ga2/data_addr_wave_t44.h"
#include "ga2/data_addr_wave_t48.h"
#include "ga2/data_addr_wave_t53.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace t40;

    namespace
    {
        constexpr uint32_t kBase = 0x00c40000u, kSize = 0x00020000u;
        std::vector<uint8_t> snapshot() { return std::vector<uint8_t>(::ga2test::mem(kBase), ::ga2test::mem(kBase) + kSize); }
        void clearRegion() { std::memset(::ga2test::mem(kBase), 0, kSize); }
        // every byte of the region equals `before` except the words listed (each is 4 bytes at addr)
        bool onlyWordsChanged(const std::vector<uint8_t> &before, std::initializer_list<uint32_t> words)
        {
            std::vector<uint8_t> expect = before;
            const auto now = snapshot();
            for (uint32_t w : words)
                std::memcpy(expect.data() + (w - kBase), now.data() + (w - kBase), 4);
            return expect == now;
        }
    } // namespace

    int runWT101Tests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;

        // ---- C02052, C02063, C02079, C02096, C02110: the reader loaders
        {
            const uint32_t kReader = kBase + 0x1000u, kDecoy = kBase + 0x1100u, kTable = kBase + 0x2000u;
            struct Case
            {
                void (*call)(uint64_t, gptr<CIdxRead>);
                uint32_t first, last; // the first and the last global the loader stores
            };
            const Case cases[] = {
                {&CUnitOCTrick_vfn_6, kData_Param_C02012_NUM_ATTENDANT_FLYER, kData_Param_C02012_RETURN_TURN_ROT_Rad},
                {&CUnitOCKungFu_vfn_6, kData_Param_SPATTACK_RANGE_MAX, kData_Param_TIME_TILL_HOME},
                {&CUnitOCHappy_vfn_6, kData_Param_C02066_SPATTACK_START_RANGE_MAX, kData_Param_C02066_SPATTACK_FINISH_LAG},
                {&CUnitOCSharp_vfn_6, kData_Word0_C02081, kData_Word6_C02081},
                {&CUnitOCLucky_vfn_6, kData_Word0_C02098, kData_Word6_C02098},
            };
            for (const Case &c : cases)
                for (const uint64_t junk : {uint64_t(kDecoy), (uint64_t(0xFFFFFFFFu) << 32) | kDecoy, uint64_t(0)})
                {
                    clearRegion();
                    wr(kReader + 0, 0x1234u);
                    wr(kReader + 4, 1u);
                    wr(kReader + 8, 7u);
                    wr(kReader + 12, kTable);
                    wr(kDecoy + 0, 0x5678u);
                    wr(kDecoy + 4, 1u);
                    wr(kDecoy + 8, 9u);
                    wr(kDecoy + 12, kTable);
                    wr(c.first, 0xA5A5A5A5u);
                    wr(c.last, 0xA5A5A5A5u);
                    c.call(junk, gptr<CIdxRead>(kReader));
                    GA2T_CHECK(rd(kReader + 0) == 0u && rd(kReader + 4) == 1u && rd(kReader + 8) == 0u && rd(kReader + 12) == kTable);
                    GA2T_CHECK(rd(kDecoy + 0) == 0x5678u && rd(kDecoy + 4) == 1u && rd(kDecoy + 8) == 9u);
                    GA2T_CHECK(rd(c.first) == 0u && rd(c.last) == 0u);
                }
        }

        // ---- C02322, C02592: the range object at self + 0x60
        {
            const uint32_t self = kBase + 0x4000u;
            for (auto call : {&Game_ReleaseRangeStorageAt60_C02322, &Game_ReleaseRangeStorageAt60_C02592})
            {
                // bit 1 of the flag word set: its masked value (2) comes back and nothing is written
                clearRegion();
                wr(self + 0x1C, 0x55u); // the same word of the owner itself: a callee called with self would use it
                wr(self + 0x60 + 0x1C, 0x0Fu);
                auto snap = snapshot();
                GA2T_CHECK(call(gptr<void>(self)) == 2u);
                GA2T_CHECK(onlyWordsChanged(snap, {}));
                // bit 1 clear, no block (+4 is 0): the flag word becomes flags | 2 and is returned
                clearRegion();
                wr(self + 0x1C, 0x2u);
                wr(self + 0x60 + 0x1C, 0x8u);
                snap = snapshot();
                GA2T_CHECK(call(gptr<void>(self)) == 0xAu);
                GA2T_CHECK(rd(self + 0x60 + 0x1C) == 0xAu && rd(self + 0x1C) == 0x2u);
                GA2T_CHECK(onlyWordsChanged(snap, {self + 0x60 + 0x1C}));
            }
        }

        // ---- C01195: COmakeGalleryPage slot 6 (Game_UpdateSelectionReferences_C01128); only the first slot object is live
        {
#if GA2_FAMILY_IS(C)
            constexpr uint32_t kSelected = 0x114, kRecords = 0x11C, kHeader = 0x28;
#else
            constexpr uint32_t kSelected = 0x100, kRecords = 0x108, kHeader = 8; // + 0x10 * step (0)
#endif
            const uint32_t self = kBase + 0x8000u, slot = kBase + 0x9000u, tbl = kBase + 0xA000u;
            struct Step
            {
                uint32_t flagWord;
                uint32_t selected;
                uint32_t flagsBefore, flagsAfter;
            };
            // the slot object holds bit 30 of its word +0x10 when the page is active and the selection equals its index (0)
            const Step steps[] = {{1u, 0u, 0x77u, 0x40000077u}, {1u, 1u, 0x40000077u, 0x77u}, {0u, 0u, 0x40000077u, 0x77u},
                                  {5u, 0u, 0x40000099u, 0x40000099u}, {0u, 3u, 0x11u, 0x11u}};
            for (const Step &s : steps)
            {
                clearRegion();
                wr(self + 4, 0x2222u);
                wr(self + 8, s.flagWord);
                wr(self + 0x48, slot);
                wr(self + kSelected, s.selected);
                wr(self + kRecords, tbl);
                wr(tbl + kHeader + 8, 1u); // divisor 1, count 0, numerator 0: no records and a percentage of 0
                wr(slot + 0x10, s.flagsBefore);
                const auto snap = snapshot();
                COmakeGalleryPage_vfn_6(gptr<void>(self));
                GA2T_CHECK(rd(slot + 0x10) == s.flagsAfter);
                GA2T_CHECK(onlyWordsChanged(snap, {slot + 0x10}));
            }
        }

#if GA2_DISC_IS(EIGOU_1)
        // ---- C01181: COmakeGalleryTopPage slot 6 (Game_RefreshObjectReferences_C01113, eight objects)
        {
            const uint32_t self = kBase + 0xC000u;
            auto obj = [](uint32_t k) { return kBase + 0xD000u + 0x100u * k; };
            auto val = [](uint32_t k) { return kBase + 0xE000u + 0x100u * k; };
            const uint32_t flagObj = kBase + 0xF000u;
            auto setup = [&](uint32_t gate, uint32_t selector, uint32_t frozenFlag) {
                clearRegion();
                for (uint32_t k = 0; k < 32; ++k)
                    wr(val(k) + 0x18, 5u + k);
                wr(self + 4, 0x4321u);
                wr(self + 8, gate);
                for (uint32_t i = 0; i < 8; ++i)
                {
                    wr(self + 0x18 + 4 * i, obj(i));
                    wr(self + 0x3C + 8 * i, val(i));
                    wr(self + 0x3C + 8 * i + 4, val(i + 10));
                }
                wr(self + 0x38, flagObj);
                wr(flagObj + 0x10, 0x40000011u);
                wr(flagObj + 8, frozenFlag);
                for (uint32_t k = 0; k < 8; ++k)
                    wr(self + 0x7C + 4 * k, k == 2 ? val(25) : 0u);
                wr(self + 0x9C, selector);
            };
            // no selection (-1): every object gets its first value, bit 30 of the flag object is cleared, result 1
            setup(0u, 0xFFFFFFFFu, 0u);
            GA2T_CHECK(COmakeGalleryTopPage_vfn_6(gptr<void>(self)) == 1u);
            for (uint32_t i = 0; i < 8; ++i)
                GA2T_CHECK(rd(obj(i) + 0x28) == val(i) && rd(val(i) + 0x18) == 6u + i);
            GA2T_CHECK(rd(flagObj + 0x10) == 0x11u && rd(flagObj + 0x28) == 0u);
            // gate set, selector 2 with a value: object 2 takes the second value, the flag object bit 30 is set and the flag object
            // takes the value of slot 2 (result 1)
            setup(1u, 2u, 0u);
            GA2T_CHECK(COmakeGalleryTopPage_vfn_6(gptr<void>(self)) == 1u);
            for (uint32_t i = 0; i < 8; ++i)
                GA2T_CHECK(rd(obj(i) + 0x28) == (i == 2 ? val(12) : val(i)));
            GA2T_CHECK(rd(flagObj + 0x10) == 0x40000011u && rd(flagObj + 0x28) == val(25) && rd(val(25) + 0x18) == 31u);
            // the flag object refuses the new reference (its word +8 is set): result 0, bit 30 still set
            setup(1u, 2u, 1u);
            GA2T_CHECK(COmakeGalleryTopPage_vfn_6(gptr<void>(self)) == 0u);
            GA2T_CHECK(rd(flagObj + 0x10) == 0x40000011u && rd(flagObj + 0x28) == 0u && rd(val(25) + 0x18) == 30u);
        }

        // ---- C01205: COmakeSoundTest slot 6 (Game_UpdateCgFadeState_C01134)
        {
            const uint32_t s = 0xc10000u, A = 0xc11000u, B = 0xc11100u, C = 0xc11200u, D = 0xc11300u, desc = 0xc11400u;
            auto setup = [&](uint32_t frame44, uint32_t start4c, uint32_t end48, uint32_t w50, uint32_t flagsA) {
                for (uint32_t o = 0; o < 0x60; o += 4)
                    wr(s + o, 0u);
                wr(s + 4, 0x1234u);
                wr(s + 0x18, A);
                wr(s + 0x1c, B);
                wr(s + 0x3c, C);
                wr(s + 0x40, D);
                wr(s + 0x44, frame44);
                wr(s + 0x4c, start4c);
                wr(s + 0x48, end48);
                wr(s + 0x50, w50);
                wr(desc + 0x14, 0u);
                for (uint32_t obj : {A, B})
                {
                    wr(obj + 8, 4u);
                    wr(obj + 0x28, desc);
                    wr(obj + 0x10, 0u);
                    wr(obj + 0x38, 0x5555u);
                    wr(obj + 0x3c, 0x6666u);
                }
                wr(A + 0x10, flagsA);
                wr(C + 8, 0u);
                wr(D + 8, 0u);
                wr(C + 0x10, 0u);
                wr(D + 0x10, 0u);
            };
            // frame counter -1: a visible A is hidden; B gets the pair (0, 40 * (12 - 2)); C visible (2 > 0), D visible (2 < 20 - 7)
            setup(0xffffffffu, 2u, 12u, 20u, 0x20000007u | 0x100u);
            GA2T_CHECK(COmakeSoundTest_vfn_6(gptr<void>(s)) == 1u);
            GA2T_CHECK(rd(A + 0x10) == 0x100u && rd(A + 0x38) == 0x5555u);
            GA2T_CHECK(bitsf(rd(B + 0x38)) == 0.0f && bitsf(rd(B + 0x3c)) == 400.0f && rd(B + 0x10) == 0x800u);
            GA2T_CHECK(rd(C + 0x10) == 0x20000000u && rd(D + 0x10) == 0x20000000u);
            // hidden A, 3 frames in (10 - 7): pair (0, 120) and started
            setup(10u, 7u, 9u, 30u, 0u);
            GA2T_CHECK(COmakeSoundTest_vfn_6(gptr<void>(s)) == 1u);
            GA2T_CHECK(bitsf(rd(A + 0x38)) == 0.0f && bitsf(rd(A + 0x3c)) == 120.0f && rd(A + 0x10) == 0x20000f01u);
            GA2T_CHECK(bitsf(rd(B + 0x3c)) == 80.0f && rd(C + 0x10) == 0x20000000u && rd(D + 0x10) == 0x20000000u);
        }
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT101Tests);
} // namespace tests
GA2_END_DISC_NS
