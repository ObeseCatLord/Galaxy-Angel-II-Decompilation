// t165: art-free tests of the target tracking updates (C06891 / C02148) and the quaternion slerp C04807. The models follow
// the listing with plain float steps; the already native callees (quaternion, matrix, vector, swing step) work on the model's
// own copies.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_d.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t165e
    {
        using namespace t57env;
        using ::ga2::gptr;
        using V = std::array<float, 4>;
        constexpr uint32_t kSelf = 0x00c90000u, kModel = 0x00c92000u, kTargetAt = 0x00c94000u, kQuat = 0x00c94100u,
                           kAxis = 0x00c94200u, kMat = 0x00c94300u, kSize = 0x1000u;

        void putF(uint32_t a, float f) { std::memcpy(mem(a), &f, 4); }
        float getF(uint32_t a)
        {
            float f;
            std::memcpy(&f, mem(a), 4);
            return f;
        }
        void putV(uint32_t a, const V &v) { std::memcpy(mem(a), v.data(), 16); }
        V getV(uint32_t a)
        {
            V v;
            std::memcpy(v.data(), mem(a), 16);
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
            const float len = 0.0f + std::sqrt(std::fabs(dot3(a, a)));
            const float inv = len != 0.0f ? 1.0f / len : 3.402823466e+38f;
            return V{a[0] * inv, a[1] * inv, a[2] * inv, 0.0f};
        }
        V cross(const V &a, const V &b)
        {
            return V{a[1] * b[2] - b[1] * a[2], a[2] * b[0] - b[2] * a[0], a[0] * b[1] - b[0] * a[1], 0.0f};
        }
        V rowTimes(const V &v, uint32_t matrix)
        {
            V out;
            for (int i = 0; i < 4; ++i)
            {
                float a = getF(matrix + i * 4u) * v[0];
                a = a + getF(matrix + 0x10u + i * 4u) * v[1];
                a = a + getF(matrix + 0x20u + i * 4u) * v[2];
                out[i] = a + getF(matrix + 0x30u + i * 4u) * v[3];
            }
            return out;
        }
        void identity(uint32_t a)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                putF(a + i * 4u, (i % 5u) == 0u ? 1.0f : 0.0f);
        }
        float length(const V &n) { return std::sqrt(std::fabs(dot3(n, n))); }
        float limit(uint32_t state, float angle, float dt, float step)
        {
            const float scaled = angle * dt;
            if (scaled < (step + step) / 3.0f)
            {
                putF(state, getF(state - 4u));
                return scaled;
            }
            if (scaled < step)
            {
                put32(state, 0u);
                return scaled;
            }
            putF(state, -getF(state - 4u));
            return step;
        }
        V axisOf(const V &c, const V &d)
        {
            V n = cross(c, d);
            if (length(n) < 1e-4f)
                n = cross(c, V{-c[1], -c[2], c[0], 0.0f});
            return n;
        }
        void finish(uint32_t dirOffset, uint32_t matOffset, const V &copy, bool aim, uint32_t targetOffset, float dt)
        {
            putV(kModel + dirOffset, rowTimes(copy, kMat));
            for (uint32_t r = 0; r < 4u; ++r)
            {
                const V row = getV(kModel + matOffset + r * 0x10u);
                putV(kModel + matOffset + r * 0x10u, rowTimes(row, kMat));
            }
            if (aim)
            {
                const float z = getF(kMat + 0x28u);
                float value = 0.0f;
                if (1e-4f < std::fabs(z))
                {
                    const float a = Libc_atanf(getF(kMat + 0x20u) / z);
                    if (1e-4f < std::fabs(a))
                        value = a * 100.0f * (getF(kModel + matOffset + 0x14u) < 0.0f ? -1.0f : 1.0f);
                }
                putF(kModel + targetOffset, value);
            }
            Game_StepSwingRotation(gptr<void>(kModel), dt);
        }

        struct Scene
        {
            uint32_t kind, mode, flag338;
            V toward, dir;
            float rate, dt, flipY;
            uint32_t snap, f3ac, f3b4;
            float way;
        };
        const Scene kScenes[]{
            {1u, 0u, 0u, {1.0f, 0.1f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, 3.0f, 0.5f, 1.0f, 0u, 1u, 0u, 0.0f},
            {1u, 1u, 0u, {0.0f, 1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, 0.25f, 0.5f, -1.0f, 0u, 1u, 1u, -1.0f},
            {1u, 2u, 1u, {0.0f, 1.0f, 2.0f, 0.0f}, {1.0f, 0.0f, 1.0f, 0.0f}, 2.0f, 1.0f, 1.0f, 1u, 1u, 1u, 1.0f},
            {2u, 2u, 1u, {-3.0f, 1.0f, 2.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, 0.001f, 0.001f, -1.0f, 0u, 1u, 1u, -1.0f},
            {4u, 2u, 1u, {0.5f, 0.0f, -2.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, 1.0f, 0.25f, 1.0f, 0u, 0u, 1u, 1.0f},
            {4u, 2u, 0u, {-1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, 1.0f, 0.5f, 1.0f, 0u, 1u, 0u, 0.0f},
            {53u, 3u, 0u, {0.3f, -0.4f, 0.9f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, 8.0f, 0.5f, -1.0f, 1u, 1u, 1u, 1.0f},
            {53u, 5u, 0u, {1.0f, 1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, 1.0f, 0.5f, 1.0f, 0u, 1u, 1u, 1.0f},
            {100u, 0xffffffffu, 1u, {0.0f, -1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, 0.75f, 0.5f, 1.0f, 0u, 1u, 0u, 1.0f},
            {1u, 7u, 1u, {1.0f, 0.0f, 0.02f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, 0.001f, 0.01f, -1.0f, 0u, 1u, 1u, -1.0f},
        };
    }

    int runW165Track()
    {
        using namespace t165e;
        const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPos = 0x180u, kDir = 0x190u, kMatrix = 0x710u, kRate = 0x238u, kState = 0x20cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPos = 0x190u, kDir = 0x1a0u, kMatrix = 0x870u, kRate = 0x280u, kState = 0x254u;
#else
        constexpr uint32_t kPos = 0x190u, kDir = 0x1a0u, kMatrix = 0x780u, kRate = 0x274u, kState = 0x248u;
#endif
        for (const Scene &s : kScenes)
        {
            Env57 env;
            auto &ctx = env.ctx;
            const float coefs[4] = {2.7557319e-06f, -1.9841270e-04f, 8.3333333e-03f, -1.6666667e-01f};
            std::memcpy(mem(kData_AxlSinCoefs), coefs, 16);
            std::memset(mem(kSelf), 0, kSize);
            const V position{10.0f, -2.0f, 3.0f, 1.0f};
            putV(kSelf + kPos, position);
            putV(kSelf + kDir, s.dir);
            putV(kTargetAt, V{position[0] + s.toward[0], position[1] + s.toward[1], position[2] + s.toward[2], 1.0f});
            identity(kSelf + kMatrix);
            putF(kSelf + kMatrix + 0x14u, s.flipY);
            put32(kSelf + 0x168u, s.kind);
            put32(kSelf + 0x16cu, s.kind == 53u ? 1u : (s.kind == 2u ? 0x33u : s.kind));
            put32(kSelf + 0x338u, s.flag338);
            put32(kSelf + 0x970u, s.mode);
            for (uint32_t at : {0x204u, 0x208u, 0x210u, 0x218u, 0x228u, 0x22cu})
                putF(kSelf + at, static_cast<float>(at) * 0.01f);
            putF(kSelf + kRate, s.rate);
            putF(kSelf + 0x1a8u, 1.0f);
            putF(kSelf + 0x1b8u, 1.0f);
            putF(kSelf + kRate + 4u, 0.125f * s.rate);
            putF(kSelf + kState - 4u, 0.375f);
            putF(kSelf + kState, 9.0f);
#if GA2_DISC_IS(EIGOU_1)
            put32(kSelf + 0x3a0u, s.snap);
            put32(kSelf + 0x3acu, s.f3ac);
            put32(kSelf + 0x3b4u, s.f3b4);
            putF(kSelf + 0x3b8u, s.way);
#elif !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            put32(kSelf + 0x380u, s.snap);
#endif
            std::memcpy(mem(kModel), mem(kSelf), kSize);
            identity(kMat);
            Axl_QuatIdentity(gptr<float>(kQuat));

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            Game_UpdateFloats244From16C(gptr<void>(kModel));
#else
            const uint32_t range = static_cast<uint32_t>(Game_RangeBaseOfWord168(gptr<void>(kModel)));
            auto take = [](uint32_t to, float v) { putF(kModel + to, v); };
            if (range != 1u)
            {
                take(0x208u, getF(kModel + 0x204u));
                take(0x214u, getF(kModel + 0x210u));
                take(0x21cu, getF(kModel + 0x218u));
            }
            else if (s.mode == 0u)
            {
                take(0x214u, getF(kModel + 0x210u));
                take(0x21cu, getF(kModel + 0x218u));
            }
            else if (s.mode >= 1u && s.mode <= 3u)
            {
                const bool special = s.mode == 2u && s.flag338 != 0u;
                const float a = getF(kModel + 0x228u), b = getF(kModel + 0x22cu);
                if (special && s.kind == 2u)
                {
                    take(0x214u, a / 10.0f);
                    take(0x21cu, b / 10.0f);
                }
                else
                {
                    if (special && s.kind == 4u)
                        take(0x208u, getF(kModel + 0x208u) * 10.0f);
                    take(0x214u, a);
                    take(0x21cu, b);
                }
            }
#endif
            float step = getF(kModel + kRate) * getF(kModel + (kRate == 0x238u ? 0x1a8u : 0x1b8u));
            step = (step + getF(kModel + kRate + 4u)) * s.dt;
#if GA2_DISC_IS(EIGOU_1)
            if (s.f3ac == 0u)
                step = 0.0f;
#endif
            const V target = getV(kTargetAt), pos = getV(kModel + kPos);
            const V d = normal(V{target[0] - pos[0], target[1] - pos[1], target[2] - pos[2], 0.0f});
            const V c = normal(getV(kModel + kDir));
            float dot = dot3(d, c);
            dot = 1.0f <= dot ? 1.0f : (dot <= -1.0f ? -1.0f : dot);
            const float angle = Libc_acosf_C05483(dot);
            float turn = limit(kModel + kState, angle, s.dt, step);
            V copy = c;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            if (angle <= turn)
            {
                const V n = cross(c, d);
                const float q = std::sqrt(std::fabs((angle + 1.0f) + (angle + 1.0f)));
                putV(kQuat, V{n[0] / q, n[1] / q, n[2] / q, q * 0.5f});
            }
            else
            {
                putV(kAxis, normal(axisOf(c, d)));
                Axl_AxisAngleToQuat(gptr<float>(kQuat), gptr<float>(kAxis), turn);
            }
            Axl_QuatToMatrix(gptr<float>(kMat), gptr<float>(kQuat));
            const int32_t cls = Game_RangeBaseOfWord168(gptr<void>(kModel));
            finish(kDir, kMatrix, copy, cls == 1 || cls == 0x33, 0x1c0u, s.dt);
#else
            if (angle <= turn || s.snap == 1u)
                turn = angle;
            V n = axisOf(c, d);
#if GA2_DISC_IS(EIGOU_1)
            if (s.f3b4 != 0u && n[1] != 0.0f && turn != 0.0f)
            {
                const float sign = 0.0f <= n[1] ? 1.0f : -1.0f;
                const float way = getF(kModel + 0x3b8u) * sign;
                n = V{0.0f, sign, 0.0f, 0.0f};
                if (way < 0.0f && turn < 0.01f)
                    turn = 0.0f;
                else
                    putF(kModel + 0x3b8u, turn * sign);
            }
#endif
            putV(kAxis, normal(n));
            Axl_AxisAngleToQuat(gptr<float>(kQuat), gptr<float>(kAxis), turn);
            Axl_QuatToMatrix(gptr<float>(kMat), gptr<float>(kQuat));
            finish(kDir, kMatrix, copy, Game_IsWord16COneOrConst(gptr<void>(kModel)) != 0u, 0x1d0u, s.dt);
#endif

            set(ctx, 29u, kStack57);
            set(ctx, 16u, 0x1111222233334444ull);
            ctx.f[20] = 7.5f;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Game_TrackTargetDirection_C06891(gptr<void>(kSelf), gptr<float>(kTargetAt), s.dt);
            const uint32_t frame = kStack57 - 0xe0u;
#else
            Game_TrackTargetDirection_C02148(gptr<void>(kSelf), gptr<float>(kTargetAt), s.dt);
            const uint32_t frame = kStack57 - 0xf0u;
#endif
            GA2T_CHECK(get(ctx, 29u) == kStack57);
            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x90u) == 0x1111222233334444ull);
            GA2T_CHECK(getF(frame + 0xd0u) == 7.5f);
            for (uint32_t offset = 0; offset < kSize; offset += 4u)
                if (get32(kSelf + offset) != get32(kModel + offset))
                {
                    std::printf("w165 track scene %d offset 0x%x: 0x%08x model 0x%08x\n",
                                static_cast<int>(&s - kScenes), offset, get32(kSelf + offset), get32(kModel + offset));
                    GA2T_CHECK(false);
                }
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW165Track);

    namespace t165e
    {
        float modelSine(float t, const float *c)
        {
            const float pi = ::ga2::floatFromBits(0x40490fdau), half = ::ga2::floatFromBits(0x3fc90fdau),
                        two = ::ga2::floatFromBits(0x40c90fdau), far = ::ga2::floatFromBits(0x4096cbe3u);
            const bool above = half < t, below = t < -half;
            if (above || below)
            {
                t = t - static_cast<float>(static_cast<int32_t>(t / two)) * two;
                if (above)
                {
                    if (far < t)
                        t = t - two;
                    if (half < t)
                        t = pi - t;
                }
                else
                {
                    if (t < -far)
                        t = t + two;
                    if (t < -half)
                        t = -pi - t;
                }
            }
            const float t2 = t * t;
            float v[4];
            for (int i = 0; i < 4; ++i)
                v[i] = c[i] * t * t2;
            for (int i = 0; i < 3; ++i)
                v[i] = v[i] * t2;
            float r = t + v[3];
            v[0] = v[0] * t2;
            v[1] = v[1] * t2;
            r = r + v[2];
            v[0] = v[0] * t2;
            r = r + v[1];
            return r + v[0];
        }
    }

    int runW165Slerp()
    {
        using namespace t165e;
        const int before = ::ga2test::counters().failures;
        const float coefs[4] = {2.7557319e-06f, -1.9841270e-04f, 8.3333333e-03f, -1.6666667e-01f};
        const V quats[][2]{
            {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.7071068f, 0.0f, 0.7071068f}},
            {{0.5f, 0.5f, 0.5f, 0.5f}, {-0.1f, -0.9f, 0.3f, -0.2f}},
            {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}, // dot 1: linear
            {{0.0f, 0.0f, 0.0f, 2.0f}, {0.0f, 1.0f, 0.0f, 3.0f}}, // dot above 1: linear
            {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}}, // dot 0
        };
        for (const bool guest : {false, true})
            for (const auto &pair : quats)
                for (const float t : {0.0f, 0.25f, 0.5f, 1.0f, -7.5f, 9.0f, 23.0f})
                {
                    Env57 env;
                    auto &ctx = env.ctx;
                    std::memcpy(mem(kData_AxlSinCoefs), coefs, 16);
                    putV(kSelf, pair[0]);
                    putV(kSelf + 0x10u, pair[1]);
                    const uint32_t a = kSelf, b = kSelf + 0x10u, out = kSelf + 0x20u, work = kModel, model = kModel + 0x10u;
                    Vu0_MulVector(gptr<float>(work), gptr<float>(a), gptr<float>(b));
                    const V m = getV(work);
                    float dot = m[0] + m[1];
                    dot = dot + m[2];
                    dot = dot + m[3];
                    if (dot < 0.0f)
                    {
                        dot = -dot;
                        Vu0_ScaleVector(gptr<float>(work), gptr<float>(b), -1.0f);
                    }
                    else
                        Vu0_CopyVector(gptr<float>(work), gptr<float>(b));
                    float w0 = 1.0f - t, w1 = t;
                    if (-1.0f <= dot && dot < 1.0f)
                    {
                        const float angle = Libc_acosf_C05483(dot);
                        const float s = modelSine(angle, coefs);
                        if (std::fabs(s) > 0.0f)
                        {
                            w0 = modelSine((1.0f - t) * angle, coefs) / s;
                            w1 = modelSine(t * angle, coefs) / s;
                        }
                    }
                    Vu0_ScaleVector(gptr<float>(model), gptr<float>(a), w0);
                    Vu0_ScaleVector(gptr<float>(work), gptr<float>(work), w1);
                    Vu0_AddVector(gptr<float>(model), gptr<float>(model), gptr<float>(work));
                    V e = getV(model);
                    float sum = e[0] * e[0] + e[1] * e[1];
                    sum = sum + e[2] * e[2];
                    sum = sum + e[3] * e[3];
                    const float inv = 1.0f / std::sqrt(std::fabs(sum));
                    for (float &lane : e)
                        lane = lane * inv;

                    set(ctx, 29u, kStack57);
                    set(ctx, 18u, 0x1111222233334444ull);
                    ctx.f[22] = 6.5f;
                    if (guest)
                    {
                        set(ctx, 4u, out);
                        set(ctx, 5u, a);
                        set(ctx, 6u, b);
                        ctx.f[12] = t;
                        ctx.pc = kAddr_Axl_QuatSlerp_C04807;
                        ::ga2::abi::callin<&Axl_QuatSlerp_C04807, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        GA2T_CHECK(ctx.pc == 0x12345678u);
                    }
                    else
                        Axl_QuatSlerp_C04807(gptr<float>(out), gptr<float>(a), gptr<float>(b), t);
                    const V got = getV(out);
                    GA2T_CHECK(std::memcmp(got.data(), e.data(), 16) == 0);
                    GA2T_CHECK(get(ctx, 29u) == kStack57);
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack57 - 0x70u + 0x30u) == 0x1111222233334444ull);
                    GA2T_CHECK(getF(kStack57 - 0x70u + 0x60u) == 6.5f);
                    GA2T_CHECK(_mm_cvtss_f32(ctx.vu0_vf[5]) == std::sqrt(std::fabs(sum)));
                }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW165Slerp);
}
GA2_END_DISC_NS
