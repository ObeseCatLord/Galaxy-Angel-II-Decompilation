// Art-free synthetic tests for wave t44; expected values are worked out from the instruction listings, not from the natives.
#include "ga2gen.h"

#include <cmath>
#include <cstdint>
#include <cstring>

#include "ga2/data_addr_wave_t44.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        uint32_t rd(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(a), 4);
            return v;
        }
        void wr(uint32_t a, uint32_t v) { std::memcpy(::ga2test::mem(a), &v, 4); }
        uint32_t fb(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void wf(uint32_t a, float f) { wr(a, fb(f)); }
        void putVec(uint32_t a, float x, float y, float z, float w)
        {
            wf(a, x);
            wf(a + 4, y);
            wf(a + 8, z);
            wf(a + 12, w);
        }
        float dot3(const float *a, const float *b) { return (a[0] * b[0] + a[1] * b[1]) + a[2] * b[2]; }
    } // namespace

    int runWT44VecTests()
    {
        ::ga2test::installArena();
        ::ga2test::installContext();
        const int before = ::ga2test::counters().failures;

        // C02752: look-at matrix (a0 unused, a1 out, a2 eye, a3 target, t0 up)
        {
            const uint32_t out = 0xc11000u, eye = 0xc11100u, target = 0xc11110u, up = 0xc11120u;
            const float e[4]{1.0f, 2.0f, 3.0f, 1.0f}, t[4]{2.0f, 4.0f, 7.0f, 1.0f}, u[4]{0.25f, 1.0f, -0.5f, 0.0f};
            putVec(eye, e[0], e[1], e[2], e[3]);
            putVec(target, t[0], t[1], t[2], t[3]);
            putVec(up, u[0], u[1], u[2], u[3]);
            for (uint32_t i = 0; i != 16u; ++i)
                wr(out + 4u * i, 0xcccccccc);
            Game_LookAtMatrixShifted_C02752(0x123456789ull, gptr<void>(out), gptr<const void>(eye), gptr<const void>(target),
                                            gptr<const void>(up));
            const auto normalize = [](const float *v, float *r) {
                const float q = 1.0f / std::sqrt(std::fabs(dot3(v, v)));
                r[0] = v[0] * q;
                r[1] = v[1] * q;
                r[2] = v[2] * q;
            };
            const auto cross = [](const float *a, const float *b, float *r) { // a x b
                r[0] = a[1] * b[2] - a[2] * b[1];
                r[1] = a[2] * b[0] - a[0] * b[2];
                r[2] = a[0] * b[1] - a[1] * b[0];
            };
            const float d[3]{t[0] - e[0], t[1] - e[1], t[2] - e[2]};
            float fwd[3], rawRight[3], right[3], newUp[3];
            normalize(d, fwd);
            cross(fwd, u, rawRight);
            normalize(rawRight, right);
            cross(right, fwd, newUp);
            const float expected[16]{-right[0], newUp[0], fwd[0], 0.0f, -right[1], newUp[1], fwd[1], 0.0f,
                                     -right[2], newUp[2], fwd[2], 0.0f, dot3(right, e), -dot3(newUp, e), -dot3(fwd, e), 1.0f};
            for (uint32_t i = 0; i != 16u; ++i)
                GA2T_CHECK(rd(out + 4u * i) == fb(expected[i]));
            // the three input vectors are not written
            GA2T_CHECK(rd(eye) == fb(e[0]) && rd(target + 8) == fb(t[2]) && rd(up + 4) == fb(u[1]));
        }

        // C02752: the eye vector is read again after the stores, so an output that overlaps it changes the dot products
        {
            const uint32_t out = 0xc12000u, target = 0xc12100u, up = 0xc12120u;
            const float e[4]{0.5f, -1.0f, 2.0f, 1.0f}, t[4]{-3.0f, 1.0f, 1.0f, 1.0f}, u[4]{0.0f, 1.0f, 0.0f, 0.0f};
            const uint32_t eye = out + 0x10u; // the eye lies on the second row of the output
            putVec(eye, e[0], e[1], e[2], e[3]);
            putVec(target, t[0], t[1], t[2], t[3]);
            putVec(up, u[0], u[1], u[2], u[3]);
            Game_LookAtMatrixShifted_C02752(0, gptr<void>(out), gptr<const void>(eye), gptr<const void>(target), gptr<const void>(up));
            const auto normalize = [](const float *v, float *r) {
                const float q = 1.0f / std::sqrt(std::fabs(dot3(v, v)));
                r[0] = v[0] * q;
                r[1] = v[1] * q;
                r[2] = v[2] * q;
            };
            const auto cross = [](const float *a, const float *b, float *r) {
                r[0] = a[1] * b[2] - a[2] * b[1];
                r[1] = a[2] * b[0] - a[0] * b[2];
                r[2] = a[0] * b[1] - a[1] * b[0];
            };
            const float d[3]{t[0] - e[0], t[1] - e[1], t[2] - e[2]};
            float fwd[3], rawRight[3], right[3], newUp[3];
            normalize(d, fwd);
            cross(fwd, u, rawRight);
            normalize(rawRight, right);
            cross(right, fwd, newUp);
            // row 1 (the eye) becomes (-right.y, newUp.x, fwd.x ... ) as the listing stores it; the word +0x10 is eye.x
            // after -right[1] is stored, +0x14 is eye.y, +0x18 eye.z, +0x1c eye.w
            float eyeNow[3]{-right[1], e[1], e[2]};
            // stores before the first re-read: out+0 = -right[0], out+0x10 = -right[1], out+0x20 = -right[2]
            eyeNow[0] = -right[1];
            const float d1 = dot3(right, eyeNow);
            GA2T_CHECK(rd(out + 0x30) == fb(d1));
            // then +4, +0x14, +0x24 are stored: the eye y lane (+0x14) is replaced by newUp[1]
            eyeNow[1] = newUp[1];
            const float d2 = -dot3(newUp, eyeNow);
            GA2T_CHECK(rd(out + 0x34) == fb(d2));
            // then +8, +0x18, +0x28 are stored: eye z (+0x18) becomes fwd[1]
            eyeNow[2] = fwd[1];
            const float d3 = -dot3(fwd, eyeNow);
            GA2T_CHECK(rd(out + 0x38) == fb(d3));
            GA2T_CHECK(rd(out + 0x3c) == fb(1.0f) && rd(out + 0x0c) == 0u && rd(out + 0x1c) == 0u && rd(out + 0x2c) == 0u);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT44VecTests);
    int runWT44SmallTests()
    {
        ::ga2test::installArena();
        ::ga2test::installContext();
        const int before = ::ga2test::counters().failures;

        // C02046: collect the entities near the anchor (per-disc offsets from the listings)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kAnchor = 0x2FC, kState = 0x364, kHealth = 0x1D0, kPos = 0x180, kTable = 0x174;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kAnchor = 0x340, kState = 0x3BC, kHealth = 0x204, kPos = 0x190, kTable = 0x178;
#else
            constexpr uint32_t kAnchor = 0x360, kState = 0x3EC, kHealth = 0x208, kPos = 0x190, kTable = 0x178;
#endif
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kLimit = 0x64, kTab = 0x76C;
#else
            constexpr uint32_t kLimit = 0x50, kTab = 0x6A8;
#endif
            const uint32_t self = 0xd00000u, game = 0xd10000u, out = 0xd20000u;
            const auto E = [](uint32_t k) { return 0xd30000u + k * 0x1000u; };
            ::ga2test::installArena();
            auto &ctx = ::ga2test::installContext();
            wr(kData_Ptr_Table_C02046, game);
            wf(kData_Float_Radius_C02046, 3.0f);
            wr(self + kAnchor, E(0));
            wr(self + 0x168, 0u); // range base 0
            wr(self + 0x174, 2u);
            wr(game + 0x54c, 1u);
            const auto entity = [&](uint32_t k, float x, float y, float z, int32_t health, uint32_t state, uint32_t id) {
                wr(E(k) + kHealth, static_cast<uint32_t>(health));
                wr(E(k) + kState, state);
                wr(E(k) + 0x168, id);
                putVec(E(k) + kPos, x, y, z, 7.0f * static_cast<float>(k));
            };
            // entity k is placed in the table at the index listed below
            entity(0, 0, 0, 0, 5, 1, 50);  // [0] the anchor
            entity(1, 1, 2, 2, 5, 1, 50);  // [1] distance^2 = 9 = radius^2: kept
            entity(2, 2, 2, 2, 5, 1, 50);  // [3] 12: too far
            entity(3, 0, 0, 1, 0, 1, 50);  // [4] health 0
            entity(4, 0, 0, 1, 5, 0, 50);  // [5] state 0
            entity(5, 0, 0, 1, 5, 1, 70);  // [6] the range check refuses
            entity(6, 0, 0, 3, 5, 1, 50);  // [7] kept
            entity(7, 0, 1, 0, -1, 1, 50); // [8] negative health
            entity(8, 0, 1, 0, 5, 1, 50);  // [0x50] kept, a candidate on eigou-1 only
            entity(9, 1, 0, 0, 5, 1, 50);  // [0x63] kept, a candidate on eigou-1 only
            entity(10, 0, 0, 1, 5, 1, 50); // [0x64] never tried
            entity(20, 0, 0, 0, 0, 1, 50); // [50] the record of id 50 (accepted)
            entity(21, 0, 0, 0, 0, 1, 70); // [70] the record of id 70 (refused)
            const uint32_t at[][2]{{0, 0}, {1, 1}, {3, 2}, {4, 3}, {5, 4}, {6, 5}, {7, 6}, {8, 7}, {0x50, 8}, {0x63, 9},
                                   {0x64, 10}, {50, 20}, {70, 21}};
            for (const auto &a : at)
                wr(game + kTable + 4u * a[0], E(a[1]));
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            // IsSlotFlagA: the record needs its state word and the game word ((self[0x174] * 3 + record[0x174]) * 4) + kTab
            wr(E(20) + 0x174, 1u); // (2 * 3 + 1) * 4 = 0x1c: set below
            wr(game + 0x1cu + kTab, 1u);
            wr(E(21) + 0x174, 2u); // (2 * 3 + 2) * 4 = 0x20: stays 0
#endif
            const auto reset = [&]() {
                for (uint32_t i = 0; i != 10u; ++i)
                    wr(out + 4u * i, 0xeeeeeeeeu);
            };
            const auto outAt = [&](uint32_t i) { return rd(out + 4u * i); };

            reset();
            const bool eigou1 = kLimit == 0x64u;
            GA2T_CHECK(Game_CollectNearbyEntities_C02046(gptr<void>(self), gptr<uint32_t>(out), 100) == (eigou1 ? 5 : 3));
            GA2T_CHECK(outAt(0) == E(0) && outAt(1) == E(1) && outAt(2) == E(6));
            GA2T_CHECK(eigou1 ? (outAt(3) == E(8) && outAt(4) == E(9) && outAt(5) == 0xeeeeeeeeu) : outAt(3) == 0xeeeeeeeeu);
            // the count stops the walk
            reset();
            ctx.vu0_vf[4] = _mm_set1_ps(-1.f);
            ctx.vu0_vf[5] = _mm_set1_ps(-1.f);
            GA2T_CHECK(Game_CollectNearbyEntities_C02046(gptr<void>(self), gptr<uint32_t>(out), 2) == 2);
            float anchor[4], squared[4];
            _mm_storeu_ps(anchor, ctx.vu0_vf[4]);
            _mm_storeu_ps(squared, ctx.vu0_vf[5]);
            GA2T_CHECK(anchor[0] == 0.f && anchor[1] == 0.f && anchor[2] == 0.f && anchor[3] == 0.f);
            GA2T_CHECK(squared[0] == 9.f && squared[1] == 4.f && squared[2] == 4.f && squared[3] == 7.f);
            GA2T_CHECK(outAt(0) == E(0) && outAt(1) == E(1) && outAt(2) == 0xeeeeeeeeu);
            reset();
            GA2T_CHECK(Game_CollectNearbyEntities_C02046(gptr<void>(self), gptr<uint32_t>(out), 3) == 3);
            GA2T_CHECK(outAt(2) == E(6) && outAt(3) == 0xeeeeeeeeu);
            // count <= 1 only stores the anchor (a whole register: 0x100000001 is large, -3 + 2^32 * k is negative)
            const int64_t smallCounts[]{1, 0, -5, static_cast<int64_t>(0xffffffff00000005ull), static_cast<int64_t>(0x8000000000000000ull)};
            for (const int64_t c : smallCounts)
            {
                reset();
                GA2T_CHECK(Game_CollectNearbyEntities_C02046(gptr<void>(self), gptr<uint32_t>(out), c) == 1);
                GA2T_CHECK(outAt(0) == E(0) && outAt(1) == 0xeeeeeeeeu);
            }
            reset();
            GA2T_CHECK(Game_CollectNearbyEntities_C02046(gptr<void>(self), gptr<uint32_t>(out), static_cast<int64_t>(0x100000001ll)) == (eigou1 ? 5 : 3));
            GA2T_CHECK(outAt(1) == E(1) && outAt(2) == E(6));
            // the radius is squared: 2.9 keeps the (0,0,3) entity out
            wf(kData_Float_Radius_C02046, 2.9f);
            reset();
            GA2T_CHECK(Game_CollectNearbyEntities_C02046(gptr<void>(self), gptr<uint32_t>(out), 100) == (eigou1 ? 3 : 1));
            GA2T_CHECK(eigou1 ? (outAt(1) == E(8) && outAt(2) == E(9)) : outAt(1) == 0xeeeeeeeeu);
        }

        // C02973: blend step
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kTable = 0x174, kPos = 0x180, kRef = 0x320;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kTable = 0x178, kPos = 0x190, kRef = 0x360;
#else
            constexpr uint32_t kTable = 0x178, kPos = 0x190, kRef = 0x380;
#endif
            const uint32_t self = 0xd40000u, game = 0xd41000u, rec = 0xd42000u, obj = 0xd43000u;
            const float target[4]{10.0f, 20.0f, 30.0f, 40.0f}, ref[4]{4.0f, 5.0f, 6.0f, 7.0f};
            const auto setup = [&](float timer, const float *pos) {
                ::ga2test::installArena();
                ::ga2test::installContext();
                wr(kData_Ptr_Table_C02046, game);
                wr(game + kTable + 12u, rec);
                putVec(rec + kPos, target[0], target[1], target[2], target[3]);
                putVec(rec + kRef, ref[0], ref[1], ref[2], ref[3]);
                putVec(obj, pos[0], pos[1], pos[2], pos[3]);
                wf(obj + 0x40, timer);
                putVec(obj + 0x50, 1.5f, 2.5f, 3.5f, 4.5f);
                putVec(obj + 0x60, 9.0f, 8.0f, 7.0f, 6.0f);
            };
            const float p0[4]{1.0f, 2.0f, 3.0f, 4.0f};
            const auto rf = [&](uint32_t a) { float f; std::memcpy(&f, ::ga2test::mem(a), 4); return f; };
            // timer 0: the position is saved, the record position copied; 0.5 < 1.0: no blend, the object moves by the delta
            setup(0.0f, p0);
            Game_StepObjectBlend_C02973(0.5f, gptr<void>(self), gptr<void>(obj));
            GA2T_CHECK(rd(obj + 0x40) == fb(0.5f));
            GA2T_CHECK(rd(obj + 0x50) == fb(1.0f) && rd(obj + 0x54) == fb(2.0f) && rd(obj + 0x58) == fb(3.0f) && rd(obj + 0x5c) == fb(4.0f));
            GA2T_CHECK(rd(obj + 0x60) == fb(10.0f) && rd(obj + 0x64) == fb(20.0f) && rd(obj + 0x68) == fb(30.0f) && rd(obj + 0x6c) == fb(40.0f));
            GA2T_CHECK(rd(obj) == fb(1.0f + (10.0f - 4.0f)) && rd(obj + 4) == fb(2.0f + (20.0f - 5.0f)) && rd(obj + 8) == fb(3.0f + (30.0f - 6.0f)));
            GA2T_CHECK(rd(obj + 0xc) == fb(4.0f) && rd(obj + 0x44) == 0u);
            // timer 0.75 + 0.5 = 1.25: blend by t = 0.25 of +0x50 -> +0x60 (w of the stored quadword = word +0x5c), then the delta
            setup(0.75f, p0);
            Game_StepObjectBlend_C02973(0.5f, gptr<void>(self), gptr<void>(obj));
            {
                const float a[3]{1.5f, 2.5f, 3.5f}, b[3]{9.0f, 8.0f, 7.0f}, d[3]{target[0] - ref[0], target[1] - ref[1], target[2] - ref[2]};
                const float t = 1.25f - 1.0f;
                GA2T_CHECK(rd(obj + 0x40) == fb(1.25f));
                for (int i = 0; i != 3; ++i)
                {
                    const float diff = b[i] - a[i];
                    const float mixed = a[i] + diff * t;
                    GA2T_CHECK(rd(obj + 4u * i) == fb(mixed + d[i]));
                }
                GA2T_CHECK(rd(obj + 0xc) == fb(4.5f));
                GA2T_CHECK(rd(obj + 0x44) == fb(1.0f - t) && rd(obj + 0x48) == fb(1.0f - t));
                GA2T_CHECK(rd(obj + 0x50) == fb(1.5f) && rd(obj + 0x60) == fb(9.0f)); // not saved again
            }
            // timer 1.8 + 0.5 is capped at 2.0: t = 1.0 gives the target position; the object is relinked
            const uint32_t prevObj = 0xd44000u, nextObj = 0xd45000u, oldHead = 0xd46000u;
            const auto link = [&](uint32_t prev, uint32_t next) {
                setup(1.8f, p0);
                wr(obj + 0x70, prev);
                wr(obj + 0x74, next);
                wr(prevObj + 0x70, 0x11u);
                wr(prevObj + 0x74, obj);
                wr(nextObj + 0x70, obj);
                wr(nextObj + 0x74, 0x22u);
                wr(self + 0x68, oldHead);
                wr(self + 0x6c, prev == 0u ? obj : 0x77u);
                Game_StepObjectBlend_C02973(0.5f, gptr<void>(self), gptr<void>(obj));
                GA2T_CHECK(rd(obj + 0x40) == fb(2.0f));
                {
                    const float a[3]{1.5f, 2.5f, 3.5f}, b[3]{9.0f, 8.0f, 7.0f};
                    for (int i = 0; i != 3; ++i)
                        GA2T_CHECK(rd(obj + 4u * i) == fb((a[i] + (b[i] - a[i]) * 1.0f) + (target[i] - ref[i])));
                    GA2T_CHECK(rd(obj + 0x44) == fb(0.0f));
                }
                GA2T_CHECK(rd(obj + 0x74) == oldHead && rd(self + 0x68) == obj);
            };
            link(0u, nextObj); // first element with a successor: the head word moves to it
            GA2T_CHECK(rd(self + 0x6c) == nextObj && rd(nextObj + 0x70) == 0u && rd(prevObj + 0x74) == obj);
            link(prevObj, nextObj); // in the middle
            GA2T_CHECK(rd(nextObj + 0x70) == prevObj && rd(prevObj + 0x74) == nextObj && rd(self + 0x6c) == 0x77u);
            link(0u, 0u); // alone: the head word is cleared
            GA2T_CHECK(rd(self + 0x6c) == 0u && rd(prevObj + 0x74) == obj && rd(nextObj + 0x70) == obj);
            link(prevObj, 0u); // last element: the predecessor loses its successor
            GA2T_CHECK(rd(prevObj + 0x74) == 0u && rd(self + 0x6c) == 0x77u && rd(nextObj + 0x70) == obj);
            // 1.0 <= timer < 2.0 does not touch the lists
            setup(1.2f, p0);
            wr(self + 0x68, 0x55u);
            wr(obj + 0x74, 0x66u);
            Game_StepObjectBlend_C02973(0.5f, gptr<void>(self), gptr<void>(obj));
            GA2T_CHECK(rd(self + 0x68) == 0x55u && rd(obj + 0x74) == 0x66u && rd(obj + 0x40) == fb(1.2f + 0.5f));
            (void)rf;
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // C02723: orbit position (the rotation matrix comes from the callee sceVu0RotMatrix, the rest is computed from the listing)
        {
            const uint32_t self = 0xd60000u, global = 0xd70000u, scratch = 0xd80000u;
            float pi, twoPi;
            { const uint32_t pb = 0x40490FDAu, tb = 0x40C90FDAu; std::memcpy(&pi, &pb, 4); std::memcpy(&twoPi, &tb, 4); }
            struct Case
            {
                float a198, a19c, r1a0, r1a4, r1a8, dist, dt;
            };
            const Case cases[] = {
                {0.3f, 3.0f, 0.5f, 1.0f, 2.0f, 4.0f, 0.5f},     // 3.5 > pi: wraps down
                {0.3f, -3.0f, 0.5f, -1.0f, 2.0f, 4.0f, 0.5f},   // -3.5 < -pi: wraps up
                {-1.25f, 1.0f, 0.75f, 0.25f, -0.5f, 2.5f, 0.125f}, // no wrap, the distance shrinks
                {0.0f, 3.1f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f},       // 3.1 < pi: no wrap, zero rates
            };
            for (const Case &c : cases)
            {
                ::ga2test::installArena();
                ::ga2test::installContext().r[29] = _mm_cvtsi64_si128(0x00f00000);
                wr(kData_Ptr_Orbit_C02723, global);
                putVec(global + 0x190, 10.0f, 20.0f, 30.0f, 1.0f);
                wf(self + 0x198, c.a198);
                wf(self + 0x19c, c.a19c);
                wf(self + 0x1a0, c.r1a0);
                wf(self + 0x1a4, c.r1a4);
                wf(self + 0x1a8, c.r1a8);
                wf(self + 0x15c, c.dist);
                Game_UpdateOrbitPosition_C02723(c.dt, gptr<void>(self));
                // expected, step by step in single precision
                const float x = c.a198 + c.r1a0 * c.dt;
                float y = c.a19c + c.r1a4 * c.dt;
                if (pi < y)
                    y = y - twoPi;
                if (y < -pi)
                    y = y + twoPi;
                const float dist = c.dist + c.r1a8 * c.dt;
                GA2T_CHECK(rd(self + 0x198) == fb(x) && rd(self + 0x19c) == fb(y) && rd(self + 0x15c) == fb(dist));
                // the matrix: identity rotated by (x, y, 0) through the SDK routine
                const uint32_t m = scratch, rot = scratch + 0x80u;
                putVec(m, 1, 0, 0, 0);
                putVec(m + 0x10, 0, 1, 0, 0);
                putVec(m + 0x20, 0, 0, 1, 0);
                putVec(m + 0x30, 0, 0, 0, 1);
                putVec(rot, x, y, 0.0f, 0.0f);
                sceVu0RotMatrix(gptr<float>(m), gptr<float>(m), gptr<float>(rot));
                const float vec[4]{0.0f, 0.0f, -dist, 0.0f};
                const float base[4]{10.0f, 20.0f, 30.0f, 1.0f};
                for (uint32_t lane = 0; lane != 4u; ++lane)
                {
                    float row[4];
                    for (uint32_t r = 0; r != 4u; ++r)
                        std::memcpy(&row[r], ::ga2test::mem(m + 0x10 * r + 4 * lane), 4);
                    float acc = row[0] * vec[0];
                    acc = acc + row[1] * vec[1];
                    acc = acc + row[2] * vec[2];
                    const float result = acc + row[3] * vec[3];
                    GA2T_CHECK(rd(self + 4 * lane) == fb(result + base[lane]));
                    GA2T_CHECK(rd(self + 0x1c0 + 4 * lane) == fb(base[lane]));
                }
                GA2T_CHECK(rd(self + 0x1b0) == 0u && rd(self + 0x1b4) == fb(1.0f) && rd(self + 0x1b8) == 0u && rd(self + 0x1bc) == fb(1.0f));
            }
        }
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // C02563: fade-out step
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFlagObject = 0x5E0, kAlive = 0x3EC, kHealth = 0x208;
#else
            constexpr uint32_t kFlagObject = 0x540, kAlive = 0x3BC, kHealth = 0x204;
#endif
            const uint32_t self = 0xd90000u, game = 0xd91000u, flagObj = 0xd92000u, objPtr = 0xd93000u, objList = 0xd94000u,
                           block = 0xd95000u, d = 0xd96000u, record = 0xd97000u, target = 0xd98000u, other = 0xd99000u;
            const auto setup = [&](float b4, uint32_t state, uint32_t health) {
                ::ga2test::installArena();
                ::ga2test::installContext();
                wr(kData_Ptr_Game_C02563, game);
                wr(game + kFlagObject, flagObj);
                wr(flagObj + 0x198, 0xffffffffu);
                wr(kData_Ptr_Obj_C02563, objPtr);
                wr(objPtr + 0xC, objList);
                wr(objList, block);
                wf(block + 4, b4);
                wr(block + 0x150, 0u);
                wr(self + 0x10, d);
                wr(d + 0x60, record);
                wr(self + 0x34, 5u);
                wr(self + 0x28, other);
                wr(target + kAlive, state);
                wr(target + kHealth, health);
                wr(other + kAlive, 1u);
                wr(other + kHealth, 3u);
            };
            const float k08 = 0.79999995f, kM2 = -1.9999999f;
            // not finished, live target: the state starts on the block, self +0x20 / +0x24 follow
            setup(1.0f, 1u, 5u);
            const uint64_t wide = 0x1234500000000ull | target;
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), wide) == 0u);
            {
                const float b4 = 1.0f * k08 + kM2;
                const float f20 = (-b4) / 10.0f;
                GA2T_CHECK(rd(flagObj + 0x198) == 0xfffffffdu); // bit 1 cleared
                GA2T_CHECK(rd(block + 4) == fb(b4) && rd(self + 0x3c) == fb(f20) && rd(record + 0xd4) == fb(f20));
                GA2T_CHECK(rd(block + 0x170) == target && rd(block + 0x154) == 0u && rd(block + 0x150) == 2u);
                GA2T_CHECK(rd(self + 0x20) == target && rd(self + 0x24) == 1u);
            }
            // a target that is not alive (state 0) or has no health starts nothing
            for (const uint32_t bad : {0u, 1u})
            {
                setup(1.0f, bad ? 1u : 0u, bad ? 0u : 5u);
                wr(self + 0x20, 0x77u);
                GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), target) == 0u);
                GA2T_CHECK(rd(self + 0x20) == 0x77u && rd(self + 0x24) == 0u && rd(block + 0x150) == 0u);
            }
            setup(1.0f, 1u, 0xffffffffu); // negative health
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), target) == 0u && rd(self + 0x24) == 0u);
            // target 0: nothing starts, finished when the fade value read back is above 0.9
            setup(1.0f, 1u, 5u);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), 0u) == 0u && rd(self + 0x20) == 0u);
            // finished: -(-20 * 0.8 - 2) / 10 = 1.8 > 0.9
            setup(-20.0f, 1u, 5u);
            wr(block + 0x150, 9u);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), 0u) == 1u);
            GA2T_CHECK(rd(self + 0x3c) == fb(1.0f) && rd(record + 0xd4) == fb(1.0f) && rd(block + 0x150) == 0u);
            GA2T_CHECK(rd(self + 8) == 5u && rd(self + 0xc) == 5u); // the other object is alive: both take +0x34
            setup(-20.0f, 1u, 5u);
            wr(self + 0x34, 0xB);
            wr(self + 8, 0x99u);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), 0u) == 1u && rd(self + 8) == 0u && rd(self + 0xc) == 0u);
            setup(-20.0f, 1u, 5u);
            wr(self + 0x28, 0u);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), 0u) == 1u && rd(self + 8) == 0u && rd(self + 0xc) == 0u);
            setup(-20.0f, 1u, 5u);
            wr(other + kAlive, 0u);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), 0u) == 1u && rd(self + 8) == 0u && rd(self + 0xc) == 0u);
            setup(-20.0f, 1u, 5u);
            wr(other + kHealth, 0u);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), 0u) == 1u && rd(self + 8) == 0u && rd(self + 0xc) == 0u);
            setup(-20.0f, 1u, 5u);
            wr(other + kHealth, 0xffffffffu);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), 0u) == 1u && rd(self + 8) == 0u && rd(self + 0xc) == 0u);
            // finishing with a live target also starts the state first (then the clear removes the state word)
            setup(-20.0f, 1u, 5u);
            GA2T_CHECK(Game_StepFadeOut_C02563(gptr<void>(self), target) == 1u && rd(block + 0x170) == target && rd(block + 0x150) == 0u);
            GA2T_CHECK(rd(self + 0x20) == target && rd(self + 0x24) == 1u);
        }
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT44SmallTests);
} // namespace tests
GA2_END_DISC_NS
