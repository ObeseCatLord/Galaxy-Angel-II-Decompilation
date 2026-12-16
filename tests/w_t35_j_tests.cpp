// Tests of the wave t35 natives, part j: two-unit framing camera (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n6_b.h"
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
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffLink = 0x360u, kOffKind = 0x354u;
#else
        constexpr uint32_t kOffLink = 0x340u, kOffKind = 0x334u;
#endif
        constexpr uint32_t S = 0x00210000u, U = 0x00211000u, L = 0x00212000u, Cam = 0x00213000u, Inner = 0x00214000u,
                           Fov = 0x00215000u;

        void wf(uint32_t a, float v) { at<float>(a) = v; }
        float rf(uint32_t a) { return at<float>(a); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        void setup(uint32_t kind, bool withUnit, bool withLink, float fov, const float (&a)[4], const float (&b)[4])
        {
            installContext();
            installArena();
            at<uint32_t>(kData_Word_2e9ad8) = withUnit ? U : 0u;
            at<uint32_t>(U + kOffKind) = kind;
            at<uint32_t>(U + kOffLink) = withLink ? L : 0u;
            for (int i = 0; i < 4; ++i)
            {
                wf(U + 0x190 + 4u * i, a[i]);
                wf(L + 0x190 + 4u * i, b[i]);
            }
            at<uint32_t>(kData_ObjPtr_2b6640) = Cam;
            at<uint32_t>(Cam + 0xc) = Inner;
            at<uint32_t>(Inner + 0xc) = Fov;
            wf(Fov + 0xa0, fov);
            at<uint32_t>(S + 0x190) = 0u;
        }
    } // namespace

    int runW35FrameTwoUnits()
    {
        const int before = counters().failures;
        const float a[4] = {1000.0f, 200.0f, 300.0f, 1.0f};
        const float b[4] = {3000.0f, 800.0f, 700.0f, 1.0f};
        // the failure forms only store -1 at +0x190
        setup(2, false, true, 1.0f, a, b);
        Game_FrameTwoUnits_C02725(gptr<void>(S));
        GA2T_CHECK(at<uint32_t>(S + 0x190) == 0xffffffffu && rf(S + 0x1c0) == 0.0f);
        setup(1, true, true, 1.0f, a, b);
        Game_FrameTwoUnits_C02725(gptr<void>(S));
        GA2T_CHECK(at<uint32_t>(S + 0x190) == 0xffffffffu && rf(S + 0x1c0) == 0.0f);
        setup(4, true, true, 1.0f, a, b);
        Game_FrameTwoUnits_C02725(gptr<void>(S));
        GA2T_CHECK(at<uint32_t>(S + 0x190) == 0xffffffffu);
        setup(3, true, false, 1.0f, a, b);
        Game_FrameTwoUnits_C02725(gptr<void>(S));
        GA2T_CHECK(at<uint32_t>(S + 0x190) == 0xffffffffu);
        // the frame: kinds 2 and 3, two fields of view (the horizontal or the vertical reach decides)
        struct Case { uint32_t kind; float fov; float ay, by; };
        for (const Case &c : {Case{2, 1.0f, 200.0f, 800.0f}, Case{3, 0.5f, 200.0f, 800.0f}, Case{2, 1.0f, 0.0f, 6000.0f},
                              Case{3, 2.0f, 5000.0f, 0.0f}})
        {
            float va[4] = {1000.0f, c.ay, 300.0f, 1.0f};
            float vb[4] = {3000.0f, c.by, 700.0f, 1.0f};
            setup(c.kind, true, true, c.fov, va, vb);
            Game_FrameTwoUnits_C02725(gptr<void>(S));
            GA2T_CHECK(static_cast<int32_t>(at<uint32_t>(S + 0x190)) != -1);
            // expected values: formulas of the listing with the library natives as the oracles
            const float half = 0.5f;
            const float f23 = c.fov * half;
            float f0 = Libc_atanf(Libc_tanf(f23) * ::ga2::floatFromBits(0x3FAAAAAAu));
            f0 = f0 + f0;
            float mid[4], diff[4];
            for (int i = 0; i < 4; ++i)
            {
                mid[i] = (va[i] + vb[i]) * half;
                diff[i] = vb[i] - va[i];
            }
            const float perp[4] = {-diff[2], 0.0f, diff[0], 0.0f};
            const float sq = (perp[0] * perp[0] + perp[1] * perp[1]) + perp[2] * perp[2];
            const float length = std::sqrt(sq);
            float f21 = (length * half) / Libc_tanf(f0 * half);
            float f20 = (std::fabs(vb[1] - va[1]) * half) / Libc_tanf(f23);
            if (!(f20 < f21))
                f21 = f20;
            f21 = f21 * ::ga2::floatFromBits(0x3F999999u);
            const float inv = 1.0f / length;
            float eye[4];
            for (int i = 0; i < 4; ++i)
                eye[i] = mid[i] + (perp[i] * inv) * f21;
            for (int i = 0; i < 4; ++i)
            {
                GA2T_CHECK(bitsOf(rf(S + 0x1c0 + 4u * i)) == bitsOf(mid[i]));
                GA2T_CHECK(bitsOf(rf(S + 0x4u * i)) == bitsOf(eye[i]));
            }
            GA2T_CHECK(rf(S + 0x1b0) == 0.0f && rf(S + 0x1b4) == 1.0f && rf(S + 0x1b8) == 0.0f && rf(S + 0x1bc) == 1.0f);
            GA2T_CHECK(::ga2::vu0::q() == inv);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35FrameTwoUnits);
#endif
} // namespace tests
GA2_END_DISC_NS
