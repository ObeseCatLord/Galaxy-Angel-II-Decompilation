// Tests of the wave t35 natives, part k: unit approach state test (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOffRecord = 0x9b8u, kOffLink = 0x2fcu, kOffA = 0x364u, kOffB = 0x1d0u, kOffW1DC = 0x1dcu,
                           kOffPos = 0x180u, kOffRadius = 0x7f0u, kOffOther = 0x9c4u, kOffS338 = 0x338u, kOffS5EC = 0x5ecu,
                           kOffState = 0x9b0u, kOffSub = 0x9b4u, kOffS1E8 = 0x1e8u, kMapObject = 0x510u, kMapArray = 0x18u,
                           kMapCount = 0x1cu, kTableBase = 0x174u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffRecord = 0xba8u, kOffLink = 0x360u, kOffA = 0x3ecu, kOffB = 0x208u, kOffW1DC = 0x21cu,
                           kOffPos = 0x190u, kOffRadius = 0x968u, kOffOther = 0xbb4u, kOffS338 = 0x398u, kOffS5EC = 0x720u,
                           kOffState = 0xba0u, kOffSub = 0xba4u, kOffS1E8 = 0x228u, kMapObject = 0x5c0u, kMapArray = 0x20u,
                           kMapCount = 0x24u, kTableBase = 0x178u, kSlotCheck = 0x3ecu, kSlotTab = 0x76cu, kState = 0x14u,
                           kRadiusSel = 0x7c0u;
#else
        constexpr uint32_t kOffRecord = 0xaa8u, kOffLink = 0x340u, kOffA = 0x3bcu, kOffB = 0x204u, kOffW1DC = 0x210u,
                           kOffPos = 0x190u, kOffRadius = 0x860u, kOffOther = 0xab4u, kOffS338 = 0x378u, kOffS5EC = 0x648u,
                           kOffState = 0xaa0u, kOffSub = 0xaa4u, kOffS1E8 = 0x21cu, kMapObject = 0x520u, kMapArray = 0x20u,
                           kMapCount = 0x24u, kTableBase = 0x178u, kSlotCheck = 0x3bcu, kSlotTab = 0x6a8u, kState = 0xAu,
                           kRadiusSel = 0x6e0u;
#endif
        constexpr uint32_t S = 0x00220000u, R = 0x00221000u, L = 0x00222000u, O = 0x00223000u, G = 0x00224000u,
                           Rec = 0x00225000u, Map = 0x00226000u, Segs = 0x00227000u;

        void wf(uint32_t a, float v) { at<float>(a) = v; }
        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }

        struct Setup
        {
            uint32_t recordType = 4;
            bool link = true;
            bool wordA = true;
            int32_t wordB = 3;
            bool checkOk = true;
            int32_t w1dc = 5;
            int32_t threshold = 0;
            float radius = 100.0f;
            float angle = 0.0f;
            float otherDir[3] = {1.0f, 0.0f, 0.0f};
            bool crossing = false;
            bool extra184 = true; // eigou-1 only
        };

        void build(const Setup &s)
        {
            installContext();
            installArena();
            wr(kData_GamePtr_2cca6c, G);
            // the sentinel values of the words the function writes
            for (uint32_t o : {kOffS338, kOffS5EC, kOffState, kOffSub, kOffS1E8})
                wr(S + o, 0x77u);
            wr(S + kOffRecord, R);
            wr(R + 4, s.recordType);
            wf(R + 8, s.angle);
            wr(R + 8 + 0x18, static_cast<uint32_t>(s.threshold));
            wr(S + kOffW1DC, static_cast<uint32_t>(s.w1dc));
            wr(S + kOffLink, s.link ? L : 0u);
            wr(L + kOffA, s.wordA ? 1u : 0u);
            wr(L + kOffB, static_cast<uint32_t>(s.wordB));
#if GA2_DISC_IS(EIGOU_1)
            wr(L + 0x184, s.extra184 ? 1u : 0u);
#endif
            wr(L + 0x168, 12u);
            // the check for the id 12
            wr(G + kTableBase + 4u * 12u, Rec);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // Game_CheckRange168Transition: self +0x168 of 20 (range base 10), record word +0x364 set, record +0x168 of 0 (base 0),
            // the game object's word +0x54c clear: the target base is not 10, so the transition is allowed
            wr(S + 0x168, 20u);
            wr(Rec + 0x364, s.checkOk ? 1u : 0u);
            wr(Rec + 0x168, 0u);
            wf(L + 0x680, s.radius);
#else
            wr(Rec + kSlotCheck, s.checkOk ? 1u : 0u);
            wr(S + 0x174, 1u);
            wr(Rec + 0x174, 2u);
            wr(G + (1u * 3u + 2u) * 4u + kSlotTab, 1u);
            wr(L + 0x16c, kState);
            wf(L + kRadiusSel, s.radius);
#endif
            wf(L + kOffRadius, 1.0f);
            wf(S + kOffPos, 0.0f);
            wf(L + kOffPos, 500.0f);
            wf(kData_Float_2cd16c, 100.0f);
            wf(kData_Float_2cd168, 1000.0f);
            wr(S + kOffOther, O);
            for (int i = 0; i < 3; ++i)
                wf(O + 0x90 + 4u * i, s.otherDir[i]);
            wr(G + kMapObject, Map);
            if (s.crossing)
            {
                wr(Map + kMapArray, Segs);
                wr(Map + kMapCount, 1u);
                wf(Segs + 0, 0.25f);
                wf(Segs + 4, -1.0f);
                wf(Segs + 8, 0.25f);
                wf(Segs + 12, 1.0f);
            }
        }

        bool changed()
        {
            return rd(S + kOffS338) != 0x77u || rd(S + kOffS5EC) != 0x77u || rd(S + kOffState) != 0x77u || rd(S + kOffSub) != 0x77u ||
                   rd(S + kOffS1E8) != 0x77u;
        }

        void expectSet(int line)
        {
            check(rd(S + kOffS338) == 1u && rd(S + kOffS5EC) == 0x37u && rd(S + kOffState) == 2u && rd(S + kOffSub) == 0u &&
                      rd(S + kOffS1E8) == 0u,
                  "state words set", GA2_DISC_NAME, line);
        }

        void expectFail(int line)
        {
            check(rd(S + kOffSub) == 0u && rd(S + kOffState) == 5u && rd(S + kOffS338) == 0x77u && rd(S + kOffS5EC) == 0x77u &&
                      rd(S + kOffS1E8) == 0x77u,
                  "fail words", GA2_DISC_NAME, line);
        }

        void expectUntouched(int line) { check(!changed(), "nothing written", GA2_DISC_NAME, line); }
    } // namespace

    int runW35ApproachState()
    {
        const int before = counters().failures;
        const gptr<void> self(S);
        Setup s;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectSet(__LINE__);
        // the record type is not 4
        for (uint32_t type : {0u, 3u, 5u})
        {
            s = Setup();
            s.recordType = type;
            build(s);
            Game_UpdateApproachState_C02083(self);
            expectUntouched(__LINE__);
        }
        // the failures
        s = Setup();
        s.link = false;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectFail(__LINE__);
        s = Setup();
        s.wordA = false;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectFail(__LINE__);
        for (int32_t b : {0, -1})
        {
            s = Setup();
            s.wordB = b;
            build(s);
            Game_UpdateApproachState_C02083(self);
            expectFail(__LINE__);
        }
#if GA2_DISC_IS(EIGOU_1)
        s = Setup();
        s.extra184 = false;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectFail(__LINE__);
#endif
        s = Setup();
        s.checkOk = false;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectFail(__LINE__);
        // the word +0x1dc against the word +0x18 of the record's block: below it fails, equal and above go on
        s = Setup();
        s.w1dc = 4;
        s.threshold = 5;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectFail(__LINE__);
        s = Setup();
        s.w1dc = -3;
        s.threshold = -2;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectFail(__LINE__);
        s = Setup();
        s.w1dc = 5;
        s.threshold = 5;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectSet(__LINE__);
        // the reach window: distance 500 less radius: (100, 1000) exclusive
        for (float radius : {400.0f, 450.0f, 500.0f, -600.0f, -500.0f, 0.0f})
        {
            s = Setup();
            s.radius = radius;
            build(s);
            Game_UpdateApproachState_C02083(self);
            const float f3 = 500.0f - radius * 1.0f;
            if (f3 > 100.0f && f3 < 1000.0f)
                expectSet(__LINE__);
            else
                expectUntouched(__LINE__);
        }
        // the view cone: the other object's direction against cos(angle in degrees)
        {
            struct Cone { float angle; float dir[3]; bool pass; };
            const Cone cones[] = {{0.0f, {1, 0, 0}, true},    {0.0f, {0, 0, 1}, false}, {60.0f, {0, 0, 1}, false},
                                  {120.0f, {0, 0, 1}, true},  {60.0f, {1, 0, 0}, true},  {70.0f, {0.5f, 0, 0.8660254f}, true},
                                  {10.0f, {0.5f, 0, 0.8660254f}, false}, {180.0f, {-1, 0, 0}, true}, {90.0f, {-1, 0, 0}, false}};
            for (const Cone &c : cones)
            {
                s = Setup();
                s.angle = c.angle;
                for (int i = 0; i < 3; ++i)
                    s.otherDir[i] = c.dir[i];
                build(s);
                Game_UpdateApproachState_C02083(self);
                if (c.pass)
                    expectSet(__LINE__);
                else
                    expectUntouched(__LINE__);
            }
        }
        // a map segment between the other object and the target blocks the change
        s = Setup();
        s.crossing = true;
        build(s);
        Game_UpdateApproachState_C02083(self);
        expectUntouched(__LINE__);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35ApproachState);
} // namespace tests
GA2_END_DISC_NS
