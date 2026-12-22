// t202: the path update of a unit (C01977). Vector steps are written out lane by lane (row product, cross, normalise);
// the quaternion, Hermite basis, direction and swing callees are the oracle for their own parts. A case builds the
// expected memory by the listing's writes on the seeded start, then compares the run on the same start against it.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t112_support.h"

#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace path202
    {
        using V = std::array<float, 4>;
        using M = std::array<V, 4>;

        float getF(uint32_t a) { return std::bit_cast<float>(get32(a)); }
        void putF(uint32_t a, float v) { put32(a, floatBitsOf(v)); }
        V getV(uint32_t a) { return {getF(a), getF(a + 4u), getF(a + 8u), getF(a + 12u)}; }
        void putV(uint32_t a, V v)
        {
            for (unsigned i = 0; i < 4u; ++i)
                putF(a + 4u * i, v[i]);
        }
        M getM(uint32_t a) { return {getV(a), getV(a + 0x10u), getV(a + 0x20u), getV(a + 0x30u)}; }
        void putM(uint32_t a, const M &m)
        {
            for (unsigned i = 0; i < 4u; ++i)
                putV(a + 0x10u * i, m[i]);
        }
        const M kIdentity{V{1, 0, 0, 0}, V{0, 1, 0, 0}, V{0, 0, 1, 0}, V{0, 0, 0, 1}};

        float dot3(V a, V b)
        {
            float d = a[0] * b[0];
            d = d + a[1] * b[1];
            return d + a[2] * b[2];
        }
        V normal(V a)
        {
            const float q = ::ga2::vu0::div(1.0f, std::sqrt(std::fabs(dot3(a, a))));
            return {a[0] * q, a[1] * q, a[2] * q, 0.0f};
        }
        V rotate(V a, const M &m)
        {
            V out{};
            for (unsigned lane = 0; lane < 4u; ++lane)
            {
                float acc = m[0][lane] * a[0];
                acc = acc + m[1][lane] * a[1];
                acc = acc + m[2][lane] * a[2];
                out[lane] = acc + m[3][lane] * a[3];
            }
            return out;
        }
        V add4(V a, V b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2], a[3] + b[3]}; }
        V sub4(V a, V b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2], a[3] - b[3]}; }
        V neg4(V a) { return {-a[0], -a[1], -a[2], -a[3]}; }
        V cross(V a, V b)
        {
            return {a[1] * b[2] - b[1] * a[2], a[2] * b[0] - b[2] * a[0], a[0] * b[1] - b[0] * a[1], a[3]};
        }
        float length3(V a, V b)
        {
            const V d = sub4(a, b);
            return std::sqrt(std::fabs(dot3(d, d)));
        }

        // ---------------------------------------------------------------------------------------- the layout
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr bool kFirst = true;
        constexpr uint32_t kTargetAt = 0x2fcu, kState = 0x5ecu, kPrevious = 0xabcu, kPos = 0x180u, kDir = 0x190u,
                           kLast = 0x320u, kFar = 0x34cu, kNear = 0x350u, kBusy = 0x24cu, kAim = 0x5f0u, kRate = 0x230u,
                           kMatrix = 0x710u, kSpeed = 0x1a8u, kSwing = 0x1c0u, kSwingB = 0x21cu, kTimerIn = 0x9bcu,
                           kP0 = 0x9d0u, kP1 = 0x9e0u, kM0 = 0x9f0u, kM1 = 0xa00u, kFrom = 0xa10u, kTo = 0xa50u,
                           kDone = 0xaacu, kTargetsTarget = 0xac0u, kKept = 0xa9cu, kModelAt = 0x970u, kSide = 0xab0u,
                           kReached = 0xad0u, kReachTime = 0xa98u, kEnded = 0xaccu, kView = 0x624u, kTimerOut = 0x9c0u,
                           kDuration = 0xa90u, kAngle = 0xaa0u, kStep = 0xa94u, kPick = 0xab8u, kRadius = 0x600u,
                           kSize = 0xa90u, kAimPoint = 0xa80u, kIndexAt = 0x448u, kModeAt = 0x44cu, kActive = 0x364u,
                           kCount = 0x1d0u;
        constexpr uint32_t kShift = 0u, kFrameSize = 0x370u;
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTargetAt = 0x360u, kState = 0x720u, kPrevious = 0xd80u, kLast = 0x380u, kFar = 0x3d0u,
                           kNear = 0x3d4u, kBusy = 0x294u, kKeys = 0x400u, kScale = 0x968u, kAim = 0x730u, kRate = 0x278u,
                           kMatrix = 0x870u, kSwingB = 0x264u, kTimerIn = 0xc78u, kP0 = 0xc80u, kP1 = 0xc90u,
                           kM0 = 0xca0u, kM1 = 0xcb0u, kFrom = 0xcc0u, kTo = 0xd00u, kDone = 0xd74u,
                           kTargetsTarget = 0xd84u, kKept = 0xd4cu, kModelAt = 0xb50u, kSide = 0xd78u, kReached = 0xda0u,
                           kReachTime = 0xd48u, kEnded = 0xd9cu, kView = 0x764u, kTimerOut = 0xc7cu, kDuration = 0xd40u,
                           kAngle = 0xd50u, kStep = 0xd44u, kPick = 0xd7cu, kRadius = 0x740u, kSize = 0xc70u,
                           kAimPoint = 0xc60u, kIndexAt = 0x4f0u, kModeAt = 0x4f4u, kActive = 0x3ecu, kCount = 0x208u,
                           kLimit = 0x62cu, kRadiusState = 0x14u, kRadiusAt = 0x7c0u, kResolveAt = 0x5c0u, kOther = 0x3du;
#else
        constexpr uint32_t kTargetAt = 0x340u, kState = 0x648u, kPrevious = 0xc80u, kLast = 0x360u, kFar = 0x3a0u,
                           kNear = 0x3a4u, kBusy = 0x288u, kKeys = 0x3d0u, kScale = 0x860u, kAim = 0x650u, kRate = 0x26cu,
                           kMatrix = 0x780u, kSwingB = 0x258u, kTimerIn = 0xb78u, kP0 = 0xb80u, kP1 = 0xb90u,
                           kM0 = 0xba0u, kM1 = 0xbb0u, kFrom = 0xbc0u, kTo = 0xc00u, kDone = 0xc74u,
                           kTargetsTarget = 0xc84u, kKept = 0xc4cu, kModelAt = 0xa50u, kSide = 0xc78u, kReached = 0xca0u,
                           kReachTime = 0xc48u, kEnded = 0xc9cu, kView = 0x684u, kTimerOut = 0xb7cu, kDuration = 0xc40u,
                           kAngle = 0xc50u, kStep = 0xc44u, kPick = 0xc7cu, kRadius = 0x660u, kSize = 0xb70u,
                           kAimPoint = 0xb60u, kIndexAt = 0x450u, kModeAt = 0x454u, kActive = 0x3bcu, kCount = 0x204u,
                           kLimit = 0x580u, kRadiusState = 0xau, kRadiusAt = 0x6e0u, kResolveAt = 0x520u, kOther = 0x33u;
#endif
        constexpr bool kFirst = false;
        constexpr uint32_t kPos = 0x190u, kDir = 0x1a0u, kSpeed = 0x1b8u, kSwing = 0x1d0u;
        constexpr uint32_t kShift = 0x70u, kFrameSize = 0x300u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kResolveAt = 0x510u;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kRecordAt = 0x178u, kRecordIndexAt = 0x554u, kSubAt = 0x684u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRecordAt = 0x178u, kRecordIndexAt = 0x5fcu, kSubAt = 0x764u;
#else
        constexpr uint32_t kRecordAt = 0x174u, kRecordIndexAt = 0x544u, kSubAt = 0x624u;
#endif

        constexpr uint32_t kBase = 0x00800000u, kBaseSize = 0x10000u;
        constexpr uint32_t kSelf = kBase, kTarget = kBase + 0x1000u, kGame = kBase + 0x2000u, kRoot = kBase + 0x3000u,
                           kTableAt = kBase + 0x3100u, kScene = kBase + 0x4000u, kScene1 = kBase + 0x4400u,
                           kRecord = kBase + 0x4800u, kSub = kBase + 0x5000u, kSubVt = kBase + 0x5100u,
                           kViewS = kBase + 0x6000u, kViewT = kBase + 0x6100u, kVtS = kBase + 0x6200u,
                           kVtT = kBase + 0x6400u, kTQuads = kBase + 0x6600u, kQuadA = kBase + 0x6700u,
                           kQuadB = kBase + 0x6800u, kShown = kBase + 0x6900u, kResolve = kBase + 0x7000u,
                           kModel = kBase + 0x8000u, kEntries = kBase + 0x8400u, kEntry = kBase + 0x8500u,
                           kRecords = kBase + 0x8600u, kRec = kBase + 0x8700u, kClumpPtr = kBase + 0x8800u,
                           kNode = kBase + 0x8900u, kFloatOut = kBase + 0x8a00u, kOtherTarget = kBase + 0x9000u;
        constexpr uint32_t kScratch = 0x00a00000u;

        const V kSelfPos{1.0f, 2.0f, 3.0f, 1.0f}, kTargetPos{4.0f, 6.0f, 15.0f, 1.0f}; // 13 apart

        void seed(uint32_t state)
        {
            std::memset(mem(kBase), 0, kBaseSize);
            std::memset(mem(kScratch), 0, 0x1000u);
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            put32(kSelf + kState, state);
            put32(kSelf + kTargetAt, kTarget);
            putV(kSelf + kPos, kSelfPos);
            putV(kTarget + kPos, kTargetPos);
            putV(kSelf + kDir, {0.6f, 0.8f, 0.0f, 0.0f});
            putV(kTarget + kDir, {0.0f, 0.0f, 1.0f, 0.0f});
            putM(kSelf + kMatrix, kIdentity);
            putM(kTarget + kMatrix, kIdentity);
            putF(kSelf + kRate, 0.5f);
            putF(kSelf + 0x1b8u, 1.0f);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kTarget + 0x168u, 12u); // range base 10: radius at +0x680
            putF(kTarget + 0x680u, 3.0f);
            put32(kSelf + 0x168u, 12u);
#else
            put32(kSelf + 0x16cu, kRadiusState);
            put32(kTarget + 0x16cu, kRadiusState);
            putF(kSelf + kRadiusAt, 2.0f);
            putF(kTarget + kRadiusAt, 3.0f);
            putF(kSelf + kScale, 1.5f);
            putF(kTarget + kScale, 4.0f);
#endif
            put32(kData_Ptr_GameGlobal_t202, kGame);
            put32(kData_Ptr_SceneRoot_t202, kRoot);
            put32(kData_Word_DebugText_t202, 1u);
            put32(kData_Word_DebugText_t202 + 4u, 2u);
            put32(kData_Obj_DebugText_t202 + 0x14u, 0u);
            put32(kData_Float_ReachDistance_t202, 0x5a5a5a5au);
            put32(kRoot + 0xcu, kTableAt);
            put32(kTableAt + 4u, kScene1);
            put32(kTableAt + 8u, kScene);
            put32(kGame + kIndexAt, 2u);
            put32(kGame + kResolveAt, kResolve); // an empty map: nothing crosses
            put32(kGame + kRecordIndexAt, 3u);
            put32(kGame + kRecordAt + 12u, kRecord);
            put32(kRecord + kSubAt, kSub);
            put32(kSub, kSubVt);
            put32(kSubVt + 0x6cu, stubAddress(2));
            putF(kScene + 0x158u, 1.0f);
            putF(kScene + 0x15cu, 4.0f);
            putF(kScene + 0x160u, 2.0f);
            put32(kSelf + kView, kViewS);
            put32(kViewS, kVtS);
            put16(kVtS + 0x78u, 0x20u);
            put32(kVtS + 0x7cu, stubAddress(1));
            put32(kTarget + kView, kViewT);
            put32(kViewT, kVtT);
            put32(kVtT + 0x7cu, stubAddress(0));
            putV(kTQuads, {1.0f, 2.0f, 2.0f, 0.0f});
            putV(kTQuads + 0x10u, {2.0f, 1.0f, -1.0f, 0.0f});
            putV(kTQuads + 0x20u, {2.0f, -1.0f, 2.0f, 0.0f});
            putV(kQuadA, {1.0f, 2.0f, 2.0f, 0.0f});
            putV(kQuadB + 0x20u, {2.0f, -1.0f, 2.0f, 0.0f});
            put32(kTarget + kModelAt, kModel);
            put32(kModel + 0x44u, kEntries);
            put32(kModel + 0x24u, kRecords);
            for (uint32_t i = 0; i < 8u; ++i)
                put32(kEntries + 4u * i, kEntry);
            put32(kEntry + 4u, 0xffffffffu);
            put32(kRecords, kRec);
            put32(kRec + 4u, kClumpPtr);
            put32(kClumpPtr + 4u, kNode);
            put32(kClumpPtr + 0xcu, kNode);
            put32(kModel + 0xdcu, 1u);
            putM(kModel + 0x90u, kIdentity);
            for (unsigned i = 0; i < 3u; ++i)
                g_stubs[i].seen.clear();
            g_stubs[0].results = {kTQuads};
            g_stubs[1].results = {kQuadA, kQuadB};
            g_stubs[2].results = {kFloatOut};
            put32(kData_RandomIndex, 0u);
            put32(kData_RandomState + 4u, 0x214u);
            std::memset(mem(kData_RngState_7fd890), 0, 0x840u);
            for (uint32_t i = 1u; i < 0x210u; ++i)
                put32(kData_RngState_7fd890 + 4u * i, i * 0x01234567u);
        }

        struct Image
        {
            std::vector<uint8_t> base;
            uint32_t reach;
        };
        Image take()
        {
            return {std::vector<uint8_t>(mem(kBase), mem(kBase) + kBaseSize), get32(kData_Float_ReachDistance_t202)};
        }
        void restore(const Image &image)
        {
            std::memcpy(mem(kBase), image.base.data(), kBaseSize);
            put32(kData_Float_ReachDistance_t202, image.reach);
        }
        bool equals(const Image &want)
        {
            bool same = get32(kData_Float_ReachDistance_t202) == want.reach;
            if (!same)
                std::fprintf(stderr, "t202 path: distance got %08x want %08x\n", get32(kData_Float_ReachDistance_t202), want.reach);
            unsigned shown = 0;
            for (uint32_t i = 0; i < kBaseSize; i += 4u)
                if (std::memcmp(mem(kBase + i), want.base.data() + i, 4) != 0)
                {
                    same = false;
                    uint32_t w;
                    std::memcpy(&w, want.base.data() + i, 4);
                    if (shown++ < 12u)
                        std::fprintf(stderr, "t202 path %08x: got %08x want %08x\n", kBase + i, get32(kBase + i), w);
                }
            return same;
        }

        void run(float dt, float distance) { Game_UnitPathUpdate_C01977(gptr<void>(kSelf), dt, distance); }

        // the listing's writes on the seeded start (`model`), then the same start run; the RNG words are put back too
        template <class Model> bool matches(float dt, float distance, Model model)
        {
            const Image start = take();
            const uint32_t index = get32(kData_RandomIndex);
            std::vector<uint8_t> rng(mem(kData_RngState_7fd890), mem(kData_RngState_7fd890) + 0x840u);
            std::vector<uint8_t> rng2(mem(kData_RandomState), mem(kData_RandomState) + 0x400u);
            const auto back = [&] {
                restore(start);
                put32(kData_RandomIndex, index);
                std::memcpy(mem(kData_RngState_7fd890), rng.data(), rng.size());
                std::memcpy(mem(kData_RandomState), rng2.data(), rng2.size());
                for (unsigned i = 0; i < 3u; ++i)
                    g_stubs[i].seen.clear();
            };
            model();
            uint32_t previous;
            std::memcpy(&previous, start.base.data() + (kSelf - kBase) + kState, 4);
            put32(kSelf + kPrevious, previous);
            const Image want = take();
            back();
            run(dt, distance);
            return equals(want);
        }

        void approach(uint32_t goal, float dt)
        {
            (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(kGame), gptr<float>(kScratch),
                                                                gptr<float>(kSelf + kPos), gptr<float>(goal));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Game_TrackTargetDirection_C06891(gptr<void>(kSelf), gptr<float>(kScratch), dt);
#else
            Game_TrackTargetDirection_C02148(gptr<void>(kSelf), gptr<float>(kScratch), dt);
#endif
        }

        // ---------------------------------------------------------------------------------- the state words
        void testPlainStates()
        {
            const float dt = 0.25f;
            struct Case
            {
                uint32_t state, next;
            };
            const Case cases[]{{3u, 0u}, {4u, 2u}, {5u, 5u}, {9u, 9u}, {10u, 10u}, {0x80000000u, 0x80000000u}, {0xffffffffu, 0xffffffffu}};
            for (const Case &c : cases)
            {
                Fixture f(3);
                GA2T_CHECK(f.ready());
                seed(c.state);
                put32(kSelf + kPrevious, 0x12345678u);
                GA2T_CHECK(matches(dt, 1.0f, [&] { put32(kSelf + kState, c.next); }));
                GA2T_CHECK(get32(kSelf + kPrevious) == c.state && get32(kSelf + kState) == c.next);
                GA2T_CHECK(g_stubs[0].seen.empty() && g_stubs[1].seen.empty() && g_stubs[2].seen.empty());
            }
        }

        void testTurn()
        {
            Fixture f(3);
            GA2T_CHECK(f.ready());
            const float dt = 0.25f;
            seed(1u);
            putV(kSelf + kAim, {0.0f, 0.0f, 1.0f, 0.0f});
            GA2T_CHECK(matches(dt, 1.0f, [&] {
                putM(kScratch, kIdentity);
                putV(kScratch + 0x40u, getV(kSelf + kDir));
                (void)Common_BuildAlignRotation_C00067(gptr<float>(kScratch), gptr<float>(kScratch + 0x40u),
                                                       gptr<float>(kSelf + kAim), 0.5f * dt);
                const M work = getM(kScratch);
                putV(kSelf + kDir, rotate(getV(kSelf + kDir), work));
                const M old = getM(kSelf + kMatrix);
                for (unsigned i = 0; i < 4u; ++i)
                    putV(kSelf + kMatrix + 0x10u * i, rotate(old[i], work));
            }));
            GA2T_CHECK(getF(kSelf + kDir + 8u) > 0.0f && get32(kSelf + kState) == 1u);
            // aligned
            seed(1u);
            putV(kSelf + kAim, {0.6f, 0.8f, 0.0f, 0.0f});
            GA2T_CHECK(matches(dt, 1.0f, [&] { put32(kSelf + kState, 2u); }));
        }

        void testLeave()
        {
            const float dt = 0.25f;
            struct Case
            {
                float far;
                uint32_t busy, keys, word16c, next;
            };
            const float gap = 6.0f;
            const Case cases[]{{5.5f, 0u, 0u, 0u, 0u}, {6.0f, 0u, 0u, 0u, 0u}, {6.5f, 0u, 0u, 0u, 2u}, {5.0f, 1u, 0u, 0u, 2u},
                               {7.0f, 0u, 1u, 1u, 0u}, {7.0f, 0u, 1u, 2u, 2u}, {7.0f, 0u, 2u, 1u, 2u}, {7.0f, 1u, 1u, 0xffu, 0u}};
            for (const Case &c : cases)
            {
                Fixture f(3);
                GA2T_CHECK(f.ready());
                seed(2u);
                putF(kSelf + kFar, c.far);
                put32(kSelf + kBusy, c.busy);
                uint32_t next = c.next;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                if (c.keys != 0u) // the second rule is Mugen 1 / Eigou's
                    next = 2u;
                put32(kSelf + 0x204u, 0x3f000001u);
                put32(kSelf + 0x210u, 0x3f000003u);
#else
                put32(kTarget + 0x168u, 3u);
                put32(kSelf + kKeys + 12u, c.keys);
                // the class is the target's; this unit holds the opposite answer
                const uint32_t targetClass = c.word16c == 0xffu ? kOther : c.word16c;
                put32(kTarget + 0x16cu, targetClass);
                put32(kSelf + 0x16cu, targetClass == 1u || targetClass == kOther ? 2u : 1u);
                put32(kSelf + (GA2_DISC_IS(EIGOU_1) ? 0x250u : 0x244u), 0x3f000002u);
#endif
                GA2T_CHECK(matches(dt, gap, [&] {
                    put32(kSelf + kState, next);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    Game_SelectSwingTargets_C06892(gptr<void>(kSelf), dt);
#else
                    Game_ResetFloatsAndStepSwing_C02179(gptr<void>(kSelf), dt);
#endif
                }));
                GA2T_CHECK(get32(kSelf + kState) == next);
            }
        }

        // ------------------------------------------------------------------------------------------ state 0
        void testAcquire()
        {
            const float dt = 0.25f;
            struct Case
            {
                float nearRange, limit;
            };
            const float gap = 6.0f;
            const Case cases[]{{5.5f, 3.0f}, {6.0f, 3.0f}, {7.0f, 5.0f}};
            for (const Case &c : cases)
            {
                Fixture f(3);
                GA2T_CHECK(f.ready());
                seed(0u);
                putF(kSelf + kNear, c.nearRange);
                const bool picks = gap <= c.nearRange;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                // C04806 writes nine of the matrix words: the others are what the frame held (sp + 0x40)
                const uint32_t frameMatrix = kStack - kFrameSize + 0x40u;
                V goal{};
                {
                    const Image start = take();
                    std::vector<uint8_t> rng(mem(kData_RngState_7fd890), mem(kData_RngState_7fd890) + 0x840u);
                    const uint32_t quat = kScratch + 0x40u, matrix = kScratch + 0x80u, at = kScratch + 0x20u;
                    for (uint32_t i = 0; i < 16u; ++i)
                        putF(matrix + 4u * i, 0.25f * static_cast<float>(i + 1u));
                    V forward = normal(getV(kQuadA));
                    V axis = normal(getV(kQuadB + 0x20u));
                    const float random = static_cast<float>(static_cast<int32_t>(Axl_NextRandomFromGlobalState()));
                    const float part = ::ga2::fdivS(random, std::bit_cast<float>(0x4effffffu)) * std::bit_cast<float>(0x40490fdau);
                    GA2T_CHECK(part != 0.0f);
                    Axl_QuatIdentity(gptr<float>(quat));
                    putV(at, axis);
                    Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(at), part + part);
                    Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
                    forward[3] = 0.0f;
                    putV(at, rotate(forward, getM(matrix)));
                    Axl_QuatIdentity(gptr<float>(quat));
                    Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(at), std::bit_cast<float>(0x3e490fdau));
                    Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
                    axis[3] = 0.0f;
                    goal = normal(rotate(axis, getM(matrix)));
                    restore(start);
                    std::memcpy(mem(kData_RngState_7fd890), rng.data(), rng.size());
                }
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(frameMatrix + 4u * i, 0.25f * static_cast<float>(i + 1u));
                const Image start = take();
                std::vector<uint8_t> rng(mem(kData_RngState_7fd890), mem(kData_RngState_7fd890) + 0x840u);
                if (picks)
                {
                    putV(kSelf + kAim, goal);
                    put32(kSelf + kState, 1u);
                }
                approach(kTarget + kPos, dt);
                put32(kSelf + kPrevious, 0u);
                const Image want = take();
                restore(start);
                std::memcpy(mem(kData_RngState_7fd890), rng.data(), rng.size());
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(frameMatrix + 4u * i, 0.25f * static_cast<float>(i + 1u));
                g_stubs[1].seen.clear();
                run(dt, gap);
                GA2T_CHECK(equals(want));
                GA2T_CHECK(g_stubs[1].seen.size() == (picks ? 2u : 0u));
                GA2T_CHECK(get32(kSelf + kState) == (picks ? 1u : 0u));
#else
                putF(kGame + kLimit, c.limit);
                // radius 2 * scale 1.5 = 3 against radius 3 * scale 4 = 12: ratio 4
                GA2T_CHECK(matches(dt, gap, [&] {
                    if (picks)
                    {
                        Game_RandomSpreadDirection_C02141(gptr<void>(kSelf), gptr<void>(kSelf + kAim), gap, 3.0f + 12.0f);
                        put32(kSelf + kState, 4.0f < c.limit ? 2u : 1u);
                    }
                    approach(kTarget + kPos, dt);
                }));
                GA2T_CHECK(get32(kSelf + kState) == (picks ? (4.0f < c.limit ? 2u : 1u) : 0u));
#endif
            }
        }

        // ------------------------------------------------------------------------------- the path, both kinds
        M attitude(uint32_t from, uint32_t to, float t)
        {
            const uint32_t first = kScratch + 0x300u, second = kScratch + 0x310u, out = kScratch + 0x320u,
                           matrix = kScratch + 0x340u;
            Axl_QuatIdentity(gptr<float>(first));
            Axl_QuatIdentity(gptr<float>(second));
            Axl_QuatIdentity(gptr<float>(out));
            Common_MatrixToQuaternion_C00066(gptr<float>(first), gptr<const float>(from));
            Common_MatrixToQuaternion_C00066(gptr<float>(second), gptr<const float>(to));
            Axl_QuatSlerp_C04807(gptr<float>(out), gptr<float>(first), gptr<float>(second), t);
            putM(matrix, kIdentity);
            Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(out));
            return getM(matrix);
        }
        // position and attitude at t, from the points and matrices in the object
        void ride(float t, float scale)
        {
            const uint32_t basis = kScratch + 0x200u;
            Game_HermiteBasis_C02001(t, static_cast<uint64_t>(kSelf), gptr<float>(basis));
            const V h = getV(basis), p0 = getV(kSelf + kP0), p1 = getV(kSelf + kP1), m0 = getV(kSelf + kM0),
                    m1 = getV(kSelf + kM1);
            for (unsigned i = 0; i < 3u; ++i)
            {
                float sum = p0[i] * h[0] + p1[i] * h[1];
                sum = sum + m0[i] * scale * h[2];
                sum = sum + m1[i] * scale * h[3];
                putF(kSelf + kPos + 4u * i, sum);
            }
            const M turned = attitude(kSelf + kFrom, kSelf + kTo, t);
            putM(kSelf + kMatrix, turned);
            putV(kSelf + kDir, turned[2]);
        }
        void seedPath()
        {
            putV(kSelf + kP0, {0.5f, 1.0f, -2.0f, 1.0f});
            putV(kSelf + kP1, {10.0f, -3.0f, 6.0f, 1.0f});
            putV(kSelf + kM0, {1.0f, 0.0f, 0.0f, 0.0f});
            putV(kSelf + kM1, {0.0f, 1.0f, 0.0f, 0.0f});
            putM(kSelf + kFrom, kIdentity);
            putM(kSelf + kTo, {V{0, 0, -1, 0}, V{0, 1, 0, 0}, V{1, 0, 0, 0}, V{0, 0, 0, 1}});
        }

        // ------------------------------------------------------------------------------------------ state 6
        void testCloseIn()
        {
            const float dt = 0.25f;
            struct Case
            {
                float aimZ, speed, timer, reachTime;
                uint32_t motion;
                int parity; // of the random draw on arrival, -1: none is drawn
                bool print;
            };
            // the aim point is at (4, 6, aimZ): 13 from the object at z 15, radius 3; z 3003: beyond 2900
            const Case cases[]{
                {15.0f, 1.0f, 0.0f, 9.0f, 1u, -1, false},   // the target moves and no path: approach
                {15.0f, 1.0f, -1.0f, 9.0f, 1u, -1, true},   // as above, printing
                {3003.0f, 0.0f, 0.0f, 9.0f, 1u, -1, false}, // still but too far: approach
                {15.0f, 0.0f, 0.0f, 9.0f, 1u, -1, false},   // near: the path starts
                {15.0f, 0.0f, 0.0f, 0.0f, 1u, -1, true},    // starts, the ramp already due at t 0
                {3003.0f, 0.0f, 1.0f, 9.0f, 1u, -1, false}, // a started path goes on
                {15.0f, 1.0f, 2.5f, 0.5f, 1u, -1, true},    // ramp due exactly
                {15.0f, 1.0f, 2.5f, 0.75f, 1u, -1, false},  // not yet
                {15.0f, 1.0f, 6.0f, 9.0f, 1u, -1, false},   // past the end: the timer is held at 5
                {15.0f, 0.0f, 5.0f, 9.0f, 0u, 0, false}, // arrived, motion 0: a random side
                {15.0f, 0.0f, 5.0f, 9.0f, 4u, 1, false}, // arrived, motion 4
                {15.0f, 0.0f, 5.0f, 9.0f, 2u, -1, false}, // arrived, another motion: side 0
            };
            unsigned odd = 0, even = 0;
            for (const Case &c : cases)
            {
                Fixture f(3);
                GA2T_CHECK(f.ready());
                seed(6u);
                seedPath();
                putV(kTarget + kAimPoint, {4.0f, 6.0f, c.aimZ, 1.0f});
                putF(kTarget + kSpeed, c.speed);
                putF(kSelf + kTimerIn, c.timer);
                putF(kSelf + kReachTime, c.reachTime);
                put32(kTarget + kModelAt + 4u, c.motion);
                put32(kSelf + kSide, 0x77u);
                put32(kSelf + kActive, 1u);
                put32(kSelf + kCount, 1u);
                put32(kTarget + kTargetAt, kOtherTarget);
                put32(kSelf + kSpeed, 0x41000000u);
                put32(kSelf + kSwingB, 0x41000000u);
                putF(kScene + 0x158u, 1.0f);
                if (c.print)
                    put32(kData_Word_DebugText_t202 + 4u, 1u);
                const uint32_t printFrame = kStack - kFrameSize - 0x480u;
                std::memset(mem(printFrame), 0x6b, 0x480u);
                const float reach = length3({4.0f, 6.0f, c.aimZ, 1.0f}, kSelfPos) + 3.0f;
                const bool started = c.timer > 0.0f || (c.speed == 0.0f && reach <= 2900.0f);
                const bool arrives = started && c.timer == 5.0f;
                uint32_t side = 0u;
                if (c.parity >= 0)
                {
                    // a generator word whose next value has the wanted parity
                    const uint32_t index = get32(kData_RandomIndex);
                    uint32_t word = 0x200u;
                    for (; word < 0x300u; ++word)
                    {
                        put32(kData_RandomState + 4u, word);
                        put32(kData_RandomIndex, index);
                        if (static_cast<int32_t>(Common_RandomNext31()) % 2 == c.parity)
                            break;
                    }
                    GA2T_CHECK(word < 0x300u);
                    put32(kData_RandomIndex, index);
                    put32(kData_RandomState + 4u, word);
                }
                if (arrives && (c.motion == 0u || c.motion == 4u))
                {
                    const uint32_t index = get32(kData_RandomIndex);
                    side = static_cast<uint32_t>(static_cast<int32_t>(Common_RandomNext31()) % 2);
                    put32(kData_RandomIndex, index);
                    (side != 0u ? odd : even) += 1u;
                }
                GA2T_CHECK(matches(dt, 1.0f, [&] {
                    putV(kSelf + kP1, {4.0f, 6.0f, c.aimZ, 1.0f});
                    if (!started)
                    {
                        approach(kSelf + kP1, dt);
                        return;
                    }
                    float timer = c.timer;
                    if (timer == 0.0f)
                    {
                        putF(kScene + 0x158u, 0.0f);
                        putF(kSelf + kSpeed, 0.0f);
                        putF(kSelf + kSwingB, 0.0f);
                        putV(kSelf + kP0, kSelfPos);
                        putV(kSelf + kM0, getV(kSelf + kDir));
                        putM(kSelf + kFrom, getM(kSelf + kMatrix));
                        putM(kSelf + kTo, kIdentity);
                        Game_BuildObjectRotation_C02128(gptr<void>(kTarget), gptr<void>(kSelf + kTo));
                        putV(kSelf + kM1, getV(kSelf + kTo + 0x20u));
                    }
                    const float t = timer / 5.0f;
                    ride(t, reach * 1.5f);
                    if (t == 1.0f)
                    {
                        put32(kGame + kModeAt, 2u);
                        put32(kSelf + kDone, 1u);
                        put32(kSelf + kTargetsTarget, kOtherTarget);
                        put32(kSelf + kState, 7u);
                        put32(kTarget + kTargetAt, kSelf);
                        put32(kSelf + kKept, kTarget);
                        (void)Common_SelectEntryByIndex(gptr<void>(kModel), static_cast<int32_t>(c.motion));
                        put32(kSelf + kTimerIn, 0u);
                        put32(kSelf + kSide, side);
                        return;
                    }
                    if (c.reachTime <= t)
                    {
                        put32(kSelf + kReached, 1u);
                        Game_StepTimedRamp_C02633(dt, gptr<void>(kScene), 1u);
                    }
                    putF(kSelf + kTimerIn, timer < 5.0f ? timer + dt : 5.0f);
                    put32(kSelf + kSwing, 0u);
                }));
                const bool printed = c.print && !arrives;
                // the callee's frame: a2 in its slot; other callees use the same stack, so the absence of a print is told by
                // the thirteen zero words this native passes after a2
                bool zeros = true;
                for (uint32_t at = 0x430u; at < 0x450u; at += 4u)
                    zeros = zeros && get32(printFrame + at) == 0u;
                for (uint32_t at = 0x458u; at < 0x480u; at += 4u)
                    zeros = zeros && get32(printFrame + at) == 0u;
                const bool slot = ld64(printFrame + 0x450u) == ::t36test::sx(c.motion);
                if (printed)
                    GA2T_CHECK(slot);
                else
                    GA2T_CHECK(!(slot && zeros));
            }
            GA2T_CHECK(odd != 0u && even != 0u);
        }

        // ------------------------------------------------------------------------------------------ state 7
        void testMotion()
        {
            const float dt = 0.25f;
            struct Case
            {
                uint32_t word100, side;
                bool node;
            };
            const Case cases[]{{0u, 0u, true}, {2u, 1u, true}, {1u, 0u, true}, {1u, 1u, true}, {1u, 1u, false}};
            for (const Case &c : cases)
            {
                Fixture f(3);
                GA2T_CHECK(f.ready());
                seed(7u);
                std::memset(mem(kStack - kFrameSize - 0x70u), 0, 0x70u);
                put32(kModel + 0x100u, c.word100);
                put32(kSelf + kSide, c.side);
                put32(kSelf + kEnded, 0x55u);
                put32(kScene1 + 0x158u, 0x40000000u);
                put32(kSelf + kSpeed, 0x41000000u);
                putM(kNode + 0x30u, {V{0, 1, 0, 0}, V{-1, 0, 0, 0}, V{0, 0, 1, 0}, V{2, 3, 4, 1}});
                putM(kTarget + kMatrix, {V{1, 0, 0, 0}, V{0, 0, 1, 0}, V{0, -1, 0, 0}, V{5, 0, 0, 1}});
                if (!c.node)
                    put32(kClumpPtr + 4u, 0u);
                g_stubs[1].results = {kShown};
                GA2T_CHECK(matches(dt, 1.0f, [&] {
                    Common_UpdateModelMotion_C00398(gptr<void>(kModel), dt);
                    if (c.word100 != 1u)
                    {
                        put32(kSelf + kState, 8u);
                        put32(kSelf + kEnded, 0u);
                        put32(kScene1 + 0x158u, 0u);
                        return;
                    }
                    put32(kSelf + kSpeed, 0u);
                    putM(kModel + 0x90u, kIdentity);
                    putV(kSelf + kLast, kSelfPos);
                    M frame = getM((c.node ? kNode : 0u) + 0x70u);
                    if (c.side != 0u)
                        for (V &row : frame)
                            row[0] = -row[0];
                    for (V &row : frame)
                        row = rotate(row, getM(kTarget + kMatrix));
                    if (c.side != 0u)
                        for (unsigned i = 0; i < 3u; ++i)
                            frame[0][i] = -frame[0][i];
                    putM(kScratch + 0x100u, frame);
                    sceVu0TransMatrix(gptr<float>(kScratch + 0x100u), gptr<float>(kScratch + 0x100u),
                                      gptr<float>(kTarget + kPos));
                    frame = getM(kScratch + 0x100u);
                    putV(kSelf + kPos, frame[3]);
                    putV(kSelf + kDir, frame[2]);
                    putM(kSelf + kMatrix, frame);
                    putM(kShown, frame);
                }));
                if (c.word100 == 1u)
                {
                    GA2T_CHECK(g_stubs[1].seen.size() == 1u && g_stubs[1].seen[0].a0 == kViewS + 0x20u &&
                               g_stubs[1].seen[0].a1 == kViewS);
                    // the assertion's printf leaves its arguments in its frame (below this function's): file, line,
                    // function, expression
                    const uint32_t words = kStack - kFrameSize - 0x70u + 0x38u;
                    const bool printed = ld64(words) == ::t36test::sx(kData_Str_AssertFile_t202) &&
                                         ld64(words + 8u) == 0x225u &&
                                         ld64(words + 16u) == ::t36test::sx(kData_Str_AssertFunc_t202) &&
                                         ld64(words + 24u) == ::t36test::sx(kData_Str_AssertExpr_t202);
                    GA2T_CHECK(printed == !c.node);
                }
                else
                    GA2T_CHECK(g_stubs[1].seen.empty());
            }
        }

        // ------------------------------------------------------------------------------------------ state 8
        void testPassStart()
        {
            const float dt = 0.25f;
            struct Case
            {
                float dirZ, velocityY, step;
                uint32_t side;
            };
            const Case cases[]{{1.0f, 1.0f, 0.0f, 0u},   {-1.0f, 1.0f, 60.0f, 1u},  {1.0f, -1.0f, 60.0f, 0u},
                               {-1.0f, -1.0f, 60.0f, 1u}, {-1.0f, 1.0f, 60.0f, 0u}, {1.0f, 1.0f, 90.0f, 0u},
                               {1.0f, -1.0f, 60.0f, 1u}};
            unsigned picked[3]{}, wraps[3]{};
            for (unsigned n = 0; n < 42u; ++n)
            {
                const Case &c = cases[n % 7u];
                const uint32_t random = 0x210u + n / 7u;
                Fixture f(3);
                GA2T_CHECK(f.ready());
                seed(8u);
                put32(kData_RandomState + 4u, random);
                putV(kTarget + kDir, {0.0f, 0.0f, c.dirZ, 0.0f});
                putV(kTQuads + 0x10u, {2.0f, c.velocityY, -1.0f, 0.0f});
                putF(kSelf + kStep, c.step);
                put32(kSelf + kSide, c.side);
                putF(kSelf + kDuration, 4.0f);
                putF(kTarget + kSize, 2.0f);
                putF(kTarget + 0x6a0u, 3.0f);
                putF(kTarget + 0x6a4u, 5.0f);
                putF(kTarget + 0x6b0u, 3.0f);
                putF(kTarget + 0x6b4u, 5.0f);
                putF(kSelf + kRadius, 7.0f);
                putF(kSelf + kRadius + 4u, 11.0f);
                putV(kSelf + kLast, {0.0f, 0.0f, 3.0f, 0.5f});
                putM(kTarget + kMatrix, {V{0, 0, 1, 0}, V{0, 1, 0, 0}, V{-1, 0, 0, 0}, V{1, 1, 1, 1}});
                const uint32_t index = get32(kData_RandomIndex);
                const uint32_t pick = static_cast<uint32_t>(static_cast<int32_t>(Common_RandomNext31()) % 3);
                put32(kData_RandomIndex, index);
                put32(kData_RandomState + 4u, random);
                if (pick < 3u)
                    picked[pick] += 1u;
                GA2T_CHECK(matches(dt, 1.0f, [&] {
                    const V away = normal(sub4(kSelfPos, kTargetPos)), heading = getV(kTarget + kDir);
                    const V up = cross(away, heading);
                    const V velocity = getV(kTQuads + 0x10u);
                    float angle = Libc_acosf_C05483(dot3(away, heading));
                    angle = angle * (up[1] < 0.0f ? 1.0f : -1.0f);
                    angle = angle * (velocity[1] < 0.0f ? -1.0f : 1.0f);
                    put32(kSelf + kPick, pick);
                    float step = getF(kSelf + kStep);
                    if (c.side == 0u)
                        step = -step;
                    const float pi = std::bit_cast<float>(0x40490fdau), twoPi = std::bit_cast<float>(0x40c90fdau);
                    const float sum = angle + ::ga2::fdivS(step * pi, 180.0f);
                    float wrapped = Libc_modff(::ga2::fdivS(sum, twoPi), gptr<float>(kScratch + 0x400u)) * twoPi;
                    if (pi < wrapped)
                    {
                        wrapped = wrapped - twoPi;
                        wraps[1] += 1u;
                    }
                    else if (wrapped <= -pi)
                    {
                        wrapped = wrapped + twoPi;
                        wraps[2] += 1u;
                    }
                    else
                        wraps[0] += 1u;
                    putF(kSelf + kAngle, wrapped);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    (void)Game_CopyRange10Floats_C06920(gptr<void>(kTarget), gptr<void>(kSelf + kRadius),
                                                        gptr<void>(kSelf + kRadius + 4u));
#else
                    Game_CopySelectedFloatPair_C02219(gptr<void>(kTarget), gptr<void>(kSelf + kRadius),
                                                      gptr<void>(kSelf + kRadius + 4u));
#endif
                    putV(kSelf + kP0, kSelfPos);
                    putV(kSelf + kM0, normal(sub4(kSelfPos, getV(kSelf + kLast))));
                    V offset{};
                    offset[0] = getF(kSelf + kRadius + 4u) * 2.0f * Libc_sinf(wrapped);
                    offset[2] = getF(kSelf + kRadius) * 2.0f * Libc_cosf(wrapped);
                    offset = rotate(offset, getM(kTarget + kMatrix));
                    M turn = kIdentity;
                    if (pick != 0u)
                    {
                        const uint32_t quat = kScratch + 0x420u, matrix = kScratch + 0x440u, axis = kScratch + 0x480u;
                        putV(axis, getV(kTQuads));
                        putM(matrix, kIdentity);
                        Axl_QuatIdentity(gptr<float>(quat));
                        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(axis),
                                            std::bit_cast<float>(pick == 1u ? 0xbe860a91u : 0x3e860a91u));
                        Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
                        turn = getM(matrix);
                    }
                    offset = rotate(offset, turn);
                    const V end = add4(offset, kTargetPos);
                    putV(kSelf + kP1, end);
                    const V tangent = normal(sub4(kTargetPos, end));
                    putM(kSelf + kFrom, getM(kSelf + kMatrix));
                    const V turned = rotate(velocity, turn), side = normal(cross(tangent, neg4(turned)));
                    putM(kSelf + kTo, {side, turned, tangent, V{0, 0, 0, 1}});
                    putV(kSelf + kM1, c.side != 0u ? neg4(side) : side);
                    putF(kData_Float_ReachDistance_t202, length3(kSelfPos, end));
                    ride(0.0f, 375.0f);
                    putF(kSelf + kTimerOut, dt);
                }));
            }
            GA2T_CHECK(picked[0] != 0u && picked[1] != 0u && picked[2] != 0u);
            GA2T_CHECK(wraps[0] != 0u && wraps[1] != 0u && wraps[2] != 0u);
        }

        void testPassRide()
        {
            const float dt = 0.25f;
            struct Case
            {
                float timer, duration;
            };
            const Case cases[]{{1.0f, 4.0f}, {4.0f, 4.0f}, {5.0f, 4.0f}, {-1.0f, 4.0f}, {3.875f, 4.0f}};
            for (const Case &c : cases)
            {
                Fixture f(3);
                GA2T_CHECK(f.ready());
                seed(8u);
                seedPath();
                putF(kSelf + kTimerOut, c.timer);
                putF(kSelf + kDuration, c.duration);
                GA2T_CHECK(matches(dt, 1.0f, [&] {
                    const float t = c.timer / c.duration;
                    ride(t, 375.0f);
                    if (t == 1.0f)
                    {
                        put32(kSelf + kTimerOut, 0u);
                        put32(kSelf + kState, 9u);
                    }
                    else
                        putF(kSelf + kTimerOut, c.timer < c.duration ? c.timer + dt : c.duration);
                }));
                GA2T_CHECK(g_stubs[0].seen.empty());
            }
        }

        // the frame's saves: s0 .. s7, fp, ra and f20 .. f22 in their slots
        void testFrame()
        {
            Fixture f(3);
            GA2T_CHECK(f.ready());
            seed(3u);
            const uint32_t sp = kStack - kFrameSize;
            std::memset(mem(sp), 0, kFrameSize);
            // entered as the guest enters it, so that ra is the caller's own word
            set(f.ctx, 4u, static_cast<uint64_t>(kSelf));
            f.ctx.f[12] = 0.25f;
            f.ctx.f[13] = 1.0f;
            ::ga2::abi::runNative<&Game_UnitPathUpdate_C01977>(::ga2::g_env.rdram, &f.ctx, &f.runtime());
            GA2T_CHECK(get32(kSelf + kState) == 0u);
            const uint32_t saves = sp + 0x300u - kShift;
            for (unsigned i = 0; i < 8u; ++i)
                GA2T_CHECK(ld64(saves + 8u * i) == kJunk + 16u + i);
            GA2T_CHECK(ld64(saves + 0x40u) == kJunk + 30u && ld64(saves + 0x48u) == kReturn);
            for (unsigned i = 0; i < 3u; ++i)
                GA2T_CHECK(get32(saves + 0x50u + 8u * i) == floatBitsOf(27.0f + static_cast<float>(i)));
        }
    }

    int runW202Path()
    {
        using namespace path202;
        const int before = counters().failures;
        testPlainStates();
        testTurn();
        testLeave();
        testAcquire();
        testCloseIn();
        testMotion();
        testPassStart();
        testPassRide();
        testFrame();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW202Path);
}
GA2_END_DISC_NS
