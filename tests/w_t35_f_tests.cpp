// Tests of the wave t35 natives, part f: group list rebuild with Cg marks (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/field.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffA = 0x184u, kOffB = 0x3ecu, kOffC = 0x208u;
        constexpr uint32_t kColor3 = 0xff00ff00u; // (a, b, c, d) = (0, 0xff, 0, 0xff)
#else
        constexpr uint32_t kOffA = 0x180u, kOffB = 0x3bcu, kOffC = 0x204u;
        constexpr uint32_t kColor3 = 0xff0000ffu; // (0, 0, 0xff, 0xff)
#endif
        constexpr uint32_t kColor0 = 0xff0000ffu, kColor2 = 0xffffff00u, kColorNone = 0u;
        constexpr uint32_t S = 0x001a0000u, kMgr = 0x001a8000u, kMarkA = 0x001a9000u, kMarkB = 0x001a9100u, kObjects = 0x001b0000u;

        uint32_t objectOf(int group, int j) { return kObjects + static_cast<uint32_t>(group * 8 + j) * 0x1000u; }
        uint32_t entryAddr(int group, int j) { return S + 8 + static_cast<uint32_t>(group * 0x27 + j) * 0x20u + 0x70u; }

        void makeObject(uint32_t o, bool a, bool b, int32_t c)
        {
            wr(o + kOffA, a ? 1u : 0u);
            wr(o + kOffB, b ? 1u : 0u);
            wr(o + kOffC, static_cast<uint32_t>(c));
        }

        void setup(const int (&counts)[4], int cur, int32_t word74)
        {
            installArena();
            wr(S + 0x48, kMgr);
            wr(S + 0x60, kMarkA);
            wr(S + 0x64, kMarkB);
            for (int g = 0; g < 4; ++g)
                wr(S + 0x13f8 + 4u * g, static_cast<uint32_t>(counts[g]));
            // group 0: valid, invalid (word A is 0), valid
            wr(entryAddr(0, 0), objectOf(0, 0));
            makeObject(objectOf(0, 0), true, true, 1);
            wr(entryAddr(0, 1), objectOf(0, 1));
            makeObject(objectOf(0, 1), false, true, 1);
            wr(entryAddr(0, 2), objectOf(0, 2));
            makeObject(objectOf(0, 2), true, true, 100);
            // group 2: valid, null entry (the word at 0x180 of address 0 is read first; it is non-zero here)
            wr(entryAddr(2, 0), objectOf(2, 0));
            makeObject(objectOf(2, 0), true, true, 7);
            wr(entryAddr(2, 1), 0u);
            wr(kOffA, 1u);
            wr(kOffB, 1u);
            wr(kOffC, 1u);
            // group 3: B zero, C zero, C negative, valid
            wr(entryAddr(3, 0), objectOf(3, 0));
            makeObject(objectOf(3, 0), true, false, 5);
            wr(entryAddr(3, 1), objectOf(3, 1));
            makeObject(objectOf(3, 1), true, true, 0);
            wr(entryAddr(3, 2), objectOf(3, 2));
            makeObject(objectOf(3, 2), true, true, -5);
            wr(entryAddr(3, 3), objectOf(3, 3));
            makeObject(objectOf(3, 3), true, true, 9);
            wr(S + 0x1688, static_cast<uint32_t>(cur));
            wr(S + 0x74, static_cast<uint32_t>(word74));
            // stale counters and lists (rebuilt)
            for (int g = 0; g < 4; ++g)
                wr(S + 0x1678 + 4u * g, 0x77u);
        }

        uint32_t listWord(int group, int n) { return rd(S + 8 + 0x1400 + static_cast<uint32_t>(group * 0x27 + n) * 4u); }
        uint32_t counter(int g) { return rd(S + 0x1678 + 4u * g); }
    } // namespace

    int runW35GroupMarks()
    {
        const int before = counters().failures;
        const int counts[4] = {3, 0, 2, 4};
        // current group 0 with a count of 2: the word at +0x74 (5) is clamped to 1; next 2, previous 3
        setup(counts, 0, 5);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(counter(0) == 2u && counter(1) == 0u && counter(2) == 1u && counter(3) == 1u);
        GA2T_CHECK(listWord(0, 0) == 0u && listWord(0, 1) == 2u && listWord(2, 0) == 0u && listWord(3, 0) == 3u);
        GA2T_CHECK(rd(S + 0x1688) == 0u && rd(S + 0x74) == 1u && rd(S + 0x1690) == 3u && rd(S + 0x168c) == 2u);
        GA2T_CHECK((rd(kMarkA + 0x10) & 0x20000000u) != 0u && (rd(kMarkB + 0x10) & 0x20000000u) != 0u);
        GA2T_CHECK(rd(kMarkA + 0x38) == kColor3 && rd(kMarkB + 0x38) == kColor2);
        // the word at +0x74 below the count stays
        setup(counts, 0, 0);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(rd(S + 0x74) == 0u);
        setup(counts, 0, 1);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(rd(S + 0x74) == 1u);
        // negative word (signed compare): -3 < 2 stays
        setup(counts, 0, -3);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(rd(S + 0x74) == 0xfffffffdu);
        // current group 1 has no entries: moves on to 2; next is 3, previous 0
        setup(counts, 1, 0);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(rd(S + 0x1688) == 2u && rd(S + 0x168c) == 3u && rd(S + 0x1690) == 0u);
        GA2T_CHECK(rd(kMarkA + 0x38) == kColor0 && rd(kMarkB + 0x38) == kColor3);
        // current group 3: next 0 (wraps), previous 2
        setup(counts, 3, 0);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(rd(S + 0x1688) == 3u && rd(S + 0x168c) == 0u && rd(S + 0x1690) == 2u);
        GA2T_CHECK(rd(kMarkA + 0x38) == kColor2 && rd(kMarkB + 0x38) == kColor0);
        // a negative current group counts towards zero with C remainders: -3 -> -2 -> -1 -> 0
        setup(counts, -3, 0);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(rd(S + 0x1688) == 0u && rd(S + 0x168c) == 2u && rd(S + 0x1690) == 3u);
        // groups 1 and 3 empty, only group 2 with an entry (group 0 count 0): one usable group -> -1 / -1, marks cleared
        {
            const int one[4] = {0, 0, 2, 0};
            setup(one, 0, 4);
            Game_UpdateGroupMarks_C03192(gptr<void>(S));
            GA2T_CHECK(rd(S + 0x1688) == 2u && rd(S + 0x168c) == 0xffffffffu && rd(S + 0x1690) == 0xffffffffu);
            GA2T_CHECK(rd(S + 0x74) == 0u); // 4 is not below the count 1: becomes 0
            GA2T_CHECK(rd(kMarkA + 0x38) == kColorNone && rd(kMarkB + 0x38) == kColorNone);
            GA2T_CHECK((rd(kMarkA + 0x10) & 0x20000000u) != 0u);
        }
        // a selected group number outside 0 .. 3 gives the default colour; the marks themselves are objects of kind 0
        // (group numbers are always 0 .. 3 here, so this checks the colours of 1 and 2 on both marks)
        setup(counts, 2, 0);
        Game_UpdateGroupMarks_C03192(gptr<void>(S));
        GA2T_CHECK(rd(S + 0x168c) == 3u && rd(S + 0x1690) == 0u && rd(kMarkA + 0x38) == kColor0 && rd(kMarkB + 0x38) == kColor3);
        {
            // two groups: 0 and 2 only (counts of 1 and 3 are 0): next of 0 is 2, previous of 0 is 2 -> colour 2 on both
            const int two[4] = {3, 0, 2, 0};
            setup(two, 0, 0);
            Game_UpdateGroupMarks_C03192(gptr<void>(S));
            GA2T_CHECK(rd(S + 0x168c) == 2u && rd(S + 0x1690) == 2u);
            GA2T_CHECK(rd(kMarkA + 0x38) == kColor2 && rd(kMarkB + 0x38) == kColor2);
            // groups 0 and 1 (count of 1 needs usable entries: group 1 has none) -> group 1 never selected; groups 2 and 3
            const int pair[4] = {0, 0, 2, 4};
            setup(pair, 2, 0);
            Game_UpdateGroupMarks_C03192(gptr<void>(S));
            GA2T_CHECK(rd(S + 0x168c) == 3u && rd(S + 0x1690) == 3u);
            GA2T_CHECK(rd(kMarkA + 0x38) == kColor3 && rd(kMarkB + 0x38) == kColor3);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35GroupMarks);
#endif
} // namespace tests
GA2_END_DISC_NS
