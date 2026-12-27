// Art-free tests of the N5 group D natives (VU0 macro mode: Axl sine/cosine, quaternion builders, vector and matrix helpers,
// a plane test, projection and record setup). Compiled once per disc. Each function is run on synthetic guest memory and
// compared with a scalar model of the same single-precision operations in the same order (the VU0 operations are plain
// IEEE single per lane), plus a coarse check against the host's math where that makes sense, and the VU0 registers the
// function must leave are checked lane by lane (the lockstep harness compares them too).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kStack = 0x01c00000u;

        inline uint32_t fb(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        inline float bf(uint32_t b)
        {
            float f;
            std::memcpy(&f, &b, 4);
            return f;
        }
        inline uint32_t R32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        inline void W32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        inline float Rf(uint32_t a) { return bf(R32(a)); }
        inline void Wf(uint32_t a, float f) { W32(a, fb(f)); }
        inline void lanes(__m128 v, uint32_t out[4]) { std::memcpy(out, &v, 16); }
        inline __m128 mkf(float x, float y, float z, float w) { return _mm_set_ps(w, z, y, x); }
        // a recognisable, non-NaN value for lane l of register n
        inline float sentinelLane(unsigned n, unsigned l) { return static_cast<float>(n * 10u + l) + 0.5f; }
        inline __m128 sentinel(unsigned n) { return mkf(sentinelLane(n, 0), sentinelLane(n, 1), sentinelLane(n, 2), sentinelLane(n, 3)); }
        inline bool vecIs(__m128 v, uint32_t x, uint32_t y, uint32_t z, uint32_t w)
        {
            uint32_t l[4];
            lanes(v, l);
            return l[0] == x && l[1] == y && l[2] == z && l[3] == w;
        }
        inline bool vecIsF(__m128 v, float x, float y, float z, float w) { return vecIs(v, fb(x), fb(y), fb(z), fb(w)); }

        // the context of a call: stack pointer, a t0 whose upper half is not zero, sentinels in vf4..vf9/ACC/Q, and the
        // sine polynomial's coefficients in the program's data (c9 c7 c5 c3 in x y z w: the Taylor coefficients)
        constexpr float kC9 = 2.7557319e-06f, kC7 = -1.984127e-04f, kC5 = 8.3333333e-03f, kC3 = -1.6666667e-01f;
        constexpr uint32_t kT0x = 0x55555555u, kT0y = 0x66666666u, kT0z = 0x77777777u, kT0w = 0x08888888u;

        R5900Context &begin()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            c.r[8] = _mm_set_epi32(static_cast<int>(kT0w), static_cast<int>(kT0z), static_cast<int>(kT0y), static_cast<int>(kT0x));
            for (unsigned n = 4; n <= 9; ++n)
                c.vu0_vf[n] = sentinel(n);
            c.vu0_acc = sentinel(20);
            c.vu0_q = 1.0f;
            Wf(kData_AxlSinCoefs + 0, kC9);
            Wf(kData_AxlSinCoefs + 4, kC7);
            Wf(kData_AxlSinCoefs + 8, kC5);
            Wf(kData_AxlSinCoefs + 12, kC3);
            return c;
        }

        const float kHalfPi = bf(0x3fc90fdau), kPi = bf(0x40490fdau), kTwoPi = bf(0x40c90fdau), k3HalfPi = bf(0x4096cbe3u);

        // The reduction to [-pi/2, pi/2], written with the host's own truncation.
        float modelReduce(float x)
        {
            if (!(x > kHalfPi) && !(x < -kHalfPi))
                return x;
            if (x > kHalfPi)
            {
                x = x - static_cast<float>(static_cast<int32_t>(x / kTwoPi)) * kTwoPi;
                if (x > k3HalfPi)
                    x = x - kTwoPi;
                if (x > kHalfPi)
                    x = kPi - x;
                return x;
            }
            x = x - static_cast<float>(static_cast<int32_t>(x / kTwoPi)) * kTwoPi;
            if (x < -k3HalfPi)
                x = x + kTwoPi;
            if (x < -kHalfPi)
                x = -kPi - x;
            return x;
        }

        struct PolyModel
        {
            float res;
            float t2;
            float v7[4]; // vf7 lanes x y z w: c9 t^9, c7 t^7, c5 t^5, c3 t^3 products as the lanes hold them
        };
        // t + c3 t^3 + c5 t^5 + c7 t^7 + c9 t^9 in the VU0 order of the products and sums
        PolyModel modelPoly(float t)
        {
            PolyModel m;
            m.t2 = t * t;
            float w = kC3 * t;
            w = w * m.t2;
            float z = kC5 * t;
            z = z * m.t2;
            z = z * m.t2;
            float y = kC7 * t;
            y = y * m.t2;
            y = y * m.t2;
            y = y * m.t2;
            float x = kC9 * t;
            x = x * m.t2;
            x = x * m.t2;
            x = x * m.t2;
            x = x * m.t2;
            float s = 0.0f + t;
            s = s + w;
            s = s + z;
            s = s + y;
            s = s + x;
            m.res = s;
            m.v7[0] = x;
            m.v7[1] = y;
            m.v7[2] = z;
            m.v7[3] = w;
            return m;
        }
        float modelSin(float x) { return modelPoly(modelReduce(x)).res; }
        float modelCos(float x) { return modelPoly(modelReduce(x + kHalfPi)).res; }

        // the registers the sine body leaves, for the last evaluation of a call whose argument (after the reduction) was t and
        // whose t0 had `t0z` in its z lane; vf4's y z w are the sentinel's
        void checkSinRegs(R5900Context &c, float t, uint32_t t0z, const char *what)
        {
            (void)what;
            const PolyModel m = modelPoly(t);
            uint32_t l[4];
            lanes(c.vu0_vf[4], l);
            GA2T_CHECK(l[0] == fb(m.res));
            GA2T_CHECK(l[1] == fb(sentinelLane(4, 1)) && l[2] == fb(sentinelLane(4, 2)) && l[3] == fb(sentinelLane(4, 3)));
            GA2T_CHECK(vecIsF(c.vu0_vf[5], kC9, kC7, kC5, kC3));
            const uint32_t signExt = (fb(t) & 0x80000000u) ? 0xffffffffu : 0u;
            GA2T_CHECK(vecIs(c.vu0_vf[6], fb(m.t2), signExt, t0z, fb(t)));
            GA2T_CHECK(vecIsF(c.vu0_vf[7], m.v7[0], m.v7[1], m.v7[2], m.v7[3]));
            // t0 = vf4, all 128 bits (`qmfc2 $t0, $vf4`)
            GA2T_CHECK(vecIs(c.vu0_vf[4], static_cast<uint32_t>(_mm_cvtsi128_si32(c.r[8])),
                             static_cast<uint32_t>(_mm_extract_epi32(c.r[8], 1)), static_cast<uint32_t>(_mm_extract_epi32(c.r[8], 2)),
                             static_cast<uint32_t>(_mm_extract_epi32(c.r[8], 3))));
            // untouched
            GA2T_CHECK(vecIs(c.vu0_vf[8], fb(sentinelLane(8, 0)), fb(sentinelLane(8, 1)), fb(sentinelLane(8, 2)), fb(sentinelLane(8, 3))));
            GA2T_CHECK(c.vu0_q == 1.0f);
        }

        const float kAngles[] = {0.0f, -0.0f, 0.25f, -0.25f, 0.5f, 1.0f, 1.5f, kHalfPi, -kHalfPi, 1.6f, 2.0f, 3.0f, kPi, -kPi, 4.0f,
                                 4.7f, 5.0f, 6.0f, kTwoPi, 7.0f, 10.0f, 25.0f, 100.0f, -1.0f, -1.6f, -2.0f, -3.0f, -4.0f, -4.7f,
                                 -5.0f, -6.0f, -7.0f, -10.0f, -25.0f, -100.0f};

        void testSinCos()
        {
            for (const float x : kAngles)
            {
                R5900Context &c = begin();
                const float s = Axl_Sin(x);
                GA2T_CHECK(fb(s) == fb(modelSin(x)));
                GA2T_CHECK(std::fabs(s - std::sin(x)) < 2e-3f);
                checkSinRegs(c, modelReduce(x), kT0z, "sin");
                R5900Context &c2 = begin();
                const float co = Axl_Cos(x);
                GA2T_CHECK(fb(co) == fb(modelCos(x)));
                GA2T_CHECK(std::fabs(co - std::cos(x)) < 2e-3f);
                checkSinRegs(c2, modelReduce(x + kHalfPi), kT0z, "cos");
            }
            // back to back with nothing in between (Game_BuildRingVertices): the sine's vf6.z is the cosine's vf4.z via t0
            for (const float x : kAngles)
            {
                R5900Context &c = begin();
                (void)Axl_Cos(x);
                const float s = Axl_Sin(x);
                GA2T_CHECK(fb(s) == fb(modelSin(x)));
                checkSinRegs(c, modelReduce(x), fb(sentinelLane(4, 2)), "cos+sin");
            }
            // a negative zero argument: 0 + t makes the first term +0 (vaddx.x of vf0.x = 0)
            begin();
            GA2T_CHECK(fb(Axl_Sin(-0.0f)) == fb(modelSin(-0.0f)));
            // a NaN stays a NaN
            begin();
            GA2T_CHECK(std::isnan(Axl_Sin(bf(0x7fc00000u))));
            // the vectors outside the polynomial's own reduction range: more than three half-pi turns out
            begin();
            GA2T_CHECK(fb(Axl_Sin(40.0f)) == fb(modelSin(40.0f)));
        }

        // ------------------------------------------------------------------------------------------------ Axl_NormalizeVec4InPlace
        void testNormalize()
        {
            const uint32_t v = 0x00600000u;
            const float in[4] = {1.0f, 2.0f, 3.0f, 4.0f};
            for (int k = 0; k < 3; ++k)
            {
                R5900Context &c = begin();
                float src[4] = {in[0], in[1], in[2], in[3]};
                if (k == 1)
                    for (float &f : src)
                        f = -f * 7.5f;
                if (k == 2)
                    src[0] = src[1] = src[2] = src[3] = 0.0f;
                for (int i = 0; i < 4; ++i)
                    Wf(v + 4u * i, src[i]);
                // an address with low bits set reaches the same quadword
                Axl_NormalizeVec4InPlace(gptr<float>(v + 4u));
                float s = src[0] * src[0];
                s = s + src[1] * src[1];
                s = s + src[2] * src[2];
                s = s + src[3] * src[3];
                const float root = std::sqrt(s);
                const float q = (root != 0.0f) ? (1.0f / root) : 3.402823466e+38f;
                for (int i = 0; i < 4; ++i)
                    GA2T_CHECK(R32(v + 4u * i) == fb(src[i] * q));
                GA2T_CHECK(c.vu0_q == q);
                GA2T_CHECK(vecIsF(c.vu0_vf[4], src[0] * q, src[1] * q, src[2] * q, src[3] * q));
                // vf5 = qmtc2 of t0 after mfc1: x = the root, y = its sign extension, z w = t0's upper half
                GA2T_CHECK(vecIs(c.vu0_vf[5], fb(root), 0u, kT0z, kT0w));
            }
        }

        // ------------------------------------------------------------------------------------------------ Axl_EulerToQuat, Axl_AxisAngleToQuat
        void testQuaternions()
        {
            const uint32_t in = 0x00601000u, out = 0x00601100u;
            const float eul[][3] = {{0.0f, 0.0f, 0.0f}, {0.3f, -0.4f, 0.5f}, {1.0f, 2.0f, 3.0f}, {-2.5f, 0.1f, 4.0f}, {7.0f, -8.0f, 9.0f}};
            for (const auto &e : eul)
            {
                R5900Context &c = begin();
                for (int i = 0; i < 3; ++i)
                    Wf(in + 4u * i, e[i]);
                for (int i = 0; i < 4; ++i)
                    W32(out + 4u * i, 0xdeadbeefu);
                Axl_EulerToQuat(gptr<float>(out), gptr<float>(in));
                const float cx = modelSin(e[0] * 0.5f + kHalfPi), sx = modelSin(e[0] * 0.5f);
                const float cy = modelSin(e[1] * 0.5f + kHalfPi), sy = modelSin(e[1] * 0.5f);
                const float cz = modelSin(e[2] * 0.5f + kHalfPi), sz = modelSin(e[2] * 0.5f);
                const float f2 = sx * cy, f4 = cx * sy, f1 = cx * cy, f0 = sx * sy;
                const float qx = f2 * cz + f4 * sz, qy = f4 * cz - f2 * sz, qz = f1 * sz - f0 * cz, qw = f1 * cz + f0 * sz;
                GA2T_CHECK(R32(out + 0) == fb(qx) && R32(out + 4) == fb(qy) && R32(out + 8) == fb(qz) && R32(out + 12) == fb(qw));
                // the host's quaternion of the same angles (x, then y, then z rotations composed as the formulas say)
                const double hx = std::sin(e[0] * 0.5), hcx = std::cos(e[0] * 0.5), hy = std::sin(e[1] * 0.5), hcy = std::cos(e[1] * 0.5);
                const double hz = std::sin(e[2] * 0.5), hcz = std::cos(e[2] * 0.5);
                GA2T_CHECK(std::fabs(qx - (hx * hcy * hcz + hcx * hy * hz)) < 4e-3);
                GA2T_CHECK(std::fabs(qy - (hcx * hy * hcz - hx * hcy * hz)) < 4e-3);
                GA2T_CHECK(std::fabs(qz - (hcx * hcy * hz - hx * hy * hcz)) < 4e-3);
                GA2T_CHECK(std::fabs(qw - (hcx * hcy * hcz + hx * hy * hz)) < 4e-3);
                // registers: the last evaluation is sin(angle z / 2); its t0 z lane is vf4's (sentinel) z
                checkSinRegs(c, modelReduce(e[2] * 0.5f), fb(sentinelLane(4, 2)), "euler");
            }

            const float axisAngle[][4] = {{1.0f, 0.0f, 0.0f, 0.7f}, {0.0f, 0.6f, 0.8f, -2.0f}, {0.3f, -0.5f, 0.2f, 5.0f}, {0.0f, 0.0f, 1.0f, 9.0f}};
            for (const auto &a : axisAngle)
            {
                R5900Context &c = begin();
                for (int i = 0; i < 3; ++i)
                    Wf(in + 4u * i, a[i]);
                for (int i = 0; i < 4; ++i)
                    W32(out + 4u * i, 0xdeadbeefu);
                Axl_AxisAngleToQuat(gptr<float>(out), gptr<float>(in), a[3]);
                const float h = a[3] * 0.5f;
                const float s = modelSin(h), co = modelSin(h + kHalfPi);
                GA2T_CHECK(R32(out + 0) == fb(a[0] * s) && R32(out + 4) == fb(a[1] * s) && R32(out + 8) == fb(a[2] * s) && R32(out + 12) == fb(co));
                GA2T_CHECK(std::fabs(s - std::sin(h)) < 2e-3f && std::fabs(co - std::cos(h)) < 2e-3f);
                checkSinRegs(c, modelReduce(h + kHalfPi), fb(sentinelLane(4, 2)), "axis");
            }
            // out = axis (in place): axis[2] is read after out[0], out[1] were stored, out[3] before out[2]
            {
                begin();
                const float a[3] = {0.3f, -0.5f, 0.2f};
                for (int i = 0; i < 3; ++i)
                    Wf(in + 4u * i, a[i]);
                W32(in + 12, 0xdeadbeefu);
                Axl_AxisAngleToQuat(gptr<float>(in), gptr<float>(in), 1.2f);
                const float h = 1.2f * 0.5f;
                const float s = modelSin(h), co = modelSin(h + kHalfPi);
                GA2T_CHECK(R32(in + 0) == fb(a[0] * s) && R32(in + 4) == fb(a[1] * s) && R32(in + 8) == fb(a[2] * s) && R32(in + 12) == fb(co));
            }
        }

        // ------------------------------------------------------------------------------------------------ Axl_ConcatNodeMatrices
        // out[l] = (((p0[l]*r.x) + p1[l]*r.y) + p2[l]*r.z) + p3[l]*r.w, the accumulator form of the original
        void modelApply(const float p[16], const float r[4], float out[4], float acc[4])
        {
            for (int l = 0; l < 4; ++l)
            {
                acc[l] = (p[0 + l] * r[0] + p[4 + l] * r[1]) + p[8 + l] * r[2];
                out[l] = acc[l] + p[12 + l] * r[3];
            }
        }
        void wMat(uint32_t a, const float m[16])
        {
            for (int i = 0; i < 16; ++i)
                Wf(a + 4u * i, m[i]);
        }
        void rMat(uint32_t a, float m[16])
        {
            for (int i = 0; i < 16; ++i)
                m[i] = Rf(a + 4u * i);
        }

        void testNodeTree()
        {
            const uint32_t nA = 0x00610000u, nB = 0x00611000u, nC = 0x00612000u, nD = 0x00613000u, nE = 0x00614000u, par = 0x00615000u;
            float P[16], LA[16], LB[16], LC[16], LD[16], LE[16];
            for (int i = 0; i < 16; ++i)
            {
                P[i] = 0.25f * static_cast<float>(i + 1) - 1.5f * static_cast<float>(i % 3);
                LA[i] = 0.5f * static_cast<float>((i * 7) % 11) - 2.0f;
                LB[i] = 1.0f / static_cast<float>(i + 3);
                LC[i] = static_cast<float>(i % 5) - 1.25f;
                LD[i] = 0.125f * static_cast<float>(i * i) - 3.0f;
                LE[i] = static_cast<float>((i * 3) % 7) * 0.75f;
            }
            // A (child C, sibling B), B and C leaves
            R5900Context &c = begin();
            wMat(par, P);
            wMat(nA + 0x30, LA);
            wMat(nB + 0x30, LB);
            wMat(nC + 0x30, LC);
            W32(nA + 0x20, nC);
            W32(nA + 0x18, nB);
            Axl_ConcatNodeMatrices(gptr<void>(nA), gptr<float>(par));
            float WA[16], WB[16], WC[16];
            rMat(nA + 0x70, WA);
            rMat(nB + 0x70, WB);
            rMat(nC + 0x70, WC);
            float acc[4], accLast[4];
            for (int r = 0; r < 4; ++r)
            {
                float e[4];
                modelApply(P, LA + 4 * r, e, acc);
                GA2T_CHECK(WA[4 * r + 0] == e[0] && WA[4 * r + 1] == e[1] && WA[4 * r + 2] == e[2] && WA[4 * r + 3] == e[3]);
                modelApply(WA, LC + 4 * r, e, acc); // the child's parent is A's world matrix
                GA2T_CHECK(WC[4 * r + 0] == e[0] && WC[4 * r + 1] == e[1] && WC[4 * r + 2] == e[2] && WC[4 * r + 3] == e[3]);
                modelApply(P, LB + 4 * r, e, accLast);
                GA2T_CHECK(WB[4 * r + 0] == e[0] && WB[4 * r + 1] == e[1] && WB[4 * r + 2] == e[2] && WB[4 * r + 3] == e[3]);
            }
            // the registers are the last node processed's (B: parent P, local LB, row 3)
            GA2T_CHECK(vecIsF(c.vu0_vf[4], P[0], P[1], P[2], P[3]) && vecIsF(c.vu0_vf[5], P[4], P[5], P[6], P[7]));
            GA2T_CHECK(vecIsF(c.vu0_vf[6], P[8], P[9], P[10], P[11]) && vecIsF(c.vu0_vf[7], P[12], P[13], P[14], P[15]));
            GA2T_CHECK(vecIsF(c.vu0_vf[8], LB[12], LB[13], LB[14], LB[15]));
            GA2T_CHECK(vecIsF(c.vu0_vf[9], WB[12], WB[13], WB[14], WB[15]));
            GA2T_CHECK(vecIsF(c.vu0_acc, accLast[0], accLast[1], accLast[2], accLast[3]));

            // D with child E and no sibling: the last node processed in program order is the child
            R5900Context &c2 = begin();
            wMat(par, P);
            wMat(nD + 0x30, LD);
            wMat(nE + 0x30, LE);
            W32(nD + 0x20, nE);
            W32(nD + 0x18, 0u);
            Axl_ConcatNodeMatrices(gptr<void>(nD), gptr<float>(par));
            float WD[16], WE[16];
            rMat(nD + 0x70, WD);
            rMat(nE + 0x70, WE);
            for (int r = 0; r < 4; ++r)
            {
                float e[4];
                modelApply(P, LD + 4 * r, e, acc);
                GA2T_CHECK(WD[4 * r + 0] == e[0] && WD[4 * r + 1] == e[1] && WD[4 * r + 2] == e[2] && WD[4 * r + 3] == e[3]);
                modelApply(WD, LE + 4 * r, e, accLast);
                GA2T_CHECK(WE[4 * r + 0] == e[0] && WE[4 * r + 1] == e[1] && WE[4 * r + 2] == e[2] && WE[4 * r + 3] == e[3]);
            }
            GA2T_CHECK(vecIsF(c2.vu0_vf[4], WD[0], WD[1], WD[2], WD[3]) && vecIsF(c2.vu0_vf[7], WD[12], WD[13], WD[14], WD[15]));
            GA2T_CHECK(vecIsF(c2.vu0_vf[8], LE[12], LE[13], LE[14], LE[15]) && vecIsF(c2.vu0_vf[9], WE[12], WE[13], WE[14], WE[15]));
            GA2T_CHECK(vecIsF(c2.vu0_acc, accLast[0], accLast[1], accLast[2], accLast[3]));
        }

        // ------------------------------------------------------------------------------------------------ Common_TestSixPlanes
        float dotModel(const float a[4], const float b[4])
        {
            float m[4];
            for (int i = 0; i < 4; ++i)
                m[i] = a[i] * b[i];
            float s = m[0] + m[1];
            s = s + m[2];
            s = s + m[3];
            return s;
        }

        void testSixPlanes()
        {
            const uint32_t pl = 0x00620000u, vec = 0x00620100u;
            const float v[4] = {1.0f, 2.0f, 3.0f, 1.0f};
            float p[6][4];
            for (int i = 0; i < 6; ++i)
            {
                p[i][0] = 0.5f * static_cast<float>(i + 1);
                p[i][1] = -0.25f * static_cast<float>(i);
                p[i][2] = 1.0f;
                p[i][3] = static_cast<float>(i) - 2.0f;
            }
            float d[6];
            for (int i = 0; i < 6; ++i)
                d[i] = dotModel(v, p[i]);
            for (int i = 0; i < 6; ++i)
                for (int j = 0; j < 4; ++j)
                    Wf(pl + 16u * i + 4u * j, p[i][j]);
            for (int j = 0; j < 4; ++j)
                Wf(vec + 4u * j, v[j]);
            float mx = d[0];
            for (int i = 1; i < 6; ++i)
                if (d[i] > mx)
                    mx = d[i];
            // limit above all the dots: all six planes are tested, 1
            {
                R5900Context &c = begin();
                GA2T_CHECK(Common_TestSixPlanes(gptr<float>(pl), gptr<float>(vec), mx + 1.0f) == 1);
                GA2T_CHECK(vecIs(c.vu0_vf[4], fb(d[5]), fb(v[1] * p[5][1]), fb(v[2] * p[5][2]), fb(v[3] * p[5][3])));
                GA2T_CHECK(vecIsF(c.vu0_vf[5], p[5][0], p[5][1], p[5][2], p[5][3]));
            }
            // limit equal to the largest dot: not "less than", so 1 still
            {
                begin();
                GA2T_CHECK(Common_TestSixPlanes(gptr<float>(pl), gptr<float>(vec), mx) == 1);
            }
            // every plane k as the first whose dot exceeds the limit
            for (int k = 0; k < 6; ++k)
            {
                R5900Context &c = begin();
                float lim = d[k] - 0.125f;
                bool earlier = false;
                int first = 0;
                for (int i = 0; i < 6; ++i)
                    if (lim < d[i])
                    {
                        earlier = true;
                        first = i;
                        break;
                    }
                GA2T_CHECK(earlier);
                GA2T_CHECK(Common_TestSixPlanes(gptr<float>(pl), gptr<float>(vec), lim) == 0);
                GA2T_CHECK(vecIsF(c.vu0_vf[5], p[first][0], p[first][1], p[first][2], p[first][3]));
                GA2T_CHECK(fb(::ga2::vu0::lane<::ga2::vu0::x>(c.vu0_vf[4])) == fb(d[first]));
            }
            // a NaN limit never compares less
            {
                begin();
                GA2T_CHECK(Common_TestSixPlanes(gptr<float>(pl), gptr<float>(vec), bf(0x7fc00000u)) == 1);
            }
        }

        // ------------------------------------------------------------------------------------------------ CSpaceSoundSourceControlKeepBase::vfn_4
        void testSoundVelocity()
        {
            const uint32_t obj = 0x00630000u, cur = 0x00630200u;
            const float P[4] = {3.0f, 4.0f, -5.5f, 1.0f}, prev[4] = {1.0f, 0.5f, 2.25f, 0.75f};
            const float dts[] = {0.5f, 0.016f, -2.0f, 0.0f};
            for (const float dt : dts)
            {
                R5900Context &c = begin();
                for (uint32_t i = 0; i < 0x80; i += 4)
                    W32(obj + i, 0xa5a5a5a5u);
                W32(obj + 0x24, 0u);
                W32(obj + 0x10, cur);
                for (int i = 0; i < 4; ++i)
                {
                    Wf(cur + 4u * i, P[i]);
                    Wf(obj + 0x30 + 4u * i, prev[i]);
                }
                CSpaceSoundSourceControlKeepBase_vfn_4(gptr<void>(obj), dt);
                const float s = (dt != 0.0f) ? 1.0f / dt : 3.402823466e+38f;
                float d[4];
                for (int i = 0; i < 4; ++i)
                {
                    d[i] = P[i] - prev[i];
                    GA2T_CHECK(R32(obj + 0x40 + 4u * i) == fb(d[i] * s));
                    GA2T_CHECK(R32(obj + 0x30 + 4u * i) == fb(P[i]));
                }
                GA2T_CHECK(R32(obj + 0x10) == cur && R32(obj + 0x24) == 0u && R32(obj + 0x20) == 0xa5a5a5a5u);
                GA2T_CHECK(vecIsF(c.vu0_vf[4], d[0], d[1], d[2], d[3]));
                GA2T_CHECK(vecIsF(c.vu0_vf[5], prev[0], prev[1], prev[2], prev[3]));
            }
            // a non-zero word at +0x24: nothing is touched
            R5900Context &c = begin();
            for (uint32_t i = 0; i < 0x80; i += 4)
                W32(obj + i, 0xa5a5a5a5u);
            W32(obj + 0x24, 1u);
            CSpaceSoundSourceControlKeepBase_vfn_4(gptr<void>(obj), 1.0f);
            bool same = true;
            for (uint32_t i = 0; i < 0x80; i += 4)
                if (i != 0x24 && R32(obj + i) != 0xa5a5a5a5u)
                    same = false;
            GA2T_CHECK(same && R32(obj + 0x24) == 1u);
            GA2T_CHECK(vecIs(c.vu0_vf[4], fb(sentinelLane(4, 0)), fb(sentinelLane(4, 1)), fb(sentinelLane(4, 2)), fb(sentinelLane(4, 3))));
        }

        // ------------------------------------------------------------------------------------------------ Game_UpdateTimedState_14a1e0
        void testTimedState()
        {
            const uint32_t obj = 0x00631000u;
            const float k = bf(0x3ea66666u);
            struct Case
            {
                uint32_t w0, w4;
                float t30, dt;
            };
            const Case cases[] = {{0, 0x1234, 0.0f, 0.1f}, {7, 0x1234, 0.1f, 0.1f},   {7, 0x1234, 0.3f, 0.1f}, {7, 0, 0.3f, 0.1f},
                                  {7, 0, 0.05f, 0.1f},     {0, 0, 0.2f, 0.1f},       {7, 0, 0.9f, 0.01f},     {0, 0, 0.0f, 0.1f},
                                  {0, 0, 0.3f, 0.1f},      {7, 0x55, 0.1f, 0.2f},    {7, 0, 0.0f, 0.0f},      {0, 0, 0.325f, 0.0f}};
            for (const Case &cs : cases)
            {
                R5900Context &c = begin();
                for (uint32_t i = 0; i < 0x60; i += 4)
                    W32(obj + i, 0xaaaaaaaau);
                W32(obj + 0, cs.w0);
                W32(obj + 4, cs.w4);
                Wf(obj + 0x30, cs.t30);
                Wf(obj + 0x3c, 1.5f);
                Wf(obj + 0x40, 0.5f);
                Wf(obj + 0x44, 0.1f);
                for (uint32_t i = 0; i < 4; ++i)
                    W32(obj + 0x20 + 4 * i, 0x11111111u * (i + 1));
                Game_UpdateTimedState_14a1e0(gptr<void>(obj), cs.dt);
                // model
                uint32_t m0 = cs.w0, m4 = cs.w4;
                float t = cs.t30;
                bool copied = false;
                if (cs.w4 != 0)
                {
                    bool take = (cs.w0 == 0);
                    if (cs.w0 != 0)
                    {
                        t = t + cs.dt;
                        take = (k <= t);
                    }
                    if (take)
                    {
                        m0 = cs.w4;
                        m4 = 0;
                        copied = true;
                        t = k;
                    }
                }
                else if (cs.w0 != 0)
                {
                    t = t - cs.dt;
                    if (t < 0.0f)
                        t = 0.0f;
                }
                const float r = ((k - t) / k) * 4.0f;
                const float cl = (r < 1.0f) ? ((r < 0.0f) ? 0.0f : r) : 1.0f;
                const float sRatio = t / k;
                const float arg = (1.0f < sRatio) ? kHalfPi : sRatio * kHalfPi;
                const float sinv = modelSin(arg);
                GA2T_CHECK(R32(obj + 0) == m0 && R32(obj + 4) == m4);
                GA2T_CHECK(R32(obj + 0x30) == fb(t));
                GA2T_CHECK(R32(obj + 0x34) == fb(cl));
                GA2T_CHECK(R32(obj + 0x38) == fb(sinv));
                for (uint32_t i = 0; i < 4; ++i)
                    GA2T_CHECK(R32(obj + 0x10 + 4 * i) == (copied ? 0x11111111u * (i + 1) : 0xaaaaaaaau));
                const float w40 = Axl_WrapAngle(0.5f + cs.dt * bf(0x3fa0d97bu));
                const float w3c = Axl_WrapAngle(1.5f + (0.1f * kTwoPi) * cs.dt);
                GA2T_CHECK(R32(obj + 0x40) == fb(w40));
                GA2T_CHECK(R32(obj + 0x3c) == fb(w3c));
                GA2T_CHECK(R32(obj + 0x44) == fb(0.1f));
                checkSinRegs(c, modelReduce(arg), kT0z, "timed");
            }
        }

        // ------------------------------------------------------------------------------------------------ Game_InitRecord_1e5c28
        void testInitRecord()
        {
            const uint32_t obj = 0x00632000u;
            R5900Context &c = begin();
            for (uint32_t i = 0; i < 0x340; i += 4)
                W32(obj + i, 0xc3c3c3c3u);
            Game_InitRecord_1e5c28(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0) == 0u && R32(obj + 4) == 0u && R32(obj + 8) == 0u && R32(obj + 12) == fb(1.0f)); // vf0 = (0, 0, 0, 1)
            GA2T_CHECK(R32(obj + 0x10) == 0u);
            bool zero = true;
            for (uint32_t i = 0x14; i < 0x314; i += 4)
                zero = zero && R32(obj + i) == 0u;
            GA2T_CHECK(zero);
            GA2T_CHECK(R32(obj + 0x314) == 0u && R32(obj + 0x318) == 0xffffffffu && R32(obj + 0x31c) == fb(20.0f));
            GA2T_CHECK(R32(obj + 0x320) == fb(3.25f) && R32(obj + 0x324) == 0u && R32(obj + 0x328) == 0xffffffffu);
            GA2T_CHECK(R32(obj + 0x32c) == 0xc3c3c3c3u);
            // vf0 is read from the context: a context with another vf0 stores that
            c.vu0_vf[0] = mkf(1.0f, 2.0f, 3.0f, 4.0f);
            Game_InitRecord_1e5c28(gptr<void>(obj + 0x4)); // low address bits are ignored by sqc2: the quadword goes to obj
            GA2T_CHECK(R32(obj + 0) == fb(1.0f) && R32(obj + 4) == fb(2.0f) && R32(obj + 8) == fb(3.0f) && R32(obj + 12) == fb(4.0f));
        }

        // ------------------------------------------------------------------------------------------------ Axl_SetupProjectionMatrices
        void testProjection()
        {
            const uint32_t obj = 0x00640000u;
            const float A = 1.5f, B = 0.75f, C = 2.0f, D = 3.0f, E = -4.0f, F = 10.0f, G = -6.0f, H = 0.5f, I = 100.0f;
            const float CX = 320.0f, CY = 224.0f;
            for (uint32_t i = 0; i < 0x100; i += 4)
                W32(obj + i, 0xabababu);
            R5900Context &c = begin();
            Wf(kData_ProjCenterX, CX);
            Wf(kData_ProjCenterY, CY);
            Wf(kData_ProjNear, -1.0f);
            Wf(kData_ProjFar, -1.0f);
            Axl_SetupProjectionMatrices(gptr<void>(obj), A, B, C, D, E, F, G, H, I);
            float e[0xd0 / 4];
            for (int i = 0; i < 0xd0 / 4; ++i)
                e[i] = 0.0f;
            for (int m = 0; m < 3; ++m)
                for (int d = 0; d < 4; ++d)
                    e[m * 16 + d * 5] = 1.0f;
            const float k = I - H;
            auto set = [&](uint32_t off, float v) { e[off / 4] = v; };
            set(0x00, B * A);
            set(0x14, C * A);
            set(0x28, (F - G) / k);
            set(0x30, D);
            set(0x34, E);
            set(0x38, (G * I - F * H) / k);
            set(0x3c, 1.0f);
            set(0x40, (B * A) / CX);
            set(0x54, (C * A) / CY);
            set(0x68, 2.0f / k);
            set(0x78, (-I - H) / k);
            set(0x7c, 1.0f);
            set(0x80, CX);
            set(0x94, CY);
            set(0xa8, (F - G) * 0.5f);
            set(0xb0, D);
            set(0xb4, E);
            set(0xb8, (G + F) * 0.5f);
            set(0xbc, 1.0f);
            set(0xc0, k / (CX + CX));
            set(0xc4, k / (CY + CY));
            set(0xc8, (I + H) * 0.5f);
            set(0xcc, k * 0.5f);
            bool ok = true;
            for (int i = 0; i < 0xd0 / 4; ++i)
                if (R32(obj + 4u * i) != fb(e[i]))
                    ok = false;
            GA2T_CHECK(ok);
            GA2T_CHECK(R32(obj + 0xd0) == 0xabababu);
            GA2T_CHECK(R32(kData_ProjNear) == fb(H) && R32(kData_ProjFar) == fb(I));
            GA2T_CHECK(R32(kData_ProjCenterX) == fb(CX) && R32(kData_ProjCenterY) == fb(CY));
            // the last unit matrix (obj + 0x80) left vf4..vf7 as sceVu0UnitMatrix does
            GA2T_CHECK(vecIsF(c.vu0_vf[4], 0.0f, 0.0f, 0.0f, 1.0f) && vecIsF(c.vu0_vf[7], 1.0f, 0.0f, 0.0f, 0.0f));
        }

        // ------------------------------------------------------------------------------------------------ Axl_InitVecRecord_*
        void testVecRecords()
        {
            const uint32_t obj = 0x00641000u;
            const uint32_t c0 = 0x3f800000u, c1 = 0x40000000u, c2 = 0xc0400000u, c3 = 0x40800000u;
            auto fillConst = [&](uint32_t addr) {
                ::ga2::store<uint32_t>(addr + 0, c0);
                ::ga2::store<uint32_t>(addr + 4, c1);
                ::ga2::store<uint32_t>(addr + 8, c2);
                ::ga2::store<uint32_t>(addr + 12, c3);
            };
            auto q = [&](uint32_t off, uint32_t x, uint32_t y, uint32_t z, uint32_t w) {
                return R32(obj + off) == x && R32(obj + off + 4) == y && R32(obj + off + 8) == z && R32(obj + off + 12) == w;
            };
            auto prep = [&]() {
                R5900Context &c = begin();
                for (uint32_t i = 0; i < 0x80; i += 4)
                    W32(obj + i, 0xcdcdcdcdu);
                fillConst(kData_DefaultVecA);
                fillConst(kData_DefaultVecB);
                fillConst(kData_DefaultVecC);
                return &c;
            };
            const uint32_t one = 0x3f800000u;
            {
                prep();
                Axl_InitVecRecord_23c940(gptr<void>(obj));
                GA2T_CHECK(R32(obj + 0) == 0u && R32(obj + 4) == one && R32(obj + 8) == 0xcdcdcdcdu && R32(obj + 12) == 0xcdcdcdcdu);
                GA2T_CHECK(q(0x10, 0, 0, 0, one) && q(0x20, 0, 0, 0, one) && q(0x30, c0, c1, c2, c3) && q(0x40, 0, 0, 0, one));
                GA2T_CHECK(R32(obj + 0x50) == 0xcdcdcdcdu);
            }
            {
                prep();
                Axl_InitVecRecord_23c9d0(gptr<void>(obj));
                GA2T_CHECK(q(0, c0, c1, c2, c3) && R32(obj + 0x10) == 0u && R32(obj + 0x14) == 0u);
                GA2T_CHECK(R32(obj + 0x18) == 0xcdcdcdcdu && R32(obj + 0x1c) == 0xcdcdcdcdu);
            }
            {
                R5900Context &c = *prep();
                Axl_InitVecRecord_23ca18(gptr<void>(obj));
                GA2T_CHECK(R32(obj + 0) == 0u && R32(obj + 4) == 0xcdcdcdcdu && R32(obj + 8) == 0xcdcdcdcdu);
                GA2T_CHECK(q(0x10, 0, 0, 0, one) && q(0x20, 0, 0, 0, one) && q(0x30, c0, c1, c2, c3));
                GA2T_CHECK(q(0x40, one, 0, 0, 0) && q(0x50, 0, one, 0, 0) && q(0x60, 0, 0, one, 0) && q(0x70, 0, 0, 0, one));
                GA2T_CHECK(vecIsF(c.vu0_vf[4], 0.0f, 0.0f, 0.0f, 1.0f) && vecIsF(c.vu0_vf[7], 1.0f, 0.0f, 0.0f, 0.0f));
            }
        }

        // ------------------------------------------------------------------------------------------------ Common_InitViewParams, Common_UpdateFocalScale
        float u2f(uint32_t v)
        {
            if (static_cast<int32_t>(v) < 0)
            {
                const float f = static_cast<float>(static_cast<int32_t>((v & 1u) | (v >> 1)));
                return f + f;
            }
            return static_cast<float>(static_cast<int32_t>(v));
        }

        void testView()
        {
            const uint32_t obj = 0x00650000u;
            const gptr<void> st = Axl_GetStateMember();
            const uint32_t sa = st.addr;
            const uint32_t words[][4] = {{640u, 448u, 1280u, 896u}, {0x80000001u, 0xfffffff0u, 0x80000000u, 0x90000003u}, {1u, 2u, 3u, 4u}};
            for (const auto &w : words)
            {
                R5900Context &c = begin();
                W32(sa + 0x08, w[0]);
                W32(sa + 0x0c, w[1]);
                W32(sa + 0x18, w[2]);
                W32(sa + 0x1c, w[3]);
                Wf(sa + 0x30, 2.0f);
                for (uint32_t i = 0; i < 0xe0; i += 4)
                    W32(obj + i, 0xe1e1e1e1u);
                Common_InitViewParams(gptr<void>(obj));
                GA2T_CHECK(R32(obj + 0x08) == fb(-20.0f) && R32(obj + 0x04) == fb(-2.0f) && R32(obj + 0xa0) == 0x3f860a91u);
                GA2T_CHECK(R32(obj + 0xa4) == fb(1.0f) && R32(obj + 0xac) == fb(1.0f) && R32(obj + 0xa8) == fb(16777214.0f));
                GA2T_CHECK(R32(obj + 0xb0) == fb(100000.0f) && R32(obj + 0xb4) == fb(2048.0f) && R32(obj + 0xb8) == fb(2048.0f));
                GA2T_CHECK(R32(obj + 0xc8) == kData_Block_2d3f98);
                GA2T_CHECK(R32(obj + 0x00) == 0u && R32(obj + 0x0c) == 0u && R32(obj + 0x10) == 0u);
                GA2T_CHECK(R32(obj + 0x14) == 0u && R32(obj + 0x18) == 0u && R32(obj + 0x1c) == 0u);
                const float r0 = (1.0f / 2.0f) * (u2f(w[0]) / u2f(w[2]));
                const float r1 = 1.0f * (u2f(w[1]) / u2f(w[3]));
                GA2T_CHECK(R32(obj + 0xc0) == fb(r0) && R32(obj + 0xc4) == fb(r1));
                // the focal scale: Libc_tanf is the original's callee, so the expected value uses it too
                const float focal = (u2f(w[3]) * 0.5f) / Libc_tanf(bf(0x3f860a91u) * 0.5f);
                GA2T_CHECK(R32(obj + 0xbc) == fb(focal));
                // the unit matrix at +0x20
                bool unit = true;
                for (int r = 0; r < 4; ++r)
                    for (int col = 0; col < 4; ++col)
                        unit = unit && R32(obj + 0x20 + 16u * r + 4u * col) == fb(r == col ? 1.0f : 0.0f);
                GA2T_CHECK(unit);
                GA2T_CHECK(R32(obj + 0x60) == 0xe1e1e1e1u);
                GA2T_CHECK(vecIsF(c.vu0_vf[4], 0.0f, 0.0f, 0.0f, 1.0f) && vecIsF(c.vu0_vf[5], 0.0f, 0.0f, 1.0f, 0.0f));
                GA2T_CHECK(vecIsF(c.vu0_vf[6], 0.0f, 1.0f, 0.0f, 0.0f) && vecIsF(c.vu0_vf[7], 1.0f, 0.0f, 0.0f, 0.0f));
            }
            // Common_UpdateFocalScale alone, with a field of view and a word that are not the defaults
            {
                begin();
                W32(sa + 0x1c, 0x80000001u);
                Wf(obj + 0xa0, 1.2f);
                Common_UpdateFocalScale(gptr<void>(obj));
                const float expect = (u2f(0x80000001u) * 0.5f) / Libc_tanf(1.2f * 0.5f);
                GA2T_CHECK(R32(obj + 0xbc) == fb(expect));
                W32(sa + 0x1c, 480u);
                Common_UpdateFocalScale(gptr<void>(obj));
                GA2T_CHECK(R32(obj + 0xbc) == fb((480.0f * 0.5f) / Libc_tanf(1.2f * 0.5f)));
            }
        }

        void testViewScreenSetup()
        {
            const uint32_t obj = 0x00642000u;
            const float A = 1.5f, B = 0.75f, C = 2.0f, D = 3.0f, E = -4.0f, F = 10.0f, G = -6.0f, H = 0.5f, I = 100.0f;
            const float CX = 320.0f, CY = 224.0f;
            for (uint32_t i = 0; i < 0x100; i += 4)
                W32(obj + i, 0xabababu);
            begin();
            Wf(kData_ProjCenterX, CX);
            Wf(kData_ProjCenterY, CY);
            Axl_SetupViewScreenMatrices(gptr<void>(obj), A, B, C, D, E, F, G, H, I);
            GA2T_CHECK(R32(kStack-0x80u)==fb(I));
            GA2T_CHECK(R32(kStack-0x120u)==fb(B));
            GA2T_CHECK(R32(kStack-0x120u+0x14u)==fb(C));
            GA2T_CHECK(R32(kStack-0x120u+0x30u)==fb(D));
            GA2T_CHECK(R32(kStack-0x120u+0x34u)==fb(E));
            // the matrix at +0 is sceVu0ViewScreenMatrix's output, which that function's own tests cover: here it is checked
            // against the callee (same arguments into a separate buffer)
            const uint32_t ref = 0x00642200u;
            Axl_SetupViewScreenMatrices(gptr<void>(ref), A, B, C, D, E, F, G, H, I);
            const float k = I - H;
            auto chk = [&](uint32_t off, float v) { return R32(obj + off) == fb(v); };
            GA2T_CHECK(chk(0x6c, 1.0f) && R32(obj + 0x7c) == 0u && chk(0x78, (I * H * -2.0f) / k) && chk(0x68, (I + H) / k));
            GA2T_CHECK(chk(0x40, A / CX) && chk(0x54, A / CY) && chk(0x80, B * CX) && chk(0x94, C * CY));
            GA2T_CHECK(chk(0xa8, (F - G) * 0.5f) && chk(0xb0, D) && chk(0xb4, E) && chk(0xb8, (G + F) * 0.5f) && chk(0xbc, 1.0f));
            GA2T_CHECK(chk(0xc0, k / (CX + CX)) && chk(0xc4, k / (CY + CY)) && chk(0xc8, (I + H) * 0.5f) && chk(0xcc, k * 0.5f));
            GA2T_CHECK(R32(kData_ProjNear) == fb(H) && R32(kData_ProjFar) == fb(I));
            // matrices 1 and 2 keep unit elements where nothing is stored (+0x44 .. +0x50, +0x84 .. +0x90)
            GA2T_CHECK(chk(0x4c, 0.0f) && chk(0x44, 0.0f) && chk(0x84, 0.0f) && chk(0x88, 0.0f));
            bool same = true;
            for (uint32_t i = 0; i < 0x10; i += 4)
                same = same && R32(obj + i) == R32(ref + i);
            GA2T_CHECK(same);
        }
    } // namespace

    int runN5D()
    {
        installArena();
        const int before = counters().failures;
        testSinCos();
        testNormalize();
        testQuaternions();
        testNodeTree();
        testSixPlanes();
        testSoundVelocity();
        testTimedState();
        testInitRecord();
        testProjection();
        testViewScreenSetup();
        testVecRecords();
        testView();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
