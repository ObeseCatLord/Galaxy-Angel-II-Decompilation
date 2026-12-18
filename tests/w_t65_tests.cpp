// Art-free tests of the wave t65 natives (compiled once per disc): the slot family C02792 / C02799 / C02825 and the slot loop
// C06820 (src/game/w_t65_slots.cpp), and the range object pair C01626 / C01627, the list search C03191, the mask setter C03321,
// the record lookup C03906, the quotient setter C03923, the ramp step C04192 and the blend start C02886 (src/game/w_t65_small.cpp).
// Expected values are worked out from the instruction listings (dossiers); the callees run for real, and the per-disc numbers below
// are the listings' offsets, not the sources under test.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t65.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        void clear65(uint32_t from, uint32_t bytes) { std::memset(mem(from), 0, bytes); }
        void put8x(uint32_t a, uint8_t v) { *mem(a) = v; }
        uint32_t bits65(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        // the listings' lui / addiu numbers of the data objects (zettai, mugen-1, mugen-2, eigou-1, eigou-2)
        void checkData65()
        {
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_Vtbl_CHGObjAnime == 0x2D0000u + 0x5BB0u && kData_Heap_t65 == 0x2B0000u + 0x6420u);
            GA2T_CHECK(kData_Str_Repalloc_t65 == 0x2E0000u + 0x4318u && kData_Holder_t65 == 0x2D0000u - 0x3594u);
            GA2T_CHECK(kData_Blend_C02886 == 0x2B0000u + 0x68F4u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_Vtbl_CHGObjAnime == 0x2F0000u + 0x1450u && kData_Heap_t65 == 0x2D0000u + 0x2920u);
            GA2T_CHECK(kData_Str_Repalloc_t65 == 0x300000u - 0x4550u && kData_Holder_t65 == 0x2F0000u - 0x7044u);
            GA2T_CHECK(kData_Blend_C02886 == 0x2D0000u + 0x2DF4u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Vtbl_CHGObjAnime == 0x2D0000u + 0x76F8u && kData_Heap_t65 == 0x2B0000u + 0x7F20u);
            GA2T_CHECK(kData_Str_Repalloc_t65 == 0x2E0000u + 0x5FB8u && kData_Holder_t65 == 0x2D0000u - 0x1A74u);
            GA2T_CHECK(kData_Blend_C02886 == 0x2C0000u - 0x7C0Cu);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_Vtbl_CHGObjAnime == 0x300000u - 0xA20u && kData_Heap_t65 == 0x2E0000u + 0x9A0u);
            GA2T_CHECK(kData_Str_Repalloc_t65 == 0x310000u - 0x6198u && kData_Holder_t65 == 0x2F0000u + 0x7070u);
            GA2T_CHECK(kData_Blend_C02886 == 0x2E0000u + 0xE74u);
#else
            GA2T_CHECK(kData_Vtbl_CHGObjAnime == 0x2F0000u + 0x2510u && kData_Heap_t65 == 0x2D0000u + 0x39A0u);
            GA2T_CHECK(kData_Str_Repalloc_t65 == 0x300000u - 0x3138u && kData_Holder_t65 == 0x2F0000u - 0x5F94u);
            GA2T_CHECK(kData_Blend_C02886 == 0x2D0000u + 0x3E74u);
#endif
        }

        [[maybe_unused]] constexpr uint32_t kS = 0x00800000u, kI = 0x00801000u, kBlk = 0x00802000u, kH = 0x00900000u, kRec = 0x00901000u,
                           kRec2 = 0x00902000u, kSlot = 0x00910000u;
        uint32_t slotAddr(uint32_t i) { return kSlot + 0x1000u * i; }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // the listings' offsets of the slot family (mugen-1 / eigou-2, eigou-1) and the other form's, as decoys
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdxOff = 0x5FC, kIdxOther = 0x554, kRecOff = 0x5C4, kRecOther = 0x524;
        constexpr uint32_t kFlagOff = 0x3EC, kFlagOther = 0x3BC, kCountOff = 0x208, kCountOther = 0x204;
        constexpr uint32_t kLowOff = 0x224, kHighOff = 0x228, kLowOther = 0x218, kHighOther = 0x21C;
#else
        constexpr uint32_t kIdxOff = 0x554, kIdxOther = 0x5FC, kRecOff = 0x524, kRecOther = 0x5C4;
        constexpr uint32_t kFlagOff = 0x3BC, kFlagOther = 0x3EC, kCountOff = 0x204, kCountOther = 0x208;
        constexpr uint32_t kLowOff = 0x218, kHighOff = 0x21C, kLowOther = 0x224, kHighOther = 0x228;
#endif
        constexpr uint32_t kTable = 0x178; // the table word idx is at +0x178 + 4 idx (Game_GetTableWord178; eigou-1's 174 reads +0x178)
        constexpr uint32_t kStream = 0x5000u, kSeekWord = 0x24u;

        // self -> inner -> block: byte +2 is the first indexed byte, word +4 the seek word; the holder word of the global.
        void slotBase(int8_t first)
        {
            clear65(kS, 0x3000);
            clear65(kH, 0x2000);
            clear65(kSlot, 0x8000);
            put32(kData_Holder_t65, kH);
            put32(kS, kI);
            put32(kI + 4, kStream);
            put32(kI + 8, kBlk);
            put32(kI + 0x10, 0x77u);
            put8x(kBlk + 2, static_cast<uint8_t>(first));
            put32(kBlk + 4, kSeekWord);
            // a record of the other form that names nothing
            put32(kH + kRecOther, kRec2);
            put32(kRec2 + 0x28, 0xDEADu);
            put32(kH + kIdxOther, 1u);
        }
        // slot number n of the table, current in the holder record, with the first condition words set
        uint32_t slotReady(uint32_t n)
        {
            const uint32_t a = slotAddr(n);
            put32(kH + kTable + 4u * n, a);
            put32(kH + kRecOff, kRec);
            put32(kRec + 0x28, a);
            put32(a + kFlagOff, 1u);
            put32(a + kCountOff, 1u);
            return a;
        }
        bool sought() { return get32(kI + 8) == kStream + kSeekWord && get32(kI + 0x10) == 0u; }
        bool notSought() { return get32(kI + 8) == kBlk && get32(kI + 0x10) == 0x77u; }

        void run02792(bool seek)
        {
            GA2T_CHECK(Game_SeekStreamIfSlotIsCurrent_C02792(gptr<void>(kS)) == 0u);
            GA2T_CHECK(seek ? sought() : notSought());
        }
        void run02799(bool seek)
        {
            GA2T_CHECK(Game_SeekStreamIfSlotProgressReached_C02799(gptr<void>(kS)) == 0u);
            GA2T_CHECK(seek ? sought() : notSought());
        }
#endif
    }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C02792
    int runW65SeekIfSlotCurrent()
    {
        const int before = counters().failures;
        Env57 env;
        checkData65();
        // first byte 2: slot 2 of the table, current: the stream is sought
        slotBase(2);
        slotReady(2);
        put32(kH + kTable + 0, slotAddr(7)); // a wrong index would find a slot that is not current
        run02792(true);
        // byte 0 is a plain index too
        slotBase(0);
        slotReady(0);
        run02792(true);
        // a negative byte takes the holder word instead (3), -128 as well
        slotBase(-1);
        put32(kH + kIdxOff, 3u);
        slotReady(3);
        run02792(true);
        slotBase(-128);
        put32(kH + kIdxOff, 1u);
        slotReady(1);
        run02792(true);
        // negative byte, holder word not positive: no slot, although slot 0 would qualify
        for (int32_t word : {0, -2, INT32_MIN})
        {
            slotBase(-1);
            put32(kH + kIdxOff, static_cast<uint32_t>(word));
            slotReady(0);
            run02792(false);
        }
        // the table word is zero
        slotBase(4);
        slotReady(4);
        put32(kH + kTable + 16, 0u);
        run02792(false);
        // flag word zero (the other form's offset set), count not positive (0, -1; the other form's offset positive)
        slotBase(2);
        {
            const uint32_t a = slotReady(2);
            put32(a + kFlagOff, 0u);
            put32(a + kFlagOther, 5u);
            run02792(false);
        }
        for (int32_t count : {0, -1})
        {
            slotBase(2);
            const uint32_t a = slotReady(2);
            put32(a + kCountOff, static_cast<uint32_t>(count));
            put32(a + kCountOther, 5u);
            run02792(false);
        }
        // another slot is the current one
        slotBase(2);
        slotReady(2);
        put32(kRec + 0x28, slotAddr(3));
        run02792(false);
        // the record of the other form is not looked at
        slotBase(2);
        slotReady(2);
        put32(kRec + 0x28, slotAddr(3));
        put32(kRec2 + 0x28, slotAddr(2));
        put32(kH + kRecOther, kRec2);
        run02792(false);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65SeekIfSlotCurrent);

    // ------------------------------------------------------------------------------------------------ C02799
    int runW65SeekIfSlotProgress()
    {
        const int before = counters().failures;
        Env57 env;
        auto ready = [&](uint32_t n, int32_t low, int32_t high) {
            const uint32_t a = slotReady(n);
            put32(a + kLowOff, static_cast<uint32_t>(low));
            put32(a + kHighOff, static_cast<uint32_t>(high));
            return a;
        };
        // the low word not above the high word: sought (equal, below, both negative, across zero)
        const int32_t cases[][2] = {{5, 5}, {4, 9}, {-3, -3}, {-9, -3}, {-3, 4}, {INT32_MIN, INT32_MAX}, {0, 0}};
        for (auto &c : cases)
        {
            slotBase(2);
            ready(2, c[0], c[1]);
            run02799(true);
        }
        // the low word above the high word: not sought
        const int32_t noCases[][2] = {{6, 5}, {-3, -4}, {4, -4}, {INT32_MAX, INT32_MIN}};
        for (auto &c : noCases)
        {
            slotBase(2);
            ready(2, c[0], c[1]);
            run02799(false);
        }
        // the words of the other form are not looked at (they would allow / refuse the opposite)
        slotBase(2);
        {
            const uint32_t a = ready(2, 7, 3);
            put32(a + kLowOther, 1u);
            put32(a + kHighOther, 9u);
            run02799(false);
        }
        slotBase(2);
        {
            const uint32_t a = ready(2, 3, 7);
            put32(a + kLowOther, 9u);
            put32(a + kHighOther, 1u);
            run02799(true);
        }
        // the slot lookup, as in C02792: byte 0, negative byte with the holder word, no slot
        slotBase(0);
        ready(0, 1, 1);
        run02799(true);
        slotBase(-1);
        put32(kH + kIdxOff, 4u);
        ready(4, 1, 2);
        run02799(true);
        for (int32_t word : {0, -7})
        {
            slotBase(-5);
            put32(kH + kIdxOff, static_cast<uint32_t>(word));
            ready(0, 1, 2);
            run02799(false);
        }
        slotBase(3);
        ready(3, 1, 2);
        put32(kH + kTable + 12, 0u);
        run02799(false);
        // flag word zero, count not positive
        slotBase(2);
        {
            const uint32_t a = ready(2, 1, 2);
            put32(a + kFlagOff, 0u);
            put32(a + kFlagOther, 1u);
            run02799(false);
        }
        for (int32_t count : {0, -4})
        {
            slotBase(2);
            const uint32_t a = ready(2, 1, 2);
            put32(a + kCountOff, static_cast<uint32_t>(count));
            put32(a + kCountOther, 1u);
            run02799(false);
        }
        // this function does not compare with the holder's current slot
        slotBase(2);
        ready(2, 1, 2);
        put32(kRec + 0x28, slotAddr(6));
        run02799(true);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65SeekIfSlotProgress);
#endif

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02825
    int runW65OrSlotFlags()
    {
        const int before = counters().failures;
        Env57 env;
        checkData65();
        // the first indexed byte is at block +2, the byte read with index 1 at block +3
        auto base = [&](int8_t first, uint8_t bits) {
            clear65(kS, 0x3000);
            clear65(kH, 0x2000);
            clear65(kSlot, 0x8000);
            put32(kData_Holder_t65, kH);
            put32(kS, kI);
            put32(kI + 8, kBlk);
            put8x(kBlk + 2, static_cast<uint8_t>(first));
            put8x(kBlk + 3, bits);
            put32(kH + 0x554, 1u); // the other forms' index word
        };
        auto ready = [&](uint32_t n) {
            const uint32_t a = slotAddr(n);
            put32(kH + 0x178 + 4u * n, a);
            put32(a + 0x3EC, 1u);
            put32(a + 0x208, 1u);
            put32(a + 0x17C, 0x00001234u);
            return a;
        };
        auto run = [&]() { return Game_OrSlotFlagsFromTableByte_C02825(gptr<void>(kS)); };
        // byte 2: slot 2 gains the byte (zero-extended: 0xF0)
        base(2, 0xF0);
        uint32_t a = ready(2);
        GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x000012F4u);
        // byte 0 and 5 are plain indices
        base(0, 0x81);
        a = ready(0);
        GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x000012B5u);
        // a negative byte takes the holder word +0x5f4
        base(-1, 0x0F);
        put32(kH + 0x5F4, 4u);
        a = ready(4);
        GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x0000123Fu);
        base(-100, 0x01);
        put32(kH + 0x5F4, 1u);
        a = ready(1);
        GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x00001235u);
        // negative byte, holder word not positive: nothing happens although slot 0 qualifies
        for (int32_t word : {0, -1})
        {
            base(-1, 0xFF);
            put32(kH + 0x5F4, static_cast<uint32_t>(word));
            a = ready(0);
            GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x00001234u);
        }
        // no slot, flag word zero, count not positive
        base(3, 0xFF);
        a = ready(3);
        put32(kH + 0x178 + 12, 0u);
        GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x00001234u);
        base(3, 0xFF);
        a = ready(3);
        put32(a + 0x3EC, 0u);
        GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x00001234u);
        for (int32_t count : {0, -1})
        {
            base(3, 0xFF);
            a = ready(3);
            put32(a + 0x208, static_cast<uint32_t>(count));
            GA2T_CHECK(run() == 0u && get32(a + 0x17C) == 0x00001234u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65OrSlotFlags);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06820
    int runW65SelectionLinkLoop()
    {
        const int before = counters().failures;
        Env57 env;
        checkData65();
        constexpr uint32_t kSentinel = 0x5A5A5A5Au;
        // slot i is at kSlot + 0x1000 i; table words at holder +0x174 + 4 i; the flag word of C06890 is +0x2f8, its link +0x2fc
        auto base = [&]() {
            clear65(kH, 0x2000);
            clear65(kSlot, 0x8000);
            put32(kData_Holder_t65, kH);
            put32(kH + 0x544, 7u); // the selected entry differs from word +0x168 (0) of every slot: the link is stored
            for (uint32_t i = 0; i <= 6; ++i)
            {
                const uint32_t a = slotAddr(i);
                put32(kH + 0x174 + 4u * i, a);
                put32(a + 0x364, 1u);
                put32(a + 0x338, 0u);
                put32(a + 0x2F8, kSentinel);
                put32(a + 0x2FC, kSentinel);
            }
        };
        auto called = [&](uint32_t i, int32_t flag, uint32_t link) {
            return get32(slotAddr(i) + 0x2F8) == static_cast<uint32_t>(flag) && get32(slotAddr(i) + 0x2FC) == link;
        };
        auto untouched = [&](uint32_t i) { return get32(slotAddr(i) + 0x2F8) == kSentinel && get32(slotAddr(i) + 0x2FC) == kSentinel; };
        // flag 2: slots 1 .. 5 are called, the table words 0 and 6 are not looked at
        base();
        Game_SetSelectionLinkOnSlots_C06820(gptr<void>(0u), 2, 0x1234);
        for (uint32_t i = 1; i <= 5; ++i)
            GA2T_CHECK(called(i, 2, 0x1234u));
        GA2T_CHECK(untouched(0) && untouched(6));
        // zero slot word, zero +0x364, non-zero +0x338 are skipped
        base();
        put32(kH + 0x174 + 4 * 2, 0u);
        put32(slotAddr(3) + 0x364, 0u);
        put32(slotAddr(4) + 0x338, 1u);
        Game_SetSelectionLinkOnSlots_C06820(gptr<void>(0u), 2, 0x77);
        GA2T_CHECK(called(1, 2, 0x77u) && untouched(2) && untouched(3) && untouched(4) && called(5, 2, 0x77u));
        // flag 3: the slot that is the target is skipped; the others get flag 3
        base();
        Game_SetSelectionLinkOnSlots_C06820(gptr<void>(0u), 3, static_cast<int64_t>(slotAddr(2)));
        GA2T_CHECK(called(1, 3, slotAddr(2)) && untouched(2) && called(3, 3, slotAddr(2)) && called(4, 3, slotAddr(2)) &&
                   called(5, 3, slotAddr(2)));
        // the target is a whole register: slot 3's address with a bit above 32 set is not that slot
        base();
        Game_SetSelectionLinkOnSlots_C06820(gptr<void>(0u), 3, static_cast<int64_t>(0x100000000ll + slotAddr(3)));
        GA2T_CHECK(called(3, 3, slotAddr(3)) && called(1, 3, slotAddr(3)));
        // a sign-extended negative register is not a slot either
        base();
        Game_SetSelectionLinkOnSlots_C06820(gptr<void>(0u), 3, -1);
        for (uint32_t i = 1; i <= 5; ++i)
            GA2T_CHECK(called(i, 3, 0xFFFFFFFFu));
        // flag 2 with the target being a slot: still called (only flag 3 skips)
        base();
        Game_SetSelectionLinkOnSlots_C06820(gptr<void>(0u), 2, static_cast<int64_t>(slotAddr(2)));
        GA2T_CHECK(called(2, 2, slotAddr(2)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65SelectionLinkLoop);
#endif

    // ------------------------------------------------------------------------------------------------ C01626 / C01627
    namespace
    {
        constexpr uint32_t kHeap65 = kData_Heap_t65;
        struct RangeResult
        {
            uint64_t result = 0;
            std::vector<uint8_t> heap, object;
        };
        // an object (+4 begin, +8 end, +0x1c flags, +0x20 filler) and a block it owns, in a freshly seeded heap
        struct RangeSetup
        {
            uint32_t self = 0, block = 0;
        };
        RangeSetup rangeBuild(Env57 &env, bool withBlock, int32_t length, uint32_t flagsWord)
        {
            env.reseed();
            RangeSetup r;
            r.self = allocate57(0x40u).addr;
            r.block = withBlock ? allocate57(0x80u).addr : 0u;
            for (uint32_t o = 0; o < 0x40; o += 4)
                put32(r.self + o, 0x5A5A0000u + o);
            put32(r.self + 4, r.block);
            put32(r.self + 8, r.block + static_cast<uint32_t>(length));
            put32(r.self + 0x1C, flagsWord);
            return r;
        }
        RangeResult rangeSnapshot(const RangeSetup &s, uint64_t result)
        {
            RangeResult r;
            r.result = result;
            r.heap = heapImage57();
            r.object = snapshot57(s.self, 0x40);
            return r;
        }
        bool sameRange(const RangeResult &a, const RangeResult &b) { return a.result == b.result && a.heap == b.heap && a.object == b.object; }
    }

    int runW65RangeDestructor()
    {
        const int before = counters().failures;
        Env57 env;
        checkData65();
        struct Case { bool block; int32_t length; uint32_t flags; };
        const Case cases[] = {{true, 0x10, 0}, {true, 0x10, 1}, {true, 0, 0}, {true, 0, 1}, {true, 4, 0xFFFFFFFEu}, {true, 3, 3},
                              {true, -8, 0}, {false, 0, 0}, {false, 0, 1}, {false, 0x20, 0}, {false, 0, 0xFFFFFFFFu}, {true, 0x30, 0x80000001u}};
        for (const Case &c : cases)
        {
            // the function
            RangeSetup s = rangeBuild(env, c.block, c.length, 0x1234u);
            const uint64_t got = CHGObjAnime_vfn_1(gptr<void>(s.self), c.flags);
            const RangeResult actual = rangeSnapshot(s, got);
            // the reference, step by step from the listing: the class table, the range emptied (+8 = begin), the block released with the
            // default heap, C00060(self) when bit 0 of the flags is set; otherwise 0
            RangeSetup e = rangeBuild(env, c.block, c.length, 0x1234u);
            put32(e.self + 0x20, kData_Vtbl_CHGObjAnime);
            put32(e.self + 8, c.block ? e.block : 0u);
            if (c.block)
                (void)C00024(gptr<void>(kHeap65), gptr<void>(e.block), kData_Str_Repalloc_t65, 0x86u);
            uint64_t result = 0;
            if ((c.flags & 1u) != 0u)
                result = C00060(gptr<void>(e.self));
            const RangeResult expected = rangeSnapshot(e, result);
            GA2T_CHECK(s.self == e.self && s.block == e.block);
            GA2T_CHECK(sameRange(actual, expected));
            GA2T_CHECK(get32(s.self + 0x20) == kData_Vtbl_CHGObjAnime || (c.flags & 1u) != 0u);
            if ((c.flags & 1u) == 0u)
                GA2T_CHECK(got == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65RangeDestructor);

    int runW65RangeRelease()
    {
        const int before = counters().failures;
        Env57 env;
        checkData65();
        struct Case { bool block; int32_t length; uint32_t flags; };
        const Case cases[] = {{true, 0x10, 0}, {true, 0x10, 2}, {true, 0x10, 1}, {true, 0, 0}, {true, 3, 0}, {true, 4, 0}, {true, -8, 0},
                              {true, -3, 0}, {false, 0, 0}, {false, 0x20, 0}, {false, 0x20, 2}, {false, 0, 0xFFFFFFFDu}, {true, 8, 0xFFFFFFFFu},
                              {true, 0x40, 0x80000000u}};
        for (const Case &c : cases)
        {
            RangeSetup s = rangeBuild(env, c.block, c.length, c.flags);
            const uint32_t got = Game_ReleaseRangeStorage_C01627(gptr<void>(s.self));
            const RangeResult actual = rangeSnapshot(s, got);
            // the reference: the range is emptied only when length >> 2 (arithmetic) is non-zero; a set bit 1 ends there (result 2);
            // else the block (if any) is released and the word gains bit 1 (result = the new word)
            RangeSetup e = rangeBuild(env, c.block, c.length, c.flags);
            const bool empties = (c.length >> 2) != 0;
            if (empties)
                put32(e.self + 8, c.block ? e.block : 0u);
            uint32_t result;
            if ((c.flags & 2u) != 0u)
                result = 2u;
            else
            {
                if (c.block)
                    (void)C00024(gptr<void>(kHeap65), gptr<void>(e.block), kData_Str_Repalloc_t65, 0x86u);
                result = c.flags | 2u;
                put32(e.self + 0x1C, result);
            }
            const RangeResult expected = rangeSnapshot(e, result);
            GA2T_CHECK(sameRange(actual, expected));
            GA2T_CHECK(static_cast<uint32_t>(got) == result);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65RangeRelease);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C03191
    int runW65FindMatchingEntry()
    {
        const int before = counters().failures;
        Env57 env;
        checkData65();
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRecordOff = 0x5C4, kRecordOther = 0x524;
#else
        constexpr uint32_t kRecordOff = 0x524, kRecordOther = 0x5C4;
#endif
        constexpr uint32_t kWanted = 0x1234u;
        // n = selector at +0x1688; count word at 8 + 4 n + 0x1670; list at 8 + 0x9c n + 0x1400; entry e's word at 8 + 0x20 (0x27 n + e) + 0x70
        auto build = [&](uint32_t n, int32_t count, int32_t base, const std::vector<uint32_t> &entryOfI, int matchAt) {
            clear65(kS, 0x4000);
            clear65(kH, 0x2000);
            put32(kData_Holder_t65, kH);
            put32(kH + kRecordOff, kRec);
            put32(kRec + 0x28, kWanted);
            put32(kH + kRecordOther, kRec2);
            put32(kRec2 + 0x28, 0x9999u);
            put32(kS + 0x1688, n);
            put32(kS + 0x16A4, static_cast<uint32_t>(base));
            put32(kS + 8 + 4 * n + 0x1670, static_cast<uint32_t>(count));
            for (size_t i = 0; i < entryOfI.size(); ++i)
            {
                put32(kS + 8 + 0x9C * n + 0x1400 + 4 * static_cast<uint32_t>(i), entryOfI[i]);
                put32(kS + 8 + 0x20 * (0x27 * n + entryOfI[i]) + 0x70, i == static_cast<size_t>(matchAt) ? kWanted : 0x4000u + static_cast<uint32_t>(i));
            }
        };
        const std::vector<uint32_t> entries{3, 5, 1, 4, 0, 2, 7, 6, 9, 8, 10, 11};
        auto run = [&]() { return Game_FindMatchingEntryIndex_C03191(gptr<void>(kS)); };
        for (uint32_t n : {0u, 2u, 3u})
        {
            // base 3: a match below it gives the base; 3 .. 9 give the index; 10 and up give the base
            const struct { int match; int32_t expect; } rows[] = {{0, 3}, {1, 3}, {2, 3}, {3, 3}, {4, 4}, {6, 6}, {9, 9}, {10, 3}, {11, 3}};
            for (auto &r : rows)
            {
                build(n, 12, 3, entries, r.match);
                GA2T_CHECK(run() == r.expect);
            }
            // no match: the base word; count 0 and negative count likewise (entry 0 would match)
            build(n, 12, 3, entries, -1);
            GA2T_CHECK(run() == 3);
            build(n, 0, 3, entries, 0);
            GA2T_CHECK(run() == 3);
            build(n, -2, 3, entries, 0);
            GA2T_CHECK(run() == 3);
            // the count limits the search: a match at i = 5 is not reached with count 5
            build(n, 5, 0, entries, 5);
            GA2T_CHECK(run() == 0);
            build(n, 6, 0, entries, 5);
            GA2T_CHECK(run() == 5);
        }
        // a negative base: i below base + 7 = 2 gives i; others the base
        build(2, 12, -5, entries, 1);
        GA2T_CHECK(run() == 1);
        build(2, 12, -5, entries, 4);
        GA2T_CHECK(run() == -5);
        build(2, 12, -5, entries, 0);
        GA2T_CHECK(run() == 0);
        // the holder record of the other form is not used
        build(2, 12, 3, entries, 4);
        put32(kH + kRecordOther, kRec);
        put32(kH + kRecordOff, kRec2);
        put32(kRec2 + 0x28, 0x9999u);
        GA2T_CHECK(run() == 3);
        // the holder is read once: only the listed entry words count (entry 4 compared against a different wanted word)
        build(2, 12, 3, entries, 4);
        put32(kRec + 0x28, 0x4005u); // matches entry word of i = 5 (0x4000 + 5)
        GA2T_CHECK(run() == 5);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65FindMatchingEntry);

    // ------------------------------------------------------------------------------------------------ C03321
    int runW65SetFlagAndPickIndex()
    {
        const int before = counters().failures;
        Env57 env;
        auto run = [&](uint32_t mask, uint32_t word0) {
            clear65(kS, 0x200);
            put32(kS, word0);
            put32(kS + 0xAC, 0xDEADBEEFu);
            Game_SetFlagAndPickIndexByMask_C03321(gptr<void>(kS), mask);
        };
        // each mask bit picks its position
        const uint32_t bitsTable[] = {0x80000u, 0x100000u, 0x200000u, 0x400000u, 0x800000u, 0x1000000u};
        for (uint32_t k = 0; k < 6; ++k)
        {
            run(bitsTable[k], 0x1000u);
            GA2T_CHECK(get32(kS) == 0x1008u && get32(kS + 0xAC) == k);
            // other bits (below, above and the 0x200000-wide neighbours) do not change the pick
            run(bitsTable[k] | 0xFE00000Fu | 0x7FFFFu, 0u);
            GA2T_CHECK(get32(kS) == 8u && get32(kS + 0xAC) == k);
        }
        // several bits: the lowest wins
        run(0x1800000u, 0u);
        GA2T_CHECK(get32(kS + 0xAC) == 4u);
        run(0x1180000u, 0u);
        GA2T_CHECK(get32(kS + 0xAC) == 0u);
        run(0x1500000u, 0u);
        GA2T_CHECK(get32(kS + 0xAC) == 1u);
        // no bit of 19 .. 24 set: only bit 3 of the first word changes
        for (uint32_t mask : {0u, 0x2000000u, 0xFE000000u, 0x7FFFFu, 0xFFFFFFFFu & ~0x1F80000u})
        {
            run(mask, 0xA0u);
            GA2T_CHECK(get32(kS) == 0xA8u && get32(kS + 0xAC) == 0xDEADBEEFu);
        }
        run(0u, 8u);
        GA2T_CHECK(get32(kS) == 8u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65SetFlagAndPickIndex);
#endif

    // ------------------------------------------------------------------------------------------------ C03906
    int runW65RecordQuadAndSegment()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t kRecs = 0x00B00000u, kOut = 0x00A80000u;
        auto build = [&](uint32_t recBase, uint32_t byteLength, const int32_t (&words)[4]) {
            clear65(kS, 0x2000);
            clear65(kRecs, 0x1000);
            clear65(kOut, 0x100);
            put32(kS + 0x1614, recBase);
            put32(kS + 0x1618, recBase + byteLength);
            for (uint32_t k = 0; k < 4; ++k)
            {
                put32(kS + 0x1624 + 8 * k, static_cast<uint32_t>(words[k]));
                put32(kS + 0x1628 + 8 * k, 0xAAAAAAAAu); // the other word of each pair is not used
            }
            // record i: +0x10 .. +0x1f is 16 distinguishable bytes
            for (uint32_t i = 0; i < 8; ++i)
                for (uint32_t b = 0; b < 16; ++b)
                    put8x(recBase + 0x60 * i + 0x10 + b, static_cast<uint8_t>(0x10 * (i + 1) + b));
            for (uint32_t o = 0; o < 0x40; o += 4)
                put32(kOut + o, 0xEEEE0000u + o);
        };
        auto quadIs = [&](uint32_t dst, uint32_t record) {
            for (uint32_t b = 0; b < 16; ++b)
                if (*mem(dst + b) != static_cast<uint8_t>(0x10 * (record + 1) + b))
                    return false;
            return true;
        };
        const int32_t words[4] = {2, 4, 4, 9};
        // five records (byte length 0x1e0): index 0 .. 4 are valid; the first word not below the index picks the pair
        const struct { int64_t index; uint32_t record; uint32_t pair; } hits[] = {{0, 0, 0}, {2, 2, 0}, {3, 3, 1}, {4, 4, 1}};
        for (auto &h : hits)
        {
            build(kRecs, 0x1E0, words);
            GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), h.index, gptr<void>(kOut)) == 1u);
            GA2T_CHECK(quadIs(kOut, h.record) && get32(kOut + 0x10) == h.pair && get32(kOut + 0x14) == 0xEEEE0014u);
        }
        // index 5 .. is not a record (count 5), a negative index neither: nothing is written, 0 returned
        for (int64_t index : {int64_t{5}, int64_t{6}, int64_t{0x100000000ll}, int64_t{0x100000002ll}, int64_t{-1}, INT64_MIN, INT64_MAX})
        {
            build(kRecs, 0x1E0, words);
            GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), index, gptr<void>(kOut)) == 0u);
            for (uint32_t o = 0; o < 0x20; o += 4)
                GA2T_CHECK(get32(kOut + o) == 0xEEEE0000u + o);
        }
        // index 4 finds pair 1 (the second word is not below it)
        build(kRecs, 0x1E0, words);
        GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 4, gptr<void>(kOut)) == 1u && get32(kOut + 0x10) == 1u);
        {
            const int32_t low[4] = {-5, -1, 0, 3};
            build(kRecs, 0x1E0, low);
            GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 4, gptr<void>(kOut)) == 0u);
            GA2T_CHECK(quadIs(kOut, 4) && get32(kOut + 0x10) == 0xEEEE0010u);
            // signed words: -5 is below 0, 0 is not below 0
            build(kRecs, 0x1E0, low);
            GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 0, gptr<void>(kOut)) == 1u && get32(kOut + 0x10) == 2u);
            build(kRecs, 0x1E0, low);
            GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 3, gptr<void>(kOut)) == 1u && get32(kOut + 0x10) == 3u);
        }
        // a byte length that is not a multiple of 0x60: the count is the low word of (length >> 5) * 0xaaaaaaab, sign-extended
        // (length 0x20: 0xaaaaaaab, which reads as a huge unsigned count: any index is a record), length 0x40: 0xaaaaaaab * 2 = 1 + ...
        build(kRecs, 0x20, words);
        GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 2, gptr<void>(kOut)) == 1u && quadIs(kOut, 2) &&
                   get32(kOut + 0x10) == 0u);
        // an index with upper bits: below the huge count; the record is taken with the low word, every word is below the index
        build(kRecs, 0x20, words);
        GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 0x100000002ll, gptr<void>(kOut)) == 0u && quadIs(kOut, 2) &&
                   get32(kOut + 0x10) == 0xEEEE0010u);
        build(kRecs, 0x40, words); // (0x40 >> 5) = 2: 2 * 0xaaaaaaab = 0x155555556 -> low word 0x55555556: a count of 1431655766
        GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 7, gptr<void>(kOut)) == 1u && quadIs(kOut, 7));
        // a negative byte length (end below begin): the arithmetic shift keeps the sign (-0x60 >> 5 = -3; -3 * 0xaaaaaaab has the low word
        // 0xffffffff: a count that reads as the largest unsigned value)
        build(kRecs + 0x400, 0u, words);
        put32(kS + 0x1614, kRecs + 0x400);
        put32(kS + 0x1618, kRecs + 0x400 - 0x60);
        GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 0, gptr<void>(kOut)) == 1u);
        // unaligned source and destination: lq / sq use the aligned-down quadwords; the word at +0x10 uses the exact address
        build(kRecs + 4, 0x1E0, words); // record i's quadword is at kRecs + 4 + 0x60 i + 0x10 -> read from kRecs + 0x10 + 0x60 i
        GA2T_CHECK(Game_GetRecordQuadAndSegment_C03906(gptr<void>(kS), 1, gptr<void>(kOut + 4)) == 1u);
        {
            bool ok = true;
            for (uint32_t b = 0; b < 16; ++b)
                ok = ok && *mem(kOut + b) == *mem(kRecs + 0x60 + 0x10 + b);
            GA2T_CHECK(ok);
            GA2T_CHECK(get32(kOut + 0x14) == 0u);          // pair 0 (2 is not below 1): the word +0x10 of the exact address (out + 4)
            GA2T_CHECK(get32(kOut + 0x10) == 0xEEEE0010u); // outside the stored (aligned-down) quadword: untouched
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65RecordQuadAndSegment);

    // ------------------------------------------------------------------------------------------------ C03923
    int runW65SetWordsByQuotient()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t kObj = 0x00B00000u; // objects 0x1000 apart; the word C03697 stores is at +0x318
        auto build = [&](int32_t count, uint32_t shift) {
            clear65(kS, 0x100);
            clear65(kObj, 0x10000);
            put32(kS, static_cast<uint32_t>(count));
            for (uint32_t k = 0; k < 8; ++k)
            {
                put32(kS + 4 + 4 * k, kObj + 0x1000u * k + shift);
                put32(kObj + 0x1000u * k + 0x318, 0xEEEE0000u + k);
            }
        };
        auto word = [&](uint32_t k) { return get32(kObj + 0x1000u * k + 0x318); };
        // 250: quotient 2, remainder 50: object 1 gets 50, the others -1
        build(4, 0);
        Game_SetWordsByQuotient_C03923(gptr<void>(kS), 250);
        GA2T_CHECK(word(0) == 0xFFFFFFFFu && word(1) == 50u && word(2) == 0xFFFFFFFFu && word(3) == 0xFFFFFFFFu && word(4) == 0xEEEE0004u);
        // 100: quotient 1, remainder 0: object 0 gets 0
        build(3, 0);
        Game_SetWordsByQuotient_C03923(gptr<void>(kS), 100);
        GA2T_CHECK(word(0) == 0u && word(1) == 0xFFFFFFFFu && word(2) == 0xFFFFFFFFu && word(3) == 0xEEEE0003u);
        // 350 with five objects: object 2 gets 50; 799: quotient 7: object 6 (beyond count 5) is not reached
        build(5, 0);
        Game_SetWordsByQuotient_C03923(gptr<void>(kS), 350);
        GA2T_CHECK(word(2) == 50u && word(0) == 0xFFFFFFFFu && word(4) == 0xFFFFFFFFu && word(5) == 0xEEEE0005u);
        build(5, 0);
        Game_SetWordsByQuotient_C03923(gptr<void>(kS), 799);
        for (uint32_t k = 0; k < 5; ++k)
            GA2T_CHECK(word(k) == 0xFFFFFFFFu);
        // a quotient of 0 (q - 1 = -1 never equals an index) and negative values (C division truncates toward zero: -250 -> -2 r -50)
        for (int32_t value : {0, 99, 1, -1, -99, -250, -100, INT32_MIN})
        {
            build(3, 0);
            Game_SetWordsByQuotient_C03923(gptr<void>(kS), value);
            const int32_t q = value / 100;
            for (uint32_t k = 0; k < 3; ++k)
            {
                const uint32_t expect = static_cast<int32_t>(k) == q - 1 ? static_cast<uint32_t>(value % 100) : 0xFFFFFFFFu;
                GA2T_CHECK(word(k) == expect);
            }
        }
        // the remainder is the signed one: -100 -> q -1, r 0 (no index equals -2); 1 -> (0, 1)
        // count 0 and negative: nothing is called
        for (int32_t count : {0, -1})
        {
            build(count, 0);
            Game_SetWordsByQuotient_C03923(gptr<void>(kS), 250);
            GA2T_CHECK(word(0) == 0xEEEE0000u && word(1) == 0xEEEE0001u);
        }
        // the count is read again after each call: object 0's word +0x318 is the count itself (self - 0x318 + 0x318)
        build(4, 0);
        put32(kS + 4, kS - 0x318u);
        Game_SetWordsByQuotient_C03923(gptr<void>(kS), 250); // k = 0 stores -1 over the count: the loop stops
        GA2T_CHECK(static_cast<int32_t>(get32(kS)) == -1 && word(1) == 0xEEEE0001u);
        // ... and an object that stores the remainder: value 103 (q 1, r 3): k = 0 writes 3 over the count, objects 1 and 2 follow
        build(8, 0);
        put32(kS + 4, kS - 0x318u);
        Game_SetWordsByQuotient_C03923(gptr<void>(kS), 103);
        GA2T_CHECK(get32(kS) == 3u && word(1) == 0xFFFFFFFFu && word(2) == 0xFFFFFFFFu && word(3) == 0xEEEE0003u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65SetWordsByQuotient);

    // ------------------------------------------------------------------------------------------------ C04192
    int runW65AdvanceTwoRamps()
    {
        const int before = counters().failures;
        Env57 env;
        auto fl = [&](uint32_t off) { return get32(kS + off); };
        auto build = [&](int32_t w10, float c14, float l18, int32_t w30, float c34, float l38, float c40, float l44) {
            clear65(kS, 0x100);
            put32(kS + 0x10, static_cast<uint32_t>(w10));
            put32(kS + 0x14, bits65(c14));
            put32(kS + 0x18, bits65(l18));
            put32(kS + 0x30, static_cast<uint32_t>(w30));
            put32(kS + 0x34, bits65(c34));
            put32(kS + 0x38, bits65(l38));
            put32(kS + 0x40, bits65(c40));
            put32(kS + 0x44, bits65(l44));
        };
        // both ramps live: ramp 0 steps from 1.0 by 0.5 and is capped at 1.4 (equal to its limit: the word becomes -1), ramp 1 goes
        // 0.5 -> 1.0, the float +0x40 is stepped once per live ramp: 0 -> 0.5 -> 1.0
        build(1, 1.0f, 1.4f, 0, 0.5f, 2.0f, 0.0f, 10.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 0.5f);
        GA2T_CHECK(fl(0x14) == bits65(1.4f) && fl(0x18) == bits65(1.4f) && fl(0x10) == 0xFFFFFFFFu);
        GA2T_CHECK(fl(0x34) == bits65(1.0f) && fl(0x38) == bits65(2.0f) && fl(0x30) == 0u);
        GA2T_CHECK(fl(0x40) == bits65(1.0f) && fl(0x44) == bits65(10.0f));
        // ramp 0 dead (-5): untouched and the final test is skipped (the word stays -5 although the floats are equal); ramp 1 live
        build(-5, 3.0f, 3.0f, 7, 0.25f, 5.0f, 1.0f, 1.25f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 0.5f);
        GA2T_CHECK(fl(0x10) == 0xFFFFFFFBu && fl(0x14) == bits65(3.0f));
        GA2T_CHECK(fl(0x34) == bits65(0.75f) && fl(0x30) == 7u);
        GA2T_CHECK(fl(0x40) == bits65(1.25f)); // 1.0 + 0.5 = 1.5, capped at 1.25
        // ramp 1 dead (word -1), ramp 0 live: +0x40 once
        build(2, 0.0f, 100.0f, -1, 0.5f, 9.0f, 0.0f, 100.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 0.25f);
        GA2T_CHECK(fl(0x14) == bits65(0.25f) && fl(0x10) == 2u && fl(0x34) == bits65(0.5f) && fl(0x40) == bits65(0.25f));
        // both dead: nothing changes, not even +0x40
        build(-1, 0.0f, 1.0f, -2, 0.0f, 1.0f, 0.0f, 1.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 0.5f);
        GA2T_CHECK(fl(0x14) == bits65(0.0f) && fl(0x34) == bits65(0.0f) && fl(0x40) == bits65(0.0f) && fl(0x10) == 0xFFFFFFFFu);
        // a ramp at or above its limit is not stepped (no store), and a first word equal to the limit float ends it
        build(0, 2.0f, 2.0f, 0, 3.0f, 2.0f, 4.0f, 4.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 0.5f);
        GA2T_CHECK(fl(0x14) == bits65(2.0f) && fl(0x34) == bits65(3.0f) && fl(0x40) == bits65(4.0f) && fl(0x10) == 0xFFFFFFFFu);
        // ... not equal: stays (word 0x7fffffff is live)
        build(0x7FFFFFFF, 3.0f, 2.0f, -3, 3.0f, 2.0f, 5.0f, 4.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 0.5f);
        GA2T_CHECK(fl(0x10) == 0x7FFFFFFFu && fl(0x14) == bits65(3.0f) && fl(0x40) == bits65(5.0f));
        // below the limit with room: the stepped value is kept (stepped 0.375 + 1.0), a negative step goes down
        build(1, 0.375f, 8.0f, 1, 4.0f, 8.0f, 6.0f, 8.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 1.0f);
        GA2T_CHECK(fl(0x14) == bits65(1.375f) && fl(0x34) == bits65(5.0f) && fl(0x40) == bits65(8.0f) && fl(0x10) == 1u);
        build(1, 4.0f, 8.0f, 1, 4.0f, 8.0f, 4.0f, 8.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), -1.5f);
        GA2T_CHECK(fl(0x14) == bits65(2.5f) && fl(0x34) == bits65(2.5f) && fl(0x40) == bits65(1.0f));
        // the stepped value that reaches the limit exactly is kept (not below the limit): equal words end the ramp
        build(0, 1.5f, 2.0f, 0, 0.0f, 0.5f, 0.0f, 0.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 0.5f);
        GA2T_CHECK(fl(0x14) == bits65(2.0f) && fl(0x10) == 0xFFFFFFFFu && fl(0x34) == bits65(0.5f));
        // single-precision steps: 16777216 + 1 stays 16777216 in float
        build(0, 16777216.0f, 33554432.0f, 0, 0.0f, 0.0f, 0.0f, 0.0f);
        Game_AdvanceTwoRamps_C04192(gptr<void>(kS), 1.0f);
        GA2T_CHECK(fl(0x14) == bits65(16777216.0f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65AdvanceTwoRamps);

    // ------------------------------------------------------------------------------------------------ C02886
    int runW65StartBlendFromColorBytes()
    {
        const int before = counters().failures;
        Env57 env;
        checkData65();
        constexpr uint32_t kBlock = 0x00880000u, kBlend = 0x00890000u;
        auto build = [&](int16_t h0, int16_t h1, int16_t h2, float t) {
            clear65(kS, 0x100);
            clear65(kI, 0x100);
            clear65(kBlock, 0x100);
            clear65(kBlend, 0x100);
            put32(kData_Blend_C02886, kBlend);
            put32(kS, kBlock);
            // Common_GetHalfOfWord0Obj reads the halfword idx + 1 of the array at +8 of the object *self; the float is the word 2 there
            put32(kBlock + 8, kI);
            put32(kI + 0, 0u);
            std::memcpy(mem(kI + 2), &h0, 2);
            std::memcpy(mem(kI + 4), &h1, 2);
            std::memcpy(mem(kI + 6), &h2, 2);
            put32(kI + 8, bits65(t));
            for (uint32_t o = 0; o < 0x20; o += 4)
                put32(kBlend + o, 0xEEEE0000u + o);
        };
        auto run = [&]() { return Game_StartBlendFromColorBytes_C02886(gptr<void>(kS)); };
        // the colour: (byte of half 0) << 16 + (byte of half 2) + (byte of half 1) << 8 + 0x80000000; SetBlend mode 2 with restart 1
        // stores mode 2, 1, the colour, t (0.5 when t is not positive) and 0.0 at +0x10
        build(0x1234, 0x5678, static_cast<int16_t>(0x9ABC), 0.25f);
        GA2T_CHECK(run() == 0u);
        GA2T_CHECK(get32(kBlend) == 2u && get32(kBlend + 4) == 1u && get32(kBlend + 8) == 0x80000000u + 0x340000u + 0xBCu + 0x7800u);
        GA2T_CHECK(get32(kBlend + 0xC) == bits65(0.25f) && get32(kBlend + 0x10) == bits65(0.0f));
        build(static_cast<int16_t>(0xFFFE), static_cast<int16_t>(0x8001), 0x00FF, 2.5f);
        GA2T_CHECK(run() == 0u && get32(kBlend + 8) == 0x80000000u + 0xFE0000u + 0xFFu + 0x0100u && get32(kBlend + 0xC) == bits65(2.5f));
        // the sum carries into bit 31 only through the constant: three 0xff bytes
        build(0xFF, 0xFF, 0xFF, 1.0f);
        GA2T_CHECK(run() == 0u && get32(kBlend + 8) == 0x80FFFFFFu);
        // a float that is not positive is replaced by 0.5
        for (float t : {0.0f, -1.0f, -0.0f})
        {
            build(1, 2, 3, t);
            GA2T_CHECK(run() == 0u && get32(kBlend + 0xC) == 0x3F000000u && get32(kBlend + 8) == 0x80000000u + 0x10000u + 3u + 0x200u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW65StartBlendFromColorBytes);
} // namespace tests
GA2_END_DISC_NS
