// t124 art-free test (compiled once per disc): C02128, the object rotation from three axis angles. The three axis callees read a
// child object's vtable entry +0x78 (a jalr, served by the stub of w_t111_stub.h); the quaternion and matrix callees run for real
// and the expected matrix is built in the test from the same callee natives and plain single precision row arithmetic.
#include "ga2gen.h"

#include "ga2/bits.h"

#include "w_t111_stub.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00a40000u, kChild = 0x00a50000u, kVt = 0x00b00000u, kRecord = 0x00a60000u, kOut = 0x00a70000u,
                           kScratch = 0x00a80000u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kChildWord = 0x684u, kMatrix = 0x780u, kIndex = 0xa54u, kAngles = 0xae0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kChildWord = 0x764u, kMatrix = 0x870u, kIndex = 0xb54u, kAngles = 0xbe0u;
#else
        constexpr uint32_t kChildWord = 0x624u, kMatrix = 0x710u, kIndex = 0x974u, kAngles = 0xa00u;
#endif
        float fb(uint32_t b) { return ::ga2::floatFromBits(b); }
        uint32_t bf(float f) { return ::ga2::bitsOfFloat(f); }
        struct Mat
        {
            float r[4][4];
        };
        // rows * matrix: res[l] = ((m0[l]*x + m1[l]*y) + m2[l]*z) + m3[l]*w for every row (x, y, z, w) of `rows`
        Mat multiply(const Mat &rows, const Mat &m)
        {
            Mat out;
            for (int i = 0; i < 4; ++i)
                for (int l = 0; l < 4; ++l)
                {
                    float acc = m.r[0][l] * rows.r[i][0];
                    acc = acc + m.r[1][l] * rows.r[i][1];
                    acc = acc + m.r[2][l] * rows.r[i][2];
                    out.r[i][l] = acc + m.r[3][l] * rows.r[i][3];
                }
            return out;
        }
        void putMat(uint32_t at, const Mat &m) { std::memcpy(mem(at), m.r, 0x40); }
        Mat getMat(uint32_t at)
        {
            Mat m;
            std::memcpy(m.r, mem(at), 0x40);
            return m;
        }
        // the unit vector of (x, y, z, w) as the listing computes it: w = 0 in the result
        void unit(const float in[4], float out[4])
        {
            float sum = in[0] * in[0];
            sum = sum + in[1] * in[1];
            sum = sum + in[2] * in[2];
            const float root = std::sqrt(std::fabs(sum));
            const float q = 0.0f + root;
            const float inv = q != 0.0f ? 1.0f / q : std::copysign(3.402823466e+38f, std::signbit(1.0f) != std::signbit(q) ? -1.0f : 1.0f);
            out[0] = in[0] * inv;
            out[1] = in[1] * inv;
            out[2] = in[2] * inv;
            out[3] = 0.0f;
        }
    }

    int runW124ObjectRotation()
    {
        const int before = counters().failures;
        struct Case
        {
            uint32_t index;
            float axes[3][4];
            float angles[3];
        };
        const Case cases[] = {
            {0u, {{3.0f, 0.0f, 4.0f, 0.0f}, {0.0f, 2.0f, 0.0f, 0.0f}, {1.0f, 2.0f, 2.0f, 5.0f}}, {0.5f, -1.25f, 2.0f}},
            {2u, {{1.0f, 1.0f, 1.0f, 0.0f}, {-2.0f, 0.5f, 0.25f, 1.0f}, {0.0f, 0.0f, 7.0f, 0.0f}}, {3.0f, 0.0f, -0.75f}},
            {1u, {{0.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}}, {0.1f, 0.2f, 0.3f}},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env57 env;
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                // the child object: vtable at its +0, entry +0x78 = (adjustment 0, the stub); the stub answers with the record
                put32(kSelf + kChildWord, kChild);
                put32(kChild, kVt);
                put16(kVt + 0x78u, 0u);
                put32(kVt + 0x7cu, kStubAddr[0]);
                for (unsigned k = 0; k < 3u; ++k)
                    script(0).push_back(0x2200000000ull | kRecord); // the whole register: the upper half is ignored
                for (unsigned k = 0; k < 3u; ++k)
                    for (unsigned l = 0; l < 4u; ++l)
                        put32(kRecord + 0x10u * k + 4u * l, bf(c.axes[k][l]));
                put32(kSelf + kIndex, c.index);
                for (unsigned i = 0; i < 4u; ++i)
                    for (unsigned k = 0; k < 3u; ++k)
                        put32(kSelf + kAngles + 0x10u * i + 4u * k, bf(c.angles[k] + 0.0625f * static_cast<float>(i)));
                // the object's own matrix
                Mat own;
                for (int r = 0; r < 4; ++r)
                    for (int l = 0; l < 4; ++l)
                        own.r[r][l] = 0.5f + 0.25f * static_cast<float>(r) - 0.125f * static_cast<float>(l) + (r == l ? 1.0f : 0.0f);
                putMat(kSelf + kMatrix, own);
                // the expected matrix from the same callee natives on separate memory
                Mat running;
                std::memset(&running, 0, sizeof running);
                for (int r = 0; r < 4; ++r)
                    running.r[r][r] = 1.0f;
                for (unsigned k = 0; k < 3u; ++k)
                {
                    float axis[4];
                    unit(c.axes[k], axis);
                    const float angle = c.angles[k] + 0.0625f * static_cast<float>(c.index);
                    std::memcpy(mem(kScratch + 0x100u), axis, 16);
                    Mat ident;
                    std::memset(&ident, 0, sizeof ident);
                    for (int r = 0; r < 4; ++r)
                        ident.r[r][r] = 1.0f;
                    putMat(kScratch + 0x40u, ident);
                    Axl_QuatIdentity(gptr<float>(kScratch));
                    Axl_AxisAngleToQuat(gptr<float>(kScratch), gptr<float>(kScratch + 0x100u), angle);
                    Axl_QuatToMatrix(gptr<float>(kScratch + 0x40u), gptr<float>(kScratch));
                    running = multiply(running, getMat(kScratch + 0x40u));
                }
                const Mat expected = multiply(own, running);
                for (unsigned i = 0; i < 0x40u; ++i)
                    *mem(kOut + i) = 0xdd;
                if (guest)
                {
                    set(ctx, 4u, kSelf);
                    set(ctx, 5u, kOut);
                    ctx.pc = kAddr_Game_BuildObjectRotation_C02128;
                    ::ga2::abi::callin<&Game_BuildObjectRotation_C02128, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    Game_BuildObjectRotation_C02128(gptr<void>(kSelf), gptr<void>(kOut));
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                GA2T_CHECK(std::memcmp(mem(kOut), expected.r, 0x40) == 0);
                GA2T_CHECK(recs().size() == 3u);
                // the frame: s0 .. s7 at +0x110 .. +0x148, ra at +0x150 of 0x160 bytes
                for (unsigned i = 0; i < 8u; ++i)
                    GA2T_CHECK(get64(kStack57 - 0x160u + 0x110u + 8u * i) == kJunk + 16u + i);
                GA2T_CHECK(get64(kStack57 - 0x160u + 0x150u) == kReturn);
                // the VU0 registers: vf4 .. vf7 the rows of the running matrix, vf9 the last row written to out
                for (unsigned r = 0; r < 4u; ++r)
                {
                    uint32_t v[4];
                    std::memcpy(v, &ctx.vu0_vf[4 + r], 16);
                    for (unsigned l = 0; l < 4u; ++l)
                        GA2T_CHECK(v[l] == bf(running.r[r][l]));
                }
                uint32_t v9[4];
                std::memcpy(v9, &ctx.vu0_vf[9], 16);
                for (unsigned l = 0; l < 4u; ++l)
                    GA2T_CHECK(v9[l] == bf(expected.r[3][l]));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124ObjectRotation);
} // namespace tests
GA2_END_DISC_NS
