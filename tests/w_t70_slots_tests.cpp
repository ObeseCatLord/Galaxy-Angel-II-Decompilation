// Art-free tests of the wave t70 slot natives (compiled once per disc): C02798, C02791, C02873, C02924 (mugen-1 / eigou-1 /
// eigou-2), C02827 (eigou-1) and C07146 (zettai / mugen-2) (src/game/w_t70_slots.cpp). Expected values are worked out from the
// instruction listings (dossiers), not from the sources under test; the per-disc offsets below are the listings'. Callees run for
// real: the table word loads (+0x174 + 4 idx on zettai / mugen-2, +0x178 + 4 idx elsewhere), Cg_TestFlagBySelector (selector 2 is
// bit 1 of the word +0x10), Cg_Start (mode 2 on a kind 0 object with bit 29 set and bit 1 clear sets bit 1, stores 0.0 at +0x74, 0 at
// +0x70 and the high byte 0xff of +0x38), Common_SeekStream (+8 = +4 + table word 0, +0x10 cleared), Game_IsWord16COneOrConst and
// Game_StoreGlobalWord_C01969 (eigou-1: stores a0 at 0x2f7604).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t68.h"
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
        struct CtxGuard70
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard70()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }

        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u, kHolder = 0x00900000u;
        constexpr uint32_t kBase = 0x00700000u; // the word +4 of the stream object: seek targets are kBase + the table word
        constexpr uint32_t kTable0 = 0x1234u;   // the stream's table word 0 (the word at block + 4)
        constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u;
        constexpr uint32_t kOther = 0x00930000u, kMgr = 0x00940000u, kObjA = 0x00950000u, kObjB = 0x00951000u;
        constexpr uint32_t kTab = 0x174; // Game_GetTableWord174 on zettai / mugen-2 (+0x178 + 4 idx elsewhere, eigou-1 included)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTabOff = kTab;
#else
        constexpr uint32_t kTabOff = 0x178;
#endif
        uint32_t tabAddr(int32_t idx) { return kHolder + kTabOff + 4u * static_cast<uint32_t>(idx); }
        uint32_t entryAddr(int32_t b) { return kOther + 0x10u + 4u * static_cast<uint32_t>(b); }

        // self -> inner -> block: the byte 0 (Common_GetIndexedByte2 / 2B) is at block + 2, the table word 0 at block + 4
        void seedStream(int8_t b0)
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            W32(kSelf, kInner);
            W32(kInner + 4, kBase);
            W32(kInner + 8, kBlock);
            W32(kInner + 0x10, 0x55u);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W32(kBlock + 4, kTable0);
            W32(kData_Holder_t68, kHolder);
        }
        bool seeked() { return R32(kInner + 8) == kBase + kTable0 && R32(kInner + 0x10) == 0u; }
        bool notSeeked() { return R32(kInner + 8) == kBlock && R32(kInner + 0x10) == 0x55u; }
    }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMode = 0x4F0, kIdxWord = 0x5FC, kFlag = 0x3EC, kMatch = 0x720, kMgrWord = 0x500, kDecoyMgr = 0x460;
        constexpr uint32_t kFrom = 0x224, kTo = 0x228;
#else
        constexpr uint32_t kMode = 0x450, kIdxWord = 0x554, kFlag = 0x3BC, kMatch = 0x648, kMgrWord = 0x460, kDecoyMgr = 0x500;
        constexpr uint32_t kFrom = 0x218, kTo = 0x21C;
#endif
    }

    // ------------------------------------------------------------------------------------------------ C02798
    int runW70SeekIfSlotWordMatchesByte()
    {
        CtxGuard70 guard;
        const int before = counters().failures;
        // the holder word kMode is 2, the holder word kIdxWord is 4 and names slot A, whose flag word is set and whose word kMatch
        // is the sign extended byte
        auto base = [&](int8_t b0) {
            seedStream(b0);
            W32(kHolder + kMode, 2u);
            W32(kHolder + kIdxWord, 4u);
            W32(tabAddr(0), kSlotB); // decoy: index 0 is never used (not positive)
            W32(kSlotB + kFlag, 1u);
            W32(kSlotB + kMatch, static_cast<uint32_t>(static_cast<int32_t>(b0)));
            W32(tabAddr(4), kSlotA);
            W32(kSlotA + kFlag, 1u);
            W32(kSlotA + kMatch, static_cast<uint32_t>(static_cast<int32_t>(b0)));
        };
        auto run = [&]() { return Game_SeekStreamIfSlotWordMatchesByte_C02798(gptr<void>(kSelf)); };
        for (int8_t b : {int8_t(3), int8_t(0), int8_t(127), int8_t(-1), int8_t(-128)})
        {
            base(b);
            GA2T_CHECK(run() == 0u && seeked());
        }
        // the word is compared as a signed word with the sign extended byte: 0xff is not the byte -1; off by one
        base(-1);
        W32(kSlotA + kMatch, 0xFFu);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(5);
        W32(kSlotA + kMatch, 6u);
        GA2T_CHECK(run() == 0u && notSeeked());
        // the mode word must be 2
        for (uint32_t m : {0u, 1u, 3u, 0x102u, 0xFFFFFFFEu, 0x80000002u})
        {
            base(5);
            W32(kHolder + kMode, m);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        // the index word: not positive means no slot (0, -1, the lowest value); positive reaches the table
        for (uint32_t i : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(5);
            W32(kHolder + kIdxWord, i);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        base(5);
        W32(kHolder + kIdxWord, 1u);
        W32(tabAddr(1), kSlotA);
        W32(tabAddr(4), 0u);
        GA2T_CHECK(run() == 0u && seeked());
        // no slot, flag word zero
        base(5);
        W32(tabAddr(4), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(5);
        W32(kSlotA + kFlag, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(5);
        W32(kSlotA + kFlag, 0x80000000u);
        GA2T_CHECK(run() == 0u && seeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70SeekIfSlotWordMatchesByte);

    // ------------------------------------------------------------------------------------------------ C02791
    int runW70SeekIfCgFlag2Mgr()
    {
        CtxGuard70 guard;
        const int before = counters().failures;
        auto base = [&](int8_t b0, uint32_t flagsA) {
            seedStream(b0);
            W32(kHolder + kMgrWord, kMgr);
            W32(kHolder + kDecoyMgr, 0x7777u);
            W32(kHolder + 0x458, 0x7778u);
            W32(entryAddr(b0), kObjA);
            W32(kObjA + 0x10, flagsA);
            W32(kObjB + 0x10, 0xFFFFFFFFu);
        };
        auto run = [&]() { return Game_SeekStreamIfCgFlag2OfTableEntryMgr_C02791(gptr<void>(kSelf), gptr<void>(kOther)); };
        base(3, 2u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0x20000002u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0xFFFFFFFDu); // bit 1 clear
        GA2T_CHECK(run() == 0u && notSeeked());
        base(3, 1u); // the selector 1 bit does not count
        GA2T_CHECK(run() == 0u && notSeeked());
        base(3, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(0, 2u);
        GA2T_CHECK(run() == 0u && seeked());
        base(-1, 2u); // other + 0x10 - 4
        GA2T_CHECK(run() == 0u && seeked() && entryAddr(-1) == kOther + 0xCu);
        base(-128, 2u);
        GA2T_CHECK(run() == 0u && seeked() && entryAddr(-128) == kOther + 0x10u - 512u);
        base(127, 2u);
        GA2T_CHECK(run() == 0u && seeked());
        // no entry for the byte: the entries of the neighbours do not count
        base(3, 2u);
        W32(entryAddr(3), 0u);
        W32(entryAddr(2), kObjB);
        W32(entryAddr(4), kObjB);
        W32(kObjB + 0x10, 2u);
        GA2T_CHECK(run() == 0u && notSeeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70SeekIfCgFlag2Mgr);

    // ------------------------------------------------------------------------------------------------ C02873
    int runW70StartCgMode2()
    {
        CtxGuard70 guard;
        const int before = counters().failures;
        // the object: kind 0, flags 0x20000001 (bit 29 set, bit 1 clear), word +0x38 = 0x12345678, +0x70 / +0x74 set
        auto base = [&](int8_t b0) {
            seedStream(b0);
            W32(kHolder + kMgrWord, kMgr);
            W32(kHolder + kDecoyMgr, 0x00BAD000u);
            W32(kHolder + 0x458, 0x00BAD000u);
            W32(kObjA + 8, 0u);
            W32(kObjA + 0x10, 0x20000001u);
            W32(kObjA + 0x38, 0x12345678u);
            W32(kObjA + 0x70, 0x77u);
            W32(kObjA + 0x74, 0x78u);
            W32(entryAddr(b0), kObjA);
        };
        auto ended = [&]() { return R32(kObjA + 0x10) == 0x20000002u && R32(kObjA + 0x74) == 0u && R32(kObjA + 0x70) == 0u && R32(kObjA + 0x38) == 0xFF345678u; };
        auto untouched = [&]() { return R32(kObjA + 0x10) == 0x20000001u && R32(kObjA + 0x74) == 0x78u && R32(kObjA + 0x70) == 0x77u && R32(kObjA + 0x38) == 0x12345678u; };
        auto run = [&]() { return Game_StartCgMode2OfTableEntry_C02873(gptr<void>(kSelf), gptr<void>(kOther)); };
        for (int8_t b : {int8_t(3), int8_t(0), int8_t(127), int8_t(-1), int8_t(-128)})
        {
            base(b);
            GA2T_CHECK(run() == 0u && ended());
        }
        // no entry: nothing started (the neighbours' entries do not count)
        base(3);
        W32(entryAddr(3), 0u);
        W32(entryAddr(2), kObjA);
        W32(entryAddr(4), kObjA);
        GA2T_CHECK(run() == 0u && untouched());
        // the mode is 2 (not 1): an object without bit 29 is refused by Cg_Start, one with bit 1 set is refused too
        base(3);
        W32(kObjA + 0x10, 1u);
        GA2T_CHECK(run() == 0u && R32(kObjA + 0x10) == 1u && R32(kObjA + 0x74) == 0x78u);
        base(3);
        W32(kObjA + 0x10, 0x20000003u);
        GA2T_CHECK(run() == 0u && R32(kObjA + 0x10) == 0x20000003u && R32(kObjA + 0x74) == 0x78u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70StartCgMode2);

    // ------------------------------------------------------------------------------------------------ C02924
    int runW70CopySlotWord()
    {
        CtxGuard70 guard;
        const int before = counters().failures;
        auto base = [&](int8_t b0) {
            seedStream(b0);
            W32(kHolder + kIdxWord, 4u);
            W32(tabAddr(0), kSlotB); // decoy
            W32(kSlotB + kFrom, 0xBBBBu);
            W32(kSlotB + kTo, 0xDDDDu);
            const int32_t idx = b0 >= 0 ? b0 : 4;
            W32(tabAddr(idx), kSlotA);
            W32(kSlotA + kFrom, 0x1234u);
            W32(kSlotA + kTo, 0x99u);
            W32(kSlotA + kTo + 4, 0x5A5Au);
            W32(kSlotA + kFrom - 4, 0xA5A5u);
        };
        auto run = [&]() { return Game_CopySlotWord218To21C_C02924(gptr<void>(kSelf)); };
        for (int8_t b : {int8_t(2), int8_t(1), int8_t(127)})
        {
            base(b);
            GA2T_CHECK(run() == 0u && R32(kSlotA + kTo) == 0x1234u && R32(kSlotA + kFrom) == 0x1234u);
            GA2T_CHECK(R32(kSlotA + kTo + 4) == 0x5A5Au && R32(kSlotA + kFrom - 4) == 0xA5A5u);
        }
        // a negative byte takes the holder word as the index
        base(-1);
        GA2T_CHECK(run() == 0u && R32(kSlotA + kTo) == 0x1234u);
        base(-128);
        GA2T_CHECK(run() == 0u && R32(kSlotA + kTo) == 0x1234u);
        // index 0 is a valid table index for a byte 0, but a holder word of 0 or less is no slot
        base(0);
        GA2T_CHECK(run() == 0u && R32(kSlotA + kTo) == 0x1234u);
        for (uint32_t i : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(-1);
            W32(kHolder + kIdxWord, i);
            GA2T_CHECK(run() == 0u && R32(kSlotA + kTo) == 0x99u && R32(kSlotB + kTo) == 0xDDDDu);
        }
        // no slot
        base(2);
        W32(tabAddr(2), 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + kTo) == 0x99u && R32(kSlotB + kTo) == 0xDDDDu);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70CopySlotWord);
#endif

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02827
    int runW70ClearSlotWord230()
    {
        CtxGuard70 guard;
        const int before = counters().failures;
        constexpr uint32_t kGlobal = 0x002f7604u; // Game_StoreGlobalWord_C01969 stores a0 here on eigou-1
        // slot A: word +0x3ec set, +0x208 positive, word +0x230 set, word +0x16c = 1, word +0x170 = 3
        auto base = [&](int8_t b0) {
            seedStream(b0);
            W32(kHolder + 0x5FC, 4u);
            W32(tabAddr(0), kSlotB);
            const int32_t idx = b0 >= 0 ? b0 : 4;
            W32(tabAddr(idx), kSlotA);
            W32(kSlotA + 0x3EC, 1u);
            W32(kSlotA + 0x208, 1u);
            W32(kSlotA + 0x230, 0xABCDu);
            W32(kSlotA + 0x16C, 1u);
            W32(kSlotA + 0x170, 3u);
            W32(kGlobal, 0xFEEDu);
        };
        auto run = [&]() { return Game_ClearSlotWord230_C02827(gptr<void>(kSelf)); };
        for (int8_t b : {int8_t(2), int8_t(0), int8_t(127), int8_t(-1), int8_t(-128)})
        {
            base(b);
            GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0u && R32(kGlobal) == 1u);
        }
        // Game_IsWord16COneOrConst: the word +0x16c is 1 or 0x3d
        base(2);
        W32(kSlotA + 0x16C, 0x3Du);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0u && R32(kGlobal) == 1u);
        for (uint32_t v : {0u, 2u, 0x33u, 0x3Cu, 0x3Eu})
        {
            base(2);
            W32(kSlotA + 0x16C, v);
            GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0u && R32(kGlobal) == 0xFEEDu);
        }
        // the word +0x170 must be 3
        for (uint32_t v : {0u, 2u, 4u, 0x103u})
        {
            base(2);
            W32(kSlotA + 0x170, v);
            GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0u && R32(kGlobal) == 0xFEEDu);
        }
        // the slot's flag words: +0x3ec zero and +0x208 not positive leave the slot alone
        base(2);
        W32(kSlotA + 0x3EC, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0xABCDu && R32(kGlobal) == 0xFEEDu);
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2);
            W32(kSlotA + 0x208, v);
            GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0xABCDu && R32(kGlobal) == 0xFEEDu);
        }
        // no slot: a negative byte with a holder word that is not positive, or an empty table word
        for (uint32_t i : {0u, 0xFFFFFFFFu})
        {
            base(-1);
            W32(kHolder + 0x5FC, i);
            GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0xABCDu && R32(kGlobal) == 0xFEEDu);
        }
        base(2);
        W32(tabAddr(2), 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x230) == 0xABCDu && R32(kGlobal) == 0xFEEDu);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70ClearSlotWord230);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C07146
    int runW70SeekIfSlotWord1DC()
    {
        CtxGuard70 guard;
        const int before = counters().failures;
        // slot A is the table word b0 (or the table word the holder word +0x544 names for a negative byte): +0x364 set, +0x1d0
        // positive, +0x1dc zero
        auto base = [&](int8_t b0, uint32_t word544) {
            seedStream(b0);
            const int32_t idx = b0 >= 0 ? b0 : static_cast<int32_t>(word544);
            W32(kHolder + 0x544, word544);
            W32(tabAddr(0), kSlotB);
            W32(tabAddr(idx + 1), kSlotB);
            W32(tabAddr(idx - 1), kSlotB);
            W32(tabAddr(idx), kSlotA);
            W32(kSlotA + 0x364, 1u);
            W32(kSlotA + 0x1D0, 1u);
            W32(kSlotA + 0x1DC, 0u);
            W32(kSlotB + 0x364, 1u);
            W32(kSlotB + 0x1D0, 1u);
            W32(kSlotB + 0x1DC, 1u);
        };
        auto run = [&]() { return Game_SeekStreamIfSlotWord1DCNotPositive_C07146(gptr<void>(kSelf)); };
        for (int8_t b : {int8_t(2), int8_t(0), int8_t(127)})
        {
            base(b, 7u);
            GA2T_CHECK(run() == 0u && seeked());
        }
        // a negative byte takes the holder word +0x544 as the index: no test that it is positive
        for (uint32_t w : {5u, 0u, 0xFFFFFFFEu, 0x7Fu})
        {
            base(-1, w);
            GA2T_CHECK(run() == 0u && seeked());
        }
        base(-128, 3u);
        GA2T_CHECK(run() == 0u && seeked());
        // the holder word is not used for a non-negative byte
        base(2, 0u);
        GA2T_CHECK(run() == 0u && seeked());
        // no slot
        base(2, 0u);
        W32(tabAddr(2), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(-1, 3u);
        W32(tabAddr(3), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        // +0x364 zero; +0x1d0 not positive; +0x1dc positive
        base(2, 0u);
        W32(kSlotA + 0x364, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, 0u);
        W32(kSlotA + 0x364, 0x80000000u);
        GA2T_CHECK(run() == 0u && seeked());
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2, 0u);
            W32(kSlotA + 0x1D0, v);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        base(2, 0u);
        W32(kSlotA + 0x1D0, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && seeked());
        for (uint32_t v : {1u, 0x7FFFFFFFu})
        {
            base(2, 0u);
            W32(kSlotA + 0x1DC, v);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2, 0u);
            W32(kSlotA + 0x1DC, v);
            GA2T_CHECK(run() == 0u && seeked());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70SeekIfSlotWord1DC);
#endif
}
GA2_END_DISC_NS
