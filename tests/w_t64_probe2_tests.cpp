// Art-free test of the wave t64 probe search C06806 (zettai, mugen-2): the table walk of the modes 0, 1 and 3 (range transition test,
// sphere test), the skipped slots and the mode 2 plane tests. Expected values are worked out from the instruction listing and the
// geometry, not from the source under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t64.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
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
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        // the listing's offsets
        constexpr uint32_t kGate = 0x5F0, kMode = 0x448, kSelected = 0x544, kTable = 0x174, kAlive = 0x364, kScale = 0x7EC;
        constexpr uint32_t kPlanes = 0x460, kAxis = 0x4B0, kMatrix = 0x4C0, kHit = 0x38, kOne = 0x4C, kPoint = 0x40;
        constexpr uint32_t kSelf = 0x00800000u, kProbe = 0x00810000u, kHolder = 0x00820000u, kOwner = 0x00830000u;
        constexpr uint32_t kSlot[4] = {0x00840000u, 0x00841000u, 0x00842000u, 0x00843000u};
        constexpr uint32_t kHnd = 0x00850000u, kRecTab = 0x00851000u, kEntries = 0x00852000u, kEntry = 0x00853000u,
                           kRec = 0x00854000u, kObjRec = 0x00855000u, kObj = 0x00856000u;
        constexpr uint32_t kProbeIdx = 3u;

        // The slots are the table words 2, 3 and 4 of the holder (kSlot[0..2]); range 10 words (0x10 + i) and the float word +0x680 = 1.0
        // for the modes 0, 1 and 3 (the owner, word +0x168 = 0, accepts the slots whose range base is 10); radius = 1.0 * the scale 4.0
        // against the point (5, 3, 0) at distance 3 from the segment (0,0,0)-(10,0,0).
        void world(uint32_t mode)
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            W32(kData_Holder_t64, kHolder);
            W32(kHolder + kMode, mode);
            W32(kSelf + kGate, 1u);
            W32(kSelf + kTable + 4 * kProbeIdx, kOwner);
            W32(kProbe + 0x24, kProbeIdx);
            W32(kProbe + 0x20, 0xA5A5A5A5u);
            W32(kProbe + kHit, 0xA5A5A5A5u);
            W32(kOwner + 0x168, 0u);
            WF(kProbe + 0, 0.0f); WF(kProbe + 4, 0.0f); WF(kProbe + 8, 0.0f); WF(kProbe + 12, 0.0f);
            WF(kProbe + 0x10, 10.0f); WF(kProbe + 0x14, 0.0f); WF(kProbe + 0x18, 0.0f); WF(kProbe + 0x1C, 0.0f);
            WF(kProbe + 0x2C, 0.0f);
            // the state float chain of Game_GetFloatByRange168 for the range bases other than 10 (Common_CurrentRecordWord4)
            W32(kHnd + 0x24, kRecTab);
            W32(kHnd + 0x44, kEntries);
            W32(kHnd + 0x50, 0u);
            W32(kEntries, kEntry);
            W32(kEntry, 0u);
            W32(kRecTab, kRec);
            W32(kRec + 4, kObjRec);
            W32(kObjRec + 0x20, kObj);
            WF(kObj + 0x24, 1.0f);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t s = kSlot[i];
                W32(kHolder + kTable + 4 * (i + 2), s);
                W32(s + kAlive, 1u);
                W32(s + 0x168, 0x10u + i);
                WF(s + 0x680, 1.0f);
                W32(s + 0x62C, kHnd);
                WF(s + kScale, 4.0f);
                WF(s + 0x180, 5.0f); WF(s + 0x184, 3.0f); WF(s + 0x188, 0.0f); WF(s + 0x18C, 0.0f);
            }
        }
        uint32_t run() { return Game_FindSlotHitByProbe_C06806(gptr<void>(kSelf), gptr<void>(kProbe)); }
        bool untouchedProbe() { return R32(kProbe + kHit) == 0xA5A5A5A5u; }
    }

    int runW64ProbeTable()
    {
        CtxGuard guard;
        const int before = counters().failures;
        for (uint32_t mode : {0u, 1u, 3u})
        {
            world(mode);
            GA2T_CHECK(run() == kSlot[0]);
            GA2T_CHECK(R32(kProbe + kHit) == 0x10u && R32(kProbe + 0x20) == 0xA5A5A5A5u);
        }
        for (uint32_t mode : {4u, 5u, 0x100u, 0xFFFFFFFFu, 0x80000000u, 0x7FFFFFFFu})
        {
            world(mode);
            GA2T_CHECK(run() == 0u && untouchedProbe());
        }
        // the gate word +0x5f0 zero clears the probe's word +0x20
        world(0);
        W32(kSelf + kGate, 0u);
        GA2T_CHECK(run() == kSlot[0] && R32(kProbe + 0x20) == 0u);
        world(7);
        W32(kSelf + kGate, 0u);
        GA2T_CHECK(run() == 0u && R32(kProbe + 0x20) == 0u);
        // a radius too small for the first two slots (2.0 * 1.0 < 3): the third is the first hit
        world(0);
        WF(kSlot[0] + kScale, 2.0f);
        WF(kSlot[1] + kScale, 2.0f);
        GA2T_CHECK(run() == kSlot[2] && R32(kProbe + kHit) == 0x12u);
        world(0);
        for (uint32_t i = 0; i < 3; ++i)
            WF(kSlot[i] + kScale, 2.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // skipped slots: no table word, not alive (any non-zero word is alive)
        world(0);
        W32(kHolder + kTable + 4 * 2, 0u);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x11u);
        world(0);
        W32(kSlot[0] + kAlive, 0u);
        GA2T_CHECK(run() == kSlot[1]);
        world(0);
        W32(kSlot[0] + kAlive, 0x80000000u);
        GA2T_CHECK(run() == kSlot[0]);
        // the range transition test of the owner (range base 0, game word +0x54c clear): a slot is accepted when its range base is
        // 10; the slot with +0x168 = 5 (range base 1) is rejected, as is the slot whose index equals the owner's word +0x168
        world(0);
        W32(kSlot[0] + 0x168, 5u);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x11u);
        world(0);
        W32(kOwner + 0x168, 2u); // slot 0 is the table word 2
        GA2T_CHECK(run() == kSlot[1]);
        // an owner of another range base (80: range base -1) accepts the slots whose range base is not 10 and rejects the others:
        // the slots are all range 10 here, so nothing is accepted
        world(0);
        W32(kOwner + 0x168, 80u);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // ... and a slot of range base 1 (word +0x168 = 5, float through the state chain) is accepted by it
        world(0);
        W32(kOwner + 0x168, 80u);
        W32(kSlot[1] + 0x168, 5u);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 5u);
        // the owner is selected by the probe's word +0x24 (a decoy table word +0x174 + 4 * 2 of self names a rejecting owner)
        world(0);
        W32(kSelf + kTable + 4 * 2, kSlot[2]);
        W32(kSlot[2] + 0x168, 80u);
        GA2T_CHECK(run() == kSlot[0]);
        // the table has 0x50 words: the word 0x4f is walked, 0x50 is not
        world(0);
        for (uint32_t i = 0; i < 3; ++i)
            W32(kHolder + kTable + 4 * (i + 2), 0u);
        W32(kHolder + kTable + 4 * 0x4F, kSlot[1]);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x11u);
        world(0);
        for (uint32_t i = 0; i < 3; ++i)
            W32(kHolder + kTable + 4 * (i + 2), 0u);
        W32(kHolder + kTable + 4 * 0x50, kSlot[1]);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64ProbeTable);

    int runW64ProbeSelectedTable()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // slots 0..2 are the table words 2..4; range bases 1 (word +0x168 = 1 + i), so the float comes from the state chain; the
        // selected slot (holder word +0x544 = 3) is slot 1; the others have a sphere too small (2.0 * 1.0 < 3)
        auto selectWorld = [&]() {
            world(2);
            W32(kHolder + kSelected, 3u);
            for (uint32_t i = 0; i < 3; ++i)
                W32(kSlot[i] + 0x168, 1u + i);
            WF(kSlot[0] + kScale, 2.0f);
            WF(kSlot[2] + kScale, 2.0f);
        };
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 2u);
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSelf + kPlanes + 0x10 * 3, 1.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSelf + kPlanes + 0x50, 1.0f);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 2u);
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSelf + kPlanes + 0x50, -1.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // a selected index with no slot: the sphere test of every slot (slot 1, scale 4, hits; with scale 2 none does)
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        W32(kHolder + kSelected, 9u);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 2u);
        WF(kSlot[1] + kScale, 2.0f);
        GA2T_CHECK(run() == 0u && R32(kProbe + kHit) == 2u);
        // a non-selected slot with a big enough sphere is hit by the sphere test
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSlot[0] + kScale, 4.0f);
        GA2T_CHECK(run() == kSlot[0] && R32(kProbe + kHit) == 1u);
        // slots of range base 10 are skipped even when selected or in reach
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        W32(kSlot[1] + 0x168, 0x10u);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        W32(kSlot[0] + 0x168, 0x10u);
        WF(kSlot[0] + kScale, 4.0f);
        GA2T_CHECK(run() == kSlot[1]);
        // no table word / not alive: skipped
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        W32(kHolder + kTable + 4 * 3, 0u);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        W32(kSlot[1] + kAlive, 0u);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // the plane crossing (radius zero): n = (1,0,0,-2), p0 = (0,1,2,1), p1 = (8,1,2,1): t = 0.25, the point (2,1,2), the matrix rows
        // (100,0,0,0) (0,100,0,0) (0,0,0,0) (1900,2000,0,1): (2100, 2100, 0, 1), the screen x 372, y 292
        auto crossing = [&]() {
            selectWorld();
            WF(kProbe + 0x2C, 0.0f);
            WF(kProbe + 0, 0.0f); WF(kProbe + 4, 1.0f); WF(kProbe + 8, 2.0f); WF(kProbe + 12, 1.0f);
            WF(kProbe + 0x10, 8.0f); WF(kProbe + 0x14, 1.0f); WF(kProbe + 0x18, 2.0f); WF(kProbe + 0x1C, 1.0f);
            WF(kSelf + kAxis, 1.0f); WF(kSelf + kAxis + 4, 0.0f); WF(kSelf + kAxis + 8, 0.0f); WF(kSelf + kAxis + 12, -2.0f);
            WF(kHolder + kMatrix, 100.0f);
            WF(kHolder + kMatrix + 0x14, 100.0f);
            WF(kHolder + kMatrix + 0x30, 1900.0f);
            WF(kHolder + kMatrix + 0x34, 2000.0f);
            WF(kHolder + kMatrix + 0x3C, 1.0f);
            W32(kProbe + kOne, 0u); W32(kProbe + kPoint, 0u); W32(kProbe + kPoint + 4, 0u); W32(kProbe + kPoint + 8, 0u);
        };
        crossing();
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 2u && R32(kProbe + kOne) == bitsOf(1.0f) &&
                   R32(kProbe + kPoint) == bitsOf(2.0f) && R32(kProbe + kPoint + 4) == bitsOf(1.0f) &&
                   R32(kProbe + kPoint + 8) == bitsOf(2.0f));
        crossing(); WF(kHolder + kMatrix + 0x30, 1000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe() && R32(kProbe + kOne) == 0u);
        crossing(); WF(kHolder + kMatrix + 0x30, 3000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kHolder + kMatrix + 0x34, 1000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kHolder + kMatrix + 0x34, 3000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kHolder + kMatrix + 0x30, 1528.0f); // x = 200 + 1528 - 1728 = 0
        GA2T_CHECK(run() == kSlot[1]);
        crossing(); WF(kHolder + kMatrix + 0x30, 2167.0f); // 639
        GA2T_CHECK(run() == kSlot[1]);
        crossing(); WF(kHolder + kMatrix + 0x30, 1527.0f);
        GA2T_CHECK(run() == 0u);
        crossing(); WF(kHolder + kMatrix + 0x30, 2168.0f);
        GA2T_CHECK(run() == 0u);
        crossing(); WF(kHolder + kMatrix + 0x34, 1708.0f); // y = 100 + 1708 - 1808 = 0
        GA2T_CHECK(run() == kSlot[1]);
        crossing(); WF(kHolder + kMatrix + 0x34, 2187.0f); // 479
        GA2T_CHECK(run() == kSlot[1]);
        crossing(); WF(kHolder + kMatrix + 0x34, 1707.0f);
        GA2T_CHECK(run() == 0u);
        crossing(); WF(kHolder + kMatrix + 0x34, 2188.0f);
        GA2T_CHECK(run() == 0u);
        crossing(); WF(kHolder + kMatrix + 0x3C, 0.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kProbe + 0x10, 0.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kSelf + kAxis + 12, -20.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kSelf + kAxis + 12, 2.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kSelf + kAxis + 12, -8.0f); WF(kHolder + kMatrix + 0x30, 1000.0f); // t = 1: x = 800 + 1000 - 1728 = 72
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kPoint) == bitsOf(8.0f));
        crossing(); WF(kSelf + kAxis + 12, 0.0f); // t = 0
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kPoint) == bitsOf(0.0f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64ProbeSelectedTable);
#endif
}
GA2_END_DISC_NS
