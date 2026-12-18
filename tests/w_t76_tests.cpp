// Art-free tests of the wave t76 natives (compiled once per disc): the random range records C01848 / C01849 / C01850, the percentage
// store C01555, the reference replacements C01515, the counted child notification C01718, the indexed range count C01816, the slot
// search C03477, the camera view manager slot C02696 and the Cg start C06835 (zettai, mugen-2), C02172 and C03823 (eigou-1)
// (src/game/w_t76_small.cpp). Expected values are worked out from the instruction listings (dossiers), not from the sources under
// test. The callees run for real: Common_RandomNext31 (the state word at the index after the increment, shifted right by one),
// Common_ReplaceReference_C00617 (+0x28 of the object takes the value, the value's word +0x18 is incremented), Game_C02966 /
// Game_C02967 (+0x78 of the child at +4 becomes 1 / 0), the range counters C06827 / C01801, the pair copies C07193 (zettai, mugen-2) and
// C03324, Game_SetFlagBit1 (bit 1 of the flag word), Game_StoreWordAndMaybeClear_C03197, Game_SetupCameraAngles_C02709, Cg_SetVisible /
// Cg_Start (kind 0 object), Game_SetMaterialName_C04057 and Game_StepSceneState_C02146.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t76.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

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
        struct CtxGuard76
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard76()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] uint32_t FB(float v) { return ::ga2::bitsOfFloat(v); }
        [[maybe_unused]] void beginCtx()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        [[maybe_unused]] std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        constexpr uint32_t kSelf = 0x00800000u;
    }

    // ------------------------------------------------------------------------------------------------ C01848 / C01849 / C01850
    int runW76RandomRecords()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00900100u, kRecords = 0x00910000u;
        const int32_t indices[] = {0, 3, 5, -1};
        const int32_t entries[] = {0, 1, 7, 10, -1};
        // the record of (index, entry): the array pointer of row index sits at row + 4; the floats of the three variants
        // (+0x18/+0x1c, +0x24/+0x28, +0x2c/+0x30) get different numbers
        auto arrayOf = [&](int32_t index) { return kRecords + 0x2000u + 0x1000u * static_cast<uint32_t>(index + 1) * 0x10u; };
        auto record = [&](int32_t index, int32_t entry) { return arrayOf(index) + static_cast<uint32_t>(entry) * 56u; };
        auto minimum = [&](int32_t index, int32_t entry, uint32_t variant) {
            return 10.0f * static_cast<float>(index) - 3.0f * static_cast<float>(entry) + 0.25f + static_cast<float>(variant);
        };
        auto span = [&](int32_t index, int32_t entry, uint32_t variant) {
            return 2.5f + static_cast<float>(index) * 0.125f - static_cast<float>(entry) * 4.0f + 8.0f * static_cast<float>(variant);
        };
        const uint32_t offsets[3] = {0x18u, 0x24u, 0x2Cu};
        beginCtx();
        W32(kData_RangeTable_t76, kTable);
        for (int32_t index : indices)
        {
            W32(kTable + 16u * static_cast<uint32_t>(index) + 4u, arrayOf(index));
            for (int32_t entry : entries)
                for (uint32_t v = 0; v < 3; ++v)
                {
                    WF(record(index, entry) + offsets[v], minimum(index, entry, v));
                    WF(record(index, entry) + offsets[v] + 4u, span(index, entry, v));
                }
        }
        const auto image = snap(0x00900000u, 0x80000);
        const uint32_t words[] = {0xFFFFFFFEu, 0u, 0x80000000u, 0x12345678u, 0x00000001u, 0xFFFFFFFFu, 0x7FFFFFFEu};
        for (int32_t index : indices)
            for (int32_t entry : entries)
                for (uint32_t w : words)
                    for (uint32_t v = 0; v < 3; ++v)
                    {
                        W32(kData_RandomIndex, 0xFFFFFFFFu);
                        W32(kData_RandomState, w);
                        // the listing: CVT.S.W of the 31 bit word, DIV.S by 0x4EFFFFFF, MUL.S with the span, ADD.S with the minimum
                        const float fraction = static_cast<float>(static_cast<int32_t>(w >> 1)) / ::ga2::floatFromBits(0x4EFFFFFFu);
                        const float expected = minimum(index, entry, v) + span(index, entry, v) * fraction;
                        float got = 0.0f;
                        if (v == 0)
                            got = Game_RandomInRangeRecord_C01848(index, entry);
                        else if (v == 1)
                            got = Game_RandomInRangeRecord_C01849(index, entry);
                        else
                            got = Game_RandomInRangeRecord_C01850(index, entry);
                        GA2T_CHECK(FB(got) == FB(expected));
                        GA2T_CHECK(R32(kData_RandomIndex) == 0u);
                        W32(kData_RandomIndex, 0u);
                        W32(kData_RandomState, 0u);
                        GA2T_CHECK(snap(0x00900000u, 0x80000) == image); // the table is only read
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76RandomRecords);

    // ------------------------------------------------------------------------------------------------ C01555
    int runW76StorePercentage()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kOffset = 0x8B54u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kOffset = 0x9DB0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOffset = 0x8B5Cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffset = 0xAEC4u;
#else
        constexpr uint32_t kOffset = 0x9DB4u;
#endif
        auto run = [&](int64_t total, int64_t part) {
            beginCtx();
            std::memset(mem(kSelf), 0x6B, 0x10000);
            const auto selfBefore = snap(kSelf, 0x10000);
            Game_StorePercentageWord_C01555(gptr<void>(kSelf), total, part);
            auto after = snap(kSelf, 0x10000);
            const uint32_t word = R32(kSelf + kOffset);
            std::memcpy(after.data() + kOffset, selfBefore.data() + kOffset, 4);
            GA2T_CHECK(after == selfBefore); // only the one word is written
            return word;
        };
        // total <= 0 or part < 0 (signed 64 bit): zero
        GA2T_CHECK(run(0, 0) == 0u && run(-1, 0) == 0u && run(INT64_MIN, 5) == 0u && run(5, -1) == 0u && run(5, INT64_MIN) == 0u);
        GA2T_CHECK(run(static_cast<int64_t>(0xFFFFFFFF00000005ull), 1) == 0u);
        // the float steps of the listing for ordinary values (worked out on the host with the same single precision steps)
        struct Case { int64_t total, part; int32_t expected; };
        const Case cases[] = {
            {10, 4, 60000}, {10, 0, 100000}, {10, 10, 0}, {3, 1, -1}, {7, 2, -1}, {1, 0, 100000}, {100000, 1, -1},
            {16777216, 1, -1}, {10, 11, 0}, {10, 25, 0},
            // the conversions use the low words: total = 8 + 2^32 (positive as a register), part = 2 + 2^33
            {0x100000008ll, 0x200000002ll, 75000},
            // a total whose low word is 0x80000000: float -2147483648, so (0x80000000 - 0x40000000) / total is negative -> 0
            {0x80000000ll, 0x40000000ll, 0},
        };
        for (const Case &c : cases)
        {
            const uint32_t word = run(c.total, c.part);
            // model: CVT.S.W of the low words, DIV.S, MUL.S by 100000.0f, CVT.W.S, negative -> 0
            const int32_t d = static_cast<int32_t>(static_cast<uint32_t>(c.total) - static_cast<uint32_t>(c.part));
            const float f = (static_cast<float>(d) / static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(c.total)))) * 100000.0f;
            int32_t model = static_cast<int32_t>(f);
            if (model < 0)
                model = 0;
            GA2T_CHECK(word == static_cast<uint32_t>(model));
            if (c.expected >= 0)
                GA2T_CHECK(word == static_cast<uint32_t>(c.expected));
        }
        // the low word of total is zero: DIV.S by zero gives the largest float, times 100000 saturates (CVT.W.S): 0x7fffffff
        GA2T_CHECK(run(0x100000000ll, 0) == 0x7FFFFFFFu);
        GA2T_CHECK(run(0x100000000ll, 1) == 0u); // -1 / 0: the most negative float, converted to INT_MIN, stored as 0
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76StorePercentage);

    // ------------------------------------------------------------------------------------------------ C01515
    int runW76ReplaceFourReferences()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
        constexpr uint32_t kRef = 0x00810000u, kVal = 0x00820000u, kOwner = 0x00830000u;
        auto ref = [](uint32_t i) { return kRef + 0x1000u * i; };
        const uint32_t valueA = kVal, valueB = kVal + 0x100u; // the words +0x68 and +0x64
        auto setup = [&](uint32_t selector, uint32_t zeroMask) {
            beginCtx();
            std::memset(mem(kSelf), 0x5A, 0x100);
            W32(kSelf + 0x48, kOwner);
            W32(kSelf + 0x68, valueA);
            W32(kSelf + 0x64, valueB);
            W32(kSelf + 0x74, selector);
            W32(valueA + 0x18, 10u);
            W32(valueB + 0x18, 100u);
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(kSelf + 0x54 + 4 * i, (zeroMask >> i) & 1u ? 0u : ref(i));
                W32(ref(i) + 8, 0u);
                W32(ref(i) + 0x28, 0u);
            }
        };
        const uint32_t selectors[] = {0u, 1u, 2u, 3u, 4u, 5u, 0xFFFFFFFFu, 0x80000000u, 0x7FFFFFFFu};
        for (uint32_t selector : selectors)
            for (uint32_t zeroMask : {0u, 1u, 2u, 5u, 0xFu})
            {
                setup(selector, zeroMask);
                Game_ReplaceFourReferences_C01515(gptr<void>(kSelf));
                uint32_t aUses = 0, bUses = 0;
                for (uint32_t i = 0; i < 4; ++i)
                {
                    if ((zeroMask >> i) & 1u)
                    {
                        GA2T_CHECK(R32(ref(i) + 0x28) == 0u);
                        continue;
                    }
                    const bool useA = selector == i;
                    GA2T_CHECK(R32(ref(i) + 0x28) == (useA ? valueA : valueB));
                    aUses += useA ? 1u : 0u;
                    bUses += useA ? 0u : 1u;
                }
                GA2T_CHECK(R32(valueA + 0x18) == 10u + aUses && R32(valueB + 0x18) == 100u + bUses);
            }
        // a busy reference object (word +8 set) keeps its +0x28
        setup(9u, 0u);
        W32(ref(2) + 8, 1u);
        Game_ReplaceFourReferences_C01515(gptr<void>(kSelf));
        GA2T_CHECK(R32(ref(2) + 0x28) == 0u && R32(ref(1) + 0x28) == valueB && R32(valueB + 0x18) == 103u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76ReplaceFourReferences);

    // ------------------------------------------------------------------------------------------------ C01718
    int runW76AdjustCounter()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kCounter = 0xBB4u, kChild = 0xC7Cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCounter = 0xDA0u, kChild = 0xE68u;
#else
        constexpr uint32_t kCounter = 0x710u, kChild = 0x7C4u;
#endif
        constexpr uint32_t kC = 0x00810000u, kG = 0x00820000u;
        auto run = [&](uint32_t counter, int64_t flag, bool grandchild) {
            beginCtx();
            std::memset(mem(kSelf), 0x11, 0x1000);
            std::memset(mem(kC), 0x22, 0x100);
            std::memset(mem(kG), 0x55, 0x100);
            W32(kSelf + kCounter, counter);
            W32(kSelf + kChild, kC);
            W32(kC + 4, grandchild ? kG : 0u);
            Game_AdjustCounterAndNotifyChild_C01718(gptr<void>(kSelf), flag);
        };
        // flag 0: decrement first; at zero Game_C02967 clears +0x78 of the grandchild; nothing is incremented
        run(5, 0, true);
        GA2T_CHECK(R32(kSelf + kCounter) == 4u && R32(kG + 0x78) == 0x55555555u);
        run(1, 0, true);
        GA2T_CHECK(R32(kSelf + kCounter) == 0u && R32(kG + 0x78) == 0u && R32(kG + 0x74) == 0x55555555u);
        run(0, 0, true);
        GA2T_CHECK(R32(kSelf + kCounter) == 0xFFFFFFFFu && R32(kG + 0x78) == 0x55555555u);
        run(0x80000000u, 0, true);
        GA2T_CHECK(R32(kSelf + kCounter) == 0x7FFFFFFFu && R32(kG + 0x78) == 0x55555555u);
        // a non-zero flag (whole register): no decrement; a counter of zero notifies with Game_C02966 (+0x78 = 1); then +1
        const int64_t flags[] = {1, -1, 0x100000000ll, INT64_MIN, INT64_MAX};
        for (int64_t flag : flags)
        {
            run(0, flag, true);
            GA2T_CHECK(R32(kSelf + kCounter) == 1u && R32(kG + 0x78) == 1u && R32(kG + 0x74) == 0x55555555u);
            run(7, flag, true);
            GA2T_CHECK(R32(kSelf + kCounter) == 8u && R32(kG + 0x78) == 0x55555555u);
            run(0xFFFFFFFFu, flag, true);
            GA2T_CHECK(R32(kSelf + kCounter) == 0u && R32(kG + 0x78) == 0x55555555u);
        }
        // the child without a linked object: the callees write nothing, the counter still moves
        run(0, 1, false);
        GA2T_CHECK(R32(kSelf + kCounter) == 1u && R32(kG + 0x78) == 0x55555555u);
        run(1, 0, false);
        GA2T_CHECK(R32(kSelf + kCounter) == 0u && R32(kG + 0x78) == 0x55555555u);
        // nothing else of self is touched
        run(3, 1, true);
        auto expected = std::vector<uint8_t>(0x1000, 0x11);
        const uint32_t four = 4u;
        std::memcpy(expected.data() + kCounter, &four, 4);
        std::memcpy(expected.data() + kChild, &kC, 4);
        GA2T_CHECK(snap(kSelf, 0x1000) == expected);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76AdjustCounter);

    // ------------------------------------------------------------------------------------------------ C01816
    int runW76CountEntriesOfIndexedRange()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
        constexpr uint32_t kEnt = 0x00820000u, kArr = 0x00830000u;
        const uint32_t n = 4; // entries of the vector
        auto entryAddr = [&](uint32_t j) { return kEnt + 0x18u * j; };
        auto arrAddr = [&](uint32_t j) { return kArr + 0x800u * j; };
        auto cnt = [&](uint32_t j) { return 1u + j; }; // the count of the callee's records of the entry j
        auto setup = [&](uint32_t entries) {
            beginCtx();
            std::memset(mem(kSelf), 0, 0x200);
            W32(kSelf + 8, entryAddr(0));
            W32(kSelf + 0xC, entryAddr(entries));
            for (uint32_t j = 0; j < n; ++j)
            {
                const uint32_t e = entryAddr(j);
                const uint32_t c = cnt(j);
                W32(e + 0xC, arrAddr(j));
#if GA2_DISC_IS(EIGOU_1)
                W32(e + 0x10, arrAddr(j) + 0x24u * c);
                for (uint32_t r = 0; r < c; ++r)
                {
                    const uint32_t rr = arrAddr(j) + 0x24u * r;
                    W32(rr, 0x5555u);
                    W32(rr + 4, 0x1235u);
                    W16(rr + 0x1C, 1u);
                    W8(rr + 0x1F, 1u);
                    W8(rr + 0x20, 0u);
                }
#else
                W32(e + 0x10, arrAddr(j) + 0x20u * c);
                for (uint32_t r = 0; r < c; ++r)
                {
                    const uint32_t rr = arrAddr(j) + 0x20u * r;
                    W32(rr, 0x5555u);
                    W32(rr + 4, 0x1235u);
                    W8(rr + 0xD, 1u);
                    W8(rr + 0xE, 1u);
                    W8(rr + 0xF, 0u);
                }
#endif
            }
#if GA2_DISC_IS(EIGOU_1)
            W32(kData_Thresholds_C01799 + 4u, 4u);
#else
            W32(kData_Table6_2e0260 + 4u, 1u);
#endif
        };
        auto run = [&](int64_t index, uint64_t selection, uint64_t ring) {
            return Game_CountEntriesOfIndexedRange_C01816(gptr<void>(kSelf), index, selection, ring);
        };
        const uint64_t ring = kSelf + 0xBCu;
        setup(n);
        for (uint32_t j = 0; j < n; ++j)
            GA2T_CHECK(run(j, 1u, ring) == static_cast<int32_t>(cnt(j)));
        // the index outside [0, count): negative, equal, above, whole-register values whose low word would be valid
        GA2T_CHECK(run(-1, 1u, ring) == 0 && run(n, 1u, ring) == 0 && run(n + 1, 1u, ring) == 0 && run(1000, 1u, ring) == 0);
        GA2T_CHECK(run(INT64_MIN, 1u, ring) == 0 && run(0x7FFFFFFFll, 1u, ring) == 0);
        GA2T_CHECK(run(0x100000000ll, 1u, ring) == 0 && run(0x100000001ll, 1u, ring) == 0);
        GA2T_CHECK(run(static_cast<int64_t>(0xFFFFFFFF00000000ull), 1u, ring) == 0 &&
                   run(static_cast<int64_t>(0xFFFFFFFF00000001ull), 1u, ring) == 0);
        // the count follows the vector: with two entries only 0 and 1 are valid
        setup(2);
        GA2T_CHECK(run(1, 1u, ring) == static_cast<int32_t>(cnt(1)) && run(2, 1u, ring) == 0 && run(3, 1u, ring) == 0);
        setup(0);
        GA2T_CHECK(run(0, 1u, ring) == 0);
        // the selection register goes to the callee as it is: 6 and more, or any upper bit, select nothing
        setup(n);
        GA2T_CHECK(run(1, 6u, ring) == 0 && run(1, 0x100000001ull, ring) == 0 && run(1, 0xFFFFFFFFFFFFFFFFull, ring) == 0);
        GA2T_CHECK(run(1, 1u, ring) == static_cast<int32_t>(cnt(1)));
        // the ring register goes to the callee as it is: ring records (key, word) at self + 0xbc; record 0 of the entry 3 is found
        // in the ring and skipped by the callee
        setup(n);
        W32(kSelf + 0xBC, 0x1234u);
        W32(kSelf + 0xBC + 4, 0x5555u);
        W32(arrAddr(3) + 4, 0x1234u);
        GA2T_CHECK(run(3, 1u, ring) == static_cast<int32_t>(cnt(3)) - 1);
        GA2T_CHECK(run(2, 1u, ring) == static_cast<int32_t>(cnt(2)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76CountEntriesOfIndexedRange);

    // ------------------------------------------------------------------------------------------------ C03477
    int runW76CopyPairOfMatchingSlot()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSlots = 3;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlots = 6;
#else
        constexpr uint32_t kSlots = 4;
#endif
        constexpr uint32_t kObj = 0x00810000u, kTab = 0x00820000u, kOutA = 0x00840000u, kOutB = 0x00840010u;
        // the callee: C07193 (zettai, mugen-2): the words +0x10 / +0x14 of the element base + 4 + 8 index; C03324: +0x20 / +0x24 of
        // base + 8 index; an index of 4 or more gives zeros
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        auto pairAddr = [](uint32_t base, uint32_t index) { return base + 4u + (index << 3) + 0x10u; };
#else
        auto pairAddr = [](uint32_t base, uint32_t index) { return base + (index << 3) + 0x20u; };
#endif
        auto objectOf = [&](uint32_t i) { return kObj + 0x100u * i; };
        auto tableOf = [&](uint32_t i) { return kTab + 0x100u * i; };
        auto setup = [&](const int32_t (&keys)[8], uint32_t presentMask) {
            beginCtx();
            std::memset(mem(kSelf), 0x33, 0x100);
            std::memset(mem(kOutA), 0xEE, 0x20);
            for (uint32_t i = 0; i < 8; ++i)
            {
                // slots beyond the disc's count exist in memory too (a trap for a loop that is too long)
                W32(kSelf + 0x50 + 8 * i, (presentMask >> i) & 1u ? objectOf(i) : 0u);
                W32(objectOf(i) + 8, static_cast<uint32_t>(keys[i]));
                W32(objectOf(i) + 0x10, tableOf(i));
                for (uint32_t k = 0; k < 4; ++k)
                {
                    W32(pairAddr(tableOf(i), k), 0xA0000000u + 0x100u * i + k);
                    W32(pairAddr(tableOf(i), k) + 4u, 0xB0000000u + 0x100u * i + k);
                }
            }
        };
        const int32_t keys[8] = {11, 22, -33, 44, 55, 66, 77, 88};
        auto run = [&](uint64_t key, uint64_t index) {
            return Game_CopyPairOfMatchingSlot_C03477(gptr<void>(kSelf), key, index, gptr<void>(kOutA), gptr<void>(kOutB));
        };
        auto pairIs = [&](uint32_t a, uint32_t b) { return R32(kOutA) == a && R32(kOutB) == b; };
        // each slot of the disc is found by its key; the pair comes from its own table at the index
        setup(keys, 0xFFu);
        for (uint32_t i = 0; i < kSlots; ++i)
            for (uint32_t k = 0; k < 4; ++k)
            {
                W32(kOutA, 0xEEEEEEEEu);
                W32(kOutB, 0xEEEEEEEEu);
                GA2T_CHECK(run(static_cast<uint64_t>(static_cast<int64_t>(keys[i])), k) == 1u);
                GA2T_CHECK(pairIs(0xA0000000u + 0x100u * i + k, 0xB0000000u + 0x100u * i + k));
            }
        // the key is a whole register; the word is read sign-extended (-33 matches only the sign-extended key)
        if (kSlots > 2)
        {
            GA2T_CHECK(run(0xFFFFFFFFFFFFFFDFull, 1) == 1u && pairIs(0xA0000000u + 0x200u + 1u, 0xB0000000u + 0x200u + 1u));
            W32(kOutA, 0xEEEEEEEEu);
            GA2T_CHECK(run(0x00000000FFFFFFDFull, 1) == 0u && R32(kOutA) == 0xEEEEEEEEu);
        }
        W32(kOutB, 0xEEEEEEEEu);
        GA2T_CHECK(run(0x100000000ull + 11u, 0) == 0u && R32(kOutA) == 0xEEEEEEEEu && R32(kOutB) == 0xEEEEEEEEu);
        // no such key, and a key held only by the slot after the last one of the disc
        GA2T_CHECK(run(99u, 0) == 0u && R32(kOutA) == 0xEEEEEEEEu);
        W32(objectOf(kSlots) + 8, 0x777u);
        GA2T_CHECK(run(0x777u, 0) == 0u && R32(kOutA) == 0xEEEEEEEEu);
        W32(objectOf(kSlots) + 8, static_cast<uint32_t>(keys[kSlots]));
        GA2T_CHECK(run(static_cast<uint64_t>(static_cast<int64_t>(keys[kSlots])), 0) == 0u && R32(kOutA) == 0xEEEEEEEEu);
        // the first match wins; empty slots are skipped, also when the key is zero (an empty slot never matches)
        const int32_t same[8] = {0, 5, 0, 9, 5, 5, 5, 5};
        setup(same, 0xFFu);
        W32(kSelf + 0x50, 0u); // slot 0 empty (its object would have matched key 0)
        GA2T_CHECK(run(5u, 2) == 1u && pairIs(0xA0000000u + 0x100u + 2u, 0xB0000000u + 0x100u + 2u));
        W32(kOutA, 0xEEEEEEEEu);
        GA2T_CHECK(run(0u, 2) == 1u && pairIs(0xA0000000u + 0x200u + 2u, 0xB0000000u + 0x200u + 2u)); // slot 2: object 2 has key 0
        W32(kSelf + 0x50 + 8 * 2, 0u);
        W32(kOutA, 0xEEEEEEEEu);
        GA2T_CHECK(run(0u, 2) == 0u && R32(kOutA) == 0xEEEEEEEEu);
        // an index of 4 or more: the callee writes zeros
        setup(keys, 0xFFu);
        GA2T_CHECK(run(22u, 4) == 1u && pairIs(0u, 0u));
        W32(kOutA, 0xEEEEEEEEu);
        W32(kOutB, 0xEEEEEEEEu);
        GA2T_CHECK(run(22u, 100) == 1u && pairIs(0u, 0u));
        // the slot words themselves are never written
        setup(keys, 0xFFu);
        const auto slots = snap(kSelf, 0x100);
        (void)run(keys[1], 1);
        GA2T_CHECK(snap(kSelf, 0x100) == slots);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76CopyPairOfMatchingSlot);

    // ------------------------------------------------------------------------------------------------ C02696
    int runW76CameraViewManagerSlot3()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
        // the listings: the flag owner word, the word its flag bit lives in, the chain word of the holder, the index word
        // (zettai and mugen-2 call Game_GetWord448: +0x448), the limit floats of the chain's object +0x28
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlagOwner = 0x530, kFlagWord = 0xA8, kChain = 0x514, kIndex = 0x448, kLo = 0x7E0, kHi = 0x7E4;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagOwner = 0x5E0, kFlagWord = 0x198, kChain = 0x5C4, kIndex = 0x4F0, kLo = 0x940, kHi = 0x944;
#else
        constexpr uint32_t kFlagOwner = 0x540, kFlagWord = 0x198, kChain = 0x524, kIndex = 0x450, kLo = 0x850, kHi = 0x854;
#endif
        constexpr uint32_t kHolder = 0x00900000u, kCameraTable = 0x00910000u, kList = 0x00920000u, kCameras = 0x00930000u,
                           kFlagObject = 0x00940000u, kChainObject = 0x00950000u, kLimits = 0x00960000u, kGlobalObject = 0x00970000u;
        auto camera = [](uint32_t i) { return kCameras + 0x400u * i; };
        auto setup = [&](uint32_t index) {
            beginCtx();
            std::memset(mem(kSelf), 0x44, 0x100);
            std::memset(mem(kHolder), 0x66, 0x1000);
            W32(kData_Holder_t76, kHolder);
            W32(kData_CameraTable_t76, kCameraTable);
            std::memset(mem(kCameraTable), 0x77, 0x100);
            W32(kCameraTable + 0xC, kList);
            W32(kHolder + kFlagOwner, kFlagObject);
            std::memset(mem(kFlagObject), 0, 0x400);
            W32(kFlagObject + kFlagWord, 1u);
            W32(kHolder + 0x160, kGlobalObject);
            std::memset(mem(kGlobalObject), 0x2A, 0x2000);
            W32(kHolder + kIndex, index);
            W32(kHolder + kChain, kChainObject);
            std::memset(mem(kChainObject), 0, 0x100);
            W32(kChainObject + 0x28, kLimits);
            WF(kLimits + kLo, -1.0f);
            WF(kLimits + kHi, 1.0f);
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(kList + 4 * i, camera(i));
                std::memset(mem(camera(i)), 0, 0x400);
                W32(camera(i) + 0x160, 0x77u);
                W32(camera(i) + 0x164, 0x1111u);
                W32(camera(i) + 0x168, 0x88u);
                W32(camera(i) + 0x16C, 0x99u);
                W32(camera(i) + 0x170, 0x2222u);
                WF(camera(i) + 0x178, 0.0f);
                WF(camera(i) + 0x17C, 0.0f);
                WF(camera(i) + 0x180, 5.0f);
            }
        };
        for (uint32_t index : {2u, 0u, 3u, 1u})
        {
            setup(index);
            const auto holderBefore = snap(kHolder, 0x1000);
            const auto chainBefore = snap(kChainObject, 0x100);
            const auto limitsBefore = snap(kLimits, 0x1000);
            CSLGCameraViewManager_vfn_3(gptr<void>(kSelf));
            // self + 4 takes the word +0x28 of the chain object: the limits pointer; nothing else of self changes
            auto selfExpected = std::vector<uint8_t>(0x100, 0x44);
            std::memcpy(selfExpected.data() + 4, &kLimits, 4);
            GA2T_CHECK(snap(kSelf, 0x100) == selfExpected);
            // Game_SetFlagBit1 sets bit 1 of the flag word of the flag owner
            GA2T_CHECK(R32(kFlagObject + kFlagWord) == 3u);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            // Game_StoreWordAndMaybeClear_C03197(+0x160 object, 1): the word +0x16b0 takes 1, the word +0x16a8 stays
            GA2T_CHECK(R32(kGlobalObject + 0x16B0) == 1u && R32(kGlobalObject + 0x16A8) == 0x2A2A2A2Au);
#else
            GA2T_CHECK(R32(kGlobalObject + 0x16B0) == 0x2A2A2A2Au && R32(kGlobalObject + 0x16A8) == 0x2A2A2A2Au);
#endif
            // Game_SetupCameraAngles_C02709 ran on the camera the index picks: +0x160 / +0x168 / +0x16c cleared, +0x164 the negated
            // wrapped angle (-0.0f), +0x170 the clamped float (5.0f above the upper limit 1.0f); the other cameras are untouched
            for (uint32_t i = 0; i < 4; ++i)
            {
                if (i == index)
                {
                    GA2T_CHECK(R32(camera(i) + 0x160) == 0u && R32(camera(i) + 0x168) == 0u && R32(camera(i) + 0x16C) == 0u);
                    GA2T_CHECK(R32(camera(i) + 0x164) == 0x80000000u && R32(camera(i) + 0x170) == FB(1.0f));
                }
                else
                {
                    GA2T_CHECK(R32(camera(i) + 0x160) == 0x77u && R32(camera(i) + 0x164) == 0x1111u && R32(camera(i) + 0x168) == 0x88u &&
                               R32(camera(i) + 0x16C) == 0x99u && R32(camera(i) + 0x170) == 0x2222u);
                }
            }
            GA2T_CHECK(snap(kHolder, 0x1000) == holderBefore && snap(kChainObject, 0x100) == chainBefore &&
                       snap(kLimits, 0x1000) == limitsBefore);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76CameraViewManagerSlot3);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06835
    int runW76ApplySavedCg()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
        constexpr uint32_t kHolder = 0x00900000u, kObject = 0x00910000u;
        auto setup = [&](uint32_t enabled, uint32_t object) {
            beginCtx();
            std::memset(mem(kSelf), 0x44, 0x200);
            std::memset(mem(kHolder), 0x66, 0x1000);
            W32(kData_Holder_t76, kHolder);
            std::memset(mem(kObject), 0, 0x100);
            W32(kObject + 8, 0u);          // kind 0
            W32(kObject + 0x10, 0x00000002u); // flags
            W32(kObject + 0x38, 0xAB123456u);
            W32(kObject + 0x70, 0x99u);
            W32(kObject + 0x74, 0x9999u);
            W32(kSelf + 0x168, enabled);
            W32(kSelf + 0x160, object);
        };
        // enabled: Cg_SetVisible sets bit 29, Cg_Start (mode 1, t = 0.0f) clears bit 1, sets bits 29 and 0, clears +0x70, stores t at
        // +0x74 and keeps the low 24 bits of +0x38; then +0x16c takes the value
        for (uint32_t enabled : {1u, 0x80000000u, 0xFFFFFFFFu, 0x100u})
        {
            setup(enabled, kObject);
            GA2T_CHECK(Game_ApplySavedCg_C06835(gptr<void>(kSelf), 0xDEADBEEFu) == 0); // Cg_Start of a kind 0 object returns 0
            GA2T_CHECK(R32(kObject + 0x10) == 0x20000001u && R32(kObject + 0x38) == 0x00123456u);
            GA2T_CHECK(R32(kObject + 0x70) == 0u && R32(kObject + 0x74) == 0u);
            GA2T_CHECK(R32(kSelf + 0x16C) == 0xDEADBEEFu && R32(kSelf + 0x168) == enabled && R32(kSelf + 0x160) == kObject);
            GA2T_CHECK(R32(kSelf + 0x170) == 0x44444444u && R32(kSelf + 0x164) == 0x44444444u);
        }
        // not enabled: nothing is written
        setup(0u, kObject);
        const auto objectBefore = snap(kObject, 0x100);
        const auto selfBefore = snap(kSelf, 0x200);
        GA2T_CHECK(Game_ApplySavedCg_C06835(gptr<void>(kSelf), 0x12345678u) == 0);
        GA2T_CHECK(snap(kObject, 0x100) == objectBefore && snap(kSelf, 0x200) == selfBefore);
        // no object: the value is stored all the same
        setup(1u, 0u);
        GA2T_CHECK(Game_ApplySavedCg_C06835(gptr<void>(kSelf), 0x0BADF00Du) == -1); // Cg_Start of no object returns -1
        GA2T_CHECK(R32(kSelf + 0x16C) == 0x0BADF00Du);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76ApplySavedCg);
#endif

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02172
    int runW76ResetSceneObject()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
        constexpr uint32_t kHolder = 0x00900000u, kRecordA = 0x00910000u, kRecordB = 0x00911000u, kRecordC = 0x00912000u;
        auto setup = [&](uint32_t kind, int32_t gameIndex) {
            beginCtx();
            std::memset(mem(kSelf), 0x44, 0x800);
            std::memset(mem(kHolder), 0x66, 0x1000);
            W32(kData_Holder_t76, kHolder);
            W32(kSelf + 0x170, kind);
            W32(kHolder + 0x5FC, static_cast<uint32_t>(gameIndex));
            // the table at +0x178: entry 2 is the record A, entry 0 the record B, entry -1 (the word +0x174) the record C
            W32(kHolder + 0x178 + 4 * 2, kRecordA);
            W32(kHolder + 0x178, kRecordB);
            W32(kHolder + 0x174, kRecordC);
            for (uint32_t r : {kRecordA, kRecordB, kRecordC})
            {
                std::memset(mem(r), 0, 0x1000);
                W32(r + 0xBA4, 0xAB000000u + r);
            }
        };
        const float x = 1.5f, y = -2.25f, z = -0.0f;
        auto check = [&](uint32_t phase, uint32_t kind, int32_t gameIndex, bool clearsA) {
            setup(kind, gameIndex);
            // the fields the function writes hold something else first
            for (uint32_t off : {0x720u, 0x240u, 0x36Cu, 0x360u})
                W32(kSelf + off, 0x7777u);
            Game_ResetSceneObject_C02172(x, y, z, gptr<void>(kSelf), phase);
            GA2T_CHECK(R32(kSelf + 0x35C) == phase);
            GA2T_CHECK(R32(kSelf + 0x370) == FB(x) && R32(kSelf + 0x374) == FB(y) && R32(kSelf + 0x378) == FB(z));
            GA2T_CHECK(R32(kSelf + 0x720) == 0u && R32(kSelf + 0x240) == 0u && R32(kSelf + 0x36C) == 0u);
            GA2T_CHECK(R32(kSelf + 0x360) == 0u && R32(kSelf + 0x368) == kSelf);
            GA2T_CHECK(R32(kSelf + 0x170) == kind);
            // Game_StepSceneState_C02146: phase 1 gives the state 1, an unknown phase leaves +0x354
            GA2T_CHECK(R32(kSelf + 0x354) == (phase == 1u ? 1u : 0x44444444u));
            GA2T_CHECK(R32(kRecordA + 0xBA4) == (clearsA ? 0u : 0xAB000000u + kRecordA));
            // only the record of the positive game index is ever looked at
            GA2T_CHECK(R32(kRecordB + 0xBA4) == 0xAB000000u + kRecordB && R32(kRecordC + 0xBA4) == 0xAB000000u + kRecordC);
        };
        check(7u, 3u, 2, true);
        check(1u, 3u, 2, true);
        check(0x80000000u, 3u, 2, true);
        check(7u, 0xEu, 2, false);
        check(7u, 0u, 2, false);
        check(7u, 4u, 2, false);
        check(7u, 3u, 0, false);
        check(7u, 3u, -1, false);
        check(7u, 3u, static_cast<int32_t>(0x80000000u), false);
        // a missing record: nothing to clear, nothing written to the table
        setup(3u, 2);
        W32(kHolder + 0x178 + 4 * 2, 0u);
        Game_ResetSceneObject_C02172(x, y, z, gptr<void>(kSelf), 7u);
        GA2T_CHECK(R32(kRecordA + 0xBA4) == 0xAB000000u + kRecordA && R32(kSelf + 0x368) == kSelf);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76ResetSceneObject);

    // ------------------------------------------------------------------------------------------------ C03823
    int runW76SelectMaterialByMode()
    {
        CtxGuard76 guard;
        const int before = counters().failures;
        constexpr uint32_t kMaterial = 0x00900000u;
        auto setup = [&]() {
            beginCtx();
            std::memset(mem(kMaterial), 0xAA, 0x100);
            W32(kData_MaterialGlobal_t76, kMaterial);
        };
        // a zero event word: the selector 7 (mode <= 0) or 9 (mode > 0, a whole signed register) lands in +0x54, zero in +0x58, a
        // zero byte in +0x5c; the result is 3 on every path
        struct Case { int64_t mode; uint32_t selector; };
        const Case cases[] = {{0, 7}, {1, 9}, {-1, 7}, {0x7FFFFFFF, 9}, {0xFFFFFFFFll, 9}, {0x100000000ll, 9}, {INT64_MIN, 7},
                              {static_cast<int64_t>(0xFFFFFFFF00000001ull), 7}, {INT64_MAX, 9}, {0x80000000ll, 9}};
        for (const Case &c : cases)
        {
            setup();
            GA2T_CHECK(Game_SelectMaterialByMode_C03823(0x1111u, 0x2222u, 0u, c.mode) == 3u);
            GA2T_CHECK(R32(kMaterial + 0x54) == c.selector && R32(kMaterial + 0x58) == 0u && *mem(kMaterial + 0x5C) == 0u);
            GA2T_CHECK(R32(kMaterial + 0x50) == 0xAAAAAAAAu && *mem(kMaterial + 0x5D) == 0xAAu);
        }
        // a non-zero event word (any bit of the register): nothing is touched
        for (uint64_t word : {1ull, 0x100000000ull, 0x80000000ull, 0xFFFFFFFFFFFFFFFFull})
        {
            setup();
            const auto materialBefore = snap(kMaterial, 0x100);
            GA2T_CHECK(Game_SelectMaterialByMode_C03823(0u, 0u, word, 5) == 3u);
            GA2T_CHECK(snap(kMaterial, 0x100) == materialBefore);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW76SelectMaterialByMode);
#endif
} // namespace tests
GA2_END_DISC_NS
