// Tests of the wave t35 natives, part n: random rotation of a model matrix (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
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
        using ::ga2::floatFromBits;
        using ::ga2::gptr;

        constexpr uint32_t kSp = 0x00380000u, In = 0x00330000u, Out = 0x00331000u, Scratch = 0x00340000u;
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        void rotation(const float axis[4], float angle, float m[16])
        {
            for (int i = 0; i < 4; ++i)
                at<float>(Scratch + 0x100u + 4u * i) = axis[i];
            Axl_AxisAngleToQuat(gptr<float>(Scratch), gptr<float>(Scratch + 0x100u), angle);
            for (int i = 0; i < 16; ++i)
                at<float>(Scratch + 0x40u + 4u * i) = (i % 5 == 0) ? 1.0f : 0.0f;
            Axl_QuatToMatrix(gptr<float>(Scratch + 0x40u), gptr<float>(Scratch));
            for (int i = 0; i < 16; ++i)
                m[i] = at<float>(Scratch + 0x40u + 4u * static_cast<uint32_t>(i));
        }

        // out row k = sum over j of w[k][j] * r[j] in the multiply-accumulate order
        void rows(const float w[16], const float r[16], float out[16])
        {
            for (int row = 0; row < 4; ++row)
                for (int lane = 0; lane < 4; ++lane)
                {
                    float acc = w[row * 4 + 0] * r[0 * 4 + lane];
                    acc = acc + w[row * 4 + 1] * r[1 * 4 + lane];
                    acc = acc + w[row * 4 + 2] * r[2 * 4 + lane];
                    acc = acc + w[row * 4 + 3] * r[3 * 4 + lane];
                    out[row * 4 + lane] = acc;
                }
        }
    } // namespace

    int runW35RandomRotateMatrix()
    {
        const int before = counters().failures;
        struct Case { float range, prev; uint32_t randA, randB; };
        const Case cases[] = {{1.0f, 0.25f, 0x20000000u, 0x30000000u}, {2.0f, 0.0f, 0x7ffffff0u, 0x10000000u},
                              {0.5f, -0.5f, 0xe0000000u, 0x40000000u},   // a negative first random (signed)
                              {3.0f, 1.0f, 0x00000000u, 0x80000001u}};
        for (const Case &c : cases)
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
            installArena();
            // the generator state: index word at kData_AxlBss + 0x1da0 (-1 so the next two draws are words 1 and 2)
            at<uint32_t>(kData_AxlBss + 0x1da0u) = 0xffffffffu;
            at<uint32_t>(kData_AxlBss + 0x1da0u + 4u * 1u) = c.randA;
            at<uint32_t>(kData_AxlBss + 0x1da0u + 4u * 2u) = c.randB;
            // an input matrix: a mild rotation plus a translation
            const float in[16] = {1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.8f, 0.6f, 0.0f,  0.0f, -0.6f, 0.8f, 0.0f,  10.0f, 20.0f, 30.0f, 1.0f};
            for (int i = 0; i < 16; ++i)
                at<float>(In + 4u * i) = in[i];
            for (uint32_t i = 0; i < 0x80; ++i)
                at<uint8_t>(Out + i) = 0xee;
            const float result = Game_RandomRotateMatrix_C02239(c.range, c.prev, gptr<void>(Out), gptr<void>(In));
            // expected, from the listing
            const float twoPow31 = floatFromBits(0x4EFFFFFFu);
            const float pi = floatFromBits(0x40490FDAu);
            float w[16];
            std::memcpy(w, in, sizeof w);
            w[12] = 0.0f; w[13] = 0.0f; w[14] = 0.0f; w[15] = 1.0f;
            const float angle1 = (static_cast<float>(static_cast<int32_t>(c.randA)) / twoPow31) * pi;
            float r1[16], w2[16];
            rotation(&w[8], angle1, r1);
            rows(w, r1, w2);
            const float f20 = ((static_cast<float>(static_cast<int32_t>(c.randB)) / twoPow31) * c.range) - c.prev;
            const float f21 = c.prev + f20;
            float r2[16], o[16];
            rotation(&w2[0], f21, r2);
            rows(w2, r2, o);
            for (int row = 0; row < 3; ++row)
            {
                const float sq = (o[row * 4] * o[row * 4] + o[row * 4 + 1] * o[row * 4 + 1]) + o[row * 4 + 2] * o[row * 4 + 2];
                const float inv = 1.0f / std::sqrt(sq);
                for (int lane = 0; lane < 3; ++lane)
                    o[row * 4 + lane] = o[row * 4 + lane] * inv;
                o[row * 4 + 3] = 0.0f; // vf6 is zeroed in every lane first; vmulq writes xyz only
            }
            for (int i = 0; i < 12; ++i)
                GA2T_CHECK(bitsOf(at<float>(Out + 4u * i)) == bitsOf(o[i]));
            for (int i = 12; i < 16; ++i)
                GA2T_CHECK(bitsOf(at<float>(Out + 4u * i)) == bitsOf(in[i]));
            GA2T_CHECK(bitsOf(result) == bitsOf(f21));
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kSp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35RandomRotateMatrix);
#endif
} // namespace tests
GA2_END_DISC_NS
