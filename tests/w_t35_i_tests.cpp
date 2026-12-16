// Tests of the wave t35 natives, part i: particle step (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        constexpr uint32_t P = 0x00200000u, D = 0x00201000u, A = 0x00202000u;

        void wf(uint32_t a, float v) { at<float>(a) = v; }
        float rf(uint32_t a) { return at<float>(a); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        // five colour vectors at +0x00 .. +0x3f (the fifth would overlap the size table), times 1 2 3 at +0x74, sizes at +0x48
        void setupDefinition(float limit, float scale, int count1, int count2)
        {
            for (int k = 0; k < 4; ++k)
                for (int i = 0; i < 4; ++i)
                    wf(D + 16u * k + 4u * i, static_cast<float>(10 * (k + 1) + i) + 0.5f);
            for (int k = 0; k < 3; ++k)
            {
                wf(D + 0x48u + 8u * k, static_cast<float>(100 * (k + 1)));
                wf(D + 0x4cu + 8u * k, static_cast<float>(100 * (k + 1)) + 7.0f);
            }
            at<int16_t>(D + 0x90) = static_cast<int16_t>(count1);
            at<int16_t>(D + 0x92) = static_cast<int16_t>(count2);
            wf(D + 0x74, 1.0f);
            wf(D + 0x78, 2.0f);
            wf(D + 0x7c, 3.0f); // also the low time of size interval 1.. see below (not used: size times start at +0x84)
            wf(D + 0x84, 1.0f);
            wf(D + 0x88, 3.0f);
            wf(D + 0x94, scale);
            wf(D + 0x98, limit);
        }

        void setupParticle(float age, float life)
        {
            wf(P + 0, 1.0f); wf(P + 4, 2.0f); wf(P + 8, 3.0f); wf(P + 12, 7.0f);
            wf(P + 0x10, 1.0f); wf(P + 0x14, 0.0f); wf(P + 0x18, 0.0f); wf(P + 0x1c, 5.0f);
            wf(P + 0x38, age);
            wf(P + 0x3c, life);
            wf(A + 0, 1.0f); wf(A + 4, 2.0f); wf(A + 8, 3.0f); wf(A + 12, 99.0f);
        }
    } // namespace

    int runW35ParticleStep()
    {
        const int before = counters().failures;
        // life over: only the age is stored
        installContext();
        installArena();
        setupDefinition(0.0f, 0.5f, 3, 2);
        setupParticle(9.75f, 10.0f);
        GA2T_CHECK(Game_StepParticle_C03517(0.25f, gptr<void>(P), gptr<void>(D), gptr<void>(A)) == 0);
        GA2T_CHECK(rf(P + 0x38) == 10.0f && rf(P + 0x10) == 1.0f && rf(P) == 1.0f);
        // life not reached: velocity + acceleration (xyz), speed limit scale, position
        struct Speed { float limit; float scale; float vx, vy, vz; };
        const Speed speeds[] = {{10.0f, 0.5f, 1.0f, 1.0f, 1.5f},   // 17 > 10: scaled by 0.5
                                {0.0f, 0.5f, 1.0f, 1.0f, 1.5f},    // no limit: always scaled
                                {20.0f, 0.5f, 2.0f, 2.0f, 3.0f},   // 17 <= 20: unscaled
                                {17.0f, 0.5f, 2.0f, 2.0f, 3.0f}};  // equal: not above
        for (const Speed &s : speeds)
        {
            installContext();
            installArena();
            setupDefinition(s.limit, s.scale, 3, 2);
            setupParticle(0.5f, 10.0f);
            GA2T_CHECK(Game_StepParticle_C03517(0.25f, gptr<void>(P), gptr<void>(D), gptr<void>(A)) == 1);
            GA2T_CHECK(rf(P + 0x38) == 0.75f);
            GA2T_CHECK(rf(P + 0x10) == s.vx && rf(P + 0x14) == s.vy && rf(P + 0x18) == s.vz && rf(P + 0x1c) == 5.0f);
            GA2T_CHECK(rf(P + 0) == 1.0f + s.vx * 0.25f && rf(P + 4) == 2.0f + s.vy * 0.25f && rf(P + 8) == 3.0f + s.vz * 0.25f);
            GA2T_CHECK(rf(P + 12) == 7.0f);
            // the acceleration vector is untouched
            GA2T_CHECK(rf(A + 12) == 99.0f);
        }
        // keyframe interpolation: age 0.75 (before the first time: interval index 1 with the low time 0.0 in +0x70)
        {
            installContext();
            installArena();
            setupDefinition(0.0f, 1.0f, 3, 2);
            setupParticle(0.5f, 10.0f);
            Game_StepParticle_C03517(0.25f, gptr<void>(P), gptr<void>(D), gptr<void>(A));
            // colour: frac = (0.75 - 0) / (1 - 0) = 0.75 between the vectors 1 (low) and 2 (high)
            const float frac = (0.75f - 0.0f) / (1.0f - 0.0f);
            const float inv = 1.0f - frac;
            for (int i = 0; i < 4; ++i)
            {
                const float lo = static_cast<float>(10 * 2 + i) + 0.5f, hi = static_cast<float>(10 * 3 + i) + 0.5f;
                GA2T_CHECK(rf(P + 0x20 + 4u * i) == hi * frac + lo * inv);
            }
            // size: times +0x80 (0.0) and +0x84 (1.0): the same fraction, pairs 1 and 2
            GA2T_CHECK(rf(P + 0x30) == 300.0f * frac + 200.0f * inv);
            GA2T_CHECK(rf(P + 0x34) == 307.0f * frac + 207.0f * inv);
            GA2T_CHECK(::ga2::vu0::lane<0>(::ga2::vu0::reg(6)) == frac && ::ga2::vu0::lane<0>(::ga2::vu0::reg(7)) == 1.0f);
            GA2T_CHECK(::ga2::vu0::lane<0>(::ga2::vu0::reg(8)) == inv);
        }
        // age 1.5: colour interval index 2 (times 1 and 2); the size interval index 1 (times 0.0.. no: 1.0 / 3.0 with idx 2)
        {
            installContext();
            installArena();
            setupDefinition(0.0f, 1.0f, 3, 2);
            setupParticle(1.25f, 10.0f);
            Game_StepParticle_C03517(0.25f, gptr<void>(P), gptr<void>(D), gptr<void>(A));
            const float frac = (1.5f - 1.0f) / (2.0f - 1.0f);
            const float inv = 1.0f - frac;
            for (int i = 0; i < 4; ++i)
            {
                const float lo = static_cast<float>(10 * 3 + i) + 0.5f, hi = static_cast<float>(10 * 4 + i) + 0.5f;
                GA2T_CHECK(rf(P + 0x20 + 4u * i) == hi * frac + lo * inv);
            }
            // sizes: count 2, age 1.5: not below the first time 1.0: v1 = 2 and 2 < 2 fails: the end entry (pair 2)
            GA2T_CHECK(rf(P + 0x30) == 300.0f && rf(P + 0x34) == 307.0f);
        }
        // age 2.75: past the last colour time: the vector 3 is copied; sizes end entry too
        {
            installContext();
            installArena();
            setupDefinition(0.0f, 1.0f, 3, 2);
            setupParticle(2.5f, 10.0f);
            Game_StepParticle_C03517(0.25f, gptr<void>(P), gptr<void>(D), gptr<void>(A));
            for (int i = 0; i < 4; ++i)
                GA2T_CHECK(rf(P + 0x20 + 4u * i) == static_cast<float>(10 * 4 + i) + 0.5f);
            GA2T_CHECK(rf(P + 0x30) == 300.0f && rf(P + 0x34) == 307.0f);
        }
        // a count of 1: the vector 1 is the end entry; a count of 0: interpolation at index 1 with the times +0x70 / +0x74
        {
            installContext();
            installArena();
            setupDefinition(0.0f, 1.0f, 1, 1);
            setupParticle(0.5f, 10.0f);
            Game_StepParticle_C03517(0.25f, gptr<void>(P), gptr<void>(D), gptr<void>(A));
            for (int i = 0; i < 4; ++i)
                GA2T_CHECK(rf(P + 0x20 + 4u * i) == static_cast<float>(10 * 2 + i) + 0.5f);
            GA2T_CHECK(rf(P + 0x30) == 200.0f && rf(P + 0x34) == 207.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35ParticleStep);
} // namespace tests
GA2_END_DISC_NS
