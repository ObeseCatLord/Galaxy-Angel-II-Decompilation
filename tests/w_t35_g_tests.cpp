// Tests of the wave t35 natives, part g: position sum with half limits (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t35.h"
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
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
    } // namespace
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

    } // namespace

    int runW35ClampSum()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTable = 0x178u, kFields = 0x5b0u;
#else
        constexpr uint32_t kTable = 0x178u, kFields = 0x510u;
#endif
        constexpr uint32_t S = 0x001c0000u, kInner = 0x001c0100u, kBlock = 0x001c0200u, G = 0x001c1000u, EA = 0x001c2000u,
                           EB = 0x001c3000u;
        struct Case
        {
            float a[4], b[4], limit[4];
        };
        const Case cases[] = {
            {{1, 2, 3, 4}, {10, 20, 30, 40}, {100, 100, 100, 7}},         // inside (half 50)
            {{40, -40, 0, 1}, {40, -40, 5, 2}, {100, 100, 10, 0}},        // x 80 > 50 -> 50; y -80 -> -50; z 5 vs half 5: equal, stays
            {{0, 0, 6, 0}, {0, 0, 0, 0}, {0, 0, 10, 0}},                   // x = 0 vs half 0: stays; z 6 > 5 -> 5
            {{3, 0, 0, 0}, {-0.0f, -1, 0, 0}, {0, 0, 0, 0}},               // half 0: x 3 -> +0; y -1 -> -0; z stays 0
            {{1e30f, -1e30f, 1.5f, 9}, {1e30f, -1e30f, 1.5f, 1}, {2e30f, 3.0f, 2.0f, 0}},  // large values and halves
            {{-2, 2, -2, 8}, {-1, 1, -1, -8}, {4, 4, 4, 0}},               // sums -3, 3, -3 vs half 2
        };
        for (const Case &c : cases)
        {
            installArena();
            at<uint32_t>(kData_GamePtr_2cca6c) = G;
            at<uint32_t>(S) = kInner;
            at<uint32_t>(kInner + 8) = kBlock;
            at<int8_t>(kBlock + 2) = 3;
            at<int8_t>(kBlock + 3) = 5;
            at<uint32_t>(G + kTable + 4u * 3u) = EA;
            at<uint32_t>(G + kTable + 4u * 5u) = EB;
            for (int i = 0; i < 4; ++i)
            {
                at<float>(EA + 0x190 + 4u * i) = c.a[i];
                at<float>(EB + 0x190 + 4u * i) = c.b[i];
                at<float>(G + kFields + 4u * i) = c.limit[i];
            }
            installContext();
            const int32_t r = Game_ClampPositionSum_C02807(gptr<void>(S));
            GA2T_CHECK(r == 0);
            for (int i = 0; i < 4; ++i)
                GA2T_CHECK(at<float>(EA + 0x190 + 4u * i) == c.a[i]);
            for (int i = 0; i < 3; ++i)
            {
                const float sum = c.a[i] + c.b[i];
                const float half = c.limit[i] * 0.5f;
                float expect = sum;
                if (std::fabs(static_cast<double>(sum)) > static_cast<double>(half))
                    expect = (0.0f < sum) ? half : -half;
                GA2T_CHECK(bitsOf(at<float>(EB + 0x190 + 4u * i)) == bitsOf(expect));
            }
            GA2T_CHECK(at<float>(EB + 0x19c) == c.a[3] + c.b[3]);
            // vf4 holds the unclamped sum, vf5 the second position
            const ::ga2::vu0::Vec vf4 = ::ga2::vu0::reg(4);
            GA2T_CHECK(::ga2::vu0::lane<0>(vf4) == c.a[0] + c.b[0] && ::ga2::vu0::lane<3>(vf4) == c.a[3] + c.b[3]);
            GA2T_CHECK(::ga2::vu0::lane<1>(::ga2::vu0::reg(5)) == c.b[1]);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35ClampSum);
#endif

    int runW35RayTriangle()
    {
        const int before = counters().failures;
        constexpr uint32_t M = 0x001d0000u, P = 0x001d1000u, D = 0x001d2000u;
        struct Case
        {
            float diag[3];
            float origin[3];
            float p[3];
            float d[3];
            float limit;
            float expect; // -1.0 for no hit
        };
        const float nan = 0.0f;
        (void)nan;
        const Case cases[] = {
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, -1}, 10.0f, 4.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, -1}, 3.9f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, -1}, 4.0f, 4.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, -1}, 3.99998f, -1.0f},
            // parallel to the plane: |a| within 1e-6 of zero
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {1, 0, 0}, 10.0f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, 5e-7f}, 10.0f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, -5e-7f}, 10.0f, -1.0f},
            // just outside the parallel band: a long hit
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, -2e-6f}, 1e7f, -(-4.0f) / -(-2e-6f) * 1.0f},
            // behind the origin (t negative) and too close (t <= 1e-5)
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 4}, {0, 0, 1}, 10.0f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 5e-6f}, {0, 0, -1}, 10.0f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, 0.25f, 2e-5f}, {0, 0, -1}, 10.0f, 2e-5f},
            // outside the triangle
            {{1, 1, 1}, {0, 0, 0}, {-0.25f, 0.25f, 4}, {0, 0, -1}, 10.0f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.25f, -0.25f, 4}, {0, 0, -1}, 10.0f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.75f, 0.75f, 4}, {0, 0, -1}, 10.0f, -1.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.5f, 0.5f, 4}, {0, 0, -1}, 10.0f, 4.0f},
            {{1, 1, 1}, {0, 0, 0}, {0.0f, 0.5f, 4}, {0, 0, -1}, 10.0f, 4.0f},
            // a scaled basis and an offset origin
            {{2, 4, 1}, {1, 2, 3}, {1.125f, 2.0625f, 7}, {0, 0, -1}, 10.0f, 4.0f},
            {{2, 4, 1}, {1, 2, 3}, {1.0f, 2.0f, 7}, {0.5f, 0.25f, -1}, 10.0f, -1.0f},
            {{2, 4, 1}, {1, 2, 3}, {1.0f, 2.0f, 7}, {0.0625f, 0, -1}, 10.0f, 4.0f},
            {{2, 4, 1}, {1, 2, 3}, {1.0f, 2.0f, 7}, {0.125f, 0, -1}, 10.0f, 4.0f},
            {{2, 4, 1}, {1, 2, 3}, {1.0f, 2.0f, 7}, {0.15625f, 0, -1}, 10.0f, -1.0f},
        };
        int n = 0;
        for (const Case &c : cases)
        {
            ++n;
            installArena();
            // the three rodata doubles: -1e-6, +1e-6 and 1e-5
            at<uint64_t>(kData_Double_2e01d0) = 0xbeb0c6f7a0b5ed8dull;
            at<uint64_t>(kData_Double_2e01d8) = 0x3eb0c6f7a0b5ed8dull;
            at<uint64_t>(kData_Double_2e01e0) = 0x3ee4f8b588e368f0ull;
            at<float>(M + 0x00) = c.diag[0];
            at<float>(M + 0x14) = c.diag[1];
            at<float>(M + 0x28) = c.diag[2];
            for (int i = 0; i < 3; ++i)
            {
                at<float>(M + 0x30 + 4u * i) = c.origin[i];
                at<float>(P + 4u * i) = c.p[i];
                at<float>(D + 4u * i) = c.d[i];
            }
            const float r = Game_RayTriangleDistance_C01789(c.limit, 0u, gptr<void>(M), gptr<float>(P), gptr<float>(D));
            GA2T_CHECK(bitsOf(r) == bitsOf(c.expect));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35RayTriangle);
} // namespace tests
GA2_END_DISC_NS
