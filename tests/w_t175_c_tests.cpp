// t175, part C: the speed step (C02037) and the unit aim state machines (C02142, C06886). Vector steps are written out lane by
// lane (vmul / vaddy / vaddz, vsqrt, vdiv, vmulq; the vmulax / vmadda / vmadd row product); the quaternion, alignment and
// direction callees are the oracle for their own parts. A state 0 pass is compared with the same callees run in the listing's
// order on the same memory.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t112_support.h"

#include <array>
#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

    namespace
    {
        using V = std::array<float, 4>;
        float getF(uint32_t a) { return std::bit_cast<float>(get32(a)); }
        void putF(uint32_t a, float v) { put32(a, floatBitsOf(v)); }
        V getV(uint32_t a) { return {getF(a), getF(a + 4u), getF(a + 8u), getF(a + 12u)}; }
        void putV(uint32_t a, V v)
        {
            for (unsigned i = 0; i < 4u; ++i)
                putF(a + 4u * i, v[i]);
        }
        bool sameV(uint32_t a, V v)
        {
            bool same = true;
            for (unsigned i = 0; i < 4u; ++i)
                same = same && get32(a + 4u * i) == floatBitsOf(v[i]);
            return same;
        }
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
        V rotate(V a, uint32_t m)
        {
            V out{};
            for (unsigned lane = 0; lane < 4u; ++lane)
            {
                float acc = getF(m + lane * 4u) * a[0];
                acc = acc + getF(m + 0x10u + lane * 4u) * a[1];
                acc = acc + getF(m + 0x20u + lane * 4u) * a[2];
                out[lane] = acc + getF(m + 0x30u + lane * 4u) * a[3];
            }
            return out;
        }
        void identity(uint32_t m)
        {
            for (unsigned i = 0; i < 16u; ++i)
                putF(m + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
        }

        constexpr uint32_t kSelf = 0x00800000u, kTarget = 0x00804000u, kGlobal = 0x00808000u, kChild = 0x0080a000u,
                           kOwnChild = 0x0080b000u, kTable = 0x0080b400u, kQuadA = 0x0080c000u, kQuadB = 0x0080c100u,
                           kWork = 0x0080d000u, kChain = 0x0080e000u;
        constexpr uint32_t kSize = 0x1000u;
        constexpr uint32_t kSwing = GA2_DISC_IS(EIGOU_1) ? 0x250u : 0x244u; // C02179 copies this word to the next one

        // ------------------------------------------------------------------------------------------ C02037
        void testSteer()
        {
            struct Case
            {
                float speed;
                V target;
                int branch; // 0 below lowest, 1 above highest, 2 brake, 3 speed up, 4 keep
            };
            const Case cases[]{{2.0f, {0, 0, 1, 0}, 0},       {9.9f, {0, 0, 1, 0}, 0},     {60.0f, {0, 0, 1, 0}, 1},
                               {30.5f, {0, 0, 1, 0}, 1},      {20.0f, {-1, 0.25f, 0, 0}, 2}, {10.5f, {-1, 0.25f, 0, 0}, 2},
                               {20.0f, {1, 0.125f, 0, 0}, 3}, {29.9f, {1, 0.125f, 0, 0}, 3}, {20.0f, {-0.75f, 1, 0, 0}, 4}};
            const float dt = 0.25f, lowest = 10.0f, highest = 30.0f, rate = 8.0f, speedUp = 0.5f, brake = -0.5f, turnRate = 0.75f;
            for (const Case &c : cases)
            {
                Fixture f(0);
                GA2T_CHECK(f.ready());
                const V direction{0.8f, 0.6f, 0.0f, 0.0f}, position{3.0f, -4.0f, 5.0f, 7.0f};
                putF(kSelf + 0xf0u, c.speed);
                putV(kSelf + 0xc0u, direction);
                putV(kSelf + 0xa0u, position);
                putV(kQuadA, c.target);
                float speed = c.speed;
                if (c.branch == 0)
                    speed = std::fmin(speed + rate * dt, lowest);
                else if (c.branch == 1)
                    speed = std::fmax(speed - rate * dt, highest);
                else if (c.branch == 2)
                    speed = std::fmax(speed - rate * dt, lowest);
                else if (c.branch == 3)
                    speed = std::fmin(speed + rate * dt, highest);
                identity(kWork);
                putV(kWork + 0x40u, direction);
                (void)Common_BuildAlignRotation_C00067(gptr<float>(kWork), gptr<float>(kWork + 0x40u), gptr<float>(kQuadA),
                                                       turnRate * dt);
                const V turned = normal(rotate(direction, kWork));
                const float step = speed * dt;
                V moved = position;
                for (unsigned i = 0; i < 3u; ++i)
                    moved[i] = position[i] + turned[i] * step;
                Game_SteerAndAdvance_C02037(gptr<void>(kSelf), gptr<float>(kQuadA), dt, lowest, highest, rate, speedUp, brake,
                                            turnRate);
                GA2T_CHECK(get32(kSelf + 0xf0u) == floatBitsOf(speed));
                GA2T_CHECK(sameV(kSelf + 0xc0u, turned));
                GA2T_CHECK(sameV(kSelf + 0xa0u, moved));
            }
        }

        // ------------------------------------------------------------------------------------------ the aim updates
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTargetAt = 0x360u, kState = 0x720u, kScale = 0x968u, kNear = 0x3d4u, kFar = 0x3d0u, kAim = 0x730u,
                           kTurn = 0x278u, kMatrix = 0x870u, kLimit = 0x62cu, kPos = 0x190u, kDir = 0x1a0u,
                           kRadiusState = 0x14u, kRadiusAt = 0x7c0u, kVfnChild = 0x764u, kResolveChild = 0x5c0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kTargetAt = 0x340u, kState = 0x648u, kScale = 0x860u, kNear = 0x3a4u, kFar = 0x3a0u, kAim = 0x650u,
                           kTurn = 0x26cu, kMatrix = 0x780u, kLimit = 0x580u, kPos = 0x190u, kDir = 0x1a0u,
                           kRadiusState = 0xau, kRadiusAt = 0x6e0u, kVfnChild = 0x684u, kResolveChild = 0x520u;
#else
        constexpr uint32_t kTargetAt = 0x2fcu, kState = 0x5ecu, kScale = 0x7f0u, kNear = 0x350u, kFar = 0x34cu, kAim = 0x5f0u,
                           kTurn = 0x230u, kMatrix = 0x710u, kPos = 0x180u, kDir = 0x190u, kVfnChild = 0x624u,
                           kResolveChild = 0x510u;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr bool kMugen = true;
        void aim(float dt) { Game_UnitAimUpdate_C02142(gptr<void>(kSelf), dt); }
        void setRadius(uint32_t unit, float radius)
        {
            put32(unit + 0x16cu, kRadiusState);
            putF(unit + kRadiusAt, radius);
        }
#else
        constexpr bool kMugen = false;
        void aim(float dt) { Game_UnitAimUpdate_C06886(gptr<void>(kSelf), dt); }
        void setRadius(uint32_t unit, float radius)
        {
            put32(unit + 0x168u, 12u); // range base 10
            putF(unit + 0x680u, radius);
        }
#endif

        // self radius 2, target radius 3, scales 1.5 and 4; distance 13 (a 3-4-12 triple): gap = 13 - 3 * 4 = 1
        void seedAim(uint32_t state, float nearRange, float farRange)
        {
            std::memset(mem(kSelf), 0, 0x10000u);
            setRadius(kSelf, 2.0f);
            setRadius(kTarget, 3.0f);
            putF(kSelf + kScale, 1.5f);
            putF(kTarget + kScale, 4.0f);
            putV(kSelf + kPos, {1.0f, 2.0f, 3.0f, 1.0f});
            putV(kTarget + kPos, {4.0f, 6.0f, 15.0f, 1.0f});
            putV(kSelf + kDir, {0.6f, 0.8f, 0.0f, 0.0f});
            put32(kSelf + kTargetAt, kTarget);
            put32(kSelf + kState, state);
            putF(kSelf + kNear, nearRange);
            putF(kSelf + kFar, farRange);
            putF(kSelf + kTurn, 0.5f);
            putF(kSelf + 0x1b8u, 1.0f);
            identity(kSelf + kMatrix);
            put32(kData_Ptr_GameGlobal_t175, kGlobal);
            put32(kGlobal + kResolveChild, kChild); // an empty map: nothing crosses
            put32(kSelf + kVfnChild, kOwnChild);
            put32(kOwnChild, kTable);
            put32(kTable + 0x7cu, stubAddress(0));
            putV(kQuadA, {1.0f, 2.0f, 2.0f, 0.0f});
            putV(kQuadB + 0x20u, {2.0f, -1.0f, 2.0f, 0.0f});
            g_stubs[0].seen.clear();
            g_stubs[0].results = {kQuadA, kQuadB};
        }

        void testTurnAndLeave()
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            const float dt = 0.25f;
            // state 1, not yet aligned: direction and matrix turn towards the aim direction
            seedAim(1u, 0.0f, 0.0f);
            const V direction = getV(kSelf + kDir), goal{0.0f, 0.0f, 1.0f, 0.0f};
            putV(kSelf + kAim, goal);
            std::memcpy(mem(kWork + 0x100u), mem(kSelf + kMatrix), 0x40u);
            identity(kWork);
            putV(kWork + 0x40u, direction);
            (void)Common_BuildAlignRotation_C00067(gptr<float>(kWork), gptr<float>(kWork + 0x40u), gptr<float>(kSelf + kAim),
                                                   0.5f * dt);
            const V turned = rotate(direction, kWork);
            std::array<V, 4> rows{};
            for (unsigned i = 0; i < 4u; ++i)
                rows[i] = rotate(getV(kWork + 0x100u + 0x10u * i), kWork);
            aim(dt);
            GA2T_CHECK(sameV(kSelf + kDir, turned) && get32(kSelf + kState) == 1u);
            GA2T_CHECK(!sameV(kSelf + kDir, direction));
            for (unsigned i = 0; i < 4u; ++i)
                GA2T_CHECK(sameV(kSelf + kMatrix + 0x10u * i, rows[i]));
            // aligned: state 2, nothing turned
            seedAim(1u, 0.0f, 0.0f);
            putV(kSelf + kAim, {0.6f, 0.8f, 0.0f, 0.0f});
            aim(dt);
            GA2T_CHECK(get32(kSelf + kState) == 2u && sameV(kSelf + kDir, direction));
            // state 2: back to 0 when release + the targets radius (3) is at most the gap (1)
            for (const float release : {-2.5f, -2.0f, -1.5f})
            {
                seedAim(2u, 0.0f, release);
                put32(kSelf + 0x204u, 0x3f000001u);
                put32(kSelf + (GA2_DISC_IS(EIGOU_1) ? 0x24cu : 0x240u), 0x3f000002u);
                put32(kSelf + 0x210u, 0x3f000003u);
                aim(dt);
                GA2T_CHECK(get32(kSelf + kState) == (release + 3.0f <= 1.0f ? 0u : 2u));
                if (kMugen)
                    GA2T_CHECK(get32(kSelf + kSwing + 4u) == get32(kSelf + kSwing) && get32(kSelf + kSwing) == 0x3f000002u);
                else
                    GA2T_CHECK(get32(kSelf + 0x208u) == 0x3f000001u && get32(kSelf + 0x214u) == 0x3f000003u);
            }
            // other states: nothing
            seedAim(3u, 100.0f, -100.0f);
            std::vector<uint8_t> before(mem(kSelf), mem(kSelf) + kSize);
            aim(dt);
            GA2T_CHECK(std::memcmp(before.data(), mem(kSelf), kSize) == 0 && g_stubs[0].seen.empty());
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testAcquire()
        {
            const float dt = 0.25f;
            struct Case
            {
                float nearRange, limit;
                uint32_t held, frozen;
            };
            // range = near + 3 + 2 against gap 1; ratio = 12 / 3 = 4 against the limit
            const Case cases[]{{-3.0f, 3.0f, 0u, 0u}, {-4.0f, 5.0f, 0u, 0u}, {-4.5f, 3.0f, 0u, 0u},
                               {-3.0f, 3.0f, 1u, 0u}, {-3.0f, 3.0f, 0u, 1u}};
            for (const Case &c : cases)
            {
#if !GA2_DISC_IS(EIGOU_1)
                if (c.held != 0u || c.frozen != 0u)
                    continue;
#endif
                Fixture f(1);
                GA2T_CHECK(f.ready());
                const auto seed = [&] {
                    seedAim(0u, c.nearRange, 0.0f);
                    putF(kGlobal + kLimit, c.limit);
#if GA2_DISC_IS(EIGOU_1)
                    put32(kSelf + 0x3bcu, c.held);
                    put32(kSelf + 0x3b4u, c.frozen);
                    putV(kSelf + 0x370u, {-20.0f, 5.0f, 1.0f, 1.0f});
#endif
                    std::memset(mem(kData_RngState_7fd890), 0, 0x840u);
                    for (uint32_t i = 1u; i < 0x210u; ++i)
                        put32(kData_RngState_7fd890 + 4u * i, i * 0x01234567u);
                };
                const bool picks = c.held == 0u && c.frozen == 0u && c.nearRange + 3.0f + 2.0f >= 1.0f;
                // the listing's calls
                seed();
                if (picks)
                {
                    Game_RandomSpreadDirection_C02141(gptr<void>(kSelf), gptr<void>(kSelf + kAim), 1.0f, 3.0f + 12.0f);
                    put32(kSelf + kState, 4.0f < c.limit ? 2u : 1u);
                }
                const uint32_t point = c.held != 0u ? kSelf + 0x370u : kTarget + kPos;
                std::memset(mem(kWork), 0, 0x10u);
                (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(kGlobal), gptr<float>(kWork),
                                                                    gptr<float>(kSelf + kPos), gptr<float>(point));
                Game_TrackTargetDirection_C02148(gptr<void>(kSelf), gptr<float>(kWork), dt);
                const std::vector<uint8_t> expected(mem(kSelf), mem(kSelf) + kSize);
                const size_t calls = g_stubs[0].seen.size();
                seed();
                aim(dt);
                GA2T_CHECK(std::memcmp(expected.data(), mem(kSelf), kSize) == 0);
                GA2T_CHECK(g_stubs[0].seen.size() == calls && calls == (picks ? 2u : 0u));
                GA2T_CHECK(get32(kSelf + kState) == (picks ? (4.0f < c.limit ? 2u : 1u) : 0u));
            }
        }
#else
        void testAcquire()
        {
            const float dt = 0.25f;
            struct Case
            {
                float nearRange;
                uint32_t word168, state;
            };
            // range = near + 3 + own radius (2) against gap 1; the class picks the state
            const Case cases[]{{-4.0f, 12u, 2u}, {-4.5f, 12u, 0u}, {-3.0f, 0u, 2u}, {-3.0f, 0x32u, 2u}, {-3.0f, 3u, 1u}};
            for (const Case &c : cases)
            {
                Fixture f(1);
                GA2T_CHECK(f.ready());
                const auto seed = [&] {
                    seedAim(0u, c.nearRange, 0.0f);
                    put32(kSelf + 0x168u, c.word168);
                    if (c.word168 != 12u) // radius 2 through the current record
                    {
                        put32(kSelf + 0x62cu, kChain);
                        put32(kChain + 0x44u, kChain + 0x100u);
                        put32(kChain + 0x24u, kChain + 0x200u);
                        put32(kChain + 0x100u, kChain + 0x300u);
                        put32(kChain + 0x200u, kChain + 0x400u);
                        put32(kChain + 0x404u, kChain + 0x500u);
                        put32(kChain + 0x520u, kChain + 0x600u);
                        putF(kChain + 0x624u, 2.0f);
                    }
                    // the first draw is a multiple of 256 and is redrawn; the second gives 10
                    put32(kData_RandomIndex, 0u);
                    put32(kData_RandomState + 4u, 0x200u);
                    put32(kData_RandomState + 8u, 0x214u);
                };
                const bool picks = c.state != 0u;
                // C04806 (Axl_QuatToMatrix) writes only nine of the matrix words: the other lanes are what the native's frame held (sp + 0x40),
                // so both sides start from the same words
                const uint32_t frameMatrix = kStack - 0x110u + 0x40u;
                seed();
                V forward = normal(getV(kQuadA));
                V axis = normal(getV(kQuadB + 0x20u));
                const uint32_t quat = kWork + 0x40u, matrix = kWork + 0x80u, at = kWork + 0x20u;
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(matrix + 4u * i, 0.25f * static_cast<float>(i + 1u));
                Axl_QuatIdentity(gptr<float>(quat));
                putV(at, axis);
                const float angle = ::ga2::fdivS(1.0f, 10.0f) * std::bit_cast<float>(0x40490fdau);
                Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(at), angle + angle);
                Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
                forward[3] = 0.0f;
                putV(at + 0x10u, rotate(forward, matrix));
                Axl_QuatIdentity(gptr<float>(quat));
                Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(at + 0x10u), std::bit_cast<float>(0x3e490fdau));
                Axl_QuatToMatrix(gptr<float>(matrix), gptr<float>(quat));
                axis[3] = 0.0f;
                const V goal = rotate(axis, matrix);
                seed();
                if (picks)
                {
                    putV(kSelf + kAim, goal);
                    put32(kSelf + kState, c.state);
                }
                (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(kGlobal), gptr<float>(kWork),
                                                                    gptr<float>(kSelf + kPos), gptr<float>(kTarget + kPos));
                Game_TrackTargetDirection_C06891(gptr<void>(kSelf), gptr<float>(kWork), dt);
                const std::vector<uint8_t> expected(mem(kSelf), mem(kSelf) + kSize);
                seed();
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(frameMatrix + 4u * i, 0.25f * static_cast<float>(i + 1u));
                aim(dt);
                GA2T_CHECK(std::memcmp(expected.data(), mem(kSelf), kSize) == 0);
                GA2T_CHECK(get32(kSelf + kState) == c.state);
                GA2T_CHECK(g_stubs[0].seen.size() == (picks ? 2u : 0u));
                GA2T_CHECK(get32(kData_RandomIndex) == (picks ? 2u : 0u));
            }
        }
#endif
    }

    int runW175C()
    {
        const int before = counters().failures;
        testSteer();
        testTurnAndLeave();
        testAcquire();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW175C);
}
GA2_END_DISC_NS
