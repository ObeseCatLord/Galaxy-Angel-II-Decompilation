// t177: the steering around map boundaries (C06896, C02152) and the pick of another slot (C06859, C01962), on synthetic
// game, map and unit records. Offsets are taken from the instruction listings of each disc.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t177.h"
#include "w_t157_support.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t177c
    {
        using namespace t57env;
        using ::ga2::gptr;
        constexpr uint32_t kSelf = 0x00c70000u, kGame = 0x00c60000u, kMap = 0x00c00000u, kCols = 0x00c01000u,
                           kCells = 0x00c02000u, kHeads = 0x00c10000u, kSegments = 0x00c30000u, kScratch = 0x00c40000u,
                           kPayload = 0x00c50000u, kRecords = 0x00a20000u, kRows = 0x00c80000u;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kChild = 0x5c0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kChild = 0x520u;
#else
        constexpr uint32_t kChild = 0x510u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBlocked = 0x24cu, kReach = 0x210u, kSide = 0x214u, kVelocity = 0x190u, kPosition = 0x180u,
                           kGoal = 0x250u, kTrail = 0x320u, kSegmentArray = 0x18u, kSegmentCount = 0x1cu, kColumns = 0x14u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBlocked = 0x294u, kReach = 0x258u, kSide = 0x25cu, kVelocity = 0x1a0u, kPosition = 0x190u,
                           kGoal = 0x2a0u, kTrail = 0x380u, kSegmentArray = 0x20u, kSegmentCount = 0x24u, kColumns = 0x1cu;
#else
        constexpr uint32_t kBlocked = 0x288u, kReach = 0x24cu, kSide = 0x250u, kVelocity = 0x1a0u, kPosition = 0x190u,
                           kGoal = 0x290u, kTrail = 0x360u, kSegmentArray = 0x20u, kSegmentCount = 0x24u, kColumns = 0x1cu;
#endif

        void putF(uint32_t at, float f) { std::memcpy(mem(at), &f, 4u); }
        float getF(uint32_t at)
        {
            float f;
            std::memcpy(&f, mem(at), 4u);
            return f;
        }
        void putV(uint32_t at, float x, float y, float z, float w)
        {
            putF(at, x);
            putF(at + 4u, y);
            putF(at + 8u, z);
            putF(at + 12u, w);
        }
        std::vector<uint8_t> bytes(uint32_t at, uint32_t n) { return std::vector<uint8_t>(mem(at), mem(at) + n); }

        struct Segment
        {
            float x0, z0, x1, z1, px, pz;
        };

        // the map object: the segment list and a 16 x 24 cell grid; `filled` puts one triangle in the cell of (10, 50)
        void buildMap(const std::vector<Segment> &segments, bool filled)
        {
            std::memset(mem(kGame), 0, 0x1000u);
            std::memset(mem(kMap), 0, 0x100u);
            put32(kData_GameObjPtr_t177, kGame);
            // the sine polynomial's coefficients (t^9 .. t^3), which the turned directions are computed with
            putV(kData_AxlSinCoefs, 2.7557319e-6f, -1.9841270e-4f, 8.3333333e-3f, -1.6666667e-1f);
            put32(kGame + kChild, kMap);
            put32(kMap + kSegmentCount, static_cast<uint32_t>(segments.size()));
            put32(kMap + kSegmentArray, kSegments);
            for (size_t i = 0; i < segments.size(); ++i)
            {
                const Segment &s = segments[i];
                const float values[6] = {s.x0, s.z0, s.x1, s.z1, s.px, s.pz};
                std::memcpy(mem(kSegments + static_cast<uint32_t>(i) * 0x20u), values, sizeof values);
            }
            put32(kMap + 4u, 16u);
            put32(kMap + 8u, 24u);
            put32(kMap + 0xcu, 16u);
            put32(kMap + 0x10u, 24u);
            put32(kMap + kColumns, kCols);
            for (uint32_t x = 0; x < 32u; ++x)
            {
                put32(kCols + x * 4u, kCells + x * 0x200u);
                for (uint32_t y = 0; y < 32u; ++y)
                {
                    const uint32_t head = kHeads + (x * 32u + y) * 0x10u;
                    put32(kCells + x * 0x200u + y * 8u + 4u, head);
                    put32(head, head);
                }
            }
            if (filled)
            {
                const uint32_t head = kHeads + (2u * 32u + 7u) * 0x10u, node = kHeads - 0x100u;
                put32(head, node);
                put32(node, head);
                put32(node + 8u, kPayload);
                putV(kPayload, 0.0f, 0.0f, 0.0f, 0.0f);
                put32(kPayload + 0xcu, 0x1234u);
                putV(kPayload + 0x10u, 100.0f, 0.0f, 0.0f, 0.0f);
                putV(kPayload + 0x20u, 0.0f, 0.0f, 100.0f, 0.0f);
            }
        }

        void steer(uint32_t self, float dt)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Game_SteerAroundBoundary_C06896(gptr<void>(self), dt);
#else
            Game_SteerAroundBoundary_C02152(gptr<void>(self), dt);
#endif
        }

        // the object at (10000, 2, 50000) moving +x, reach 1 (the look-ahead ends at x = 15000), goal length 4 * side
        void buildObject(float side)
        {
            std::memset(mem(kSelf), 0, 0x1000u);
            putV(kSelf + kPosition, 10000.0f, 2.0f, 50000.0f, 1.0f);
            putV(kSelf + kVelocity, 10000.0f, 0.0f, 0.0f, 0.0f);
            putF(kSelf + kReach, 1.0f);
            putF(kSelf + kSide, side);
            putV(kSelf + kGoal, 111.0f, 222.0f, 333.0f, 444.0f);
        }

        // position + the unit vector of (x, 0, z) times length, as the VU0 sequence computes it
        void expectedGoal(float *out, float x, float z, float length)
        {
            float sum = x * x;
            sum = sum + 0.0f * 0.0f;
            sum = sum + z * z;
            const float root = std::sqrt(sum);
            const float inverse = 1.0f / (0.0f + root);
            const float ux = x * inverse, uy = 0.0f * inverse, uz = z * inverse;
            const float sx = ux * length, sy = uy * length, sz = uz * length;
            out[0] = 10000.0f + sx;
            out[1] = 2.0f + sy;
            out[2] = 50000.0f + sz;
            out[3] = 1.0f + 0.0f;
        }
    }

    // ---------------------------------------------------------------- C06896 / C02152, the look-ahead
    int runW177SteerLookAhead()
    {
        using namespace t177c;
        const int before = counters().failures;
        constexpr float kSideLength = 500.0f; // goals at 2000 world units = 2 map units
        const Segment wall{11.0f, 49.0f, 11.0f, 51.0f, 3.0f, 4.0f};
        // nothing on the way: no change
        {
            Env57 env;
            buildMap({Segment{16.0f, 49.0f, 16.0f, 51.0f, 3.0f, 4.0f}}, false);
            buildObject(kSideLength);
            const auto image = bytes(kSelf, 0x1000u);
            steer(kSelf, 0.25f);
            GA2T_CHECK(bytes(kSelf, 0x1000u) == image);
        }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // a crossing: the goal is 4 * side from the position along the segment's two payload floats
        {
            Env57 env;
            buildMap({wall}, false);
            buildObject(kSideLength);
            auto image = bytes(kSelf, 0x1000u);
            float goal[4];
            expectedGoal(goal, wall.px, wall.pz, 2000.0f);
            std::memcpy(image.data() + kGoal, goal, 16u);
            const uint32_t one = 1u;
            std::memcpy(image.data() + kBlocked, &one, 4u);
            steer(kSelf, 0.25f);
            GA2T_CHECK(bytes(kSelf, 0x1000u) == image);
            GA2T_CHECK(std::fabs(getF(kSelf + kGoal) - 11200.0f) < 0.1f && std::fabs(getF(kSelf + kGoal + 8u) - 51600.0f) < 0.1f);
        }
#else
        // a crossing: the turned directions are tried until one is free. The payload is (1, 0): the wall at x = 11 (z 49 .. 51)
        // stops the turns up to 40 degrees (there z at x = 11 is within 1), so the 50 degree one is taken
        for (const bool filled : {false, true})
        {
            Env57 env;
            buildMap({Segment{11.0f, 49.0f, 11.0f, 51.0f, 1.0f, 0.0f}}, filled);
            buildObject(kSideLength);
            auto image = bytes(kSelf, 0x1000u);
            const float angle = Axl_WrapAngle(50.0f * ::ga2::floatFromBits(0x3c8efa34u));
            const float cosine = Axl_Cos(angle), sine = Axl_Sin(angle);
            const float x = 1.0f * cosine + 0.0f * sine;
            const float z = 0.0f * cosine - 1.0f * sine;
            float goal[4];
            expectedGoal(goal, x, z, 2000.0f);
            std::memcpy(image.data() + kGoal, goal, 16u);
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t mark = filled ? 1u : 0u; // eigou-1 keeps the mark only while the own cell is not free
#else
            const uint32_t mark = 1u;
#endif
            std::memcpy(image.data() + kBlocked, &mark, 4u);
            steer(kSelf, 0.25f);
            GA2T_CHECK(bytes(kSelf, 0x1000u) == image);
            GA2T_CHECK(std::fabs(getF(kSelf + kGoal) - 11285.6f) < 1.0f && std::fabs(getF(kSelf + kGoal + 8u) - 48467.9f) < 1.0f);
        }
        // walled in on all four sides: every direction crosses and the mark is cleared; the goal is the last one tried (350)
        {
            Env57 env;
            buildMap({Segment{11.1f, 47.0f, 11.1f, 53.0f, 1.0f, 0.0f}, Segment{8.9f, 47.0f, 8.9f, 53.0f, 1.0f, 0.0f},
                      Segment{7.0f, 51.1f, 13.0f, 51.1f, 1.0f, 0.0f}, Segment{7.0f, 48.9f, 13.0f, 48.9f, 1.0f, 0.0f}},
                     false);
            buildObject(kSideLength);
            auto image = bytes(kSelf, 0x1000u);
            const float angle = Axl_WrapAngle(350.0f * ::ga2::floatFromBits(0x3c8efa34u));
            const float cosine = Axl_Cos(angle), sine = Axl_Sin(angle);
            float goal[4];
            expectedGoal(goal, 1.0f * cosine + 0.0f * sine, 0.0f * cosine - 1.0f * sine, 2000.0f);
            std::memcpy(image.data() + kGoal, goal, 16u);
            steer(kSelf, 0.25f);
            GA2T_CHECK(bytes(kSelf, 0x1000u) == image);
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177SteerLookAhead);

    // ---------------------------------------------------------------- C06896 / C02152, while blocked
    int runW177SteerBlocked()
    {
        using namespace t177c;
        const int before = counters().failures;
        for (const bool near : {false, true})
            for (const bool filled : {false, true})
            {
                Env57 env;
                auto &ctx = env.ctx;
                const auto build = [&] {
                    env.reseed();
                    buildMap({}, filled);
                    buildObject(500.0f);
                    put32(kSelf + kBlocked, 1u);
                    putF(kSelf + kReach, 4000.0f); // radius 2000
                    putV(kSelf + kTrail, 7000.0f, 2.0f, 50000.0f, 1.0f);
                    if (near)
                        putV(kSelf + kGoal, 10500.0f, 2.0f, 50000.0f, 1.0f);
                    else
                        putV(kSelf + kGoal, 10000.0f, 2.0f, 59000.0f, 1.0f);
                    std::memset(mem(kScratch), 0, 0x10u);
                };
                build();
                const auto initial = bytes(kSelf, 0x1000u);
                steer(kSelf, 0.25f);
                const auto got = bytes(kSelf, 0x1000u);
                if (near && filled)
                {
                    auto want = initial;
                    const uint32_t zero = 0u;
                    std::memcpy(want.data() + kBlocked, &zero, 4u);
                    GA2T_CHECK(got == want);
                    continue;
                }
                // otherwise the point resolved from the goal is tracked: the same callees run by hand give the same object
                build();
                ctx.f[20] = 0.0f;
                (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(kGame), gptr<float>(kScratch),
                                                                     gptr<float>(kSelf + kPosition),
                                                                     gptr<float>(kSelf + kGoal));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                Game_TrackTargetDirection_C06891(gptr<void>(kSelf), gptr<float>(kScratch), 0.25f);
#else
                Game_TrackTargetDirection_C02148(gptr<void>(kSelf), gptr<float>(kScratch), 0.25f);
#endif
                const auto want = bytes(kSelf, 0x1000u);
                GA2T_CHECK(got == want);
                GA2T_CHECK(want != initial); // the tracking does write the object
                GA2T_CHECK(get32(kSelf + kBlocked) == 1u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177SteerBlocked);

    // ---------------------------------------------------------------- C06859 / C01962
    namespace t177c
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kActive = 0x364u, kRank = 0x1d0u, kKind = 0x994u, kTarget = 0x2fcu, kPrevious = 0x300u,
                           kSpecial = 0x37u, kLimit = 0x39u, kPlayer = 0x544u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kActive = 0x3ecu, kRank = 0x208u, kKind = 0xb74u, kTarget = 0x360u, kPrevious = 0x364u,
                           kSpecial = 0x41u, kLimit = 0x43u, kPlayer = 0x5fcu, kFlag = 0xba4u, kMatrix = 0x790u;
#else
        constexpr uint32_t kActive = 0x3bcu, kRank = 0x204u, kKind = 0xa74u, kTarget = 0x340u, kPrevious = 0x344u,
                           kSpecial = 0x37u, kLimit = 0x39u, kPlayer = 0x554u, kFlag = 0xaa4u, kMatrix = 0x6ccu;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kTable = 0x178u;
#else
        constexpr uint32_t kTable = 0x174u;
#endif
        constexpr uint32_t kOld = 0x0badc0deu;
        uint32_t rec(uint32_t i) { return kRecords + i * 0x1000u; }

        void resetWorld()
        {
            std::memset(mem(kGame), 0, 0x1000u);
            std::memset(mem(kSelf), 0, 0x1000u);
            std::memset(mem(kRecords), 0, 0x48u * 0x1000u);
            std::memset(mem(kData_TextWindow_t177), 0, 0x88u);
            std::memset(mem(kRows), 0, 0x200u);
            put32(kData_GameObjPtr_t177, kGame);
            put32(kData_TextWindow_t177 + 0xcu, 32u);
            put32(kData_TextWindow_t177 + 0x10u, 100u);
            put32(kData_TextWindow_t177 + 0x14u, kRows);
            put32(kData_TextWindow_t177 + 0x1cu, 8u);
            t157test::seedStdio();
            putString57(kData_StrRepairRequest_t177, "repair");
            put32(kSelf + kTarget, kOld);
            put32(kSelf + kPrevious, 0x11111111u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            put32(kSelf + 0x16cu, 1u);
            put32(kGame + kMatrix + 4u, 1u); // team 0 against team 1
#endif
        }
        // a present, usable unit in slot i
        void unit(uint32_t i, int32_t rank, uint32_t number = 1u)
        {
            put32(kGame + kTable + i * 4u, rec(i));
            put32(rec(i) + kActive, 1u);
            put32(rec(i) + kRank, static_cast<uint32_t>(rank));
            put32(rec(i) + kKind, 1u);
            put32(rec(i) + 0x168u, number);
            put32(rec(i) + 0x174u, 1u);
        }
        int32_t pick()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return Game_PickRepairSlot_C06859(gptr<void>(kSelf));
#else
            return Game_PickRepairSlot_C01962(gptr<void>(kSelf));
#endif
        }
        std::string announced() { return std::string(reinterpret_cast<const char *>(mem(kRows))); }
        // picked slot (0: nothing was picked and nothing changes)
        void expectPick(uint32_t slot, int line)
        {
            const int32_t got = pick();
            const bool ok = slot ? got == 1 && get32(kSelf + kTarget) == rec(slot) && get32(kSelf + kPrevious) == rec(slot)
                                 : got == 0 && get32(kSelf + kTarget) == kOld && get32(kSelf + kPrevious) == 0x11111111u;
            if (!ok)
                std::fprintf(stderr, "t177 pick at line %d: %d target %08x\n", line, got, get32(kSelf + kTarget));
            GA2T_CHECK(ok);
        }
    }

    int runW177PickChoice()
    {
        using namespace t177c;
        const int before = counters().failures;
        Env57 env;
        // nothing to choose from
        resetWorld();
        expectPick(0u, __LINE__);
        GA2T_CHECK(announced().empty());
        // the range of slots and the conditions on a unit
        resetWorld();
        unit(7u, 3);
        expectPick(7u, __LINE__);
        resetWorld();
        unit(kLimit - 1u, 3);
        expectPick(kLimit - 1u, __LINE__);
        resetWorld();
        unit(kLimit, 3);
        unit(8u, 9);
        expectPick(8u, __LINE__);
        resetWorld();
        unit(5u, 1);
        put32(rec(5u) + kActive, 0u);
        unit(6u, 0);
        unit(7u, -2);
        unit(9u, 1);
        put32(rec(9u) + kKind, 2u);
        unit(10u, 50);
        expectPick(10u, __LINE__);
        // the lowest rank wins
        resetWorld();
        unit(5u, 9);
        unit(7u, 4);
        unit(11u, 6);
        expectPick(7u, __LINE__);
        resetWorld();
        unit(5u, 2);
        unit(7u, 4);
        unit(11u, 6);
        expectPick(5u, __LINE__);
        // the special object with slot 3 usable: the lowest one unless slot 3 already has it, then the "second" one, which is
        // the last element that was not lower than the lowest so far
        for (const bool taken : {false, true})
        {
            resetWorld();
            put32(kSelf + 0x168u, kSpecial);
            unit(3u, 20);
            put32(rec(3u) + kKind, 2u);
            unit(5u, 9);
            unit(7u, 4);
            unit(11u, 4);
            unit(12u, 6);
            put32(rec(3u) + kTarget, taken ? rec(7u) : rec(5u));
            put32(kGame + 0x54cu, 0u);
            expectPick(taken ? 12u : 7u, __LINE__);
        }
        // one candidate only and slot 3 already has it: nothing
        for (const bool taken : {false, true})
        {
            resetWorld();
            put32(kSelf + 0x168u, kSpecial);
            unit(3u, 20);
            put32(rec(3u) + kKind, 2u);
            unit(7u, 4);
            put32(rec(3u) + kTarget, taken ? rec(7u) : rec(5u));
            expectPick(taken ? 0u : 7u, __LINE__);
        }
        // the special object does not choose its own slot
        resetWorld();
        put32(kSelf + 0x168u, kSpecial);
        unit(kSpecial, 1);
        unit(0x35u, 7);
        expectPick(0x35u, __LINE__);
        resetWorld();
        put32(kSelf + 0x168u, 2u);
        unit(kSpecial, 1);
        unit(0x35u, 7);
        expectPick(kSpecial, __LINE__);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177PickChoice);

    int runW177PickGather()
    {
        using namespace t177c;
        const int before = counters().failures;
        Env57 env;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // units whose number is in the range based at 10 or at 0x32 are passed over
        resetWorld();
        unit(5u, 1, 20u);
        unit(6u, 1, 0x32u);
        unit(7u, 8, 0x33u);
        expectPick(7u, __LINE__);
        // while game +0x54c is set the special object looks from slot 0x33 on
        for (const uint32_t set54c : {0u, 1u})
        {
            resetWorld();
            put32(kSelf + 0x168u, kSpecial);
            put32(kGame + 0x54cu, set54c);
            unit(0x32u, 1);
            unit(0x33u, 8);
            expectPick(set54c ? 0x33u : 0x32u, __LINE__);
        }
        // and the object with number 3 stops after slot 6
        for (const uint32_t set54c : {0u, 1u})
        {
            resetWorld();
            put32(kSelf + 0x168u, 3u);
            put32(kGame + 0x54cu, set54c);
            unit(5u, 9);
            unit(6u, 8);
            unit(7u, 1);
            expectPick(set54c ? 6u : 7u, __LINE__);
        }
        // a slot passed over by its range does not stop the walk
        resetWorld();
        put32(kSelf + 0x168u, 3u);
        put32(kGame + 0x54cu, 1u);
        unit(6u, 1, 20u);
        unit(7u, 8);
        unit(8u, 1);
        expectPick(7u, __LINE__);
        // the player's request: number 3 and the player's unit marked
        for (const uint32_t mark : {1u, 2u})
            for (const uint32_t number : {3u, 4u})
                for (const bool idle : {true, false})
                {
                    resetWorld();
                    put32(kSelf + 0x168u, number);
                    put32(kGame + kPlayer, 20u);
                    unit(20u, 30);
                    put32(rec(20u) + kKind, 2u);
                    put32(rec(20u) + 0x9b4u, mark);
                    unit(9u, 1);
                    if (!idle)
                        put32(kData_TextWindowWordA_t177, 5u);
                    const bool request = mark == 1u && number == 3u;
                    expectPick(request ? 20u : 9u, __LINE__);
                    GA2T_CHECK(announced() == (request && idle ? "repair" : ""));
                }
        // the request for a unit that is not active still answers 1; the target stays and becomes the previous one
        resetWorld();
        put32(kSelf + 0x168u, 3u);
        put32(kGame + kPlayer, 20u);
        unit(20u, 30);
        put32(rec(20u) + kActive, 0u);
        put32(rec(20u) + 0x9b4u, 1u);
        GA2T_CHECK(pick() == 1 && get32(kSelf + kTarget) == kOld && get32(kSelf + kPrevious) == kOld);
#else
        // the class of the object (+0x16c), and the team matrix
        for (const uint32_t cls : {1u, 2u,
#if GA2_DISC_IS(EIGOU_1)
                                   0x3du, 0x33u
#else
                                   0x33u, 0x3du
#endif
             })
        {
            resetWorld();
            put32(kSelf + 0x16cu, cls);
            unit(7u, 4);
            const bool passes = cls == 1u ||
#if GA2_DISC_IS(EIGOU_1)
                                cls == 0x3du;
#else
                                cls == 0x33u;
#endif
            expectPick(passes ? 7u : 0u, __LINE__);
        }
        resetWorld();
        unit(5u, 1);
        put32(rec(5u) + 0x174u, 2u); // no matrix entry for this team
        unit(7u, 4);
        expectPick(7u, __LINE__);
        // the player's request: mode 3 and the player's unit flagged
        for (const uint32_t flag : {1u, 2u})
            for (const uint32_t mode : {3u, 4u})
                for (const bool idle : {true, false})
                {
                    resetWorld();
                    put32(kSelf + 0x170u, mode);
                    put32(kGame + kPlayer, 20u);
                    unit(20u, 30);
                    put32(rec(20u) + kKind, 2u);
                    put32(rec(20u) + kFlag, flag);
                    unit(9u, 1);
                    if (!idle)
                        put32(kData_TextWindowWordA_t177, 5u);
                    const bool request = flag == 1u && mode == 3u;
                    expectPick(request ? 20u : 9u, __LINE__);
                    GA2T_CHECK(announced() == (request && idle ? "repair" : ""));
                }
        // no request without a player, or with an inactive or unranked unit
        for (const int variant : {0, 1, 2})
        {
            resetWorld();
            put32(kSelf + 0x170u, 3u);
            put32(kGame + kPlayer, variant == 0 ? 0xffffffffu : 20u);
            unit(20u, variant == 2 ? 0 : 30);
            put32(rec(20u) + kKind, 2u);
            put32(rec(20u) + kFlag, 1u);
            if (variant == 1)
                put32(rec(20u) + kActive, 0u);
            unit(9u, 1);
            expectPick(9u, __LINE__);
            GA2T_CHECK(announced().empty());
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177PickGather);
} // namespace tests
GA2_END_DISC_NS
