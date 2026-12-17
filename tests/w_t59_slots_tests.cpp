// Art-free tests of the wave t59 slot natives (compiled once per disc): the percentage reducers (C02811, C07303, C02812, C02813),
// the link of a slot to the slot of byte 1 (C02808) and the link of the other slots to the slot of byte 0 (C02818). Expected values
// are worked out from the instruction listings (dossiers), not from the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t59.h"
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
        struct CtxGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard()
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
        constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kSlotC = 0x00912000u;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIdxWord = 0x5FC, kAlive = 0x3EC, kCap = 0x208, kLinked = 0x398;
#else
        constexpr uint32_t kIdxWord = 0x554, kAlive = 0x3BC, kCap = 0x204, kLinked = 0x378;
#endif
        constexpr uint32_t kTable = 0x178; // the slot table of the holder (table words 174 / 178 are the same load per disc)

        // self -> inner -> block: the bytes 0 and 1 (Common_GetIndexedByte2 / 2B) are at block + 2 and + 3
        [[maybe_unused]] void seedStream(int8_t b0, int8_t b1)
        {
            W32(kSelf, kInner);
            W32(kInner + 8, kBlock);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W8(kBlock + 3, static_cast<uint8_t>(b1));
            W32(kData_Holder_t59, kHolder);
        }

        // the listings' reduction: dst - (low 32 bits of src * pct) / 100 (signed div), negative -> 0
        [[maybe_unused]] int32_t expectReduced(int32_t dst, int32_t src, int32_t pct)
        {
            const int64_t wide = static_cast<int64_t>(src) * pct;
            const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(wide & 0xFFFFFFFF));
            const int32_t q = product / 100;
            const int32_t r = static_cast<int32_t>(static_cast<uint32_t>(dst) - static_cast<uint32_t>(q));
            return r < 0 ? 0 : r;
        }

        // slots 2 (A), 3 (B) and 4 (C) of the table; the holder word kIdxWord is 4 (slot C); every slot alive with cap word `guard`
        [[maybe_unused]] void baseSlots(int8_t b0, int8_t b1, uint32_t guard)
        {
            installArena();
            beginCtx();
            seedStream(b0, b1);
            W32(kHolder + kIdxWord, 4u);
            W32(kHolder + kTable + 4 * 2, kSlotA);
            W32(kHolder + kTable + 4 * 3, kSlotB);
            W32(kHolder + kTable + 4 * 4, kSlotC);
            for (uint32_t s : {kSlotA, kSlotB, kSlotC})
            {
                W32(s + kAlive, 1u);
                W32(s + kCap, guard);
            }
        }

        // one reducer: src (percentage base) and dst (reduced) words of the slot, the cap word kCap being the guard
        template <class Fn>
        void checkReducer(Fn run, uint32_t srcOff, uint32_t dstOff)
        {
            const int32_t srcs[] = {1000, 1, 0, -50, 99, 0x7FFFFFFF, static_cast<int32_t>(0x80000000u), 123456789, -1, 100};
            const int8_t pcts[] = {0, 10, 50, 100, 33, -10, 127, -128, 1, 99, -1};
            const int32_t dsts[] = {1, 500, 5000, 0x7FFFFFFF, 0, -7};
            for (int32_t src : srcs)
                for (int8_t pct : pcts)
                    for (int32_t dst : dsts)
                    {
                        baseSlots(2, pct, 7u);
                        for (uint32_t s : {kSlotA, kSlotB, kSlotC})
                        {
                            W32(s + srcOff, static_cast<uint32_t>(src));
                            W32(s + dstOff, static_cast<uint32_t>(dst));
                        }
                        GA2T_CHECK(run() == 0u);
                        // the reduced word is its own guard on the +0x208 / +0x204 reducers: not above 0, nothing happens
                        const bool gated = dstOff == kCap && dst <= 0;
                        GA2T_CHECK(R32(kSlotA + dstOff) == static_cast<uint32_t>(gated ? dst : expectReduced(dst, src, pct)));
                        GA2T_CHECK(R32(kSlotA + srcOff) == static_cast<uint32_t>(src));
                        // the other slots are untouched
                        GA2T_CHECK(R32(kSlotB + dstOff) == static_cast<uint32_t>(dst) && R32(kSlotC + dstOff) == static_cast<uint32_t>(dst));
                    }
            auto seedWords = [&](int8_t b0, uint32_t guard) {
                baseSlots(b0, 50, guard);
                for (uint32_t s : {kSlotA, kSlotB, kSlotC})
                {
                    W32(s + srcOff, 1000u);
                    W32(s + dstOff, 1000u);
                    if (dstOff != kCap)
                        W32(s + kCap, guard);
                }
            };
            // byte 0 negative: the slot of the holder word (4 = slot C), when that word is positive
            seedWords(-1, 7u);
            GA2T_CHECK(run() == 0u && R32(kSlotC + dstOff) == 500u && R32(kSlotA + dstOff) == 1000u && R32(kSlotB + dstOff) == 1000u);
            seedWords(-1, 7u); W32(kHolder + kIdxWord, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotC + dstOff) == 1000u && R32(kSlotA + dstOff) == 1000u);
            seedWords(-1, 7u); W32(kHolder + kIdxWord, 0xFFFFFFFDu);
            GA2T_CHECK(run() == 0u && R32(kSlotC + dstOff) == 1000u);
            seedWords(-128, 7u); W32(kHolder + kIdxWord, 3u);
            GA2T_CHECK(run() == 0u && R32(kSlotB + dstOff) == 500u && R32(kSlotC + dstOff) == 1000u);
            // slot missing, not alive, guard words
            seedWords(2, 7u); W32(kHolder + kTable + 4 * 2, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u && R32(kSlotB + dstOff) == 1000u && R32(kSlotC + dstOff) == 1000u);
            seedWords(2, 7u); W32(kSlotA + kAlive, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
            seedWords(2, 7u); W32(kSlotA + kAlive, 0x80000000u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 500u);
            if (dstOff != kCap)
            {
                seedWords(2, 0u);
                GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
                seedWords(2, 0xFFFFFFF9u);
                GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
                seedWords(2, 0x80000000u);
                GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
                seedWords(2, 0x7FFFFFFFu);
                GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 500u);
            }
            // the stream: the percentage is byte 1 (a signed byte)
            seedWords(2, 7u); seedStream(2, 0);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
        }
    }

#if GA2_DISC_IS(EIGOU_1)
    int runW59ReducersEigou1()
    {
        CtxGuard guard;
        const int before = counters().failures;
        checkReducer([&]() { return Game_ReduceSlotCapByPercentOfWord200_C02811(gptr<void>(kSelf)); }, 0x200u, kCap);
        checkReducer([&]() { return Game_ReduceSlotWord21CByPercentOfWord218_C02812(gptr<void>(kSelf)); }, 0x218u, 0x21Cu);
        checkReducer([&]() { return Game_ReduceSlotWord228ByPercentOfWord224_C02813(gptr<void>(kSelf)); }, 0x224u, 0x228u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW59ReducersEigou1);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    int runW59ReducerC07303()
    {
        CtxGuard guard;
        const int before = counters().failures;
        checkReducer([&]() { return Game_ReduceSlotCapByPercentOfWord200_C07303(gptr<void>(kSelf)); }, 0x200u, kCap);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW59ReducerC07303);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02808
    int runW59LinkToByte1()
    {
        CtxGuard guard;
        const int before = counters().failures;
        auto base = [&](int8_t b0, int8_t b1) {
            baseSlots(b0, 1u, 1u);
            for (uint32_t a : {kSlotA, kSlotB, kSlotC})
            {
                W32(a + kLinked, 0x77u);
                W32(a + 0x168, 5u);
#if GA2_DISC_IS(EIGOU_1)
                W32(a + 0x35C, 0x66u);
#else
                W32(a + 0x33C, 0x66u);
                W32(a + 0x234, 0x55u);
#endif
            }
            seedStream(b0, b1);
        };
        // Game_SetSelectionLink (C07299 / C02147) with the flag 3 and the target b: the flag word, the link word (the +0x168 word
        // 5 differs from the holder word) and the cleared link-pending word +0x378 / +0x398 (cleared by the caller before)
        auto linked = [&](uint32_t a, uint32_t b) {
#if GA2_DISC_IS(EIGOU_1)
            return R32(a + kLinked) == 0u && R32(a + 0x35C) == 3u && R32(a + 0x360) == b;
#else
            return R32(a + kLinked) == 0u && R32(a + 0x33C) == 3u && R32(a + 0x234) == 0u && R32(a + 0x340) == b;
#endif
        };
        auto untouched = [&](uint32_t a) {
#if GA2_DISC_IS(EIGOU_1)
            return R32(a + kLinked) == 0x77u && R32(a + 0x35C) == 0x66u;
#else
            return R32(a + kLinked) == 0x77u && R32(a + 0x33C) == 0x66u && R32(a + 0x234) == 0x55u;
#endif
        };
        auto run = [&]() { return Game_LinkSlotToSlotOfByte1_C02808(gptr<void>(kSelf)); };
        base(2, 3);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB) && untouched(kSlotB) && untouched(kSlotC));
        // byte 1 zero is a valid slot index (slot 0 here)
        base(2, 0); W32(kHolder + kTable, kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // byte 1 negative: nothing
        base(2, -1);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB));
        base(2, -128);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        // slot A missing / its words
        base(2, 3); W32(kHolder + kTable + 4 * 2, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        base(2, 3); W32(kSlotA + kAlive, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 3); W32(kSlotA + kAlive, 0x80000000u);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        base(2, 3); W32(kSlotA + kCap, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 3); W32(kSlotA + kCap, 0xFFFFFFFFu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 3); W32(kSlotA + kCap, 0x80000000u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 3); W32(kSlotA + kCap, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && linked(kSlotA, kSlotB));
        // slot B missing: the link is made to 0
        base(2, 3); W32(kHolder + kTable + 4 * 3, 0u);
        GA2T_CHECK(run() == 0u && linked(kSlotA, 0u) && untouched(kSlotB));
        // a target with bit 31 set (a table word is not checked): stored as it is
#if !GA2_DISC_IS(EIGOU_1) // eigou-1's link setter walks the table and would dereference the bogus slot
        base(2, 3); W32(kHolder + kTable + 4 * 3, 0x80001000u);
        GA2T_CHECK(run() == 0u && linked(kSlotA, 0x80001000u));
#endif
        // byte 0 negative: the slot of the holder word (4: slot C is A here), when that is positive
        base(-1, 3);
        GA2T_CHECK(run() == 0u && linked(kSlotC, kSlotB) && untouched(kSlotA) && untouched(kSlotB));
        base(-1, 3); W32(kHolder + kIdxWord, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        base(-1, 3); W32(kHolder + kIdxWord, 0xFFFFFFFDu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        // holder word 3: A = B = slot 3
        base(-1, 3); W32(kHolder + kIdxWord, 3u);
        GA2T_CHECK(run() == 0u && linked(kSlotB, kSlotB) && untouched(kSlotA) && untouched(kSlotC));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW59LinkToByte1);
#endif

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02818
    int runW59LinkOthersToSlot()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSlotBase = 0x00920000u;
        auto slotAt = [](uint32_t i) { return kSlotBase + i * 0x1000u; };
        // slots at the table words 2 (A), 3, 4, 50, 98 and 99; each one alive with the word +0x16c = 1, the link word +0x398 = 0x77
        auto base = [&](int8_t b0) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + 0x5FC, 9u);
            for (uint32_t i : {2u, 3u, 4u, 50u, 98u, 99u})
            {
                W32(kHolder + kTable + 4 * i, slotAt(i));
                W32(slotAt(i) + 0x3EC, 1u);
                W32(slotAt(i) + 0x16C, 1u);
                W32(slotAt(i) + 0x398, 0x77u);
                W32(slotAt(i) + 0x35C, 0x66u);
                W32(slotAt(i) + 0x168, 5u);
            }
        };
        auto linked = [&](uint32_t s, uint32_t target) {
            return R32(s + 0x398) == 0u && R32(s + 0x35C) == 3u && R32(s + 0x360) == target;
        };
        auto untouched = [&](uint32_t s) { return R32(s + 0x398) == 0x77u && R32(s + 0x35C) == 0x66u; };
        auto run = [&]() { return Game_LinkOtherSlotsToSlot_C02818(gptr<void>(kSelf)); };
        // slot A = table word 2: every other slot below table word 99 is linked to it
        base(2);
        GA2T_CHECK(run() == 0u);
        GA2T_CHECK(untouched(slotAt(2)) && linked(slotAt(3), slotAt(2)) && linked(slotAt(4), slotAt(2)) && linked(slotAt(50), slotAt(2)) &&
                   linked(slotAt(98), slotAt(2)) && untouched(slotAt(99)));
        // word +0x16c: 1 and 0x3d (eigou-1) pass, 0x33 and 2 and 0 do not
        base(2); W32(slotAt(3) + 0x16C, 0x3Du); W32(slotAt(4) + 0x16C, 0x33u); W32(slotAt(50) + 0x16C, 2u); W32(slotAt(98) + 0x16C, 0u);
        GA2T_CHECK(run() == 0u && linked(slotAt(3), slotAt(2)) && untouched(slotAt(4)) && untouched(slotAt(50)) && untouched(slotAt(98)));
        // not alive
        base(2); W32(slotAt(3) + 0x3EC, 0u); W32(slotAt(4) + 0x3EC, 0x80000000u);
        GA2T_CHECK(run() == 0u && untouched(slotAt(3)) && linked(slotAt(4), slotAt(2)));
        // a slot that is the same entry as A under another table word is skipped as well
        base(2); W32(kHolder + kTable + 4 * 50, slotAt(2));
        GA2T_CHECK(run() == 0u && untouched(slotAt(2)) && untouched(slotAt(50)) && linked(slotAt(3), slotAt(2)));
        // byte 0 negative: nothing at all
        base(-1);
        GA2T_CHECK(run() == 0u && untouched(slotAt(2)) && untouched(slotAt(3)) && untouched(slotAt(4)) && untouched(slotAt(98)));
        base(-128);
        GA2T_CHECK(run() == 0u && untouched(slotAt(3)));
        // byte 0 = 0: table word 0 is missing, every existing slot links to 0
        base(0);
        GA2T_CHECK(run() == 0u && linked(slotAt(2), 0u) && linked(slotAt(3), 0u) && linked(slotAt(98), 0u) && untouched(slotAt(99)));
        // slot A = table word 99 (the last word the loop does not visit): the others link to it, including word 98
        base(99);
        GA2T_CHECK(run() == 0u && linked(slotAt(2), slotAt(99)) && linked(slotAt(98), slotAt(99)) && untouched(slotAt(99)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW59LinkOthersToSlot);
#endif
} // namespace tests
GA2_END_DISC_NS
