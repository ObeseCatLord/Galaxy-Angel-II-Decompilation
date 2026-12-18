// Art-free tests of the wave t68 slot natives (compiled once per disc): the stream seeks C07142, C07145, C07163 (zettai /
// mugen-2) and C02790, C02800 (mugen-1 / eigou-1 / eigou-2), and the selector dispatch C02623 (src/game/w_t68_slots.cpp).
// Expected values are worked out from the instruction listings (dossiers), not from the sources under test; the per-disc numbers
// below are the listings' offsets. Callees run for real: the table word loads of Game_GetTableWord174 / 178 (+0x174 + 4 idx on
// zettai / mugen-2, +0x178 + 4 idx elsewhere), Cg_TestFlagBySelector (selector 1 is bit 0 of the word +0x10 of the object),
// Common_SeekStream (+8 = +4 + table word 0, +0x10 cleared), Game_GetSelectedWord54_C01497 (the word at +0x54 + 4 index),
// Game_FindObjectByWord16C, Game_SetWordMember_C01697 and Game_BeginObjState24 (+0x20 = p1, +0x24 = 1, and the object of the
// chain kData_ObjPtr_2b6640 gets the Game_SetObjState150 state: +0x170 p1, +0x154 p2, +0x178 / +0x17c the float, +0x150 = 2).
#include "ga2gen.h"

#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t68.h"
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
        struct CtxGuard68
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard68()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u, kHolder = 0x00900000u;
        constexpr uint32_t kBase = 0x00700000u; // the word +4 of the stream object: seek targets are kBase + the table word
        constexpr uint32_t kTable0 = 0x1234u;   // the stream's table word 0 (the word at block + 4)
        [[maybe_unused]] constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kRec = 0x00920000u, kRec2 = 0x00921000u;

        // self -> inner -> block: the byte 0 (Common_GetIndexedByte2 / 2B) is at block + 2, the table word 0 at block + 4
        void seedStream(int8_t b0)
        {
            installArena();
            beginCtx();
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

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    namespace
    {
        constexpr uint32_t kTab = 0x174; // Game_GetTableWord174 on these discs
        uint32_t tabAddr(int32_t idx) { return kHolder + kTab + 4u * static_cast<uint32_t>(idx); }

        // The slot A is named by the byte b0 (the holder word +0x544 for a negative byte); it is current (record +0x514 names it)
        // and has the words +0x364 = 1, +0x1d0 = 1, +0x1e4 = 5, +0x1e8 = 5.
        uint32_t slotBase(int8_t b0, uint32_t word544)
        {
            seedStream(b0);
            const int32_t idx = b0 >= 0 ? b0 : static_cast<int32_t>(word544);
            W32(kHolder + 0x544, word544);
            // decoys: the neighbouring table words and word 0 name a slot that never qualifies
            W32(tabAddr(0), kSlotB);
            W32(tabAddr(idx + 1), kSlotB);
            W32(tabAddr(idx - 1), kSlotB);
            W32(tabAddr(idx), kSlotA);
            W32(kSlotA + 0x364, 1u);
            W32(kSlotA + 0x1D0, 1u);
            W32(kSlotA + 0x1E4, 5u);
            W32(kSlotA + 0x1E8, 5u);
            W32(kHolder + 0x514, kRec);
            W32(kRec + 0x28, kSlotA);
            W32(kRec2 + 0x28, kSlotB);
            return kSlotA;
        }
    }

    // ------------------------------------------------------------------------------------------------ C07142
    int runW68SeekIfSlotIsCurrent()
    {
        CtxGuard68 guard;
        const int before = counters().failures;
        auto run = [&]() { return Game_SeekStreamIfSlotIsCurrent_C07142(gptr<void>(kSelf)); };
        for (int8_t b : {int8_t(0), int8_t(2), int8_t(127)})
        {
            slotBase(b, 7u);
            GA2T_CHECK(run() == 0u && seeked());
        }
        // a negative byte takes the holder word +0x544 as the index: no test that it is positive
        for (uint32_t w : {5u, 0u, 0xFFFFFFFEu, 0x7Fu})
        {
            slotBase(-1, w);
            GA2T_CHECK(run() == 0u && seeked());
        }
        slotBase(-128, 3u);
        GA2T_CHECK(run() == 0u && seeked());
        // the holder word is not used for a non-negative byte
        slotBase(2, 0u);
        W32(tabAddr(0), kSlotB);
        GA2T_CHECK(run() == 0u && seeked());
        // no slot
        slotBase(2, 0u);
        W32(tabAddr(2), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        // +0x364 zero, +0x1d0 not positive (zero, -1, the lowest value), the record names another slot
        slotBase(2, 0u);
        W32(kSlotA + 0x364, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        slotBase(2, 0u);
        W32(kSlotA + 0x364, 0x80000000u);
        GA2T_CHECK(run() == 0u && seeked());
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            slotBase(2, 0u);
            W32(kSlotA + 0x1D0, v);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        slotBase(2, 0u);
        W32(kSlotA + 0x1D0, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && seeked());
        slotBase(2, 0u);
        W32(kRec + 0x28, kSlotB);
        GA2T_CHECK(run() == 0u && notSeeked());
        slotBase(2, 0u);
        W32(kHolder + 0x514, kRec2); // another record, which names the decoy slot
        GA2T_CHECK(run() == 0u && notSeeked());
        // the progress words +0x1e4 / +0x1e8 are not looked at
        slotBase(2, 0u);
        W32(kSlotA + 0x1E4, 9u);
        W32(kSlotA + 0x1E8, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68SeekIfSlotIsCurrent);

    // ------------------------------------------------------------------------------------------------ C07145
    int runW68SeekIfSlotProgressReached()
    {
        CtxGuard68 guard;
        const int before = counters().failures;
        auto run = [&]() { return Game_SeekStreamIfSlotProgressReached_C07145(gptr<void>(kSelf)); };
        struct Pair { uint32_t low, high; bool seek; };
        // the word +0x1e8 must not be below the word +0x1e4 (signed)
        const Pair pairs[] = {{5u, 5u, true},          {5u, 6u, true},           {5u, 4u, false},          {0xFFFFFFFFu, 0u, true},
                              {0u, 0xFFFFFFFFu, false}, {0x7FFFFFFFu, 0x80000000u, false}, {0x80000000u, 0x7FFFFFFFu, true},
                              {0u, 0u, true}};
        for (const Pair &p : pairs)
        {
            slotBase(2, 0u);
            W32(kSlotA + 0x1E4, p.low);
            W32(kSlotA + 0x1E8, p.high);
            W32(kRec + 0x28, kSlotB); // the current-slot test of C07142 is not part of this routine
            GA2T_CHECK(run() == 0u && (p.seek ? seeked() : notSeeked()));
        }
        slotBase(0, 0u);
        GA2T_CHECK(run() == 0u && seeked());
        slotBase(-1, 4u);
        GA2T_CHECK(run() == 0u && seeked());
        slotBase(-1, 0xFFFFFFFDu);
        GA2T_CHECK(run() == 0u && seeked());
        slotBase(-1, 4u);
        W32(tabAddr(4), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        slotBase(2, 0u);
        W32(kSlotA + 0x364, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            slotBase(2, 0u);
            W32(kSlotA + 0x1D0, v);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        slotBase(2, 0u);
        W32(kSlotA + 0x1D0, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68SeekIfSlotProgressReached);

    // ------------------------------------------------------------------------------------------------ C07163
    namespace
    {
        constexpr uint32_t kOther = 0x00930000u, kMgr = 0x00940000u, kObjA = 0x00950000u, kObjB = 0x00951000u;
        uint32_t entryAddr(int32_t b) { return kOther + 0x10u + 4u * static_cast<uint32_t>(b); }
    }
    int runW68SeekIfCgFlag1()
    {
        CtxGuard68 guard;
        const int before = counters().failures;
        auto base = [&](int8_t b0, uint32_t flagsA) {
            seedStream(b0);
            W32(kHolder + 0x458, kMgr);
            W32(entryAddr(b0), kObjA);
            W32(kObjA + 0x10, flagsA);
            W32(kObjB + 0x10, 0xFFFFFFFFu);
        };
        auto run = [&]() { return Game_SeekStreamIfCgFlag1OfTableEntry_C07163(gptr<void>(kSelf), gptr<void>(kOther)); };
        base(3, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0x20000001u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0xFFFFFFFEu); // bit 0 clear
        GA2T_CHECK(run() == 0u && notSeeked());
        base(3, 2u); // the selector 2 bit does not count
        GA2T_CHECK(run() == 0u && notSeeked());
        base(3, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(0, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        base(-1, 1u); // other + 0x10 - 4
        GA2T_CHECK(run() == 0u && seeked() && entryAddr(-1) == kOther + 0xCu);
        base(-128, 1u);
        GA2T_CHECK(run() == 0u && seeked() && entryAddr(-128) == kOther + 0x10u - 512u);
        base(127, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        // no entry for the byte: the entries of the neighbours do not count
        base(3, 1u);
        W32(entryAddr(3), 0u);
        W32(entryAddr(2), kObjB);
        W32(entryAddr(4), kObjB);
        W32(kObjB + 0x10, 1u);
        GA2T_CHECK(run() == 0u && notSeeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68SeekIfCgFlag1);
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    namespace
    {
        constexpr uint32_t kTab178 = 0x178; // Game_GetTableWord178 (mugen-1, eigou-2) and Game_GetTableWord174 (eigou-1) read +0x178 + 4 idx
        uint32_t tabAddr(int32_t idx) { return kHolder + kTab178 + 4u * static_cast<uint32_t>(idx); }
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdxWord = 0x5FC, kFlag = 0x3EC, kCount = 0x208, kLast = 0x21C, kMgrWord = 0x500;
#else
        constexpr uint32_t kIdxWord = 0x554, kFlag = 0x3BC, kCount = 0x204, kLast = 0x210, kMgrWord = 0x460;
#endif
        constexpr uint32_t kOther = 0x00930000u, kMgr = 0x00940000u, kObjA = 0x00950000u, kObjB = 0x00951000u;
        uint32_t entryAddr(int32_t b) { return kOther + 0x10u + 4u * static_cast<uint32_t>(b); }
    }

    // ------------------------------------------------------------------------------------------------ C02790
    int runW68SeekIfCgFlag1Mgr()
    {
        CtxGuard68 guard;
        const int before = counters().failures;
        auto base = [&](int8_t b0, uint32_t flagsA) {
            seedStream(b0);
            W32(kHolder + kMgrWord, kMgr);
            W32(kHolder + 0x458, 0x7777u); // the other discs' manager word is not the one used
            W32(entryAddr(b0), kObjA);
            W32(kObjA + 0x10, flagsA);
            W32(kObjB + 0x10, 0xFFFFFFFFu);
        };
        auto run = [&]() { return Game_SeekStreamIfCgFlag1OfTableEntryMgr_C02790(gptr<void>(kSelf), gptr<void>(kOther)); };
        base(3, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0x20000001u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0xFFFFFFFEu);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(3, 2u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(0, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        base(-1, 1u);
        GA2T_CHECK(run() == 0u && seeked() && entryAddr(-1) == kOther + 0xCu);
        base(-128, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        base(127, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 1u);
        W32(entryAddr(3), 0u);
        W32(entryAddr(2), kObjB);
        W32(entryAddr(4), kObjB);
        W32(kObjB + 0x10, 1u);
        GA2T_CHECK(run() == 0u && notSeeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68SeekIfCgFlag1Mgr);

    // ------------------------------------------------------------------------------------------------ C02800
    int runW68SeekIfSlotWordNotPositive()
    {
        CtxGuard68 guard;
        const int before = counters().failures;
        // slot A is the table word b0 (or the holder word kIdxWord = 4 for a negative byte); alive, cap 1, the last word 0
        auto base = [&](int8_t b0) {
            seedStream(b0);
            W32(kHolder + kIdxWord, 4u);
            W32(tabAddr(0), kSlotB); // decoy: the slot of index 0 never qualifies
            W32(kSlotB + kFlag, 1u);
            W32(kSlotB + kCount, 1u);
            W32(kSlotB + kLast, 1u);
            const int32_t idx = b0 >= 0 ? b0 : 4;
            W32(tabAddr(idx), kSlotA);
            W32(kSlotA + kFlag, 1u);
            W32(kSlotA + kCount, 1u);
            W32(kSlotA + kLast, 0u);
        };
        auto run = [&]() { return Game_SeekStreamIfSlotWordNotPositive_C02800(gptr<void>(kSelf)); };
        for (int8_t b : {int8_t(2), int8_t(1), int8_t(127)})
        {
            base(b);
            GA2T_CHECK(run() == 0u && seeked());
        }
        base(0);
        GA2T_CHECK(run() == 0u && seeked());
        // the last word: not positive seeks (0, -1, the lowest), positive does not
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2);
            W32(kSlotA + kLast, v);
            GA2T_CHECK(run() == 0u && seeked());
        }
        for (uint32_t v : {1u, 0x7FFFFFFFu})
        {
            base(2);
            W32(kSlotA + kLast, v);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        // the flag word: non-zero (also the lowest value) is enough
        base(2);
        W32(kSlotA + kFlag, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2);
        W32(kSlotA + kFlag, 0x80000000u);
        GA2T_CHECK(run() == 0u && seeked());
        // the count word must be positive
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2);
            W32(kSlotA + kCount, v);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        base(2);
        W32(kSlotA + kCount, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && seeked());
        // no slot
        base(2);
        W32(tabAddr(2), 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        // a negative byte takes the holder word: a positive index only
        base(-1);
        GA2T_CHECK(run() == 0u && seeked());
        base(-128);
        GA2T_CHECK(run() == 0u && seeked());
        for (uint32_t w : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(-1);
            W32(kHolder + kIdxWord, w);
            W32(tabAddr(0), kSlotA); // index 0 would qualify
            W32(kSlotA + kLast, 0u);
            GA2T_CHECK(run() == 0u && notSeeked());
        }
        base(-1);
        W32(kHolder + kIdxWord, 1u);
        W32(tabAddr(1), kSlotA);
        W32(tabAddr(4), 0u);
        GA2T_CHECK(run() == 0u && seeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68SeekIfSlotWordNotPositive);
#endif

    // ------------------------------------------------------------------------------------------------ C02623
    namespace
    {
        [[maybe_unused]] constexpr uint32_t kObj = 0x00960000u, kFound = 0x00961000u, kState = 0x00962000u, kChain = 0x00963000u, kChainMid = 0x00964000u,
                           kTarget = 0x00965000u, kUnused = 0x00966000u, kGuard = 0x00967000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSelIndex = 0xA4, kStateWord = 0x514, kMemberWord = 0x44C;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSelIndex = 0x194, kStateWord = 0x5C4, kMemberWord = 0x4F4;
#else
        constexpr uint32_t kSelIndex = 0x194, kStateWord = 0x524, kMemberWord = 0x454;
#endif
        constexpr uint32_t kKey = 0x3Au;

        // The object kObj selects the key kKey (index 2, word +0x54 + 8); the holder finds kFound for it. The state chain of
        // Game_BeginObjState24 leads to kTarget (state word +0x150 zero).
        void base623()
        {
            installArena();
            beginCtx();
            W32(kData_Holder_t68, kHolder);
            W32(kObj + kSelIndex, 2u);
            W32(kObj + 0x54 + 8, kKey);
            W32(kObj + 0x54 + 4, 0x11u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // the table of 0x50 words at +0x174: the first object whose word +0x16c equals the key (nulls skipped)
            W32(kHolder + 0x174 + 4 * 5, kUnused);
            W32(kUnused + 0x16C, kKey + 1u);
            W32(kHolder + 0x174 + 4 * 9, kFound);
            W32(kFound + 0x16C, kKey);
#else
            W32(kHolder + 0x178 + 4 * kKey, kFound);
#endif
            W32(kHolder + kStateWord, kState);
            W32(kHolder + kMemberWord, 0xABCDu);
            W32(kData_ObjPtr_2b6640, kChain);
            W32(kChain + 0xC, kChainMid);
            W32(kChainMid, kTarget);
            W32(kTarget + 0x150, 0u);
            W32(kState + 0x20, 0x99u);
            W32(kState + 0x24, 0x98u);
        }
        std::vector<uint8_t> snap68(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        bool started(uint32_t found)
        {
            return R32(kHolder + kMemberWord) == 0u && R32(kState + 0x20) == found && R32(kState + 0x24) == 1u &&
                   R32(kTarget + 0x170) == found && R32(kTarget + 0x154) == 0u && R32(kTarget + 0x17C) == 0x3E4CCCCCu &&
                   R32(kTarget + 0x178) == 0x3E4CCCCCu && R32(kTarget + 0x150) == 2u;
        }
        bool untouched()
        {
            return R32(kHolder + kMemberWord) == 0xABCDu && R32(kState + 0x20) == 0x99u && R32(kState + 0x24) == 0x98u &&
                   R32(kTarget + 0x150) == 0u && R32(kTarget + 0x170) == 0u;
        }
    }

    int runW68StartSelectedObjectState()
    {
        CtxGuard68 guard;
        const int before = counters().failures;
        auto run = [&](uint64_t selector) { return Game_StartSelectedObjectState_C02623(gptr<void>(0x1234u), gptr<void>(kObj), selector); };
        // the selectors 0 and 3 run the body: the state is started, the result is that of Game_BeginObjState24
        for (uint64_t s : {0ull, 3ull})
        {
            base623();
            GA2T_CHECK(run(s) == 1u && started(kFound));
        }
        // the other selectors below 7 return their table index (selector * 4) and touch nothing
        for (uint64_t s : {1ull, 2ull, 4ull, 5ull, 6ull})
        {
            base623();
            const auto holderBefore = snap68(kHolder, 0x1000);
            GA2T_CHECK(run(s) == static_cast<uint32_t>(s * 4u) && untouched() && snap68(kHolder, 0x1000) == holderBefore);
        }
        // 7 and more, also with a nonzero upper word (the whole register is compared): result 0, nothing touched
        for (uint64_t s : {7ull, 8ull, 0xFFFFFFFFull, 0x100000000ull, 0x100000003ull, 0xFFFFFFFFFFFFFFFFull})
        {
            base623();
            GA2T_CHECK(run(s) == 0u && untouched());
        }
        // no object found: result 0, the member is kept
        base623();
        W32(kObj + 0x54 + 8, kKey + 100u);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        W32(kHolder + 0x178 + 4 * (kKey + 100u), 0u);
#endif
        GA2T_CHECK(run(0u) == 0u && untouched());
        // the key selected by a negative index is -1
        base623();
        W32(kObj + kSelIndex, 0xFFFFFFFFu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        W32(kFound + 0x16C, 0xFFFFFFFFu);
#else
        W32(kHolder + 0x178 - 4, kFound);
#endif
        GA2T_CHECK(run(3u) == 1u && started(kFound));
        // the state object is the holder word kStateWord (read after the member store): another object there is the one written
        base623();
        W32(kHolder + kStateWord, kGuard);
        GA2T_CHECK(run(0u) == 1u && R32(kGuard + 0x20) == kFound && R32(kGuard + 0x24) == 1u && R32(kState + 0x20) == 0x99u);
        // an object that is busy (state 2): Game_SetObjState150 leaves the target (p3 is 0), the state object is still written
        base623();
        W32(kTarget + 0x150, 2u);
        GA2T_CHECK(run(0u) == 1u && R32(kTarget + 0x170) == 0u && R32(kTarget + 0x150) == 2u && R32(kState + 0x20) == kFound);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW68StartSelectedObjectState);
} // namespace tests
GA2_END_DISC_NS
