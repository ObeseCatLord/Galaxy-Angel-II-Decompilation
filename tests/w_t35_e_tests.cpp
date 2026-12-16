// Tests of the wave t35 natives, part e: random direction vectors (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }
        void wf(uint32_t a, float v) { at<float>(a) = v; }
        float rf(uint32_t a) { return at<float>(a); }

        // The generator words consumed in order (the index word starts at -1 so the first draw is word 0); Next31 = word >> 1.
        // attempt 1: (-30, -0, 0) which the dot product with +x rejects; attempt 2: (30, 40, -50); then the draw 70.
        constexpr uint32_t kWords[13] = {60, 0, 0, 2, 0, 0, 60, 2, 80, 2, 100, 0, 140};

        void seed()
        {
            wr(kData_RandomIndex, 0xffffffffu);
            for (uint32_t i = 0; i < 13; ++i)
                wr(kData_RandomState + 4u * i, kWords[i]);
        }

        struct Expect
        {
            float out[3];
            float rv[3]; // the accepted unit vector
            float inv;   // 1 / length of the accepted vector
        };

        Expect expected(float axisX, float scaleFactor, float base)
        {
            (void)axisX;
            // the axis: (1000, 0, 0) normalised in the order of the listing (length by x*x + y*y + z*z, then times 1/length)
            const float sq0 = 1000.0f * 1000.0f + 0.0f * 0.0f + 0.0f * 0.0f;
            const float inv0 = 1.0f / std::sqrt(sq0);
            const float axis[3] = {1000.0f * inv0, 0.0f * inv0, 0.0f * inv0};
            // the accepted random vector (30, 40, -50)
            const float v[3] = {30.0f, 40.0f, -50.0f};
            const float sq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
            const float inv = 1.0f / std::sqrt(sq);
            Expect e;
            e.inv = inv;
            for (int i = 0; i < 3; ++i)
                e.rv[i] = v[i] * inv;
            // the dot with the axis must have been positive (a sanity check of the test data)
            const float dot = e.rv[0] * axis[0] + e.rv[1] * axis[1] + e.rv[2] * axis[2];
            if (!(dot > 0.0f))
                e.inv = 0.0f;
            const float scale = base * scaleFactor;
            for (int i = 0; i < 3; ++i)
                e.out[i] = e.rv[i] * scale;
            return e;
        }

        void checkVector(uint32_t out, const Expect &e, float scale, int line)
        {
            check(rf(out) == e.out[0] && rf(out + 4) == e.out[1] && rf(out + 8) == e.out[2], "output vector", GA2_DISC_NAME, line);
            check(rd(out + 12) == 0u, "output w lane", GA2_DISC_NAME, line);
            check(at<int32_t>(kData_RandomIndex) == 12, "draws consumed", GA2_DISC_NAME, line);
            // the VU0 state: vf6 the accepted vector, Q its 1/length, vf5.x the scale, vf4 the output
            const auto vf6 = ::ga2::vu0::reg(6);
            check(::ga2::vu0::lane<0>(vf6) == e.rv[0] && ::ga2::vu0::lane<1>(vf6) == e.rv[1] && ::ga2::vu0::lane<2>(vf6) == e.rv[2],
                  "vf6", GA2_DISC_NAME, line);
            check(::ga2::vu0::q() == e.inv, "Q", GA2_DISC_NAME, line);
            check(::ga2::vu0::lane<0>(::ga2::vu0::reg(5)) == scale, "vf5.x", GA2_DISC_NAME, line);
            check(::ga2::vu0::lane<0>(::ga2::vu0::reg(4)) == e.out[0], "vf4.x", GA2_DISC_NAME, line);
        }
    } // namespace

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW35RandomDirectionA()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 0x224u, kLimit = 0x228u, kSecond = 0x2ecu, kState = 0x14u, kScaleOff = 0x7c0u;
#else
        constexpr uint32_t kCount = 0x218u, kLimit = 0x21cu, kSecond = 0x2d8u, kState = 0xAu, kScaleOff = 0x6e0u;
#endif
        constexpr uint32_t A = 0x00180000u, B = 0x00181000u, Out = 0x00182000u;
        struct Case { int32_t bias; float factor; };
        for (const Case &c : {Case{20, 1.5f}, Case{64, 1.5f}, Case{65, 0.5f}, Case{70, 0.5f}, Case{-100, 1.5f}})
        {
            installContext();
            installArena();
            seed();
            wf(A + 0x190, 1000.0f);
            wf(A + 0x194, 0.0f);
            wf(A + 0x198, 0.0f);
            wf(A + 0x19c, 5.0f);
            wf(B + 0x190, 0.0f);
            wf(B + 0x194, 0.0f);
            wf(B + 0x198, 0.0f);
            wf(B + 0x19c, 2.0f);
            wr(A + kCount, 10u);
            wr(A + kLimit, 10u);
            wr(A + kSecond, 5u); // the cache value: bias + 5 is compared with the draw 70
            wr(B + 0x16c, kState);
            wf(B + kScaleOff, 8.0f);
            wr(Out + 12, 0x12345678u);
            Game_RandomDirection_C01673(0xdeadbeefu, gptr<void>(Out), gptr<void>(A), gptr<void>(B), c.bias);
            const Expect e = expected(1.0f, c.factor, 8.0f);
            checkVector(Out, e, 8.0f * c.factor, __LINE__);
            // threshold: bias + 5 < 70 gives 1.5, else 0.5
            GA2T_CHECK((c.bias + 5 < 70) == (c.factor == 1.5f));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35RandomDirectionA);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW35RandomDirectionB()
    {
        const int before = counters().failures;
        constexpr uint32_t O = 0x00180000u, T = 0x00181000u, Out = 0x00182000u;
        struct Case { int32_t bias; float factor; };
        for (const Case &c : {Case{20, 1.5f}, Case{64, 1.5f}, Case{65, 0.5f}, Case{70, 0.5f}, Case{-100, 1.5f}})
        {
            installContext();
            installArena();
            seed();
            wf(O + 0x180, 1000.0f);
            wf(O + 0x184, 0.0f);
            wf(O + 0x188, 0.0f);
            wf(O + 0x18c, 5.0f);
            wr(O + 0x2fc, T);
            wf(T + 0x180, 0.0f);
            wf(T + 0x184, 0.0f);
            wf(T + 0x188, 0.0f);
            wf(T + 0x18c, 2.0f);
            wr(O + 0x1e4, 10u);
            wr(O + 0x1e8, 10u);
            wr(O + 0x28c, 5u); // the cache value
            wr(T + 0x168, 12u); // range base 10: the float at +0x680
            wf(T + 0x680, 8.0f);
            wr(Out + 12, 0x12345678u);
            Game_RandomDirection_C06811(0xdeadbeefu, gptr<void>(Out), gptr<void>(O), c.bias);
            const Expect e = expected(1.0f, c.factor, 8.0f);
            checkVector(Out, e, 8.0f * c.factor, __LINE__);
            GA2T_CHECK((c.bias + 5 < 70) == (c.factor == 1.5f));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35RandomDirectionB);
#endif
} // namespace tests
GA2_END_DISC_NS
