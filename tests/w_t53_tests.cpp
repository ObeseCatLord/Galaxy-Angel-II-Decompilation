// Art-free tests of the wave t53 natives (compiled once per disc). Expected values are worked out from the instruction
// listings (dossiers), not from the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t53.h"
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
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
    }

    int runW53Search()
    {
        installArena();
        const int before = counters().failures;

        // C03905 (all discs, one listing): records of 0x60 bytes at kRecs, lists at self + 0x1620 + 8 * u
        {
            constexpr uint32_t kSelf = 0x00800000u, kRecs = 0x00810000u;
            W32(kSelf + 0x1614, kRecs);
            const float xs[6] = {10.0f, 3.0f, -4.0f, 3.0f, 0.5f, 100.0f};
            const float zs[6] = {10.0f, 4.0f, 0.0f, 4.0f, 0.5f, 100.0f};
            for (int i = 0; i < 6; ++i)
            {
                WF(kRecs + 0x60u * i + 0x10, xs[i]);
                WF(kRecs + 0x60u * i + 0x18, zs[i]);
            }
            // list 0: records 0..5; list 1: records 2..4; list 2: empty (first 3, last 2); list 3: record 5 only
            W32(kSelf + 0x1620, 0); W32(kSelf + 0x1624, 5);
            W32(kSelf + 0x1628, 2); W32(kSelf + 0x162C, 4);
            W32(kSelf + 0x1630, 3); W32(kSelf + 0x1634, 2);
            W32(kSelf + 0x1638, 5); W32(kSelf + 0x163C, 5);
            const gptr<void> s(kSelf);
            // point (0, 0): squared distances 200, 25, 16, 25, 0.5, 20000
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(0.0f, 0.0f, 100.0f, s, 0) == 4);
            // radius 5 -> limit 25: record 1 (25 <= 25), record 2 (16), record 3 (25 > 16 no), record 4 (0.5) wins
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(0.0f, 0.0f, 5.0f, s, 0) == 4);
            // list 1 (records 2..4) from (0,0): 16, 25, 0.5 -> 4; without record 4 (radius 4: limit 16) -> 2 (16 <= 16)
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(0.0f, 0.0f, 4.0f, s, 1) == 4);
            // a tie: point (3, 4): records 1 and 3 are both at 0; the later one wins (<=)
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(3.0f, 4.0f, 1.0f, s, 0) == 3);
            // tie against the limit only: point (-4, 0), r = 0 on list 1: only record 2 is at distance 0
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(-4.0f, 0.0f, 0.0f, s, 1) == 2); // r = 0: only distance 0 qualifies
            // nothing within the radius: -1
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(50.0f, 50.0f, 1.0f, s, 0) == -1);
            // empty range
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(0.0f, 0.0f, 100.0f, s, 2) == -1);
            // single record list 3
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(100.0f, 100.0f, 0.0f, s, 3) == 5);
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(99.0f, 100.0f, 0.5f, s, 3) == -1);
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(99.0f, 100.0f, 1.0f, s, 3) == 5);
            // list numbers >= 4 (unsigned, 64 bit): -1 even with a valid low part
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(0.0f, 0.0f, 100.0f, s, 4) == -1);
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(0.0f, 0.0f, 100.0f, s, 0x100000000ull) == -1);
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(0.0f, 0.0f, 100.0f, s, 0xFFFFFFFFFFFFFFFFull) == -1);
            // a negative first index (signed compare): list 0 = records -1..0, point (10, 10), r = 0 -> record 0 (d = 0)
            W32(kSelf + 0x1620, 0xFFFFFFFFu); W32(kSelf + 0x1624, 0);
            WF(kRecs - 0x60 + 0x10, 1.0f);
            WF(kRecs - 0x60 + 0x18, 0.0f);
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(10.0f, 10.0f, 0.0f, s, 0) == 0);
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(1.0f, 0.0f, 0.0f, s, 0) == -1); // record -1 is the exact hit
            GA2T_CHECK(Game_FindNearestRecordInRange_C03905(1.0f, 0.0f, 0.0f, s, 0) != 0);
        }

#if GA2_DISC_IS(EIGOU_1)
        // C01677 (eigou-1): table pointer in kData_GameHolder_t53, 100 slots at +0x178, id at entry +0x170, value at +0x758
        {
            constexpr uint32_t kTab = 0x00900000u, kEnt = 0x00910000u;
            auto entry = [](int n) { return kEnt + 0x1000u * static_cast<uint32_t>(n); };
            auto setEntry = [&](int n, uint32_t id, uint32_t value) {
                W32(entry(n) + 0x170, id);
                W32(entry(n) + 0x758, value);
            };
            auto slot = [&](int k, int n) { W32(kTab + 0x178u + 4u * static_cast<uint32_t>(k), n ? entry(n) : 0u); };
            W32(kData_GameHolder_t53, kTab);
            // nothing in the table: 0
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == 0);
            // entries with ids 0 and 7 only: not counted
            setEntry(1, 0, 50);
            setEntry(2, 7, 60);
            slot(0, 1);
            slot(1, 2);
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == 0);
            // ids 1..4 found (id 3 negative counts as 0), the duplicate of id 2 is ignored, id 5 sits in slot 100 (not scanned)
            setEntry(3, 1, 10);
            setEntry(4, 2, 20);
            setEntry(5, 2, 1000);
            setEntry(6, 3, 0xFFFFFFFBu); // -5
            setEntry(7, 4, 17);
            setEntry(8, 5, 500);
            slot(2, 3);
            slot(4, 4);
            slot(6, 5);
            slot(7, 6);
            slot(99, 7);
            slot(100, 8);
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == 11); // (10 + 20 + 0 + 17) / 4
            // slot 99 is the last one scanned; moving id 4 to slot 100 loses it: (10 + 20 + 0) / 3
            slot(99, 0);
            slot(100, 7);
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == 10);
            // all six ids: 6, 12, 18, 24, 30, 36 -> 126 / 6 = 21
            slot(100, 0);
            for (int id = 1; id <= 6; ++id)
            {
                setEntry(10 + id, static_cast<uint32_t>(id), static_cast<uint32_t>(6 * id));
                slot(20 + id, 10 + id);
            }
            slot(2, 0); slot(4, 0); slot(6, 0); slot(7, 0);
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == 21);
            // a single value of 100000
            for (int id = 2; id <= 6; ++id)
                slot(20 + id, 0);
            setEntry(11, 1, 100000);
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == 100000);
            // the sum wraps: two values of 0x7ffffffe -> sum -4, mean -2 (the negative branch: -2 - 0.5 truncates to -2)
            slot(22, 12);
            setEntry(11, 1, 0x7FFFFFFEu);
            setEntry(12, 2, 0x7FFFFFFEu);
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == -2);
            // 0x7fffffff twice: sum -2, mean -1
            setEntry(11, 1, 0x7FFFFFFFu);
            setEntry(12, 2, 0x7FFFFFFFu);
            GA2T_CHECK(Game_MeanOfFoundEntryWords_C01677() == -1);
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53Search);
} // namespace tests
GA2_END_DISC_NS
