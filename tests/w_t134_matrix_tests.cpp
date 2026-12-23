// t134: art-free tests of C00751/C00752 (rotation angles out of a 4x4 matrix). The model follows the listing with plain host
// single-precision arithmetic (no fusing: -ffp-contract=off) and the same native callees (atan2 wrapper, sceVu0RotMatrixX/Y/Z)
// on guest memory; the row products are written out as ((x*r0 + y*r1) + z*r2) + w*r3, the vmulax/vmadday/vmaddaz/vmaddw order.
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
        using Mat = std::array<float, 16>;
        constexpr uint32_t kM = 0x00900000u, kOut = 0x00900100u, kWork = 0x00900200u;

        Mat identity()
        {
            Mat m{};
            for (int i = 0; i < 4; ++i)
                m[5 * i] = 1.0f;
            return m;
        }
        void putMat(uint32_t at, const Mat &m) { std::memcpy(mem(at), m.data(), 64); }
        Mat getMat(uint32_t at)
        {
            Mat m;
            std::memcpy(m.data(), mem(at), 64);
            return m;
        }
        // result rows = rows of `a` times matrix `b` (row k: a[k].x*b0 + a[k].y*b1 + a[k].z*b2 + a[k].w*b3)
        std::array<float, 4> rowTimes(const float *v, const Mat &b, int)
        {
            std::array<float, 4> r{};
            for (int j = 0; j < 4; ++j)
            {
                float acc = v[0] * b[j];
                acc = acc + v[1] * b[4 + j];
                acc = acc + v[2] * b[8 + j];
                acc = acc + v[3] * b[12 + j];
                r[j] = acc;
            }
            return r;
        }
        Mat mulMat(const Mat &a, const Mat &b)
        {
            Mat r;
            for (int k = 0; k < 4; ++k)
            {
                const auto row = rowTimes(&a[4 * k], b, 0);
                for (int j = 0; j < 4; ++j)
                    r[4 * k + j] = row[j];
            }
            return r;
        }
        float atan2n(float y, float x) { return Libc_Atan2fWrapper_C05484(y, x); }
        float sqrtS(float v) { return sqrtf(fabsf(v)); }
        enum Axis { AxisX, AxisY, AxisZ };
        Mat rotation(Axis axis, float angle)
        {
            putMat(kWork, identity());
            switch (axis)
            {
            case AxisX: sceVu0RotMatrixX(gptr<float>(kWork), gptr<float>(kWork), angle); break;
            case AxisY: sceVu0RotMatrixY(gptr<float>(kWork), gptr<float>(kWork), angle); break;
            default: sceVu0RotMatrixZ(gptr<float>(kWork), gptr<float>(kWork), angle); break;
            }
            return getMat(kWork);
        }

        // C00751: out = {x, y, z}
        std::array<float, 3> modelYZ(const Mat &m)
        {
            std::array<float, 3> out{};
            out[2] = -atan2n(m[4], m[0]);
            const float f13 = m[0] * m[0] + m[4] * m[4];
            out[1] = atan2n(m[8], sqrtS(f13));
            Mat s1 = identity();
            s1 = mulMat(rotation(AxisY, out[1]), s1);
            s1 = mulMat(rotation(AxisZ, out[2]), s1);
            const float v[4] = {m[1], m[5], m[9], m[13]};
            const auto r = rowTimes(v, s1, 0);
            out[0] = -atan2n(r[2], r[1]);
            return out;
        }
        // C00752
        std::array<float, 3> modelXZ(const Mat &m)
        {
            std::array<float, 3> out{};
            out[2] = atan2n(m[1], m[5]);
            const float f13 = m[5] * m[5] + m[1] * m[1];
            out[0] = -atan2n(m[9], sqrtS(f13));
            Mat s1 = identity();
            s1 = mulMat(rotation(AxisX, out[0]), s1);
            s1 = mulMat(rotation(AxisZ, out[2]), s1);
            const float v[4] = {m[0], m[4], m[8], m[12]};
            const auto r = rowTimes(v, s1, 0);
            out[1] = atan2n(r[2], r[0]);
            return out;
        }
    }

    int runW134MatrixAngles()
    {
        const int before = counters().failures;
        std::fprintf(stderr, "[t134] %s runW134MatrixAngles\n", GA2_DISC_NAME);
        std::vector<Mat> inputs;
        {
            Mat a = identity();
            inputs.push_back(a);
            inputs.push_back(Mat{});
            Mat b = {0.5f, 0.25f, -0.75f, 0.0f, -0.3f, 0.9f, 0.1f, 0.0f, 0.6f, -0.2f, 0.8f, 0.0f, 3.0f, -4.0f, 5.0f, 1.0f};
            inputs.push_back(b);
            Mat c = {-0.9f, 0.4f, 0.2f, 0.0f, 0.1f, -0.7f, 0.65f, 0.0f, 0.35f, 0.55f, -0.6f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
            inputs.push_back(c);
            Mat d = {0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.5f, 2.5f, -3.5f, 1.0f};
            inputs.push_back(d);
            Mat e = {1e-3f, -2e-3f, 3e-3f, 4e-3f, 5e3f, -6e3f, 7e3f, 8e3f, -9.0f, 10.0f, -11.0f, 12.0f, 13.0f, -14.0f, 15.0f, -16.0f};
            inputs.push_back(e);
            Env env; // the rotations are built in guest memory
            env.prepare();
            inputs.push_back(mulMat(rotation(AxisX, 0.7f), rotation(AxisY, -1.2f)));
        }
        for (int which = 0; which < 2; ++which)
            for (bool guest : {true, false})
                for (const Mat &input : inputs)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    putMat(kM, input);
                    const std::array<float, 3> expect = which == 0 ? modelYZ(input) : modelXZ(input);
                    put32(kOut, 0xA5A5A5A5u);
                    put32(kOut + 4u, 0xA5A5A5A5u);
                    put32(kOut + 8u, 0xA5A5A5A5u);
                    put32(kOut + 12u, 0xA5A5A5A5u);
                    if (which == 0)
                        invoke<&Common_MatrixToAnglesYZ_C00751>(env, guest, kAddr_Common_MatrixToAnglesYZ_C00751, gptr<float>(kM), gptr<float>(kOut));
                    else
                        invoke<&Common_MatrixToAnglesXZ_C00752>(env, guest, kAddr_Common_MatrixToAnglesXZ_C00752, gptr<float>(kM), gptr<float>(kOut));
                    GA2T_CHECK(std::memcmp(mem(kM), input.data(), 64) == 0); // the matrix is only read
                    for (unsigned i = 0; i < 3; ++i)
                        GA2T_CHECK(get32(kOut + 4u * i) == floatBitsOf(expect[i]));
                    GA2T_CHECK(get32(kOut + 12u) == 0xA5A5A5A5u);
                    GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
                    constexpr uint32_t base = kStack - 0x100u;
                    GA2T_CHECK(get64(base + 0xD0u) == pattern(16) && get64(base + 0xD8u) == pattern(17));
                    GA2T_CHECK(get64(base + 0xE0u) == pattern(18) && get64(base + 0xE8u) == pattern(19));
                    GA2T_CHECK(get64(base + 0xF0u) == kReturn);
                    // the last row product stays in vf9 (the transformed vector) and vf8 holds the vector put at +0
                    const float *vec = nullptr;
                    float v[4];
                    if (which == 0)
                    {
                        v[0] = input[1]; v[1] = input[5]; v[2] = input[9]; v[3] = input[13];
                    }
                    else
                    {
                        v[0] = input[0]; v[1] = input[4]; v[2] = input[8]; v[3] = input[12];
                    }
                    vec = v;
                    float f8[4];
                    std::memcpy(f8, &env.ctx.vu0_vf[8], 16);
                    for (int i = 0; i < 4; ++i)
                        GA2T_CHECK(floatBitsOf(f8[i]) == floatBitsOf(vec[i]));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW134MatrixAngles);
}
GA2_END_DISC_NS
