// t137 art-free test (compiled once per disc): C01978, the per-frame update of an object that circles a target object. The two target
// callees (C02176, C02177) read the target's child vtable entry +0x78 (a jalr served by the stub of w_t111_stub.h); the quaternion,
// matrix, modff, sinf and cosf callees run for real. The expected memory is built in the test with plain single precision arithmetic
// in the order the listing issues it (family A: angle wrapped first, offset placed, basis from the old direction, angle advanced
// last; families B and C: angle advanced and wrapped first, basis from the new position, countdown last).
#include "ga2gen.h"

#include "ga2/bits.h"

#include "w_t111_stub.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00a40000u, kTarget = 0x00a50000u, kChild = 0x00a60000u, kVt = 0x00b00000u, kRec1 = 0x00a70000u,
                           kRec2 = 0x00a71000u, kScratch = 0x00a80000u, kObjectSize = 0x1000u;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kFrameSize = 0x100u, kChildWord = 0x624u, kMirror = 0x5ecu, kMirrorTo = 0xabcu, kMode = 0xab8u,
                           kTargetWord = 0x2fcu, kPos = 0x180u, kDir = 0x190u, kMat = 0x710u, kAngle = 0xaa0u, kCosR = 0x600u,
                           kSinR = 0x604u, kVal = 0xa90u, kSpeed = 0xaa4u, kScale = 0xaa8u, kSign = 0xab0u, kCount = 0xab4u,
                           kTargetPos = 0x180u;
#else
        constexpr uint32_t kFrameSize = 0xf0u, kPos = 0x190u, kDir = 0x1a0u, kTargetPos = 0x190u;
#if GA2_FAMILY_IS(B)
        constexpr uint32_t kChildWord = 0x684u, kMirror = 0x648u, kMirrorTo = 0xc80u, kMode = 0xc7cu, kSign = 0xc78u,
                           kTargetWord = 0x340u, kSpeed = 0xc54u, kAngle = 0xc50u, kCosR = 0x660u, kSinR = 0x664u, kVal = 0xb70u,
                           kMat = 0x780u, kPeriod = 0xc68u, kTimer = 0xc64u, kStep = 0x374u, kFrame = 0x210u;
#else
        constexpr uint32_t kChildWord = 0x764u, kMirror = 0x720u, kMirrorTo = 0xd80u, kMode = 0xd7cu, kSign = 0xd78u,
                           kTargetWord = 0x360u, kSpeed = 0xd54u, kAngle = 0xd50u, kCosR = 0x740u, kSinR = 0x744u, kVal = 0xc70u,
                           kMat = 0x870u, kPeriod = 0xd68u, kTimer = 0xd64u, kStep = 0x394u, kFrame = 0x21cu;
#endif
#endif
        float fb(uint32_t b) { return ::ga2::floatFromBits(b); }
        uint32_t bf(float f) { return ::ga2::bitsOfFloat(f); }
        using V4 = std::array<float, 4>;
        struct Mat
        {
            float r[4][4];
        };
        Mat identity()
        {
            Mat m;
            std::memset(&m, 0, sizeof m);
            for (int i = 0; i < 4; ++i)
                m.r[i][i] = 1.0f;
            return m;
        }
        // row * matrix: ((m0 x + m1 y) + m2 z) + m3 w per lane
        V4 rowTimes(const V4 &v, const Mat &m)
        {
            V4 out;
            for (int l = 0; l < 4; ++l)
            {
                float acc = m.r[0][l] * v[0];
                acc = acc + m.r[1][l] * v[1];
                acc = acc + m.r[2][l] * v[2];
                out[l] = acc + m.r[3][l] * v[3];
            }
            return out;
        }
        // xyz divided by the length as the listing computes it (x*x + y*y) + z*z, sqrt of the magnitude, 0 + root, the division by
        // zero giving the largest float of the sign; w = 0
        V4 unitOf(const V4 &in)
        {
            float sum = in[0] * in[0];
            sum = sum + in[1] * in[1];
            sum = sum + in[2] * in[2];
            const float root = std::sqrt(std::fabs(sum));
            const float q = 0.0f + root;
            const float inv = q != 0.0f ? 1.0f / q : std::copysign(3.402823466e+38f, std::signbit(1.0f) != std::signbit(q) ? -1.0f : 1.0f);
            return {in[0] * inv, in[1] * inv, in[2] * inv, 0.0f};
        }
        // a x b as vopmula/vopmsub leave it: x = a.y b.z - b.y a.z, ...; w from a
        V4 crossOf(const V4 &a, const V4 &b)
        {
            return {a[1] * b[2] - b[1] * a[2], a[2] * b[0] - b[2] * a[0], a[0] * b[1] - b[0] * a[1], a[3]};
        }
        V4 sub4(const V4 &a, const V4 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2], a[3] - b[3]}; }
        V4 add4(const V4 &a, const V4 &b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2], a[3] + b[3]}; }
        V4 read4(uint32_t at)
        {
            V4 v;
            std::memcpy(v.data(), mem(at), 16);
            return v;
        }
        void put4(uint32_t at, const V4 &v) { std::memcpy(mem(at), v.data(), 16); }
        void putF(uint32_t at, float f) { put32(at, bf(f)); }
        float getF(uint32_t at)
        {
            float f;
            std::memcpy(&f, mem(at), 4);
            return f;
        }
        void patch4(std::vector<uint8_t> &image, uint32_t at, const V4 &v) { std::memcpy(image.data() + at, v.data(), 16); }
        void patch32(std::vector<uint8_t> &image, uint32_t at, uint32_t v) { std::memcpy(image.data() + at, &v, 4); }
        void patchMat(std::vector<uint8_t> &image, uint32_t at, const V4 rows[4])
        {
            for (unsigned r = 0; r < 4u; ++r)
                patch4(image, at + 0x10u * r, rows[r]);
        }
        std::vector<uint8_t> snapshot(uint32_t at, uint32_t bytes) { return std::vector<uint8_t>(mem(at), mem(at) + bytes); }

        float wrap(float a)
        {
            const float twoPi = fb(0x40C90FDAu), pi = fb(0x40490FDAu);
            float ip;
            float f = std::modf(a / twoPi, &ip) * twoPi;
            if (pi < f)
                f = f - twoPi;
            else if (f <= -pi)
                f = f + twoPi;
            return f;
        }

        struct Case
        {
            int32_t mode;
            int32_t sign;
            V4 selfPos, targetPos, axis, vec;
            float angle, dt;
            float cosR, sinR, value, speed, scale;
            int32_t count;
            float period, timer;
            int32_t step, frame;
        };
    }

    int runW137Orbit()
    {
        const int before = counters().failures, checksBefore = counters().checks;
        const Case cases[] = {
            {1, 1, {1.0f, 2.0f, 3.0f, 1.0f}, {4.0f, -1.0f, 2.0f, 1.0f}, {0.0f, 1.0f, 0.5f, 0.0f}, {0.5f, 2.0f, -1.0f, 1.0f}, 0.75f, 0.5f,
             2.0f, 3.0f, 1.5f, 0.25f, 0.5f, 3, 0.0f, 0.0f, 3, 10},
            {2, 0, {0.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, 10.0f, 1.25f,
             0.5f, 1.0f, 2.0f, 2.0f, 0.125f, -4, 2.0f, 0.5f, 2, 5},
            {0, 1, {2.0f, 0.0f, -2.0f, 1.0f}, {0.0f, 3.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, -9.0f, 0.2f,
             1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1, 0.25f, 0.2f, 3, 10},
            {0, 0, {-3.0f, 1.0f, 0.5f, 1.0f}, {2.0f, 2.0f, 2.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {-0.0f, -0.0f, 2.0f, 0.0f}, 3.0f, 1.0f,
             1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 2, 0.5f, 0.0f, 1, 1},
            {1, 1, {0.5f, 0.25f, 0.125f, 1.0f}, {0.5f, 0.25f, 0.125f, 1.0f}, {1.0f, 1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, fb(0xC0490FDAu), 0.0f,
             1.5f, 0.75f, 2.5f, 1.0f, 0.5f, 7, 1.0f, 1.0f, 1, 2},
            {2, 1, {1.0f, 2.0f, 3.0f, 1.0f}, {1.0f, 2.0f, 3.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 3.0f, 0.0f}, fb(0x40490FDAu), 0.0f,
             1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0, 0.5f, 0.25f, 1, 0},
            {0, 1, {-1.0f, 0.5f, 0.25f, 1.0f}, {3.0f, 3.0f, -3.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.25f, -2.0f, 4.0f, 0.0f}, 0.125f, 1.0f,
             0.5f, 0.5f, 4.0f, 1.0f, 2.0f, 5, -1.0f, 0.0f, 1, 4},
            // an angle above pi wraps down (the speed 0 keeps it for the B and C advance)
            {1, 1, {0.0f, 1.0f, 0.0f, 1.0f}, {2.0f, -1.0f, 5.0f, 1.0f}, {0.5f, 0.5f, 0.5f, 0.0f}, {0.5f, 0.25f, 0.75f, 0.0f}, 4.0f, 0.0f,
             1.0f, 2.0f, 3.0f, 1.0f, 1.0f, 2, 0.5f, 0.5f, 1, 3},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env57 env;
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                // both objects: a benign float pattern everywhere, then the fields the function reads
                for (uint32_t i = 0; i < kObjectSize; i += 4u)
                {
                    putF(kSelf + i, 0.25f + 0.125f * static_cast<float>((i / 4u) % 7u));
                    putF(kTarget + i, 0.5f + 0.0625f * static_cast<float>((i / 4u) % 5u));
                }
                put32(kSelf + kMirror, 0x13572468u);
                put32(kSelf + kMode, static_cast<uint32_t>(c.mode));
                put32(kSelf + kTargetWord, kTarget);
                put4(kSelf + kPos, c.selfPos);
                put4(kTarget + kTargetPos, c.targetPos);
                putF(kSelf + kAngle, c.angle);
                putF(kSelf + kCosR, c.cosR);
                putF(kSelf + kSinR, c.sinR);
                putF(kTarget + kVal, c.value);
                putF(kSelf + kSpeed, c.speed);
                put32(kSelf + kSign, static_cast<uint32_t>(c.sign));
#if GA2_FAMILY_IS(A)
                putF(kSelf + kScale, c.scale);
                put32(kSelf + kCount, static_cast<uint32_t>(c.count));
#else
                putF(kSelf + kPeriod, c.period);
                putF(kSelf + kTimer, c.timer);
                put32(kSelf + kStep, static_cast<uint32_t>(c.step));
                put32(kSelf + kFrame, static_cast<uint32_t>(c.frame));
#endif
                // the target's own matrix
                Mat targetMat;
                for (int r = 0; r < 4; ++r)
                    for (int l = 0; l < 4; ++l)
                        targetMat.r[r][l] = 0.5f + 0.25f * static_cast<float>(r) - 0.125f * static_cast<float>(l) + (r == l ? 1.0f : 0.0f);
                std::memcpy(mem(kTarget + kMat), targetMat.r, 0x40);
                // the target's child object and the two records its vtable stub answers with
                put32(kTarget + kChildWord, kChild);
                put32(kChild, kVt);
                put16(kVt + 0x78u, 0u);
                put32(kVt + 0x7cu, kStubAddr[0]);
                put4(kRec1, c.axis);
                put4(kRec2 + 0x10u, c.vec);
                if (c.mode != 0)
                    script(0).push_back(0x2200000000ull | kRec1);
                script(0).push_back(0x2200000000ull | kRec2);

                // ---- the expected result
                Mat M = identity();
                if (c.mode != 0)
                {
                    std::memcpy(mem(kScratch + 0x100u), c.axis.data(), 16);
                    std::memcpy(mem(kScratch + 0x40u + 0x40u), M.r, 0x40);
                    Axl_QuatIdentity(gptr<float>(kScratch + 0x40u));
                    Axl_AxisAngleToQuat(gptr<float>(kScratch + 0x40u), gptr<float>(kScratch + 0x100u), fb(c.mode == 1 ? 0xBE860A91u : 0x3E860A91u));
                    Axl_QuatToMatrix(gptr<float>(kScratch + 0x80u), gptr<float>(kScratch + 0x40u));
                    std::memcpy(M.r, mem(kScratch + 0x80u), 0x40);
                }
                const std::vector<uint8_t> selfBefore = snapshot(kSelf, kObjectSize), targetBefore = snapshot(kTarget, kObjectSize);
                std::vector<uint8_t> selfAfter = selfBefore;
                patch32(selfAfter, kMirrorTo, 0x13572468u);
                const float one = fb(0x3F800000u), minusOne = fb(0xBF800000u);
                const float direction = c.sign != 0 ? one : minusOne;
                const V4 tpos = c.targetPos;
                V4 d, rpre, offsetFinal, vec;
#if GA2_FAMILY_IS(A)
                d = unitOf(sub4(tpos, c.selfPos));
                const float a1 = wrap(c.angle);
                const float sinValue = Libc_sinf(a1), cosValue = Libc_cosf(a1);
                vec = {(c.sinR * c.value) * sinValue, 0.0f, (c.cosR * c.value) * cosValue, 0.0f};
                offsetFinal = rowTimes(rowTimes(vec, targetMat), M);
                patch4(selfAfter, kPos, add4(offsetFinal, tpos));
                float f0 = c.dt * c.speed;
                f0 = f0 * fb(0x40490FDAu);
                f0 = f0 / fb(0x43340000u);
                f0 = f0 * direction;
                f0 = f0 * (static_cast<float>(c.count) * c.scale);
                patch32(selfAfter, kAngle, bf(a1 + f0));
#else
                const float step = c.dt * c.speed;
                const float a1 = wrap(c.angle + step * direction);
                const float sinValue = Libc_sinf(a1), cosValue = Libc_cosf(a1);
                vec = {(c.sinR * c.value) * sinValue, 0.0f, (c.cosR * c.value) * cosValue, 0.0f};
                offsetFinal = rowTimes(rowTimes(vec, targetMat), M);
                const V4 newPos = add4(offsetFinal, tpos);
                patch4(selfAfter, kPos, newPos);
                d = unitOf(sub4(tpos, newPos));
                patch32(selfAfter, kAngle, bf(a1));
#endif
                rpre = rowTimes(c.vec, M);
                V4 rneg;
                for (int l = 0; l < 4; ++l)
                    rneg[l] = rpre[l] * minusOne;
                if (rneg[1] != 0.0f)
                {
                    const V4 cross = unitOf(crossOf(d, rneg));
                    V4 back;
                    for (int l = 0; l < 4; ++l)
                        back[l] = rneg[l] * minusOne;
                    const V4 rows[4] = {cross, back, d, {0.0f, 0.0f, 0.0f, 1.0f}};
                    patchMat(selfAfter, kMat, rows);
                    patch4(selfAfter, kDir, d);
                }
#if !GA2_FAMILY_IS(A)
                if (0.0f < c.period)
                {
                    float timer = c.timer + step;
                    patch32(selfAfter, kTimer, bf(timer));
                    if (c.period < timer)
                    {
                        int32_t frameWord = c.frame;
                        do
                        {
                            timer = timer - c.period;
                            frameWord = frameWord - c.step;
                            if (frameWord < 0)
                                frameWord = 0;
                        } while (c.period < timer);
                        patch32(selfAfter, kTimer, bf(timer));
                        patch32(selfAfter, kFrame, static_cast<uint32_t>(frameWord));
                    }
                }
#endif

                // ---- run it
                if (guest)
                {
                    set(ctx, 4u, kSelf);
                    const uint32_t dtBits = bf(c.dt);
                    std::memcpy(&ctx.f[12], &dtBits, 4);
                    ctx.pc = kAddr_Game_UpdateOrbitAroundTarget_C01978;
                    ::ga2::abi::callin<&Game_UpdateOrbitAroundTarget_C01978, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Game_UpdateOrbitAroundTarget_C01978(gptr<void>(kSelf), c.dt);
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                const std::vector<uint8_t> selfNow = snapshot(kSelf, kObjectSize);
                GA2T_CHECK(selfNow == selfAfter);
                GA2T_CHECK(snapshot(kTarget, kObjectSize) == targetBefore);
                // the stubs: the child object in a0, one call (C02177) or two (C02176 first)
                GA2T_CHECK(recs().size() == (c.mode != 0 ? 2u : 1u));
                for (const Rec &r : recs())
                {
                    GA2T_CHECK(r.a0 == kChild);
                    GA2T_CHECK(r.sp == kStack57 - kFrameSize - 0x20u); // the native frame, the callee 0x10 byte frame, the call-out 0x10
                }
                // vf9: A the last row product (the offset), B and C the product of C02177's vector with the rotation
                uint32_t v9[4], expected9[4];
                std::memcpy(v9, &ctx.vu0_vf[9], 16);
#if GA2_FAMILY_IS(A)
                for (int l = 0; l < 4; ++l)
                    expected9[l] = bf(offsetFinal[l]);
#else
                for (int l = 0; l < 4; ++l)
                    expected9[l] = bf(rpre[l]);
#endif
                for (int l = 0; l < 4; ++l)
                    GA2T_CHECK(v9[l] == expected9[l]);
                // vf4 (and on A vf5, vf8) and Q as the last sequences leave them
                const V4 rawCross = crossOf(d, rneg);
                float sum = rawCross[0] * rawCross[0];
                sum = sum + rawCross[1] * rawCross[1];
                sum = sum + rawCross[2] * rawCross[2];
                const float lengthQ = 0.0f + std::sqrt(std::fabs(sum));
                const float inverse = lengthQ != 0.0f ? 1.0f / lengthQ : std::copysign(3.402823466e+38f, std::signbit(1.0f) != std::signbit(lengthQ) ? -1.0f : 1.0f);
                uint32_t qBits;
                std::memcpy(&qBits, &ctx.vu0_q, 4);
                GA2T_CHECK(qBits == bf(inverse));
                uint32_t v4[4], v5[4], v8[4];
                std::memcpy(v4, &ctx.vu0_vf[4], 16);
                std::memcpy(v5, &ctx.vu0_vf[5], 16);
                std::memcpy(v8, &ctx.vu0_vf[8], 16);
#if GA2_FAMILY_IS(A)
                const V4 position = add4(offsetFinal, tpos), turned = rowTimes(vec, targetMat);
                for (int l = 0; l < 4; ++l)
                {
                    GA2T_CHECK(v4[l] == bf(position[l]));
                    GA2T_CHECK(v5[l] == bf(tpos[l]));
                    GA2T_CHECK(v8[l] == bf(turned[l]));
                }
#else
                // the last of the basis writes negates the vector again; without them the last sequence is the cross product
                V4 expected4 = rawCross;
                if (rneg[1] != 0.0f)
                    for (int l = 0; l < 4; ++l)
                        expected4[l] = rneg[l] * minusOne;
                else
                    expected4[3] = d[3];
                for (int l = 0; l < 4; ++l)
                    GA2T_CHECK(v4[l] == bf(expected4[l]));
#endif
            }
        std::fprintf(stderr, "[t137] %s runW137Orbit: %d checks, %d failures\n", GA2_DISC_NAME, counters().checks - checksBefore, counters().failures - before);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW137Orbit);
} // namespace tests
GA2_END_DISC_NS
