// t134: art-free test of C00764 (angle between two vectors). The model follows the listing with plain host single-precision
// arithmetic in the listing's order (the vmul.xyz / vaddy.x / vaddz.x length, vsqrt, 1/length as vdiv, vmulq.xyz) and the same native
// callees (sceVu0InnerProduct, the atan2 wrapper) on guest memory.
#include "ga2gen.h"

#include <cstdio>

#include "w_t115_support.h"

#include <array>
#include <cmath>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        using Vec4 = std::array<float, 4>;
        constexpr uint32_t kA = 0x00900000u, kB = 0x00900040u, kWork = 0x00900100u;

        Vec4 normalised(const Vec4 &v)
        {
            float x = v[0] * v[0];
            const float y = v[1] * v[1], z = v[2] * v[2];
            x = x + y;
            x = x + z;
            const float len = sqrtf(fabsf(x));
            const float inv = len != 0.0f ? 1.0f / len : copysignf(3.402823466e+38f, 1.0f);
            return {v[0] * inv, v[1] * inv, v[2] * inv, 0.0f};
        }
        float expectedAngle(const Vec4 &a, const Vec4 &b)
        {
            const Vec4 na = normalised(a), nb = normalised(b);
            std::memcpy(mem(kWork), na.data(), 16);
            std::memcpy(mem(kWork + 16u), nb.data(), 16);
            const float c = sceVu0InnerProduct(gptr<float>(kWork), gptr<float>(kWork + 16u));
            const float f12 = sqrtf(fabsf(1.0f - c * c));
            return Libc_Atan2fWrapper_C05484(f12, c);
        }
    }

    int runW134AngleBetweenVectors()
    {
        const int before = counters().failures;
        std::fprintf(stderr, "[t134] %s runW134AngleBetweenVectors\n", GA2_DISC_NAME);
        const std::vector<std::pair<Vec4, Vec4>> cases = {
            {{1, 0, 0, 5}, {0, 1, 0, -7}},   {{1, 2, 3, 9}, {-3, 2, 1, 0}},     {{0.5f, 0.25f, 0.125f, 1}, {0.5f, 0.25f, 0.125f, 2}},
            {{1, 0, 0, 0}, {-1, 0, 0, 0}},   {{0, 0, 0, 1}, {1, 2, 3, 4}},       {{1e10f, 1e-10f, 3, 1}, {2, -4e9f, 1, 1}},
            {{-2, -3, -5, 1}, {7, 11, 13, 1}}, {{0, 0, 0, 0}, {0, 0, 0, 0}},     {{3, 4, 0, 0}, {4, 3, 0, 0}},
        };
        for (bool guest : {true, false})
            for (const auto &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                std::memcpy(mem(kA), c.first.data(), 16);
                std::memcpy(mem(kB), c.second.data(), 16);
                std::memset(mem(kA + 16u), 0x5A, 16);
                const float expect = expectedAngle(c.first, c.second);
                const std::vector<uint8_t> inputs(mem(kA), mem(kA) + 0x60u);
                float got;
                if (guest)
                {
                    // the result is the f0 the last call leaves; invoke() reads v0, so call the thunk directly
                    env.ctx.pc = kAddr_Common_AngleBetweenVectors_C00764;
                    ::t36test::set(env.ctx, 4u, kA);
                    ::t36test::set(env.ctx, 5u, kB);
                    ::ga2::abi::callin<&Common_AngleBetweenVectors_C00764, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                    got = env.ctx.f[0];
                }
                else
                {
                    env.ctx.pc = 0x00400100u;
                    got = Common_AngleBetweenVectors_C00764(gptr<void>(kA), gptr<void>(kB));
                }
                GA2T_CHECK(floatBitsOf(got) == floatBitsOf(expect));
                GA2T_CHECK(std::memcmp(mem(kA), inputs.data(), 0x60u) == 0); // the inputs are only read
                GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
                GA2T_CHECK(get64(kStack - 0x30u + 0x20u) == kReturn);
                // the normalised copies stay in the frame (+0 and +0x10) with w = 0
                const Vec4 na = normalised(c.first), nb = normalised(c.second);
                GA2T_CHECK(std::memcmp(mem(kStack - 0x30u), na.data(), 16) == 0);
                GA2T_CHECK(std::memcmp(mem(kStack - 0x20u), nb.data(), 16) == 0);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW134AngleBetweenVectors);
}
GA2_END_DISC_NS
