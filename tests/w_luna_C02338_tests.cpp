// Synthetic RAM-only coverage for C02338's distance, candidate, and projection filters.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"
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
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kGame = 0x00900000u;
        constexpr uint32_t kOwner = 0x00910000u;
        constexpr uint32_t kItems = 0x00a00000u;
        constexpr uint32_t kCandidates = 0x00a01000u;
        constexpr uint32_t kBounds = 0x00a02000u;
        constexpr uint32_t kPoint = 0x00a03000u;
        constexpr uint32_t kModelA = 0x00a10000u;
        constexpr uint32_t kModelB = 0x00a11000u;
        constexpr uint32_t kItemA = 0x00a20000u;
        constexpr uint32_t kItemB = 0x00a21000u;

        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, sizeof(v)); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), sizeof(v)); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, sizeof(v)); }
        constexpr uint32_t kScreen = 0xb00000u, kWorld = 0xb00100u;

        void identity(uint32_t address)
        {
            for (unsigned i = 0; i < 4; ++i)
                WF(address + 0x14u * i, 1.0f);
        }

        void item(uint32_t obj, uint32_t model, float x)
        {
            W32(obj + 8, model);
            W32(obj + 0x8c, 1);
            identity(model + 0x90);
            WF(obj + 0xd0, x);
            WF(obj + 0xdc, 1.0f);
        }

        uint32_t setup()
        {
            installArena();
            installContext().r[29] = _mm_cvtsi32_si128(0x01fc0000);
            W32(kData_GamePtr_2cca6c, kGame);
            W32(kSelf + 0x14, kOwner);
            W32(kOwner + 8, kGame);
            W32(kSelf + 8, kCandidates);
            W32(kSelf + 0xc, kCandidates + 8);
            W32(kCandidates, kItemA);
            W32(kCandidates + 4, kItemB);
            WF(kGame + 0x90, 1.0f);
            WF(kPoint, 4.0f);
            WF(kPoint + 12, 1.0f);
            item(kItemA, kModelA, 1.0f);
            item(kItemB, kModelB, 2.0f);
            const uint32_t projection = Game_FieldAddr4C0(gptr<void>(kGame)).addr;
            identity(projection);
            WF(projection + 0x30, 2048.0f);
            WF(projection + 0x34, 2048.0f);
            WF(kBounds, 321.0f);
            WF(kBounds + 4, 240.0f);
            WF(kBounds + 8, 322.0f);
            WF(kBounds + 12, 240.0f);
            return projection;
        }

        void filter(float radius = 4.0f)
        {
            Game_FilterProjectedItems_C02338(radius, gptr<void>(kSelf), gptr<uint32_t>(kItems),
                                              2, gptr<float>(kBounds), gptr<float>(kPoint));
        }

        int32_t collect(int32_t cap, float radius = 4.0f)
        {
            return Game_CollectProjectedItems_C02337(radius, gptr<void>(kSelf), gptr<float>(kScreen),
                                                     gptr<float>(kWorld), cap, gptr<float>(kBounds), gptr<float>(kPoint));
        }

        void seedCollectOutputSentinels()
        {
            W32(kScreen, 0x13579bdfu);
            W32(kScreen + 4, 0x2468ace0u);
            W32(kWorld, 0xdeadbeefu);
            W32(kWorld + 4, 0xcafef00du);
            W32(kWorld + 8, 0x89abcdefu);
            W32(kWorld + 12, 0x76543210u);
        }

        bool collectOutputSentinelsUnchanged()
        {
            return R32(kScreen) == 0x13579bdfu && R32(kScreen + 4) == 0x2468ace0u
                && R32(kWorld) == 0xdeadbeefu && R32(kWorld + 4) == 0xcafef00du
                && R32(kWorld + 8) == 0x89abcdefu && R32(kWorld + 12) == 0x76543210u;
        }

        void testFilter()
        {
            setup();
            W32(kItems, kItemA);
            W32(kItems + 4, kItemB);
            filter(3.0f);
            GA2T_CHECK(!R32(kItems) && !R32(kItems + 4));
            filter();
            GA2T_CHECK(R32(kItems) == kItemB && R32(kItems + 4) == kItemA);
            filter();
            GA2T_CHECK(R32(kItems) == kItemB && R32(kItems + 4) == kItemA);

            // Retain B, skip its duplicate and fill the second slot with A.
            W32(kItems + 4, 0);
            filter();
            GA2T_CHECK(R32(kItems) == kItemB && R32(kItems + 4) == kItemA);
            W32(kItemA + 0x8c, 0);
            WF(kItemB + 0xd0, 10.0f);
            filter();
            GA2T_CHECK(!R32(kItems) && !R32(kItems + 4));

            const auto projection = setup();
            WF(projection + 0x3c, 0.0f);
            filter();
            GA2T_CHECK(!R32(kItems) && !R32(kItems + 4));
            WF(projection + 0x3c, 1.0f);
            WF(kItemA + 0xd0, -1.0f);
            WF(kItemB + 0xd0, -2.0f);
            WF(kBounds, 318.0f);
            // Negative facing skips B but the first entry A falls through to projection.
            filter();
            GA2T_CHECK(R32(kItems) == kItemA && !R32(kItems + 4));
        }

        void testFilterRefillsDistanceClearedSlot()
        {
            setup();
            W32(kItems, kItemA);
            W32(kItems + 4, kItemB);
            WF(kItemA + 0xd0, 9.0f); // 25 from point: cleared by the existing-item distance check
            constexpr uint32_t replacement = 0x00a22000u;
            item(replacement, kModelA, 1.0f);
            W32(kCandidates, replacement);
            // BC1FL clears the distant item in its delay slot and skips the count increment.
            // B stays in the list, so the reverse scan must fill A's slot with the new candidate.
            filter(4.0f);
            GA2T_CHECK(R32(kItems) == replacement);
            GA2T_CHECK(R32(kItems + 4) == kItemB);
        }

        void testFilterRangeRejectFpuResidue()
        {
            setup();
            W32(kItems, kItemA);
            W32(kItems + 4, kItemB);
            WF(kGame + 0xc0, 1.0f);
            WF(kGame + 0xc4, 5.0f);
            WF(kGame + 0xc8, 3.0f);
            WF(kPoint, 4.0f);
            WF(kPoint + 4, 2.0f);
            WF(kPoint + 8, -1.0f);

            filter(1.0f); // delta=(-3,3,4), f2=34; f12=1 selects the clear-and-return path
            GA2T_CHECK(R32(kItems) == 0u && R32(kItems + 4) == 0u);
            const auto &ctx = *::ga2::g_env.ctx;
            // Listing order: f0=camY-pointY, f1=camZ-pointZ, f2=the xyz dot, f3=pointZ.
            GA2T_CHECK(ctx.f[0] == 3.0f);
            GA2T_CHECK(ctx.f[1] == 4.0f);
            GA2T_CHECK(ctx.f[2] == 34.0f);
            GA2T_CHECK(ctx.f[3] == -1.0f);
            GA2T_CHECK(ctx.f[12] == 1.0f);
        }

        void testCollect()
        {
            setup();
            GA2T_CHECK(collect(2, 3.0f) == 0);
            GA2T_CHECK(collect(2) == 2);
            GA2T_CHECK(::ga2::at<float>(kScreen) == 322.0f && ::ga2::at<float>(kScreen + 4) == 240.0f);
            GA2T_CHECK(::ga2::at<float>(kScreen + 8) == 321.0f);
            GA2T_CHECK(::ga2::at<float>(kWorld) == 2.0f && ::ga2::at<float>(kWorld + 16) == 1.0f);
            // Reject B on the right bound. A must still fit under cap=1.
            WF(kBounds + 8, 321.0f);
            W32(kScreen + 8, 0xdeadbeefu);
            W32(kWorld + 16, 0xaabbccddu);
            GA2T_CHECK(collect(1) == 1);
            GA2T_CHECK(::ga2::at<float>(kScreen) == 321.0f && ::ga2::at<float>(kWorld) == 1.0f);
            GA2T_CHECK(R32(kScreen + 8) == 0xdeadbeefu && R32(kWorld + 16) == 0xaabbccddu);
            // A single facing candidate with W=0 must not touch either output.
            const auto zeroWProjection = setup();
            W32(kSelf + 0xc, kCandidates + 4);
            seedCollectOutputSentinels();
            WF(zeroWProjection + 0x3c, 0.0f);
            GA2T_CHECK(collect(2) == 0);
            GA2T_CHECK(collectOutputSentinelsUnchanged());

            // A facing candidate outside the right clip bound must not write.
            setup();
            W32(kSelf + 0xc, kCandidates + 4);
            seedCollectOutputSentinels();
            WF(kBounds, 319.0f);
            WF(kBounds + 8, 320.0f); // A projects to x=321, outside the valid 319..320 interval.
            GA2T_CHECK(collect(2) == 0);
            GA2T_CHECK(collectOutputSentinelsUnchanged());

            setup();
            W32(kItemB + 0x8c, 0);
            WF(kItemA + 0xd0, 6.0f);
            WF(kBounds + 8, 330.0f);
            GA2T_CHECK(collect(2) == 0);
            WF(kGame + 0x90, -1.0f);
            WF(kItemA + 0xd0, 1.0f);
            GA2T_CHECK(collect(2) == 1);
        }
    }

    int runProjectedItems()
    {
        const int before = counters().failures;
        testFilter();
        testFilterRefillsDistanceClearedSlot();
        testFilterRangeRejectFpuResidue();
        testCollect();
        return counters().failures - before;
    }
    GA2T_REGISTER(runProjectedItems);
}
GA2_END_DISC_NS
