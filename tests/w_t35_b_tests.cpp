// Tests of the wave t35 natives, part b: angle and float routines (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::floatFromBits;
        using ::ga2::gptr;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }
        float rf(uint32_t a) { return at<float>(a); }
        void wf(uint32_t a, float v) { at<float>(a) = v; }
        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        float wrapAngle(float a)
        {
            const float twoPi = floatFromBits(0x40C90FDAu), pi = floatFromBits(0x40490FDAu);
            const float q = a / twoPi;
            float f = (q - std::truncf(q)) * twoPi;
            if (pi < f)
                f = f - twoPi;
            else if (f <= -pi)
                f = f + twoPi;
            return f;
        }
    } // namespace

    int runW35CameraAngles()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kOffChain = 0x524u, kOffLo = 0x850u, kOffHi = 0x854u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffChain = 0x5c4u, kOffLo = 0x940u, kOffHi = 0x944u;
#else
        constexpr uint32_t kOffChain = 0x514u, kOffLo = 0x7e0u, kOffHi = 0x7e4u;
#endif
        constexpr uint32_t S = 0x00140000u, G = 0x00150000u, C = 0x00152000u, L = 0x00153000u;
        struct Case { float a, b, v, lo, hi; };
        const Case cases[] = {
            {0.5f, 1.0f, 2.0f, 0.0f, 3.0f},          // inside the limits
            {4.0f, -4.0f, -1.0f, 0.0f, 3.0f},        // below lo, angles wrapped to the other side
            {7.0f, 100.0f, 5.0f, 0.0f, 3.0f},        // above hi
            {-7.0f, -100.0f, 3.0f, 0.0f, 3.0f},      // exactly hi
            {0.0f, 0.0f, 0.0f, 0.0f, 3.0f},          // exactly lo
            {floatFromBits(0x40490FDAu), floatFromBits(0xC0490FDAu), 1.5f, 1.0f, 1.0f},  // +-pi: not wrapped / wrapped
            {20.0f, 20.0f, 9.0f, 9.0f, 2.0f},        // lo > hi: lo wins when v <= lo
            {20.0f, 20.0f, 9.5f, 9.0f, 2.0f},        // lo > hi, v > lo: hi wins when hi < v
        };
        for (const Case &c : cases)
        {
            beginCtx();
            installArena();
            wr(kData_GamePtr_2cca6c, G);
            wr(G + kOffChain, C);
            wr(C + 0x28, L);
            wf(L + kOffLo, c.lo);
            wf(L + kOffHi, c.hi);
            wf(S + 0x178, c.a);
            wf(S + 0x17c, c.b);
            wf(S + 0x180, c.v);
            for (uint32_t o : {0x160u, 0x164u, 0x168u, 0x16cu, 0x170u})
                wr(S + o, 0x5a5a5a5au);
            wr(kData_Word_7eb7b4, 0u);
            for (uint32_t a : {kData_Word_2cd5d0, kData_Word_7eb7ac, kData_Word_7eb7b0, kData_Word_2cd5c8})
                wr(a, 0xffffffffu);
            Game_SetupCameraAngles_C02709(gptr<void>(S));
            GA2T_CHECK(rf(kData_Float_2cd5c0) == wrapAngle(c.a));
            GA2T_CHECK(rf(kData_Float_2cd5c4) == wrapAngle(c.b));
            GA2T_CHECK(rf(S + 0x164) == -wrapAngle(c.b));
            GA2T_CHECK(rd(S + 0x160) == 0u && rd(S + 0x168) == 0u && rd(S + 0x16c) == 0u);
            float expect = c.v;
            if (c.v <= c.lo)
                expect = c.lo;
            else if (c.hi < c.v)
                expect = c.hi;
            GA2T_CHECK(rf(S + 0x170) == expect);
            GA2T_CHECK(rd(kData_Word_7eb7b4) == 1u);
            GA2T_CHECK(rd(kData_Word_2cd5d0) == 0u && rd(kData_Word_7eb7ac) == 0u && rd(kData_Word_7eb7b0) == 0u &&
                       rd(kData_Word_2cd5c8) == 0u);
            // inputs untouched, the guest stack pointer restored
            GA2T_CHECK(rf(S + 0x178) == c.a && rf(S + 0x17c) == c.b && rf(S + 0x180) == c.v);
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == 0x00F00000u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35CameraAngles);

    int runW35BlinkPhase()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOffSel = 0x544u, kOffLink = 0x2fcu, kOffA = 0x364u, kOffB = 0x1d0u, kOffPos = 0x180u, kTable = 0x174u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffSel = 0x5fcu, kOffLink = 0x360u, kOffA = 0x3ecu, kOffB = 0x208u, kOffPos = 0x190u, kTable = 0x178u;
#else
        constexpr uint32_t kOffSel = 0x554u, kOffLink = 0x340u, kOffA = 0x3bcu, kOffB = 0x204u, kOffPos = 0x190u, kTable = 0x178u;
#endif
        constexpr uint32_t S = 0x00140000u, G = 0x00150000u, E = 0x00152000u, T = 0x00154000u;
        // list objects at self + 0x60 (a), +0x84 (b), +0xa8 (c), +0xcc (d), +0xf0 (e): the word +0x1c has bit 0 = visible
        constexpr uint32_t La = S + 0x60, Lb = S + 0x84, Lc = S + 0xa8, Ld = S + 0xcc, Le = S + 0xf0;
        struct Case
        {
            float phase, dt;
            float dist;        // distance between the positions (x axis); < 0: no target
            bool targetOk;     // the target has its two words
            bool entryOk;      // the entry has its two words
            float expPhase;
            int expB, expC;    // visibility of the lists b and c
            int expA;
        };
        const float half = 0.5f;
        const Case cases[] = {
            // phase below 0.5, near: grows
            {0.2f, 0.1f, 3000.0f, true, true, 0.2f + 0.1f, 1, 0, 1},
            // reaching 0.5: capped, the lists swap
            {0.45f, 0.1f, 3000.0f, true, true, half, 0, 1, 1},
            // exactly at the near limit
            {0.25f, 0.25f, 5500.0f, true, true, half, 0, 1, 1},
            // below 0.5 but far: unchanged
            {0.2f, 0.1f, 6000.0f, true, true, 0.2f, 1, 0, 1},
            // a phase of 0.5 or more, far enough: grows
            {0.5f, 0.1f, 7000.0f, true, true, 0.5f + 0.1f, 1, 0, 1},
            {0.5f, 0.1f, 6500.0f, true, true, 0.5f + 0.1f, 1, 0, 1},
            // wraps at 1.0
            {0.9f, 0.2f, 7000.0f, true, true, 0.0f, 1, 0, 1},
            {0.5f, 0.5f, 7000.0f, true, true, 0.0f, 1, 0, 1},
            // phase 0.5 and not far enough: stays, lists show the 0.5 form
            {0.5f, 0.1f, 6000.0f, true, true, half, 0, 1, 1},
            // phase above 0.5 and near: unchanged
            {0.7f, 0.1f, 3000.0f, true, true, 0.7f, 1, 0, 1},
            // no target words: cleared, both hidden; the list a follows the entry
            {0.3f, 0.1f, 3000.0f, false, true, 0.0f, 0, 0, 1},
            {0.3f, 0.1f, 3000.0f, false, false, 0.0f, 0, 0, 0},
            {0.3f, 0.1f, 3000.0f, true, false, 0.3f + 0.1f, 1, 0, 0},
        };
        int line = 0;
        for (const Case &c : cases)
        {
            ++line;
            beginCtx();
            installArena();
            wr(kData_GamePtr_2cca6c, G);
            wr(G + kOffSel, 3u);
            wr(G + kTable + 4u * 3u, E);
            wr(E + kOffLink, T);
            wr(E + kOffA, c.entryOk ? 1u : 0u);
            wr(E + kOffB, c.entryOk ? 5u : 0u);
            wr(T + kOffA, c.targetOk ? 1u : 0u);
            wr(T + kOffB, c.targetOk ? 7u : 0u);
            wf(T + kOffPos, c.dist);
            wf(E + kOffPos, 0.0f);
            wf(T + kOffPos + 4, 0.0f);
            wf(T + kOffPos + 8, 0.0f);
            wf(S + 0x11c, c.phase);
            for (uint32_t l : {La, Lb, Lc, Ld, Le})
                wr(l + 0x1c, 0x10u);
            Game_UpdateBlinkPhase_C02644(c.dt, gptr<void>(S));
            GA2T_CHECK(rf(S + 0x11c) == c.expPhase);
            GA2T_CHECK(rd(S + 0x120) == E);
            GA2T_CHECK((rd(Lb + 0x1c) & 1u) == static_cast<uint32_t>(c.expB));
            GA2T_CHECK((rd(Lc + 0x1c) & 1u) == static_cast<uint32_t>(c.expC));
            GA2T_CHECK((rd(La + 0x1c) & 1u) == static_cast<uint32_t>(c.expA));
            GA2T_CHECK((rd(Ld + 0x1c) & 1u) == 1u && (rd(Le + 0x1c) & 1u) == 1u);
            GA2T_CHECK((rd(La + 0x1c) & ~1u) == 0x10u && (rd(Lb + 0x1c) & ~1u) == 0x10u);
            (void)line;
        }
        // the distance (and Q) of the last measurement are left in vf5.x and Q
        {
            beginCtx();
            installArena();
            wr(kData_GamePtr_2cca6c, G);
            wr(G + kOffSel, 3u);
            wr(G + kTable + 4u * 3u, E);
            wr(E + kOffLink, T);
            wr(E + kOffA, 1u);
            wr(E + kOffB, 1u);
            wr(T + kOffA, 1u);
            wr(T + kOffB, 1u);
            wf(T + kOffPos, 3.0f);
            wf(T + kOffPos + 4, 0.0f);
            wf(T + kOffPos + 8, 4.0f);
            wf(E + kOffPos, 0.0f);
            wf(E + kOffPos + 4, 0.0f);
            wf(E + kOffPos + 8, 0.0f);
            wf(S + 0x11c, 0.1f);
            Game_UpdateBlinkPhase_C02644(0.1f, gptr<void>(S));
            GA2T_CHECK(::ga2::vu0::q() == 5.0f);
            GA2T_CHECK(::ga2::vu0::lane<0>(::ga2::vu0::reg(5)) == 25.0f);
            GA2T_CHECK(::ga2::vu0::lane<0>(::ga2::vu0::reg(4)) == 3.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35BlinkPhase);
} // namespace tests
GA2_END_DISC_NS
