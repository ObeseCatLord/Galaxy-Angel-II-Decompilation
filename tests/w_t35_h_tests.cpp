// Tests of the wave t35 natives, part h: next usable table entry search (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
        constexpr int32_t kN = 13;
        constexpr uint32_t kOffA = 0x3ecu, kOffB = 0x208u, kOffLink = 0x360u, kOffKind = 0x354u;
#else
        constexpr int32_t kN = 7;
        constexpr uint32_t kOffA = 0x3bcu, kOffB = 0x204u, kOffLink = 0x340u, kOffKind = 0x334u;
#endif
        constexpr uint32_t S = 0x001e0000u, G = 0x001e1000u, Out = 0x001e2000u, kEntries = 0x001f0000u, kLinks = 0x001f8000u;
        uint32_t entryOf(int slot) { return kEntries + static_cast<uint32_t>(slot) * 0x1000u; }
        uint32_t linkOf(int slot) { return kLinks + static_cast<uint32_t>(slot) * 0x1000u; }

        void begin(int32_t cursor)
        {
            installContext();
            installArena();
            at<uint32_t>(kData_GamePtr_2cca6c) = G;
            at<int32_t>(S + 0x188) = cursor;
            at<float>(Out) = 123.0f;
            at<uint32_t>(kData_RandomIndex) = 0xffffffffu;
            for (uint32_t i = 0; i < 4; ++i)
                at<uint32_t>(kData_RandomState + 4u * i) = 0u;
        }

        // slot: the table word index (the search asks for cursor + 1); usable entries have both words; kind and the distance to the link
        void makeEntry(int slot, bool usable, uint32_t kind, float distance, bool hasLink)
        {
            const uint32_t e = entryOf(slot);
            at<uint32_t>(G + 0x178 + 4u * static_cast<uint32_t>(slot)) = e;
            at<uint32_t>(e + kOffA) = usable ? 1u : 0u;
            at<int32_t>(e + kOffB) = usable ? 3 : 0;
            at<uint32_t>(e + kOffKind) = kind;
            at<float>(e + 0x190) = distance;
            if (hasLink)
            {
                at<uint32_t>(e + kOffLink) = linkOf(slot);
                at<float>(linkOf(slot) + 0x190) = 0.0f;
            }
        }
    } // namespace

    int runW35FindNextEntry()
    {
        const int before = counters().failures;
        const gptr<void> self(S);
        // nothing usable: 0, *out untouched, cursor untouched
        begin(0);
        GA2T_CHECK(Game_FindNextEntry_C02719(self, gptr<float>(Out)).addr == 0u);
        GA2T_CHECK(at<float>(Out) == 123.0f && at<int32_t>(S + 0x188) == 0);
        // an entry whose words are zero or whose second word is not positive is skipped
        begin(0);
        makeEntry(1, false, 2, 100.0f, true);
        makeEntry(2, true, 2, 100.0f, true);
        at<int32_t>(entryOf(2) + kOffB) = 0;
        makeEntry(3, true, 2, 100.0f, true);
        at<int32_t>(entryOf(3) + kOffB) = -4;
        GA2T_CHECK(Game_FindNextEntry_C02719(self, gptr<float>(Out)).addr == 0u);
        // usable entries but none measured (no link / other kind): the first one found sets -1.0, the cursor goes behind it
        begin(0);
        makeEntry(3, true, 1, 100.0f, true);      // kind 1: not measured
        makeEntry(5, true, 2, 100.0f, false);     // no link: not measured
        const gptr<void> r1 = Game_FindNextEntry_C02719(self, gptr<float>(Out));
        // first usable entry is slot 3 (found with the cursor at 2): the cursor ends at 3 and the table word of slot 3 returns
        GA2T_CHECK(r1.addr == entryOf(3) && at<float>(Out) == -1.0f && at<int32_t>(S + 0x188) == 3);
        // measured and below 5000.0: returned at once with the distance
        begin(0);
        makeEntry(2, true, 2, 3000.0f, true);
        makeEntry(4, true, 3, 100.0f, true);
        const gptr<void> r2 = Game_FindNextEntry_C02719(self, gptr<float>(Out));
        GA2T_CHECK(r2.addr == entryOf(2) && at<float>(Out) == 3000.0f && at<int32_t>(S + 0x188) == 2);
        GA2T_CHECK(::ga2::vu0::q() == 3000.0f && ::ga2::vu0::lane<0>(::ga2::vu0::reg(4)) == 9000000.0f);
        // kind 3 counts too; exactly 5000.0 is not below
        begin(0);
        makeEntry(1, true, 3, 4999.0f, true);
        const gptr<void> r3 = Game_FindNextEntry_C02719(self, gptr<float>(Out));
        GA2T_CHECK(r3.addr == entryOf(1) && at<float>(Out) == 4999.0f && at<int32_t>(S + 0x188) == 1);
        // two measured entries at or above 5000.0 (slots 2 and 4, found with the cursor at 1 and 3): the draw picks one
        for (uint32_t draw : {0u, 1u, 2u, 3u})
        {
            begin(0);
            makeEntry(2, true, 3, 6000.0f, true);
            makeEntry(4, true, 2, 7000.0f, true);
            makeEntry(5, true, 1, 7000.0f, true);
            at<uint32_t>(kData_RandomState) = draw << 1; // Next31 = draw
            const gptr<void> r = Game_FindNextEntry_C02719(self, gptr<float>(Out));
            const int pick = static_cast<int>(draw % 2u);
            const int chosenSlot = pick == 0 ? 2 : 4; // the table word the original asks for is chosen cursor + 1 = slot
            GA2T_CHECK(r.addr == entryOf(chosenSlot));
            GA2T_CHECK(at<float>(Out) == (pick == 0 ? 6000.0f : 7000.0f));
            GA2T_CHECK(at<int32_t>(S + 0x188) == chosenSlot % kN);
        }
        // 5000.0 exactly counts as measured but not near
        begin(0);
        makeEntry(1, true, 2, 5000.0f, true);
        at<uint32_t>(kData_RandomState) = 0u;
        const gptr<void> r4 = Game_FindNextEntry_C02719(self, gptr<float>(Out));
        GA2T_CHECK(r4.addr == entryOf(1) && at<float>(Out) == 5000.0f && at<int32_t>(S + 0x188) == 1);
        // a cursor near the end wraps: cursor kN - 2 -> slot kN - 1 is checked, then slot kN (table word beyond), then 1 ...
        begin(kN - 2);
        makeEntry(kN - 1, true, 2, 3000.0f, true);
        const gptr<void> r5 = Game_FindNextEntry_C02719(self, gptr<float>(Out));
        GA2T_CHECK(r5.addr == entryOf(kN - 1) && at<float>(Out) == 3000.0f && at<int32_t>(S + 0x188) == (kN - 1) % kN);
        begin(kN - 1);
        makeEntry(2, true, 2, 3000.0f, true);
        const gptr<void> r6 = Game_FindNextEntry_C02719(self, gptr<float>(Out));
        GA2T_CHECK(r6.addr == entryOf(2) && at<int32_t>(S + 0x188) == 2);
        // a negative cursor: slot -1 + 1 = 0 first; remainders keep the sign of the dividend
        begin(-3);
        makeEntry(1, true, 2, 3000.0f, true);
        const gptr<void> r7 = Game_FindNextEntry_C02719(self, gptr<float>(Out));
        // cursor -3: next -2 (table word at index -2: zero) -> cursor (-2) % N = -2; next -1 -> cursor -1; next 0 -> cursor 0; next 1 -> found
        GA2T_CHECK(r7.addr == entryOf(1) && at<float>(Out) == 3000.0f && at<int32_t>(S + 0x188) == 1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35FindNextEntry);
#endif
} // namespace tests
GA2_END_DISC_NS
