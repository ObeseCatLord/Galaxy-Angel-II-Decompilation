// Art-free tests of the wave t51 natives (compiled once per disc). Every function is run from a prepared state and compared with a
// model written from its instruction listing. The callees' documented effects: Common_ReplaceReference_C00617 stores the value at
// +0x28 of an object whose word +8 is zero and adds one to the word +0x18 of the value; Cg_SetBit30 sets or clears bit 30 of the
// word +0x10. (Neither uses its first argument, so the manager word +0x20 / +4 of the owner is not observable here.)
#include "ga2gen.h"

#include "ga2/data_addr_wave_t51.h"
#include "ga2/ee.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kRegion = 0x00800000u;
        constexpr uint32_t kRegionSize = 0x00100000u;
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kObjs = 0x00840000u; // objects, 0x100 apart
        constexpr uint32_t kVals = 0x00860000u; // referenced values, 0x100 apart
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t obj(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t val(uint32_t k) { return kVals + 0x100u * k; }

        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
        }
        // 64 objects (kind 0, no reference held, a marker in the flag word) and 64 referenced values (counter word +0x18).
        void fillObjects()
        {
            for (uint32_t k = 0; k < 64; ++k)
            {
                W32(obj(k) + 0x10, 0x00000010u + k);
                W32(val(k) + 0x18, 5u + k);
            }
        }
        // Runs `model` on the prepared state, restores it and runs `run`; true when both leave the same bytes. `changed` receives
        // the number of bytes the model changed.
        bool sameAsModel(const std::function<void()> &model, const std::function<void()> &run, int *changed = nullptr)
        {
            const auto before = snap();
            model();
            const auto expected = snap();
            restore(before);
            run();
            const auto got = snap();
            if (changed)
            {
                *changed = 0;
                for (size_t i = 0; i < before.size(); ++i)
                    *changed += before[i] != expected[i];
            }
            return got == expected;
        }
        // The documented effects of the callees.
        void repl(uint32_t o, uint32_t v)
        {
            if (o == 0 || R32(o + 8) != 0)
                return;
            W32(o + 0x28, v);
            if (v != 0)
                W32(v + 0x18, R32(v + 0x18) + 1u);
        }
        void bit30(uint32_t o, bool on)
        {
            if (o == 0)
                return;
            W32(o + 0x10, on ? (R32(o + 0x10) | 0x40000000u) : (R32(o + 0x10) & 0xBFFFFFFFu));
        }

        // ------------------------------------------------------------------------------------------------ C01030
        // The numbers of the listings: groups, selector word, match words, value array, and the data tables.
        struct GroupForm
        {
            uint32_t groups;
            uint32_t selector;
            uint32_t match;
            uint32_t values;
            uint32_t count, first, start, pair;
            uint32_t record; // 0: no group with records
            uint32_t listWords;  // words of the object list the case fills (they stay below the value array)
            uint32_t valueWords; // words of the value array the case fills (they stay below the selector)
        };

        int groupCase(const GroupForm &f, const uint32_t *counts, const uint32_t *firsts, const uint32_t *starts, const uint32_t *pairs,
                       const uint32_t *records, int32_t selector, int32_t matchBase)
        {
            std::memset(mem(kRegion), 0, kRegionSize);
            fillObjects();
            for (uint32_t g = 0; g < f.groups; ++g)
            {
                W32(f.count + 4 * g, counts[g]);
                W32(f.first + 4 * g, firsts[g]);
                W32(f.start + 4 * g, starts[g]);
            }
            for (uint32_t i = 0; i < 2 * f.groups; ++i)
                W32(f.pair + 4 * i, pairs[i]);
            if (f.record)
                for (uint32_t i = 0; i < 4; ++i)
                    W32(f.record + 4 * i, records[i]);
            W32(kSelf + 0x20, 0x1111u);
            for (uint32_t k = 0; k < f.listWords; ++k)
                W32(kSelf + 0x28 + 4 * k, obj(k));
            for (uint32_t x = 0; x < f.valueWords; ++x)
                W32(kSelf + f.values + 4 * x, val(x));
            W32(kSelf + f.selector, static_cast<uint32_t>(selector));
            for (uint32_t g = 0; g < f.groups; ++g)
                W32(kSelf + f.match + 4 * g, static_cast<uint32_t>(matchBase + static_cast<int32_t>(g % 3u)));
            int changed = 0;
            const bool same = sameAsModel(
                [&] {
                    const auto listObj = [&](uint32_t index) { return R32(kSelf + 0x28 + 4 * index); };
                    for (uint32_t g = 0; g < f.groups; ++g)
                    {
                        for (uint32_t i = 0; i < 3; ++i)
                            bit30(listObj(firsts[g] + i), static_cast<int32_t>(R32(kSelf + f.selector)) == static_cast<int32_t>(g));
                        if (f.record && g == 4)
                        {
                            for (int32_t j = 0; j < static_cast<int32_t>(counts[g]); ++j)
                            {
                                const uint32_t a = listObj(records[2 * j]);
                                const uint32_t b = listObj(records[2 * j + 1]);
                                if (static_cast<int32_t>(R32(kSelf + f.match + 4 * g)) == j)
                                {
                                    bit30(b, true);
                                    bit30(a, false);
                                }
                                else
                                {
                                    bit30(a, true);
                                    bit30(b, false);
                                }
                            }
                            continue;
                        }
                        for (int32_t j = 0; j < static_cast<int32_t>(counts[g]); ++j)
                        {
                            const uint32_t pick = pairs[2 * g + (j != 0 ? 1 : 0)] +
                                                  (static_cast<int32_t>(R32(kSelf + f.match + 4 * g)) == j ? 1u : 0u);
                            repl(listObj(starts[g] + j), R32(kSelf + f.values + 4 * pick));
                        }
                    }
                },
                [&] { Game_UpdateGroupReferences_C01030(gptr<void>(kSelf)); }, &changed);
            GA2T_CHECK(same);
            return changed;
        }

        void testGroups()
        {
            begin();
#if GA2_FAMILY_IS(A)
            // zettai, mugen-2: eight groups; selector +0x12c, match +0x130, values +0x10c
            const GroupForm f{8, 0x12C, 0x130, 0x10C, kData_Count8_C01030, kData_First8_C01030, kData_Start8_C01030, kData_Pair8_C01030, 0,
                              40, 8};
            // separate three-object windows; groups 1 and 4 without replacements
            static const uint32_t counts1[8] = {2, 0, 3, 1, 0, 2, 4, 1};
            static const uint32_t firsts1[8] = {0, 3, 6, 9, 12, 15, 18, 21};
            static const uint32_t starts1[8] = {24, 26, 26, 29, 30, 30, 32, 36};
            static const uint32_t pairs1[16] = {0, 1, 2, 3, 1, 0, 3, 2, 1, 1, 2, 0, 4, 5, 3, 3};
            // overlapping flag windows (the later group wins); counts that are negative as signed words are skipped
            static const uint32_t counts2[8] = {1, 0xFFFFFFFFu, 2, 0x80000000u, 3, 1, 2, 2};
            static const uint32_t firsts2[8] = {0, 2, 3, 3, 7, 9, 11, 13};
            static const uint32_t starts2[8] = {20, 21, 22, 22, 24, 27, 28, 30};
            static const uint32_t pairs2[16] = {0, 1, 1, 0, 2, 3, 3, 3, 0, 5, 4, 1, 2, 2, 5, 6};
            for (int32_t sel : {0, 1, 3, 7, 8, -1})
                for (int32_t matchBase : {-1, 0, 1})
                {
                    GA2T_CHECK(groupCase(f, counts1, firsts1, starts1, pairs1, nullptr, sel, matchBase) > 8);
                    GA2T_CHECK(groupCase(f, counts2, firsts2, starts2, pairs2, nullptr, sel, matchBase) > 4);
                }
#else
            // mugen-1, eigou-1, eigou-2: five groups; selector +0xac, match +0xb0, values +0x9c, records in group 4
            const GroupForm f{5, 0xAC, 0xB0, 0x9C, kData_Count5_C01030, kData_First5_C01030, kData_Start5_C01030, kData_Pair5_C01030,
                              kData_Record5_C01030, 29, 4};
            // the tables of the disc (counts 3 2 2 3 2, group 4 has two records)
            static const uint32_t counts1[6] = {3, 2, 2, 3, 2, 0};
            static const uint32_t firsts1[6] = {0, 3, 6, 9, 12, 0};
            static const uint32_t starts1[6] = {15, 18, 20, 22, 25, 0};
            static const uint32_t pairs1[10] = {0, 0, 2, 2, 2, 2, 0, 0, 0, 0};
            static const uint32_t records1[4] = {0x19, 0x1B, 0x1A, 0x1C};
            // other values: no replacements in group 0, overlapping flag windows, other records
            static const uint32_t counts2[6] = {0, 1, 4, 2, 2, 0};
            static const uint32_t firsts2[6] = {0, 1, 2, 3, 12, 0};
            static const uint32_t starts2[6] = {15, 15, 16, 20, 25, 0};
            static const uint32_t pairs2[10] = {1, 2, 0, 2, 1, 0, 2, 1, 0, 1};
            static const uint32_t records2[4] = {0x05, 0x06, 0x1A, 0x19};
            for (int32_t sel : {0, 1, 2, 3, 4, 5, 9, -1})
                for (int32_t matchBase : {-1, 0, 1, 2})
                {
                    GA2T_CHECK(groupCase(f, counts1, firsts1, starts1, pairs1, records1, sel, matchBase) > 8);
                    GA2T_CHECK(groupCase(f, counts2, firsts2, starts2, pairs2, records2, sel, matchBase) > 4);
                }
            // group 4 with a record count of one: the second record is not touched
            {
                static const uint32_t counts3[6] = {1, 0, 0, 0, 1, 0};
                static const uint32_t firsts3[6] = {0, 3, 6, 9, 12, 0};
                static const uint32_t starts3[6] = {15, 18, 20, 22, 25, 0};
                static const uint32_t pairs3[10] = {0, 1, 0, 0, 0, 0, 0, 0, 0, 0};
                GA2T_CHECK(groupCase(f, counts3, firsts3, starts3, pairs3, records1, 4, 0) > 3);
                GA2T_CHECK(groupCase(f, counts3, firsts3, starts3, pairs3, records1, 4, 5) > 3);
            }
#endif
        }

        // ------------------------------------------------------------------------------------------------ C01128
        // The numbers of the listings (zettai, mugen-1, mugen-2, eigou-2: A and B; eigou-1: C).
        struct SelectionForm
        {
            uint32_t selected;  // word compared with the slot number
            uint32_t step;      // word n
            uint32_t level;     // word m
            uint32_t records;   // pointer to the record header
            int32_t ring;       // modulus of the two ring words
            uint32_t ringOff;   // ring words at (self + 0xc) + ringOff + 4 index
            uint32_t digitOff;  // digit words at (self + 0xc) + digitOff + 4 index
            uint32_t stride;    // record size
            uint32_t recValue;  // value word in a record
            uint32_t valueEnd;  // end of the value words the case fills
            bool headerByStep;  // header at pointer + 0x10 n + 8 (else pointer + 0x28)
        };

        constexpr uint32_t kTable = 0x00830000u;
        constexpr uint32_t kRecs = 0x00890000u;

        uint32_t wordFor(uint32_t selfOffset) { return R32(kSelf + selfOffset); }

        void selectionCase(const SelectionForm &f, int32_t n, int32_t m, uint32_t flagWord, int32_t sel, int32_t numerator,
                           int32_t divisor, int32_t count, int *changedOut)
        {
            std::memset(mem(kRegion), 0, kRegionSize);
            fillObjects();
            W32(kSelf + 4, 0x2222u);
            W32(kSelf + 8, flagWord);
            for (uint32_t i = 0; i < 6; ++i)
            {
                W32(kSelf + 0x48 + 4 * i, obj(i));
                W32(kSelf + 0x18 + 4 * i, obj(20 + i));
                W32(kSelf + 0x30 + 4 * i, obj(30 + i));
                W32(kSelf + 0x60 + 4 * i, obj(40 + i));
            }
            for (uint32_t k = 0; k < 8; ++k)
                W32(kSelf + 0x78 + 4 * k, obj(10 + k));
            for (uint32_t off = 0x9C; off < f.valueEnd; off += 4)
                W32(kSelf + off, val((off - 0x9C) / 4));
            W32(kSelf + f.selected, static_cast<uint32_t>(sel));
            W32(kSelf + f.step, static_cast<uint32_t>(n));
            W32(kSelf + f.level, static_cast<uint32_t>(m));
            W32(kSelf + f.records, kTable);
            const uint32_t header = f.headerByStep ? kTable + 0x10u * static_cast<uint32_t>(n) + 8u : kTable + 0x28u;
            W32(header, static_cast<uint32_t>(count));
            W32(header + 4, static_cast<uint32_t>(numerator));
            W32(header + 8, static_cast<uint32_t>(divisor));
            W32(header + 0xC, kRecs);
            for (int32_t j = -80; j < 60; ++j)
            {
                const uint32_t r = kRecs + static_cast<uint32_t>(static_cast<int32_t>(f.stride) * j);
                const int32_t h4 = ((j % 5) + 5) % 5 - 1;     // -1 .. 3
                static const int32_t h6s[4] = {-2, 0, 1, 5};
                const int32_t h6 = h6s[(((j / 3) % 4) + 4) % 4];
                std::memcpy(mem(r + 4), &h4, 2);
                std::memcpy(mem(r + 6), &h6, 2);
                W32(r + f.recValue, val(32 + (static_cast<uint32_t>(j) & 15u)));
            }
            int changed = 0;
            const bool same = sameAsModel(
                [&] {
                    // 1. the six slots
                    for (uint32_t i = 0; i < 6; ++i)
                        bit30(wordFor(0x48 + 4 * i), flagWord != 0 && static_cast<int32_t>(wordFor(f.selected)) == static_cast<int32_t>(i));
                    const auto at = [&](int64_t index, uint32_t offset) {
                        return R32(static_cast<uint32_t>(kSelf + 0xC + offset + 4 * index));
                    };
                    // 2. ring and digit words
                    repl(wordFor(0x78), at(n, 0x90));
                    repl(wordFor(0x7C), at((static_cast<int64_t>(n) + f.ring - 1) % f.ring, f.ringOff));
                    repl(wordFor(0x80), at((static_cast<int64_t>(n) + 1) % f.ring, f.ringOff));
                    const int64_t level1 = static_cast<int64_t>(m) + 1;
                    repl(wordFor(0x90), at(level1 % 10, f.digitOff));
                    repl(wordFor(0x94), at(level1 / 10, f.digitOff));
                    bit30(wordFor(0x94), level1 / 10 > 0);
                    // 3. the records
                    const uint32_t hdr = f.headerByStep ? R32(kSelf + f.records) + 0x10u * static_cast<uint32_t>(n) + 8u
                                                        : R32(kSelf + f.records) + 0x28u;
                    const int32_t total = static_cast<int32_t>(R32(hdr));
                    int32_t k = 0;
                    for (int64_t j = 6 * static_cast<int64_t>(m); k < 6 && j < total; ++j, ++k)
                    {
                        const uint32_t r = R32(hdr + 0xC) + static_cast<uint32_t>(static_cast<int64_t>(f.stride) * j);
                        int16_t h4, h6;
                        std::memcpy(&h4, mem(r + 4), 2);
                        std::memcpy(&h6, mem(r + 6), 2);
                        repl(wordFor(0x30 + 4 * k), R32(r + f.recValue));
                        bit30(wordFor(0x30 + 4 * k), h6 > 0);
                        bit30(wordFor(0x18 + 4 * k), true);
                        bit30(wordFor(0x60 + 4 * k), h4 >= 2 && h6 > 0);
                    }
                    for (; k < 6; ++k)
                    {
                        bit30(wordFor(0x18 + 4 * k), false);
                        bit30(wordFor(0x30 + 4 * k), false);
                        bit30(wordFor(0x60 + 4 * k), false);
                    }
                    // 4. the percentage
                    const int32_t dividend = static_cast<int32_t>(100u * static_cast<uint32_t>(numerator));
                    int32_t percent = divisor == 0 ? (dividend < 0 ? 1 : -1) : static_cast<int32_t>(static_cast<int64_t>(dividend) / divisor);
                    if (percent == 0)
                        percent = numerator > 0 ? 1 : 0;
                    bit30(wordFor(0x8C), percent == 100);
                    if (percent >= 10)
                    {
                        bit30(wordFor(0x88), true);
                        repl(wordFor(0x88), at((static_cast<int64_t>(percent) / 10) % 10, f.digitOff));
                    }
                    else
                        bit30(wordFor(0x88), false);
                    repl(wordFor(0x84), at(static_cast<int64_t>(percent) % 10, f.digitOff));
                },
                [&] { Game_UpdateSelectionReferences_C01128(gptr<void>(kSelf)); }, &changed);
            GA2T_CHECK(same);
            if (changedOut)
                *changedOut = changed;
        }

        void testSelection()
        {
            begin();
#if GA2_FAMILY_IS(C)
            const SelectionForm f{0x114, 0x104, 0x10C, 0x11C, 8, 0xB0, 0xD0, 0x150, 0x14C, 0x104, false};
#else
            const SelectionForm f{0x100, 0xF4, 0xF8, 0x108, 6, 0xA8, 0xC0, 300, 0x128, 0xF4, true};
#endif
            // (numerator word, divisor word): 70, 100, 0 (with a zero and a positive numerator), 5, 11, 150, 714, -166, a divisor
            // of zero (quotient -1, or 1 for a negative dividend; no runtime here, so the break itself is not run) and
            // INT_MIN / -1
            static const int32_t pairs[][2] = {{7, 10}, {1, 1}, {0, 5}, {3, 1000}, {1, 20}, {11, 100}, {3, 2}, {50, 7}, {-5, 3},
                                               {4, 0}, {-4, 0}, {0x20000000, -1}, {9, 10}, {0, 0}};
            constexpr size_t kPairs = sizeof(pairs) / sizeof(pairs[0]);
            size_t pairIndex = 0;
            int changed = 0;
            for (int32_t n : {0, 1, 5, -4, 7})
                for (int32_t m : {0, 1, 2, 9, 10, -1, -12})
                    for (uint32_t flagWord : {0u, 0x80000000u})
                    {
                        const int32_t sel = static_cast<int32_t>((pairIndex + static_cast<size_t>(n + 4)) % 8u) - 1;
                        const auto &p = pairs[pairIndex++ % kPairs];
                        selectionCase(f, n, m, flagWord, sel, p[0], p[1], 8, &changed);
                        GA2T_CHECK(changed > 10);
                    }
            // every (numerator, divisor) pair at a fixed state, with another record count (the loop ends at the count, 3 records)
            for (const auto &p : pairs)
                for (int32_t count : {8, 3, 0, 6})
                {
                    selectionCase(f, 1, 0, 1u, 2, p[0], p[1], count, &changed);
                    GA2T_CHECK(changed > 10);
                }
        }
    } // namespace

    int runWt51()
    {
        installArena();
        const int before = counters().failures;
        if constexpr (kOnDisc_Game_UpdateGroupReferences_C01030)
            testGroups();
        if constexpr (kOnDisc_Game_UpdateSelectionReferences_C01128)
            testSelection();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt51);
} // namespace tests
GA2_END_DISC_NS
