// t165: art-free tests of the align rotation C00067. The model computes the listing's VU0 sequences with plain float steps in
// lane order and hands the same quaternion inputs to the real Axl callees.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t165d
    {
        using namespace t57env;
        using ::ga2::gptr;
        using V = std::array<float, 4>;
        constexpr uint32_t kOut = 0x00c80000u, kFrom = 0x00c80100u, kTo = 0x00c80200u, kModel = 0x00c80300u, kQuat = 0x00c80400u,
                           kAxis = 0x00c80500u;

        uint32_t bitsOf(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void putV(uint32_t at, const V &v) { std::memcpy(mem(at), v.data(), 16); }
        V getV(uint32_t at)
        {
            V v;
            std::memcpy(v.data(), mem(at), 16);
            return v;
        }
        float dot3(const V &a, const V &b)
        {
            float s = a[0] * b[0];
            s = s + a[1] * b[1];
            return s + a[2] * b[2];
        }
        V normal(const V &a)
        {
            const float len = std::sqrt(std::fabs(dot3(a, a)));
            const float inv = 0.0f + len != 0.0f ? 1.0f / (0.0f + len) : 3.402823466e+38f;
            return V{a[0] * inv, a[1] * inv, a[2] * inv, 0.0f};
        }
        V cross(const V &a, const V &b)
        {
            return V{a[1] * b[2] - b[1] * a[2], a[2] * b[0] - b[2] * a[0], a[0] * b[1] - b[0] * a[1], 0.0f};
        }
        bool same(uint32_t x, uint32_t y, uint32_t n) { return std::memcmp(mem(x), mem(y), n) == 0; }
    }

    int runW165Align()
    {
        using namespace t165d;
        const int before = ::ga2test::counters().failures;
        const float pi = ::ga2::floatFromBits(0x40490FDBu);
        struct Case
        {
            V from, to;
            float max;
            int kind; // 0 within the limit, 1 clamped about the cross product, 2 the helper axis, 3 the identity
        };
        const Case cases[]{
            {{2.0f, 0.0f, 0.0f, 9.0f}, {5.0f, 0.0f, 0.0f, 9.0f}, 0.5f, 0},
            {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 3.0f, 0.0f, 0.0f}, pi, 0},
            {{1.0f, 2.0f, -3.0f, 1.0f}, {-4.0f, 0.5f, 2.0f, 1.0f}, 3.5f, 0},
            {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, 0.25f, 1},
            {{0.3f, -0.7f, 0.2f, 0.0f}, {-0.1f, 0.4f, 0.9f, 0.0f}, 0.125f, 1},
            {{1.0f, 2.0f, 3.0f, 0.0f}, {-1.0f, -2.0f, -3.0f, 0.0f}, 0.5f, 2},
            {{1.0f, -1.0f, 1.0f, 0.0f}, {-1.0f, 1.0f, -1.0f, 0.0f}, 0.5f, 3},
            {{0.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, 3.0f, 0},
        };
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                Env57 env;
                auto &ctx = env.ctx;
                putV(kFrom, c.from);
                putV(kTo, c.to);
                std::memset(mem(kOut), 0x66, 0x40);
                std::memset(mem(kModel), 0x66, 0x40);
                const uint32_t frame = kStack57 - 0x70u;
                set(ctx, 16u, 0x1111222233334444ull);
                set(ctx, 29u, kStack57);
                ctx.f[20] = 123.5f;

                const V a = normal(c.from), b = normal(c.to);
                float d = dot3(a, b);
                if (1.0f <= d)
                    d = 1.0f;
                else if (d <= -1.0f)
                    d = -1.0f;
                const float angle = Libc_acosf_C05483(d);
                int32_t expected = 0;
                int kind = 0;
                if (angle <= c.max)
                {
                    const V n = cross(a, b);
                    const float s = std::sqrt(std::fabs((angle + 1.0f) + (angle + 1.0f)));
                    putV(kQuat, V{n[0] / s, n[1] / s, n[2] / s, s * 0.5f});
                    Axl_QuatToMatrix(gptr<float>(kModel), gptr<float>(kQuat));
                }
                else
                {
                    expected = 1;
                    kind = 1;
                    V n = cross(a, b);
                    if (std::sqrt(std::fabs(dot3(n, n))) < 1e-4f)
                    {
                        kind = 2;
                        n = cross(a, V{-a[1], -a[2], a[0], 0.0f});
                        if (std::sqrt(std::fabs(dot3(n, n))) < 1e-4f)
                        {
                            kind = 3;
                            expected = 0;
                        }
                    }
                    if (kind == 3)
                        for (uint32_t i = 0; i < 16u; ++i)
                            put32(kModel + i * 4u, (i % 5u) == 0u ? 0x3f800000u : 0u);
                    else
                    {
                        putV(kAxis, normal(n));
                        Axl_QuatIdentity(gptr<float>(kQuat));
                        Axl_AxisAngleToQuat(gptr<float>(kQuat), gptr<float>(kAxis), c.max);
                        Axl_QuatToMatrix(gptr<float>(kModel), gptr<float>(kQuat));
                    }
                }
                GA2T_CHECK(kind == c.kind);

                int32_t got;
                if (guest)
                {
                    set(ctx, 4u, kOut);
                    set(ctx, 5u, kFrom);
                    set(ctx, 6u, kTo);
                    ctx.f[12] = c.max;
                    ctx.pc = kAddr_Common_BuildAlignRotation_C00067;
                    ::ga2::abi::callin<&Common_BuildAlignRotation_C00067, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    got = static_cast<int32_t>(get(ctx, 2u));
                    GA2T_CHECK(ctx.pc == 0x12345678u);
                }
                else
                    got = Common_BuildAlignRotation_C00067(gptr<float>(kOut), gptr<float>(kFrom), gptr<float>(kTo), c.max);
                GA2T_CHECK(got == expected);
                GA2T_CHECK(same(kOut, kModel, 0x40u));
                // both inputs are left normalised
                for (int i = 0; i < 4; ++i)
                {
                    GA2T_CHECK(bitsOf(getV(kFrom)[i]) == bitsOf(a[i]));
                    GA2T_CHECK(bitsOf(getV(kTo)[i]) == bitsOf(b[i]));
                }
                GA2T_CHECK(get(ctx, 29u) == kStack57);
                GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x30u) == 0x1111222233334444ull);
                GA2T_CHECK(get32(frame + 0x60u) == bitsOf(123.5f));
                if (kind == 3)
                {
                    GA2T_CHECK(_mm_cvtss_f32(ctx.vu0_vf[7]) == 1.0f);
                    GA2T_CHECK(ctx.vu0_q < 1e-4f);
                }
            }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW165Align);
}
GA2_END_DISC_NS
