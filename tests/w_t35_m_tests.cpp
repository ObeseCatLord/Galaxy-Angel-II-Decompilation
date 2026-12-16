// Tests of the wave t35 natives, part m: sway matrix (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cmath>
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::floatFromBits;
        using ::ga2::gptr;

        constexpr uint32_t kSp = 0x00380000u, Obj = 0x00310000u, Tbl = 0x00311000u, RecTab = 0x00312000u;
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        float wrap(float x)
        {
            const float twoPi = floatFromBits(0x40C90FDAu), pi = floatFromBits(0x40490FDAu);
            const float q = x / twoPi;
            float f = (q - std::truncf(q)) * twoPi;
            if (pi < f)
                f = f - twoPi;
            else if (f <= -pi)
                f = f + twoPi;
            return f;
        }

        // the quaternion rotation matrix the natives build for an axis (at a guest address) and an angle
        void rotation(uint32_t axis, float angle, float m[16])
        {
            const uint32_t scratch = 0x00320000u;
            Axl_AxisAngleToQuat(gptr<float>(scratch), gptr<float>(axis), angle);
            for (int i = 0; i < 16; ++i)
                at<float>(scratch + 0x40u + 4u * i) = (i % 5 == 0) ? 1.0f : 0.0f; // the original starts from the identity
            Axl_QuatToMatrix(gptr<float>(scratch + 0x40u), gptr<float>(scratch));
            for (int i = 0; i < 16; ++i)
                m[i] = at<float>(scratch + 0x40u + 4u * static_cast<uint32_t>(i));
        }
    } // namespace

    int runW35SwayMatrix()
    {
        const int before = counters().failures;
        struct Case { float time, amp1, freq1, amp2, freq2; uint32_t scaleWord; float duration; float phase1, phase2; };
        const Case cases[] = {
            {1.0f, 0.5f, 2.0f, 0.25f, 3.0f, 0u, 4.0f, 0.1f, 0.2f},
            {0.5f, 1.0f, 8.0f, 0.75f, 5.0f, 1u, 2.0f, 0.3f, 7.0f},     // scaled by 1 - time / duration
            {2.5f, 0.4f, 1.0f, 0.6f, 1.5f, 0u, 1.0f, 3.0f, -3.0f},
            {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0u, 1.0f, 0.0f, 0.0f},     // identity
        };
        for (const Case &c : cases)
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
            installArena();
            at<uint32_t>(kData_Ptr_4e6598) = Tbl;
            // table entry 3 (16 bytes each), word +4 names the record array; the record is entry 2 (0x38 bytes)
            at<uint32_t>(Tbl + 3u * 16u + 4u) = RecTab;
            const uint32_t rec = RecTab + 2u * 0x38u;
            at<float>(rec + 4) = c.duration;
            at<uint32_t>(rec + 8) = c.scaleWord;
            at<float>(rec + 0x20) = c.phase1;
            at<float>(rec + 0x34) = c.phase2;
            // the two rotation axes (unit vectors, w = 0)
            const float axis1[4] = {0.0f, 1.0f, 0.0f, 0.0f}, axis2[4] = {1.0f, 0.0f, 0.0f, 0.0f};
            for (int i = 0; i < 4; ++i)
            {
                at<float>(Obj + 0x120 + 4u * i) = axis1[i];
                at<float>(Obj + 0x130 + 4u * i) = axis2[i];
            }
            Game_BuildSwayMatrix_C01840(c.time, c.amp1, c.freq1, c.amp2, c.freq2, gptr<void>(Obj), 3, 2);
            // expected: the product of the two rotation matrices, rows as the VU0 multiply-accumulate gives them
            float a1 = c.amp1, a2 = c.amp2;
            if (c.scaleWord != 0u)
            {
                const float f = 1.0f - c.time / c.duration;
                a2 = a2 * f;
                a1 = a1 * f;
            }
            float m1[16], m2[16];
            rotation(Obj + 0x120, a1 * Libc_sinf(wrap((c.freq1 * c.time + c.phase1))), m1);
            rotation(Obj + 0x130, a2 * Libc_sinf(wrap((c.freq2 * c.time + c.phase2))), m2);
            // the check restores the stack pointer; the oracle calls wrote at 0x320000 only
            for (int row = 0; row < 4; ++row)
                for (int lane = 0; lane < 4; ++lane)
                {
                    float acc = m1[row * 4 + 0] * m2[0 * 4 + lane];
                    acc = acc + m1[row * 4 + 1] * m2[1 * 4 + lane];
                    acc = acc + m1[row * 4 + 2] * m2[2 * 4 + lane];
                    acc = acc + m1[row * 4 + 3] * m2[3 * 4 + lane];
                {
                    const float got = at<float>(Obj + 0xd0 + 16u * row + 4u * lane);
                    if (bitsOf(got) != bitsOf(acc))
                        std::fprintf(stderr, "sway case %d r%d l%d got %08x want %08x\n", static_cast<int>(&c - cases), row, lane, bitsOf(got), bitsOf(acc));
                    GA2T_CHECK(bitsOf(got) == bitsOf(acc));
                }
                }
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kSp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35SwayMatrix);
} // namespace tests
GA2_END_DISC_NS
