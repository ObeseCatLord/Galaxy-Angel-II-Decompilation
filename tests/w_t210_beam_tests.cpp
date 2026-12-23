// t210 tests of CThruster's update (C01902) and of the parts of the two beam draws (C06838; C01904) that end before the
// first GS register: the early returns, the bounds and their radius cull, the near-plane test and the divide trap. The
// drawing itself is not run here. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t210.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00600000u, kGame = 0x00610000u, kHistory = 0x00620000u,
                           kDistances = 0x00621000u, kSource = 0x00622000u, kNode = 0x00630000u,
                           kParent = 0x00640000u;

        void putVec(uint32_t at, float x, float y, float z, float w)
        {
            putF(at, x);
            putF(at + 4u, y);
            putF(at + 8u, z);
            putF(at + 12u, w);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOn = 0x1f0u, kDistanceList = 0x1f4u, kCursor = 0x1f8u, kMatrix = 0x1a0u, kFrom = 0x19cu,
                           kNodeAt = 0x198u, kPos = 0x1e0u, kClock = 0x204u, kTicks = 0x21cu, kPhase = 0x208u,
                           kGlow = 0x218u, kAxis = 0x214u, kCounter = 0x210u, kScaleOut = 0x20cu, kStarted = 0x200u,
                           kReady = 0x1fcu, kOff = 0x234u, kGameStop = 0x708u;
#else
        constexpr uint32_t kOn = 0x200u, kDistanceList = 0x204u, kCursor = 0x208u, kMatrix = 0x1b0u, kFrom = 0x1a0u,
                           kNodeAt = 0x19cu, kPos = 0x1f0u, kClock = 0x214u, kTicks = 0x22cu, kPhase = 0x218u,
                           kGlow = 0x228u, kAxis = 0x224u, kCounter = 0x220u, kScaleOut = 0x21cu, kStarted = 0x210u,
                           kReady = 0x20cu, kOff = 0x244u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGameStop = 0xd98u, kGameUnit = 0x5fcu, kNodeShots = 0xd8cu, kNodeBoost = 0x220u,
                           kNodeHold = 0x21cu;
#else
        constexpr uint32_t kGameStop = 0xbacu, kGameUnit = 0x554u, kNodeShots = 0xc8cu, kNodeBoost = 0x214u,
                           kNodeHold = 0x210u;
#endif
#endif
        constexpr float kIdle = -3.0f;

        // a running thruster of eight entries, no unit, no sound node
        void seedThruster()
        {
            std::memset(mem(kSelf), 0, 0x300u);
            std::memset(mem(kGame), 0, 0x1000u);
            std::memset(mem(kHistory), 0, 0x200u);
            std::memset(mem(kDistances), 0, 0x40u);
            put32(kData_Ptr_Game_t210, kGame);
            putF(kData_Float_ThrusterIdle_t210, kIdle);
            put32(kSelf + kOn, kHistory);
            put32(kSelf + kDistanceList, kDistances);
            put32(kSelf + 0x17cu, 8u);
            put32(kSelf + kFrom, kSource);
            putF(kSelf + 0x164u, 2.0f);
            putF(kSelf + 0x194u, 2.5f);
            putF(kSelf + 0x190u, 4.0f);
            putF(kSelf + 0x184u, 0.5f);
            putF(kSelf + kPhase, 1.0f);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kSelf + kMatrix + 4u * i, 0x41000000u + i);
            // the last position is that of the matrix above; the previous entry (7) lies 5 away
            putVec(kSelf + kPos, 4.0f, 6.0f, 3.0f, 1.0f);
            putVec(kHistory + (7u << 6) + 0x30u, 1.0f, 2.0f, 3.0f, 1.0f);
            putF(kDistances + 7u * 4u, 10.0f);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            // level equal to the idle value: only the glow is stepped (no reset)
            putF(kSelf + 0x248u, kIdle);
            putF(kSelf + 0x250u, 0.5f);
            putF(kSelf + 0x254u, 5.0f);
            putF(kSelf + 0x258u, 0.5f);
            putF(kSelf + 0x25cu, 2.0f);
#endif
        }

        void checkRing(float along)
        {
            GA2T_CHECK(getF(kDistances) == along);
            for (uint32_t i = 0; i < 16u; ++i)
                GA2T_CHECK(get32(kHistory + 4u * i) == 0x41000000u + i);
            GA2T_CHECK(get32(kSelf + kCursor) == 1u && get32(kSelf + kStarted) == 1u);
        }

        void thrusterCases(Env &env)
        {
            const auto run = [&](float dt) {
                fresh(env);
                CThruster_vfn_2(gptr<void>(kSelf), dt);
            };
            // the glow rises by dt / 1.5; the clock has not passed the period: only counter and phase move
            clearState();
            seedThruster();
            putF(kSelf + 0x184u, 1.0f);
            run(0.75f);
            GA2T_CHECK(getF(kSelf + kGlow) == 0.5f && getF(kSelf + kClock) == 0.75f);
            GA2T_CHECK(get32(kSelf + kTicks) == 1u && getF(kSelf + kPhase) == 4.0f);
            GA2T_CHECK(get32(kSelf + kCursor) == 0u && getF(kDistances) == 0.0f);

            // past the period: the ring advances: 10 + 5 / (2 * 2.5)
            clearState();
            seedThruster();
            run(0.75f);
            GA2T_CHECK(getF(kSelf + kClock) == 0.25f && getF(kSelf + kPhase) == 4.0f);
            checkRing(11.0f);
            GA2T_CHECK(getF(kSelf + kScaleOut) == 1.0f);

            // the lean counter and the scale from it
            struct Lean
            {
                float axis;
                int32_t before, after;
                float glow;
            };
            const Lean leans[]{{0.5f, 3, 4, 0.0f},        {0.5f, 31, 31, 0.0f},     {0.5f, -1, 0, 0.0f},
                               {-0.5f, -3, -4, 0.0f},     {-0.5f, -31, -31, 0.0f},  {0.00009f, 7, 7, 0.0f},
                               {0.0f, 0, -1, 1.0f},       {0.0f, -14, -15, 1.0f},   {0.0f, -15, -15, 1.0f},
                               {0.0f, -16, -15, 1.0f},    {0.0f, -15, -15, 0.0f},   {0.0f, 5, 5, 0.0f}};
            for (const Lean &l : leans)
            {
                clearState();
                seedThruster();
                put32(kSelf + 0x188u, 1u);
                putF(kSelf + kAxis, l.axis);
                put32(kSelf + kCounter, static_cast<uint32_t>(l.before));
                putF(kSelf + kGlow, l.glow);
                run(0.75f);
                GA2T_CHECK(get32(kSelf + kCounter) == static_cast<uint32_t>(l.after));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                float want = l.after == 0 ? 1.0f : ::ga2::fdivS(static_cast<float>(l.after) + 32.0f, 31.0f);
                if (2.0f < want)
                    want = 2.0f;
                else if (want < bitsF(0x3e4cccccu))
                    want = bitsF(0x3e4cccccu);
                GA2T_CHECK(getF(kSelf + kScaleOut) == want);
#endif
            }

            // the history pointer is null: the node tree of +0x30 is queued and nothing else happens
            clearState();
            seedThruster();
            put32(kSelf + kOn, 0u);
            fresh(env);
            {
                // a table whose handle 0 names nothing
                constexpr uint32_t kTable = 0x00710000u;
                std::memset(mem(kTable), 0, 0x1500u);
                put32(kData_Word_C00090_HandleTable_t131, kTable);
            }
            const std::vector<uint8_t> before(mem(kSelf), mem(kSelf) + 0x300u);
            CThruster_vfn_2(gptr<void>(kSelf), 0.75f);
            GA2T_CHECK(std::memcmp(before.data(), mem(kSelf), before.size()) == 0);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // no node while the game is stopped: nothing moves
            clearState();
            seedThruster();
            put32(kGame + kGameStop, 1u);
            run(0.75f);
            GA2T_CHECK(getF(kSelf + kGlow) == 0.0f && getF(kSelf + kClock) == 0.0f);
            GA2T_CHECK(get32(kSelf + kTicks) == 0u && getF(kSelf + kPhase) == 1.0f);
            // fading out, clamped at both ends
            clearState();
            seedThruster();
            putF(kSelf + kGlow, 0.9f);
            putF(kSelf + 0x184u, 100.0f);
            run(0.75f);
            GA2T_CHECK(getF(kSelf + kGlow) == 1.0f);
            clearState();
            seedThruster();
            put32(kSelf + kOff, 1u);
            put32(kSelf + kReady, 1u);
            put32(kSelf + kStarted, 9u);
            putF(kSelf + kGlow, 0.75f);
            putF(kSelf + 0x184u, 100.0f);
            run(0.75f);
            GA2T_CHECK(getF(kSelf + kGlow) == 0.25f && get32(kSelf + kReady) == 1u);
            // reaching 0 resets the ring from the source matrix
            clearState();
            seedThruster();
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kSource + 4u * i, 0x42000000u + i);
            put32(kSelf + kOff, 1u);
            put32(kSelf + kReady, 1u);
            putF(kSelf + kGlow, 0.25f);
            putF(kSelf + 0x184u, 100.0f);
            run(0.75f);
            GA2T_CHECK(getF(kSelf + kGlow) == 0.0f && get32(kSelf + kReady) == 0u && get32(kSelf + kOff) == 0u);
            for (uint32_t row = 0; row < 8u; ++row)
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(kHistory + (row << 6) + 4u * i) == 0x42000000u + i);
            GA2T_CHECK(getF(kDistances + 7u * 4u) == 0.0f);
            // a stopped node (+0x160 == 0) with a level under the threshold: no reset
            clearState();
            seedThruster();
            put32(kSelf + kNodeAt, kNode);
            std::memset(mem(kNode), 0, 0x400u);
            put32(kNode + 0x364u, 1u);
            putF(kNode + 0x1a8u, 0.005f);
            run(0.75f);
            GA2T_CHECK(get32(kSelf + kReady) == 0u && get32(kSelf + kClock) == 0u && getF(kSelf + kPhase) == 1.0f);
            // the same with the ring running: the low level switches it off
            clearState();
            seedThruster();
            put32(kSelf + kNodeAt, kNode);
            std::memset(mem(kNode), 0, 0x400u);
            put32(kNode + 0x364u, 1u);
            putF(kNode + 0x1a8u, 0.005f);
            put32(kSelf + kReady, 1u);
            putF(kSelf + kGlow, 0.75f);
            run(0.75f);
            GA2T_CHECK(get32(kSelf + kOff) == 1u && getF(kSelf + kGlow) == 0.25f);
#else
            // the glow is stepped up by dt / 1.5; the flame values without a unit that fires
            clearState();
            seedThruster();
            run(0.75f);
            GA2T_CHECK(getF(kSelf + kGlow) == 0.5f);
            GA2T_CHECK(getF(kSelf + 0x254u) == 4.25f && getF(kSelf + 0x258u) == 0.0f);
            GA2T_CHECK(getF(kSelf + 0x25cu) == 1.0f && getF(kSelf + kScaleOut) == 1.0f);
            clearState();
            seedThruster();
            putF(kSelf + 0x250u, 1.5f); // wider than the counter gives: the lower value wins
            putF(kSelf + 0x254u, 1.0f);
            putF(kSelf + 0x25cu, 0.25f);
            run(0.75f);
            GA2T_CHECK(getF(kSelf + 0x254u) == 2.0f && getF(kSelf + 0x25cu) == 0.0f);
            GA2T_CHECK(getF(kSelf + kScaleOut) == 1.5f);

            // a firing unit: the three values grow, the first one capped
            for (const float first : {1.0f, 2.0f})
            {
                clearState();
                seedThruster();
                std::memset(mem(kNode), 0, 0x1000u);
                put32(kSelf + kNodeAt, kNode);
                put32(kNode + 0x160u, 1u);
                put32(kNode + 0x168u, 0x21u);
                put32(kGame + kGameUnit, 0x21u);
                put32(kNode + kNodeShots, 3u);
                put32(kSelf + 0x20cu, 1u);
                put32(kSelf + kOff, 1u);
                putF(kSelf + 0x254u, first);
                putF(kSelf + 0x258u, 0.0f);
                putF(kSelf + 0x25cu, 0.0f);
                run(0.75f);
                GA2T_CHECK(getF(kSelf + 0x248u) == 0.0f);
                GA2T_CHECK(getF(kSelf + 0x254u) == (first == 1.0f ? 1.75f : bitsF(0x40199999u)));
                GA2T_CHECK(getF(kSelf + 0x258u) == 0.75f && getF(kSelf + 0x25cu) == 0.75f);
                GA2T_CHECK(getF(kSelf + kScaleOut) == 1.0f);
            }
            // mode 1 takes the levels from the unit; a stopped unit changes nothing after that
            struct Mode
            {
                uint32_t shots, boost, hold, unit;
                float level, spread;
            };
            const Mode modes[]{{0u, 0u, 0u, 0x21u, 0.75f, 0.5f},
                               {3u, 0u, 0u, 0x21u, 1.0f, 1.0f},
                               {3u, 0u, 0u, 0x22u, 0.75f, 0.5f},
                               {3u, 1u, 0u, 0x21u, 0.0f, 1.0f},
                               {0u, 1u, 1u, 0x21u, 0.75f, 0.5f}};
            for (const Mode &m : modes)
            {
                clearState();
                seedThruster();
                std::memset(mem(kNode), 0, 0x1000u);
                put32(kSelf + kNodeAt, kNode);
                put32(kSelf + 0x268u, 1u);
                put32(kNode + 0x168u, 0x21u);
                put32(kGame + kGameUnit, m.unit);
                put32(kNode + kNodeShots, m.shots);
                put32(kNode + kNodeBoost, m.boost);
                put32(kNode + kNodeHold, m.hold);
                putF(kNode + 0x1b8u, 0.75f);
                putF(kNode + 0x1bcu, 0.25f);
                put32(kSelf + 0x20cu, 1u);
                put32(kSelf + kOff, 1u);
                putF(kSelf + kGlow, 1.0f);
                run(0.75f);
                GA2T_CHECK(getF(kSelf + 0x248u) == m.level && getF(kSelf + 0x24cu) == m.spread);
                GA2T_CHECK(getF(kSelf + kGlow) == 0.5f);
                GA2T_CHECK(get32(kSelf + kClock) == 0u && get32(kSelf + kTicks) == 0u);
            }
#endif
        }

        // ------------------------------------------------------------------------------------------ the beams
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kShown = 0x1fcu, kUnit = 0x198u, kTail = 0x1e0u, kHead = 0x1f8u, kRing = 0x1f0u,
                           kTick = 0x21cu, kCentre = 0x220u, kRadius = 0x230u, kPlanes = 0x460u, kViewMode = 0x448u;
#else
        constexpr uint32_t kShown = 0x20cu, kUnit = 0x19cu, kTail = 0x1f0u, kHead = 0x208u, kRing = 0x200u,
                           kTick = 0x22cu, kCentre = 0x230u, kRadius = 0x240u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPlanes = 0x510u, kViewMode = 0x4f0u;
#else
        constexpr uint32_t kPlanes = 0x470u, kViewMode = 0x450u;
#endif
#endif
        constexpr uint32_t kBreaks[]{0x0016d6f8u, 0x00178448u, 0x0016f198u, 0x0017c110u, 0x00178f68u};

        int32_t drawBeam()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return Game_DrawBeamTrail_C06838(gptr<void>(kSelf));
#else
            return Game_DrawBeamTrail_C01904(gptr<void>(kSelf));
#endif
        }

        void seedBeam()
        {
            std::memset(mem(kSelf), 0, 0x300u);
            std::memset(mem(kGame), 0, 0x1000u);
            std::memset(mem(kHistory), 0, 0x200u);
            put32(kData_Ptr_Game_t210, kGame);
            put32(kGame + kViewMode, 1u);
            put32(kSelf + kShown, 1u);
            put32(kSelf + 0x17cu, 8u);
            put32(kSelf + 0x180u, 4u); // stride 2
            put32(kSelf + kRing, kHistory);
            put32(kSelf + kTick, 4u);
            putVec(kSelf + kTail, 0.0f, 0.0f, 0.0f, 1.0f);
            // the bounds look at the entries 2 and 6 behind the head: rows 5 and 1
            putVec(kHistory + (5u << 6) + 0x30u, 10.0f, -4.0f, 6.0f, 1.0f);
            putVec(kHistory + (1u << 6) + 0x30u, -2.0f, 8.0f, 2.0f, 1.0f);
            std::memset(mem(kData_Mat_BeamPlaneBasis_t210), 0, 0x40u);
            for (uint32_t i = 0; i < 4u; ++i)
                putF(kData_Mat_BeamPlaneBasis_t210 + 20u * i, 1.0f);
        }

        void beamCases(Env &env)
        {
            const auto run = [&] {
                fresh(env);
                return drawBeam();
            };
            // not shown: returns at once
            clearState();
            seedBeam();
            put32(kSelf + kShown, 0u);
            GA2T_CHECK(run() == 1 && get32(kSelf + kTick) == 4u && get32(kSelf + kRadius) == 0u);

            // the bounds, and a plane they are wholly behind: any of the six
            for (uint32_t plane = 0; plane < 6u; ++plane)
            {
                clearState();
                seedBeam();
                putVec(kGame + kPlanes + 0x10u * plane, 0.0f, 0.0f, 0.0f, 100.0f);
                GA2T_CHECK(run() == 1);
                GA2T_CHECK(getF(kSelf + kCentre) == 4.0f && getF(kSelf + kCentre + 4u) == 2.0f &&
                           getF(kSelf + kCentre + 8u) == 3.0f && getF(kSelf + kCentre + 12u) == 1.0f);
                GA2T_CHECK(getF(kSelf + kRadius) == 18.0f && get32(kSelf + kTick) == 0u);
            }
            // under four ticks the old centre and radius are used
            clearState();
            seedBeam();
            put32(kSelf + kTick, 3u);
            putVec(kSelf + kCentre, 1.0f, 0.0f, 0.0f, 1.0f);
            putF(kSelf + kRadius, 2.0f);
            putVec(kGame + kPlanes, 3.0f, 0.0f, 0.0f, 0.0f);
            GA2T_CHECK(run() == 1 && get32(kSelf + kTick) == 3u && getF(kSelf + kRadius) == 2.0f);

            // inside the radius: on to the near plane (0, 0, -1, 20): the newest point and the tail in front of it
            clearState();
            seedBeam();
            putVec(kGame + kPlanes, 0.0f, 0.0f, 0.0f, 18.0f); // equal to the radius: not culled
            putVec(kHistory + (2u << 6) + 0x30u, 0.0f, 0.0f, 5.0f, 1.0f);
            GA2T_CHECK(run() == 1);

            // a stride as long as the ring leaves nothing to draw
            clearState();
            seedBeam();
            put32(kSelf + 0x180u, 1u);
            putVec(kHistory + (0u << 6) + 0x30u, 0.0f, 0.0f, 25.0f, 1.0f);
            GA2T_CHECK(run() == 1);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            // mode 0 without a unit entry at +0x198: nothing
            clearState();
            seedBeam();
            put32(kGame + kViewMode, 0u);
            GA2T_CHECK(run() == 1 && get32(kSelf + kTick) == 4u);
            // the ring's budget is used up: the cut runs, nothing is drawn and the count stays
            clearState();
            seedBeam();
            putVec(kHistory + (2u << 6) + 0x30u, 0.0f, 0.0f, 25.0f, 1.0f);
            put32(kData_Word_BeamBudgetCount_t210, 7u);
            put32(kData_Word_BeamBudgetLimit_t210, 7u);
            GA2T_CHECK(run() == 1 && get32(kData_Word_BeamBudgetCount_t210) == 7u);
#endif

            // a stride number of 0: `break` in the branch delay slot, then the quotient -1 and on
            clearState();
            seedBeam();
            put32(kSelf + 0x180u, 0u);
            put32(kSelf + kTick, 0u);
            putVec(kGame + kPlanes, 0.0f, 0.0f, 0.0f, 100.0f);
            putVec(kSelf + kCentre, 0.0f, 0.0f, 0.0f, 1.0f);
            fresh(env);
            env.ctx.cop0_cause = 0u;
            env.ctx.cop0_epc = 0u;
            env.ctx.cop0_status = 0x00010001u;
            env.ctx.pc = 0x00104000u;
            GA2T_CHECK(drawBeam() == 1);
            GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u && (env.ctx.cop0_cause >> 31) == 1u);
            GA2T_CHECK(env.ctx.cop0_epc == kBreaks[GA2_DISC] - 4u && env.ctx.pc == 0x00104000u);
        }
    }

    int runW210Beam()
    {
        const int before = ::ga2test::counters().failures;
        const EnvGuard guard;
        installArena();
        Env env;
        thrusterCases(env);
        beamCases(env);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW210Beam);
}
GA2_END_DISC_NS
