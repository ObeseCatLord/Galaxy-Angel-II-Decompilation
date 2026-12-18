// Art-free test of the wave t64 probe search C01652 (mugen-1, eigou-1, eigou-2): the slot lists and modes, the skipped slots, the
// sphere test (Common_PointNearSegment_C00065 on real geometry), the six plane test and the plane crossing / screen projection of
// mode 2. Expected values are worked out from the instruction listing and the geometry, not from the source under test; the
// per-disc offsets below are the listing's.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t64.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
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
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGate = 0x764, kMode = 0x4F0, kSelected = 0x5FC, kStride = 100, kList = 0x904, kAlive = 0x3EC;
        constexpr uint32_t kState = 0x14, kPlanes = 0x510, kAxis = 0x560, kHit = 0x40, kScale = 0x964, kHandle = 0x76C, kMatrix = 0x570;
#else
        constexpr uint32_t kGate = 0x6A0, kMode = 0x450, kSelected = 0x554, kStride = 0x50, kList = 0x804, kAlive = 0x3BC;
        constexpr uint32_t kState = 0xA, kPlanes = 0x470, kAxis = 0x4C0, kHit = 0x3C, kScale = 0x85C, kHandle = 0x68C, kMatrix = 0x4D0;
#endif
        constexpr uint32_t kSelf = 0x00800000u, kProbe = 0x00810000u, kHolder = 0x00820000u, kOwner = 0x00830000u;
        constexpr uint32_t kSlot[4] = {0x00840000u, 0x00841000u, 0x00842000u, 0x00843000u};
        constexpr uint32_t kHnd = 0x00850000u, kRecTab = 0x00851000u, kEntries = 0x00852000u, kEntry = 0x00853000u,
                           kRec = 0x00854000u, kObjRec = 0x00855000u, kObj = 0x00856000u;
        constexpr uint32_t kProbeIdx = 3u, kOwnerRecord = 5u;

        // a fresh world: the list of the owner's record holds the table slots 1, 2 and 3 (bytes) then a negative byte; table word 1..3
        // are slots 0..2; every slot alive, in state 1, scale 4.0 (radius 4 * the state float 1.0), point (5, 3, 0, 0); the segment
        // runs from (0,0,0,0) to (10,0,0,0), radius 0 (so the crossing test is used for the selected slot in mode 2)
        void world(uint32_t mode)
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            W32(kData_Holder_t64, kHolder);
            W32(kHolder + kMode, mode);
            W32(kSelf + kGate, 1u);
            W32(kSelf + 0x178 + 4 * kProbeIdx, kOwner);
            W32(kProbe + 0x24, kProbeIdx);
            W32(kProbe + 0x20, 0xA5A5A5A5u);
            W32(kProbe + kHit, 0xA5A5A5A5u);
            W32(kOwner + 0x174, kOwnerRecord);
            // the state float 1.0 behind every slot's handle chain (Common_CurrentRecordWord4, then the object's word +0x24)
            W32(kHnd + 0x24, kRecTab);
            W32(kHnd + 0x44, kEntries);
            W32(kHnd + 0x50, 0u);
            W32(kEntries, kEntry);
            W32(kEntry, 0u);
            W32(kRecTab, kRec);
            W32(kRec + 4, kObjRec);
            W32(kObjRec + 0x20, kObj);
            WF(kObj + 0x24, 1.0f);
            W32(kOwner + kHandle, kHnd);
            WF(kOwner + kScale, 2.0f);
            W32(kOwner + 0x16C, 1u);
            WF(kProbe + 0, 0.0f); WF(kProbe + 4, 0.0f); WF(kProbe + 8, 0.0f); WF(kProbe + 12, 0.0f);
            WF(kProbe + 0x10, 10.0f); WF(kProbe + 0x14, 0.0f); WF(kProbe + 0x18, 0.0f); WF(kProbe + 0x1C, 0.0f);
            WF(kProbe + 0x2C, 0.0f);
            // the list bytes of the owner's record (and a decoy list in the record 4)
            const uint32_t list = kHolder + kOwnerRecord * kStride + kList;
            W8(list, 1); W8(list + 1, 2); W8(list + 2, 3); W8(list + 3, 0xFF);
            const uint32_t decoy = kHolder + 4 * kStride + kList;
            W8(decoy, 1); W8(decoy + 1, 0xFF);
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t s = kSlot[i];
                W32(kHolder + 0x178 + 4 * (i + 1), s);
                W32(s + kAlive, 1u);
                W32(s + 0x16C, 1u);
                W32(s + kHandle, kHnd);
                WF(s + kScale, 4.0f);
                WF(s + 0x190, 5.0f); WF(s + 0x194, 3.0f); WF(s + 0x198, 0.0f); WF(s + 0x19C, 0.0f);
                W32(s + 0x168, 0x1000u + i);
            }
        }
        uint32_t run() { return Game_FindSlotHitByProbe_C01652(gptr<void>(kSelf), gptr<void>(kProbe)); }
        bool untouchedProbe() { return R32(kProbe + kHit) == 0xA5A5A5A5u; }
    }

    int runW64ProbeSlots()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // the first slot of the list whose sphere (radius 4 * 1.0 = 4, distance of the point (5,3,0) to the segment 3) touches
        for (uint32_t mode : {0u, 1u, 3u})
        {
            world(mode);
            GA2T_CHECK(run() == kSlot[0]);
            GA2T_CHECK(R32(kProbe + kHit) == 0x1000u && R32(kProbe + 0x20) == 0xA5A5A5A5u);
        }
        // modes outside 0..3: nothing
        for (uint32_t mode : {4u, 5u, 0x100u, 0xFFFFFFFFu, 0x80000000u, 0x7FFFFFFFu})
        {
            world(mode);
            GA2T_CHECK(run() == 0u && untouchedProbe());
        }
        // the gate word: zero clears the probe's word +0x20
        world(0);
        W32(kSelf + kGate, 0u);
        GA2T_CHECK(run() == kSlot[0] && R32(kProbe + 0x20) == 0u);
        world(9);
        W32(kSelf + kGate, 0u);
        GA2T_CHECK(run() == 0u && R32(kProbe + 0x20) == 0u);
        // a radius that is too small for the first slots (scale 2: radius 2 < 3): the third slot is the first hit
        world(0);
        WF(kSlot[0] + kScale, 2.0f);
        WF(kSlot[1] + kScale, 2.0f);
        GA2T_CHECK(run() == kSlot[2] && R32(kProbe + kHit) == 0x1002u);
        // no slot is near: the list ends at the negative byte
        world(0);
        for (uint32_t i = 0; i < 3; ++i)
            WF(kSlot[i] + kScale, 2.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // skipped slots: not in the table, not alive (any non-zero value is alive), in the skipped state
        world(0);
        W32(kHolder + 0x178 + 4 * 1, 0u);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x1001u);
        world(0);
        W32(kSlot[0] + kAlive, 0u);
        GA2T_CHECK(run() == kSlot[1]);
        world(0);
        W32(kSlot[0] + kAlive, 0x80000000u);
        GA2T_CHECK(run() == kSlot[0]);
        world(0);
        W32(kSlot[0] + 0x16C, kState);
        W32(kSlot[1] + 0x16C, kState + 1u);
        GA2T_CHECK(run() == kSlot[1]);
        world(0);
        W32(kSlot[0] + 0x16C, kState);
        W32(kSlot[1] + 0x16C, kState);
        W32(kSlot[2] + 0x16C, kState);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // a negative first byte ends the list at once; a hit slot behind a negative byte is not reached
        world(0);
        W8(kHolder + kOwnerRecord * kStride + kList, 0x80);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        world(0);
        W8(kHolder + kOwnerRecord * kStride + kList + 2, 0xFF);
        for (uint32_t i = 0; i < 2; ++i)
            WF(kSlot[i] + kScale, 2.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // the table index is a byte up to 127 (the table word at holder + 0x178 + 4 * 127)
        world(0);
        W8(kHolder + kOwnerRecord * kStride + kList, 127);
        W32(kHolder + 0x178 + 4 * 127, kSlot[2]);
        GA2T_CHECK(run() == kSlot[2] && R32(kProbe + kHit) == 0x1002u);
        // the owner record index selects the list (record 4 holds slot 1 only)
        world(0);
        W32(kOwner + 0x174, 4u);
        GA2T_CHECK(run() == kSlot[0]);
        W32(kHolder + 4 * kStride + kList, 0xFF);
        GA2T_CHECK(run() == 0u);
#if GA2_DISC_IS(EIGOU_1)
        // the owner's state word +0x170 = 7 adds the owner's radius (2.0 * 1.0) when the probe's word +0x34 is set: 2 + 1 = 3 touches
        // the point at distance 3 only with the owner's share 3 (scale 3.0: radius 1 + 3 = 4)
        auto weak = [&]() {
            for (uint32_t i = 0; i < 3; ++i)
                WF(kSlot[i] + kScale, 1.0f);
        };
        world(0); weak();
        GA2T_CHECK(run() == 0u);
        world(0); weak(); W32(kOwner + 0x170, 7u); W32(kProbe + 0x34, 1u); WF(kOwner + kScale, 3.0f);
        GA2T_CHECK(run() == kSlot[0]);
        world(0); weak(); W32(kOwner + 0x170, 7u); W32(kProbe + 0x34, 0u); WF(kOwner + kScale, 3.0f);
        GA2T_CHECK(run() == 0u);
        world(0); weak(); W32(kOwner + 0x170, 6u); W32(kProbe + 0x34, 1u); WF(kOwner + kScale, 3.0f);
        GA2T_CHECK(run() == 0u);
        world(0); weak(); W32(kOwner + 0x170, 7u); W32(kProbe + 0x34, 0x80000000u); WF(kOwner + kScale, 3.0f);
        GA2T_CHECK(run() == kSlot[0]);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64ProbeSlots);

    // ---------------------------------------------------------------------------------------------------- mode 2
    int runW64ProbeSelected()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // slots 0..2 are the table words 1..3; the selected slot (holder word at kSelected = table index 2) is slot 1
        auto selectWorld = [&]() {
            world(2);
            W32(kHolder + kSelected, 2u);
            // the other slots never hit: their sphere is too small (radius 2 < 3)
            WF(kSlot[0] + kScale, 2.0f);
            WF(kSlot[2] + kScale, 2.0f);
            // the selected slot would hit by its sphere (radius 4), which the mode 2 branch does not use
        };
        // radius set: the six plane test with the probe's end point. Planes at self + kPlanes (16 bytes each, all zero here): the
        // point's dot products are 0, not above the radius, so plane 5 gives 2 (-radius <= 0 <= radius): a hit
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x1001u);
        // a plane 0..4 with a dot above the radius (point x = 10, plane (1,0,0,0)): class 0, no hit; every other slot misses
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSelf + kPlanes + 0x10 * 2, 1.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // plane 5 above the radius: class 1, a hit
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSelf + kPlanes + 0x50, 1.0f);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x1001u);
        // plane 5 below -radius: class 3, no hit
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSelf + kPlanes + 0x50, -1.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // the selected index names the same slot through another table word (index 7); and an index with no slot (table word 8 is
        // zero): no slot is the selected one, every slot gets the sphere test (slot 1 has scale 4 and hits; with scale 2 none does)
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        W32(kHolder + kSelected, 7u);
        W32(kHolder + 0x178 + 4 * 7, kSlot[1]);
        GA2T_CHECK(run() == kSlot[1]);
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        W32(kHolder + kSelected, 8u);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x1001u); // slot 1 (scale 4) is hit by the sphere test, not the planes
        WF(kSlot[1] + kScale, 2.0f);
        GA2T_CHECK(run() == 0u);
        // a non-selected slot with a big enough sphere is hit generically
        selectWorld();
        WF(kProbe + 0x2C, 1.0f);
        WF(kSlot[0] + kScale, 4.0f);
        GA2T_CHECK(run() == kSlot[0] && R32(kProbe + kHit) == 0x1000u);
        // the radius zero: the plane crossing. Plane vector n = (1, 0, 0, -2) (the plane x = 2), p0 = (0, 1, 2, 1), p1 = (8, 1, 2, 1):
        // t = -(p0.n) / (d.n) = 2 / 8 = 0.25, the crossing point (2, 1, 2); the matrix rows (100,0,0,0) (0,100,0,0) (0,0,0,0)
        // (1900,2000,0,1) give (2100, 2100, 0, 1): screen x = 2100 - 2048 + 320 = 372, y = 2100 - 2048 + 240 = 292, on the screen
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
            W32(kProbe + 0x5C, 0u); W32(kProbe + 0x50, 0u); W32(kProbe + 0x54, 0u); W32(kProbe + 0x58, 0u);
        };
        auto crossed = [&]() {
            return R32(kProbe + kHit) == 0x1001u && R32(kProbe + 0x5C) == bitsOf(1.0f) && R32(kProbe + 0x50) == bitsOf(2.0f) &&
                   R32(kProbe + 0x54) == bitsOf(1.0f) && R32(kProbe + 0x58) == bitsOf(2.0f);
        };
        crossing();
        GA2T_CHECK(run() == kSlot[1] && crossed());
        // the crossing point off the screen: x below 0 (r3.x = 1000: 1200 - 2048 + 320 < 0), above 639 (r3.x = 3000), y below 0 and
        // above 479
        crossing(); WF(kHolder + kMatrix + 0x30, 1000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe() && R32(kProbe + 0x5C) == 0u);
        crossing(); WF(kHolder + kMatrix + 0x30, 3000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kHolder + kMatrix + 0x34, 1000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kHolder + kMatrix + 0x34, 3000.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // the corners of the screen: x = 0 (r3.x = 1728 - 200 = 1528 gives 3, so r3.x = 1528 - 3 ... use exact: 100*2 + r3.x - 2048 + 320
        // = 0 -> r3.x = 1528) and x = 639 (r3.x = 2167)
        crossing(); WF(kHolder + kMatrix + 0x30, 1528.0f);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + kHit) == 0x1001u);
        crossing(); WF(kHolder + kMatrix + 0x30, 2167.0f);
        GA2T_CHECK(run() == kSlot[1]);
        crossing(); WF(kHolder + kMatrix + 0x30, 1527.0f);
        GA2T_CHECK(run() == 0u);
        crossing(); WF(kHolder + kMatrix + 0x30, 2168.0f);
        GA2T_CHECK(run() == 0u);
        // y = 0 (100 + r3.y - 2048 + 240 = 0 -> r3.y = 1708) and y = 479 (r3.y = 2187)
        crossing(); WF(kHolder + kMatrix + 0x34, 1708.0f);
        GA2T_CHECK(run() == kSlot[1]);
        crossing(); WF(kHolder + kMatrix + 0x34, 2187.0f);
        GA2T_CHECK(run() == kSlot[1]);
        crossing(); WF(kHolder + kMatrix + 0x34, 1707.0f);
        GA2T_CHECK(run() == 0u);
        crossing(); WF(kHolder + kMatrix + 0x34, 2188.0f);
        GA2T_CHECK(run() == 0u);
        // w = 0: no projection
        crossing(); WF(kHolder + kMatrix + 0x3C, 0.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // d.n = 0 (the segment parallel to the plane): no crossing
        crossing(); WF(kProbe + 0x10, 0.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // the crossing outside the segment: t = 2 / 8 is inside; move the plane to x = 20 (n = (1,0,0,-20): t = 20 / 8 > 1) and to
        // x = -2 (t < 0)
        crossing(); WF(kSelf + kAxis + 12, -20.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        crossing(); WF(kSelf + kAxis + 12, 2.0f);
        GA2T_CHECK(run() == 0u && untouchedProbe());
        // t = 1 exactly (plane x = 8) and t = 0 (plane x = 0) count as inside
        crossing(); WF(kSelf + kAxis + 12, -8.0f); WF(kHolder + kMatrix + 0x30, 1000.0f); // x = 100 * 8 + 1000 - 1728 = 72
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + 0x50) == bitsOf(8.0f));
        crossing(); WF(kSelf + kAxis + 12, 0.0f);
        GA2T_CHECK(run() == kSlot[1] && R32(kProbe + 0x50) == bitsOf(0.0f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64ProbeSelected);
#endif
}
GA2_END_DISC_NS
