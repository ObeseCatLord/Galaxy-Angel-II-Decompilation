// Art-free tests of the N6 group A natives (compiled once per disc): the VU0/MMI matrix helpers against a float model with the
// original's operation order, _getRef0 against a transcription of its decompilation over random arguments, the list, pool and
// table functions against hand-built objects, and the small accessors. The functions that store to hardware registers
// (Gs_StartGifChain, the kick path of Gs_UploadBlitImage) and the Cg paths of Game_HideCgObjects are only exercised by the
// lockstep harness. The real check against the original code is the lockstep harness (L1).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/fpu.h"
#include "test_support.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        // the data of the discs lies below 0x00900000; the test objects are above
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kHeap = 0x00d00000u;
        constexpr uint32_t kOut = 0x00e00000u;
        constexpr uint32_t kStack = 0x01f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint32_t v) { const uint16_t x = static_cast<uint16_t>(v); std::memcpy(mem(a), &x, 2); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint32_t v) { *mem(a) = static_cast<uint8_t>(v); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float bf(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        uint32_t putStr(uint32_t a, const std::string &s)
        {
            for (size_t i = 0; i < s.size(); ++i)
                W8(a + static_cast<uint32_t>(i), static_cast<uint8_t>(s[i]));
            W8(a + static_cast<uint32_t>(s.size()), 0);
            return a + static_cast<uint32_t>(s.size()) + 1;
        }
        std::string getStr(uint32_t a)
        {
            std::string s;
            while (R8(a) != 0)
                s.push_back(static_cast<char>(R8(a++)));
            return s;
        }
        void clear(uint32_t a, uint32_t n) { std::memset(mem(a), 0, n); }
        bool same(uint32_t a, uint32_t b, uint32_t n) { return std::memcmp(mem(a), mem(b), n) == 0; }

        R5900Context &begin()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            return c;
        }
        bool lanesAre(__m128 v, float x, float y, float z, float w)
        {
            uint32_t l[4];
            std::memcpy(l, &v, 16);
            return l[0] == fb(x) && l[1] == fb(y) && l[2] == fb(z) && l[3] == fb(w);
        }

        // ------------------------------------------------------------------------------------ rigid inverse model
        struct Inv
        {
            float c0[4], c1[4], c2[4]; // the transposed rows (w lanes 0)
            float t[4];                // the translation row: -(c0*x + c1*y + c2*z) in xyz, w of row 3
            float acc[3];
        };
        // m: 16 floats (rows 0-3). The operation order of the original: acc = c0*x; acc += c1*y; r = acc + c2*z; r = 0 - r.
        Inv modelInv(const float *m)
        {
            Inv r;
            for (int i = 0; i < 4; ++i)
            {
                r.c0[i] = i < 3 ? m[i * 4 + 0] : 0.0f;
                r.c1[i] = i < 3 ? m[i * 4 + 1] : 0.0f;
                r.c2[i] = i < 3 ? m[i * 4 + 2] : 0.0f;
            }
            const float x = m[12], y = m[13], z = m[14];
            // vsub.xyz vf4 = vf4 - vf4: 0 for finite values, NaN for an infinity
            const float zx = x - x, zy = y - y, zz = z - z;
            r.c0[3] = zx;
            r.c1[3] = zy;
            r.c2[3] = zz;
            for (int i = 0; i < 3; ++i)
            {
                float a = r.c0[i] * x;
                r.acc[i] = a;
                a = a + r.c1[i] * y;
                r.acc[i] = a;
                const float s = a + r.c2[i] * z;
                const float zero = i == 0 ? zx : i == 1 ? zy : zz;
                r.t[i] = zero - s;
            }
            r.t[3] = m[15];
            return r;
        }
        void putMatrix(uint32_t a, const float *m)
        {
            for (int i = 0; i < 16; ++i)
                WF(a + 4u * i, m[i]);
        }
        void randomMatrix(Rng &rng, float *m)
        {
            for (int i = 0; i < 16; ++i)
                m[i] = (static_cast<int32_t>(rng.below(2001)) - 1000) * 0.037f;
            m[15] = 1.0f;
        }

        void checkInvRegs(R5900Context &c, const float *m, const Inv &r, bool vf45Final, bool accW = true)
        {
            GA2T_CHECK(lanesAre(c.vu0_vf[6], r.c0[0], r.c0[1], r.c0[2], r.c0[3]));
            GA2T_CHECK(lanesAre(c.vu0_vf[7], r.c1[0], r.c1[1], r.c1[2], r.c1[3]));
            GA2T_CHECK(lanesAre(c.vu0_vf[8], r.c2[0], r.c2[1], r.c2[2], r.c2[3]));
            GA2T_CHECK(lanesAre(c.vu0_vf[9], m[12] - m[12], m[13] - m[13], m[14] - m[14], m[15]));
            if (vf45Final)
            {
                GA2T_CHECK(lanesAre(c.vu0_vf[4], r.t[0], r.t[1], r.t[2], r.t[3]));
                GA2T_CHECK(lanesAre(c.vu0_vf[5], m[12], m[13], m[14], m[15]));
            }
            // ACC: xyz of the last multiply-accumulate (c0*x + c1*y), w as before (0)
            uint32_t al[4];
            std::memcpy(al, &c.vu0_acc, 16);
            GA2T_CHECK(al[0] == fb(r.acc[0]) && al[1] == fb(r.acc[1]) && al[2] == fb(r.acc[2]));
            if (accW)
                GA2T_CHECK(al[3] == 0u);
        }

        void testSetMatrixSource()
        {
            Rng rng(11);
            for (int k = 0; k < 20; ++k)
            {
                R5900Context &c = begin();
                float m[16];
                randomMatrix(rng, m);
                putMatrix(kHeap, m);
                for (uint32_t i = 0; i < 0x40; i += 4)
                    W32(kObj + i, 0xa5a5a5a5u + i);
                const uint32_t mode = k % 5 == 0 ? 0u : 1u + static_cast<uint32_t>(k);
                if (k % 5 == 0)
                {
                    Common_SetMatrixSource(gptr<void>(kObj), gptr<void>(kHeap), 0u);
                    const Inv r = modelInv(m);
                    GA2T_CHECK(R32(kObj + 0) == fb(r.t[0]) && R32(kObj + 4) == fb(r.t[1]) && R32(kObj + 8) == fb(r.t[2]) && R32(kObj + 12) == fb(r.t[3]));
                    GA2T_CHECK(R32(kObj + 0x10) == 0u && R32(kObj + 0x14) == 0u && R32(kObj + 0x18) == 0u);
                    GA2T_CHECK(R32(kObj + 0x1c) == 0xa5a5a5a5u + 0x1cu);
                    GA2T_CHECK(R32(kObj + 0x20) == kHeap && R32(kObj + 0x24) == 0u);
                    checkInvRegs(c, m, r, true);
                }
                else
                {
                    const __m128 vf4 = c.vu0_vf[4];
                    Common_SetMatrixSource(gptr<void>(kObj), gptr<void>(kHeap), mode);
                    for (uint32_t i = 0; i < 0x20; i += 4)
                        GA2T_CHECK(R32(kObj + i) == 0xa5a5a5a5u + i);
                    GA2T_CHECK(R32(kObj + 0x20) == kHeap && R32(kObj + 0x24) == mode);
                    GA2T_CHECK(R32(kObj + 0x28) == 0xa5a5a5a5u + 0x28u);
                    GA2T_CHECK(std::memcmp(&vf4, &c.vu0_vf[4], 16) == 0); // no VU0 register touched
                }
            }
            // (an infinity in the translation gives NaN lanes whose payloads the host model does not predict: left to L1)
        }

        void testUpdateMatrixSource()
        {
            Rng rng(12);
            for (int k = 0; k < 20; ++k)
            {
                R5900Context &c = begin();
                float m[16];
                randomMatrix(rng, m);
                putMatrix(kHeap, m);
                float old[4];
                for (int i = 0; i < 4; ++i)
                {
                    old[i] = (static_cast<int32_t>(rng.below(2001)) - 1000) * 0.11f;
                    WF(kObj + 4u * i, old[i]);
                    WF(kObj + 0x10 + 4u * i, 77.0f + i);
                }
                W32(kObj + 0x20, kHeap);
                const bool velocity = k % 4 != 3;
                W32(kObj + 0x24, velocity ? 0u : 5u);
                const float dt = k == 1 ? 0.0f : (k == 2 ? -0.5f : 0.0166667f * static_cast<float>(1 + k));
                Common_UpdateMatrixSource(gptr<void>(kObj), dt);
                const Inv r = modelInv(m);
                GA2T_CHECK(R32(kObj + 0) == fb(r.t[0]) && R32(kObj + 4) == fb(r.t[1]) && R32(kObj + 8) == fb(r.t[2]) && R32(kObj + 12) == fb(r.t[3]));
                if (velocity)
                {
                    const float inv = ::ga2::fdivS(1.0f, dt);
                    float diff[4];
                    for (int i = 0; i < 4; ++i)
                        diff[i] = r.t[i] - old[i];
                    for (int i = 0; i < 4; ++i)
                        GA2T_CHECK(R32(kObj + 0x10 + 4u * i) == fb(diff[i] * inv));
                    GA2T_CHECK(lanesAre(c.vu0_vf[4], diff[0], diff[1], diff[2], diff[3]));
                    GA2T_CHECK(lanesAre(c.vu0_vf[5], old[0], old[1], old[2], old[3]));
                    checkInvRegs(c, m, r, false);
                }
                else
                {
                    for (int i = 0; i < 4; ++i)
                        GA2T_CHECK(RF(kObj + 0x10 + 4u * i) == 77.0f + i);
                    checkInvRegs(c, m, r, true);
                }
                GA2T_CHECK(R32(kObj + 0x20) == kHeap);
            }
        }

        void testCamera()
        {
            Rng rng(13);
            for (int k = 0; k < 8; ++k)
            {
                R5900Context &c = begin();
                // position, angles at +0x10, +0x14, +0x18 (x, y, z)
                for (int i = 0; i < 4; ++i)
                    WF(kObj + 4u * i, (static_cast<int32_t>(rng.below(2001)) - 1000) * 0.05f);
                WF(kObj + 0x10, (static_cast<int32_t>(rng.below(1000)) - 500) * 0.003f);
                WF(kObj + 0x14, (static_cast<int32_t>(rng.below(1000)) - 500) * 0.003f);
                WF(kObj + 0x18, (static_cast<int32_t>(rng.below(1000)) - 500) * 0.003f);
                for (uint32_t i = 0x20; i < 0xa0; i += 4)
                    W32(kObj + i, 0xdeadbeefu);
                // the same steps on a copy through the libvu0 natives: the view matrix at +0x20 is unit, translated by -position,
                // then rotated about Y, X and Z by the negated angles
                const uint32_t ref = kOut;
                for (uint32_t i = 0; i < 0x20; i += 4)
                    W32(ref + i, 0);
                // the unit matrix the original builds from vf0 = (0,0,0,1), and the VU0 registers it leaves
                for (uint32_t i = 0; i < 16; ++i)
                    WF(ref + 0x20 + 4u * i, (i % 5 == 0) ? 1.0f : 0.0f);
                c.vu0_vf[4] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                c.vu0_vf[5] = _mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f);
                c.vu0_vf[6] = _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f);
                c.vu0_vf[7] = _mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f);
                Vu0_ScaleVector(gptr<float>(ref), gptr<float>(kObj), -1.0f);
                sceVu0TransMatrix(gptr<float>(ref + 0x20), gptr<float>(ref + 0x20), gptr<float>(ref));
                sceVu0RotMatrixY(gptr<float>(ref + 0x20), gptr<float>(ref + 0x20), -RF(kObj + 0x14));
                sceVu0RotMatrixX(gptr<float>(ref + 0x20), gptr<float>(ref + 0x20), -RF(kObj + 0x10));
                sceVu0RotMatrixZ(gptr<float>(ref + 0x20), gptr<float>(ref + 0x20), -RF(kObj + 0x18));
                float m[16];
                for (int i = 0; i < 16; ++i)
                    m[i] = RF(ref + 0x20 + 4u * i);
                begin();
                CCamera_vfn_3(gptr<void>(kObj));
                R5900Context &c2 = *::ga2::g_env.ctx;
                GA2T_CHECK(same(kObj + 0x20, ref + 0x20, 0x40));
                const Inv r = modelInv(m);
                GA2T_CHECK(R32(kObj + 0x60) == fb(r.c0[0]) && R32(kObj + 0x64) == fb(r.c0[1]) && R32(kObj + 0x68) == fb(r.c0[2]) && R32(kObj + 0x6c) == fb(r.c0[3]));
                GA2T_CHECK(R32(kObj + 0x70) == fb(r.c1[0]) && R32(kObj + 0x74) == fb(r.c1[1]) && R32(kObj + 0x78) == fb(r.c1[2]));
                GA2T_CHECK(R32(kObj + 0x80) == fb(r.c2[0]) && R32(kObj + 0x84) == fb(r.c2[1]) && R32(kObj + 0x88) == fb(r.c2[2]));
                GA2T_CHECK(R32(kObj + 0x90) == fb(r.t[0]) && R32(kObj + 0x94) == fb(r.t[1]) && R32(kObj + 0x98) == fb(r.t[2]) && R32(kObj + 0x9c) == fb(r.t[3]));
                checkInvRegs(c2, m, r, true, false);
                (void)c;
            }
        }

        // ------------------------------------------------------------------------------------ _getRef0
        // The decompilation of the original (Ghidra, checked against the listing) over a flat int array view of the arena.
        struct RefModel
        {
            int32_t rd(uint32_t a) { return static_cast<int32_t>(R32(a)); }
            void wr(uint32_t a, int32_t v) { W32(a, static_cast<uint32_t>(v)); }
            void run(uint32_t p1, uint32_t pic, int32_t p3, int32_t p4, int32_t p5, int32_t p6, int32_t p7, int32_t p8, int32_t p9,
                     int32_t p10, int32_t p11, int32_t p12, uint32_t tabA, uint32_t tabB)
            {
                int32_t iVar6 = rd(p1 + 0x820);
                int32_t iVar3 = iVar6 * 0x140;
                const int32_t iVar4 = rd(p1 + 0x830);
                const int32_t iVar1 = rd(p1 + 0x6cc + static_cast<uint32_t>(iVar3));
                iVar3 = static_cast<int32_t>(p1) + iVar3 + 0x5a0;
                const int32_t iVar7 = (p9 >> 1) + p7;
                const uint32_t piVar11 = static_cast<uint32_t>(iVar3 + iVar1 * 0x1c + 0xb8);
                const uint32_t piVar10 = static_cast<uint32_t>(iVar3 + iVar1 * 0x1c + 0x48);
                iVar3 = p10 >> 1;
                if (p11 != 0)
                    iVar3 = iVar3 << 1;
                int32_t iVar9 = iVar3 + p8 + p5 + p3;
                iVar3 = rd(pic + 0x10);
                const int32_t iVar14 = iVar7 >> 4;
                int32_t iVar13 = rd(pic);
                const int32_t iVar15 = iVar9 >> 4;
                int32_t iVar5 = iVar14 * iVar3 + iVar15;
                const int32_t iVar12 = iVar13 + iVar5 * 0x180;
                wr(piVar10 + 4, iVar7 + iVar14 * -0x10);
                iVar13 = (iVar5 + iVar3) * 0x180 + iVar13;
                iVar6 = static_cast<int32_t>(p1) + iVar1 * 4 + iVar6 * 0x140;
                iVar9 = iVar9 + iVar15 * -0x10;
                wr(static_cast<uint32_t>(iVar6) + 0x5a8, iVar12);
                wr(static_cast<uint32_t>(iVar6) + 0x5b8, iVar13);
                wr(piVar10, iVar4 + (p4 + p5) * 0x20);
                const int sh = p11 & 0x1f;
                if ((p10 & 1) == 0)
                {
                    if (iVar9 + (p6 << sh) < 0x11)
                    {
                        wr(piVar10 + 8, p6);
                        wr(piVar10 + 12, 0);
                    }
                    else
                    {
                        iVar6 = (0x10 >> sh) - (iVar9 >> sh);
                        wr(piVar10 + 8, iVar6);
                        wr(piVar10 + 12, p6 - iVar6);
                    }
                }
                else if (iVar9 + (p6 << sh) < 0x10)
                {
                    wr(piVar10 + 8, p6);
                    wr(piVar10 + 12, 0);
                }
                else
                {
                    iVar6 = ((0x10 >> sh) - (iVar9 >> sh)) + -1;
                    wr(piVar10 + 8, iVar6);
                    wr(piVar10 + 12, p6 - iVar6);
                }
                if (rd(p1 + 0x87c) == 0)
                {
                    iVar6 = rd(static_cast<uint32_t>(rd(p1 + 0x820) * 0x140) + p1 + 0x5a0) + iVar1 * 0x600;
                    wr(piVar10 + 0x14, iVar6 + iVar9 * 0x10);
                    wr(piVar10 + 0x18, iVar6 + iVar9 * 0x10 + 0x300);
                }
                else
                {
                    wr(piVar10 + 0x18, iVar13 + iVar9 * 0x10);
                    wr(piVar10 + 0x14, iVar12 + iVar9 * 0x10);
                    iVar6 = iVar12;
                }
                const int32_t q6 = p6 >> 1;
                const int32_t q5 = p5 >> 1;
                wr(piVar10 + 0x10, 0x10 << sh);
                const int32_t uVar9 = p9, uVar10 = p10;
                const int32_t jVar7 = ((uVar9 - (uVar9 >> 0x1f)) >> 2) + (p7 >> 1);
                iVar3 = (uVar10 - (uVar10 >> 0x1f)) >> 2;
                if (p11 == 0)
                    iVar3 = iVar3 + (p8 >> 1) + q5 + p3;
                else
                    iVar3 = iVar3 * 2 + (p8 >> 1) + q5 + p3;
                iVar5 = jVar7 >> 3;
                iVar9 = iVar3 + (iVar3 >> 3) * -8;
                const int32_t uVar8 = (p10 / 2) & 1;
                wr(piVar11 + 4, jVar7 + iVar5 * -8);
                wr(piVar11, iVar4 + (p4 + q5) * 0x10 + 0x200);
                bool skipZero = false;
                if (uVar8 == 0)
                {
                    if (8 < iVar9 + (q6 << sh))
                    {
                        const int32_t i4 = (8 >> sh) - (iVar9 >> sh);
                        wr(piVar11 + 8, i4);
                        wr(piVar11 + 12, q6 - i4);
                        skipZero = true;
                    }
                    else
                        wr(piVar11 + 8, q6);
                }
                else
                {
                    if (7 < iVar9 + (q6 << sh))
                    {
                        const int32_t i4 = ((8 >> sh) - (iVar9 >> sh)) + -1;
                        wr(piVar11 + 8, i4);
                        wr(piVar11 + 12, q6 - i4);
                        skipZero = true;
                    }
                    else
                        wr(piVar11 + 8, q6);
                }
                if (!skipZero)
                    wr(piVar11 + 12, 0);
                const int32_t i4o = ((iVar5 - iVar14) * 2 + ((iVar3 >> 3) - iVar15)) * 0x180;
                if (rd(p1 + 0x87c) == 0)
                {
                    wr(piVar11 + 0x18, iVar6 + i4o + iVar9 * 8 + 0x400);
                    wr(piVar11 + 0x14, iVar6 + i4o + iVar9 * 8 + 0x100);
                }
                else
                {
                    int32_t c6 = iVar9 * 8 + 0x100;
                    if (static_cast<uint32_t>(i4o + c6) < 0x301u)
                        c6 = iVar12 + i4o + c6;
                    else
                        c6 = iVar13 + i4o + c6 + -0x300;
                    wr(piVar11 + 0x14, c6);
                    wr(piVar11 + 0x18, iVar13 + i4o + iVar9 * 8 + 0x100);
                }
                wr(piVar11 + 0x10, 8 << sh);
                iVar6 = rd(p1 + 0x820) * 0x140;
                const uint32_t piVar10b = p1 + 0x6cc + static_cast<uint32_t>(iVar6);
                const uint32_t pbase = static_cast<uint32_t>(static_cast<int32_t>(p1) + iVar1 * 4 + iVar6);
                const int32_t cnt = rd(piVar10b);
                wr(pbase + 0x5c8, rd(tabA + static_cast<uint32_t>(((p12 << 2) | ((p9 & 1) << 1) | (p10 & 1)) * 4)));
                const int32_t fnB = rd(tabB + static_cast<uint32_t>(((p12 << 2) | (((p9 / 2) & 1) << 1) | uVar8) * 4));
                wr(piVar10b, cnt + 1);
                wr(pbase + 0x5d8, fnB);
            }
        };

        void testGetRef0()
        {
            Rng rng(14);
            const uint32_t ctx = kObj, pic = kHeap;
            const uint32_t span = 0xa00;
            for (uint32_t i = 0; i < 8; ++i)
            {
                W32(kData_MpegRef0FuncsA + 4u * i, 0xa000u + i * 0x10u);
                W32(kData_MpegRef0FuncsB + 4u * i, 0xb000u + i * 0x10u);
            }
            W32(pic, 0x01000000u);
            W32(pic + 0x10, 22);
            std::vector<uint8_t> before(span), expect(span), got(span);
            int varieties = 0;
            for (int k = 0; k < 6000; ++k)
            {
                begin();
                for (uint32_t i = 0; i < span; i += 4)
                    W32(ctx + i, 0x10000000u + rng.below(0x1000) * 0x10u + i);
                const int32_t row = static_cast<int32_t>(rng.below(2));
                W32(ctx + 0x820, static_cast<uint32_t>(row));
                W32(ctx + 0x830, rng.below(0x10000) * 0x20u);
                W32(ctx + 0x87c, rng.below(2));
                W32(ctx + 0x6cc + static_cast<uint32_t>(row) * 0x140, rng.below(4));
                W32(ctx + 0x5a0 + static_cast<uint32_t>(row) * 0x140, 0x02000000u + rng.below(0x100) * 0x100u);
                const int32_t p3 = static_cast<int32_t>(rng.below(48)) - 8;
                const int32_t p4 = static_cast<int32_t>(rng.below(60));
                const int32_t p5 = static_cast<int32_t>(rng.below(48)) - 8;
                const int32_t p6 = static_cast<int32_t>(rng.below(20));
                const int32_t p7 = static_cast<int32_t>(rng.below(64)) - 16;
                const int32_t p8 = static_cast<int32_t>(rng.below(64)) - 16;
                const int32_t p9 = static_cast<int32_t>(rng.below(90)) - 30;
                const int32_t p10 = static_cast<int32_t>(rng.below(90)) - 30;
                const int32_t p11 = static_cast<int32_t>(rng.below(3)) + (rng.below(8) == 0 ? 32 : 0);
                const int32_t p12 = static_cast<int32_t>(rng.below(2));
                std::memcpy(before.data(), mem(ctx), span);
                RefModel model;
                model.run(ctx, pic, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, kData_MpegRef0FuncsA, kData_MpegRef0FuncsB);
                std::memcpy(expect.data(), mem(ctx), span);
                std::memcpy(mem(ctx), before.data(), span);
                Mpeg_getRef0(gptr<void>(ctx), gptr<void>(pic), p3, p4, p5, p6, p7, p8, p9, p10, p11, p12);
                std::memcpy(got.data(), mem(ctx), span);
                if (got != expect)
                {
                    GA2T_CHECK(got == expect);
                    std::fprintf(stderr, "  _getRef0 case %d: %d %d %d %d %d %d %d %d %d %d\n", k, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12);
                    break;
                }
                ++varieties;
            }
            GA2T_CHECK(varieties == 6000);
            W32(pic + 0x10, 0);
        }

        // ------------------------------------------------------------------------------------ strings and copies
        void testStrcat()
        {
            Rng rng(15);
            for (int k = 0; k < 300; ++k)
            {
                const uint32_t dst = kHeap + 0x1000u + rng.below(16);
                const uint32_t src = kHeap + 0x3000u + rng.below(16);
                std::string a, b;
                const uint32_t la = rng.below(45), lb = rng.below(20);
                for (uint32_t i = 0; i < la; ++i)
                    a.push_back(static_cast<char>('A' + rng.below(26)));
                for (uint32_t i = 0; i < lb; ++i)
                    b.push_back(static_cast<char>(0x20 + rng.below(0x5f)));
                clear(kHeap + 0x1000u, 0x200);
                putStr(dst, a);
                putStr(src, b);
                W8(dst + static_cast<uint32_t>(a.size()) + 1u, 0x5a);
                const gptr<char> r = Libc_strcat(gptr<char>(dst), gptr<const char>(src));
                GA2T_CHECK(r.addr == dst);
                GA2T_CHECK(getStr(dst) == a + b);
                GA2T_CHECK(getStr(src) == b);
            }
            // a byte of 0x80 or above (the terminator test works on bytes)
            clear(kHeap + 0x1000u, 0x100);
            W8(kHeap + 0x1000u, 0x81);
            W8(kHeap + 0x1001u, 0xff);
            putStr(kHeap + 0x3000u, "x");
            Libc_strcat(gptr<char>(kHeap + 0x1000u), gptr<const char>(kHeap + 0x3000u));
            GA2T_CHECK(R8(kHeap + 0x1002u) == 'x' && R8(kHeap + 0x1003u) == 0);
        }

        void testCopyRange()
        {
            Rng rng(16);
            for (int k = 0; k < 60; ++k)
            {
                const uint32_t n = rng.below(5);
                const uint32_t src = kHeap + 0x100u + rng.below(8);
                const uint32_t dst = kOut + 0x200u + rng.below(8);
                for (uint32_t i = 0; i < 0x400; ++i)
                {
                    W8(kHeap + 0x100u + i, rng.below(256));
                    W8(kOut + 0x200u + i, 0xcc);
                }
                std::vector<uint8_t> ref(mem(kOut + 0x200u), mem(kOut + 0x200u) + 0x400);
                for (uint32_t i = 0; i < n * 0x38; ++i)
                    ref[(dst - kOut - 0x200u) + i] = R8(src + i);
                const gptr<void> r = Common_CopyRange38(gptr<void>(src), gptr<void>(src + n * 0x38), gptr<void>(dst));
                GA2T_CHECK(r.addr == dst + n * 0x38);
                GA2T_CHECK(std::memcmp(mem(kOut + 0x200u), ref.data(), 0x400) == 0);
            }
            // a null destination: the first element is skipped, the next ones go to 0x38, 0x70
            for (uint32_t i = 0; i < 0x200; ++i)
            {
                W8(kHeap + 0x100u + i, 0x11 + i);
                W8(0x38 + i, 0);
            }
            const gptr<void> r = Common_CopyRange38(gptr<void>(kHeap + 0x100u), gptr<void>(kHeap + 0x100u + 3 * 0x38), gptr<void>(0));
            GA2T_CHECK(r.addr == 3u * 0x38u);
            GA2T_CHECK(std::memcmp(mem(0x38), mem(kHeap + 0x100u + 0x38u), 0x38) == 0);
            GA2T_CHECK(std::memcmp(mem(0x70), mem(kHeap + 0x100u + 0x70u), 0x38) == 0);
            // an empty range returns the destination
            GA2T_CHECK(Common_CopyRange38(gptr<void>(kHeap), gptr<void>(kHeap), gptr<void>(0x1234u)).addr == 0x1234u);
            clear(0x38, 0x100);
        }

        // ------------------------------------------------------------------------------------ small accessors
        void testSmall()
        {
            for (uint32_t i = 0; i < 0x200; i += 4)
                W32(kObj + i, 0x30000000u + i);
            GA2T_CHECK(Common_GetWord20(gptr<void>(kObj)) == 0x30000020u);
            W32(kObj, 0x80000004u);
            GA2T_CHECK(Game_GetBit2(gptr<void>(kObj)) == 1u);
            W32(kObj, 0xfffffffbu);
            GA2T_CHECK(Game_GetBit2(gptr<void>(kObj)) == 0u);
            GA2T_CHECK(Game_AddressOf14(gptr<void>(kObj)).addr == kObj + 0x14);
            GA2T_CHECK(Game_AddressOf6C(gptr<void>(kObj)).addr == kObj + 0x6c);
            GA2T_CHECK(Game_AddressOfB0(gptr<void>(kObj)).addr == kObj + 0xb0);
            for (uint32_t i = 0; i < 8; ++i)
            {
                const gptr<void> a = Game_AddressOfRecord38(gptr<void>(kObj), i);
                GA2T_CHECK(a.addr == (i < 5 ? kObj + 0x14 + i * 0x38 : 0u));
            }
            CTaskBase_vfn_3(gptr<void>(kObj)); // nothing
            W32(kObj + 0x14, kHeap);
            W32(kHeap + 8, kOut);
            GA2T_CHECK(CEnemyUnitModel_vfn_16(gptr<void>(kObj)).addr == kOut + 0xdc);
            GA2T_CHECK(CEnemyUnitModel_vfn_17(gptr<void>(kObj)).addr == kOut + 0xf8);
            Game_ClearWords4(gptr<void>(kObj + 0x40));
            GA2T_CHECK(R32(kObj + 0x40) == 0 && R32(kObj + 0x44) == 0 && R32(kObj + 0x48) == 0 && R32(kObj + 0x4c) == 0);
            GA2T_CHECK(R32(kObj + 0x3c) == 0x3000003cu && R32(kObj + 0x50) == 0x30000050u);
            Game_InitFields6C7C(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x6c) == 6 && R32(kObj + 0x7c) == 1 && R32(kObj + 0x70) == 0x30000070u);

            // Common_GetWord10OfWord0OrMinus1
            W32(kObj, 0);
            GA2T_CHECK(Common_GetWord10OfWord0OrMinus1(gptr<void>(kObj)) == -1);
            W32(kObj, kHeap);
            W32(kHeap + 0x10, 0x8123u);
            GA2T_CHECK(Common_GetWord10OfWord0OrMinus1(gptr<void>(kObj)) == 0x8123);
            W32(kHeap + 0x10, 0xfffffff0u);
            GA2T_CHECK(Common_GetWord10OfWord0OrMinus1(gptr<void>(kObj)) == -16);

            // Common_SetPairIfStateBelow2
            clear(kObj, 0x100);
            const uint32_t states[] = {0, 1, 2, 3, 5, 0xffffffffu, 0x80000000u};
            for (const uint32_t s : states)
            {
                WF(kObj + 0x44, -1.0f);
                WF(kObj + 0x48, -2.0f);
                W32(kObj + 8, s);
                const int32_t r = Common_SetPairIfStateBelow2(gptr<void>(0x1000), gptr<void>(kObj), 3.5f, -4.25f);
                if (s < 2)
                {
                    GA2T_CHECK(r == 1 && RF(kObj + 0x44) == 3.5f && RF(kObj + 0x48) == -4.25f);
                }
                else
                {
                    GA2T_CHECK(r == 0 && RF(kObj + 0x44) == -1.0f && RF(kObj + 0x48) == -2.0f);
                }
            }
            GA2T_CHECK(Common_SetPairIfStateBelow2(gptr<void>(0x1000), gptr<void>(0), 1.0f, 2.0f) == 0);

            // Common_GetU16At2Div60
            const uint32_t vals[] = {0, 1, 7, 59, 60, 61, 1000, 32768, 65535};
            for (const uint32_t v : vals)
            {
                W16(kObj + 2, v);
                W16(kObj, 0xffff);
                GA2T_CHECK(fb(Common_GetU16At2Div60(gptr<void>(kObj))) == fb(static_cast<float>(v) / 60.0f));
            }

            // Game_TestBit100
            clear(kObj, 0x400);
            W32(kObj + 0x100, 0x80000001u);
            W32(kObj + 0x104, 0x00000100u);
            W32(kObj + 0x10c, 0x00010000u);
            W32(kObj + 0xfc, 0x00000002u); // word before: bit -31
            for (int32_t b = 0; b < 160; ++b)
            {
                const bool set = b == 0 || b == 31 || b == 40 || b == 112;
                GA2T_CHECK(Game_TestBit100(gptr<void>(kObj), b) == (set ? 1 : 0));
            }
            GA2T_CHECK(Game_TestBit100(gptr<void>(kObj), -31) == 0); // (-31 + 31) >> 5 = 0: word at +0x100, mask 1 << 1: clear
            GA2T_CHECK(Game_TestBit100(gptr<void>(kObj), -63) == 1); // (-63 + 31) >> 5 = -1: the word at +0xfc (2), mask 1 << 1
        }

        // ------------------------------------------------------------------------------------ ring, sorted vector, sizes
        void testSearches()
        {
            // Game_FindRingEntry: 16 records of 8 bytes, index at +0x84
            Rng rng(17);
            for (int k = 0; k < 200; ++k)
            {
                clear(kObj, 0x100);
                int32_t keys[16];
                for (int i = 0; i < 16; ++i)
                {
                    keys[i] = static_cast<int32_t>(rng.below(12)) - 3;
                    W32(kObj + 8u * i, static_cast<uint32_t>(keys[i]));
                    W32(kObj + 8u * i + 4, 0xabcd0000u + i);
                }
                const int32_t start = static_cast<int32_t>(rng.below(20)) - 4; // negative restarts at 15
                W32(kObj + 0x84, static_cast<uint32_t>(start));
                const int32_t key = static_cast<int32_t>(rng.below(14)) - 4;
                int32_t idx = start, found = -1;
                for (int tries = 0; tries < 16; ++tries)
                {
                    if (idx < 0)
                        idx = 15;
                    if (keys[idx] == key)
                    {
                        found = idx;
                        break;
                    }
                    --idx;
                }
                const gptr<void> r = Game_FindRingEntry(gptr<void>(kObj), key);
                if (found < 0)
                {
                    GA2T_CHECK(r.addr == 0u && R32(kObj + 0x84) == static_cast<uint32_t>(start));
                }
                else
                {
                    GA2T_CHECK(r.addr == kObj + 8u * static_cast<uint32_t>(found) && R32(kObj + 0x84) == static_cast<uint32_t>(found));
                }
            }

            // Game_FindKeyIndexSorted: records of 0x14 bytes sorted by the signed first word
            for (uint32_t n = 0; n < 40; ++n)
            {
                const uint32_t begin = kHeap + 0x40;
                std::vector<int32_t> keys;
                int32_t key = -200;
                for (uint32_t i = 0; i < n; ++i)
                {
                    key += 1 + static_cast<int32_t>(rng.below(9));
                    keys.push_back(key);
                    W32(begin + 0x14 * i, static_cast<uint32_t>(key));
                    W32(begin + 0x14 * i + 4, 0x55555555u);
                }
                W32(kObj + 4, begin);
                W32(kObj + 8, begin + 0x14 * n);
                for (int32_t q = -210; q < 20 + static_cast<int32_t>(n) * 10; ++q)
                {
                    const auto it = std::lower_bound(keys.begin(), keys.end(), q);
                    const int32_t want = (it != keys.end() && *it == q) ? static_cast<int32_t>(it - keys.begin()) : -1;
                    GA2T_CHECK(Game_FindKeyIndexSorted(gptr<void>(kObj), q) == want);
                }
            }

            // Game_AlignedSizeOfNonNullPair
            clear(kObj, 0x100);
            GA2T_CHECK(Game_AlignedSizeOfNonNullPair(gptr<void>(kObj)) == 0u);
            W32(kObj + 0x94, 5);
            GA2T_CHECK(Game_AlignedSizeOfNonNullPair(gptr<void>(kObj)) == 0x10u); // (8 + 0x13) & ~15
            W32(kObj + 0x98, 0xffffffffu);
            GA2T_CHECK(Game_AlignedSizeOfNonNullPair(gptr<void>(kObj)) == 0x20u); // (16 + 0x13) & ~15
            W32(kObj + 0x94, 0);
            GA2T_CHECK(Game_AlignedSizeOfNonNullPair(gptr<void>(kObj)) == 0x10u);

            // Game_AlignedSizeOfActiveEntries: 16 records of 0x18 bytes from +0xa8, flags bit 0 set and bit 2 clear count
            for (int k = 0; k < 100; ++k)
            {
                clear(kObj, 0x300);
                uint32_t n = 0;
                for (uint32_t i = 0; i < 16; ++i)
                {
                    const uint32_t f = rng.below(8) | (rng.below(2) ? 0x80000000u : 0u);
                    W32(kObj + 0xa8 + 0x18 * i, f);
                    if ((f & 1) && !(f & 4))
                        ++n;
                }
                W32(kObj + 0xa8 + 0x18 * 16, 1u); // the record after the sixteenth is not counted
                GA2T_CHECK(Game_AlignedSizeOfActiveEntries(gptr<void>(kObj)) == (n == 0 ? 0u : ((n * 12 + 0x13) & ~15u)));
            }
        }

        // ------------------------------------------------------------------------------------ lists and pools
        void testPackedBit()
        {
            // the vector object of the global holds three records of 0x11c bytes; record 1 has a bit set of 40 bits at heap+0x800
            clear(kHeap, 0x1000);
            const uint32_t vec = kHeap, recs = kHeap + 0x100, words = kHeap + 0x800;
            W32(kData_VectorPtr_2b694c, vec);
            W32(vec + 4, recs);
            W32(vec + 8, recs + 3 * 0x11c);
            const uint32_t rec1 = recs + 0x11c;
            W32(rec1 + 0xc, 40);
            W32(rec1 + 0x14, words);
            W32(words, 0x00000080u);
            W32(words + 4, 0x00000100u);
            const uint32_t entry = kObj;
            struct Case { uint32_t value; uint32_t key; int32_t state; };
            // record 1 has bit 7 set (and bit 40, beyond its count of 40); a missing record or a bit out of range tests as clear
            const Case cases[] = {{0, 0x10007, 5}, {9, 0x10007, 3}, {9, 0x10008, 4}, {9, 0x10028, 4}, {9, 0x00007, 4},
                                  {9, 0x30007, 4}, {2, 0xffffffffu, 4}, {3, 0x1ffff, 4}, {0x77, 0x10007, 3}};
            for (const Case &c : cases)
            {
                W32(entry, 0xfffffffeu);
                W32(entry + 4, 0xaaaaaaaau);
                W32(entry + 0x10, c.key);
                const int32_t r = Common_UpdateStateFromPackedBit(c.value, gptr<void>(entry));
                GA2T_CHECK(r == c.state);
                GA2T_CHECK(R32(entry + 8) == static_cast<uint32_t>(c.state));
                GA2T_CHECK(R32(entry) == (0xfffffffeu & 0xfffffff7u & 0xffffff1fu));
                GA2T_CHECK(R32(entry + 4) == (c.value != 0 ? c.value : 0xaaaaaaaau));
            }
        }

        void testPool()
        {
            const uint32_t t5 = kData_PoolLists_2ba178;
            const uint32_t mgr = kHeap, out = kHeap + 0x40;
            const uint32_t n1 = kHeap + 0x200, n2 = kHeap + 0x300, r1 = kHeap + 0x400, r2 = kHeap + 0x500;
            auto setup = [&]() {
                clear(kHeap, 0x600);
                W32(mgr + 4, 1);
                // source list: sentinel t5 (first +0, last +4), nodes n1, n2; count at +0x18
                W32(t5 + 0, n1);
                W32(t5 + 4, n2);
                W32(n1 + 0, n2); W32(n1 + 4, t5); W32(n1 + 8, r1);
                W32(n2 + 0, t5); W32(n2 + 4, n1); W32(n2 + 8, r2);
                W32(t5 + 0x18, 2);
                // target list: empty circular list at t5 + 0xc
                W32(t5 + 0xc, t5 + 0xc);
                W32(t5 + 0x10, t5 + 0xc);
                W32(out, 0x1234);
                for (uint32_t i = 0; i < 0x28; i += 4)
                    W32(r1 + i, 0x99999999u);
            };
            setup();
            GA2T_CHECK(Common_PoolAcquireEntry(gptr<void>(mgr), gptr<void>(out), 11, 22, 33, 44, 55) == 1);
            GA2T_CHECK(R32(out) == r1);
            GA2T_CHECK(R32(r1 + 0) == 0 && R32(r1 + 4) == 0 && R32(r1 + 8) == 0 && R32(r1 + 0x10) == 11 && R32(r1 + 0x14) == 22);
            GA2T_CHECK(R32(r1 + 0x18) == 33 && R32(r1 + 0x1c) == 44 && R32(r1 + 0x20) == 55 && R32(r1 + 0x24) == 0 && R32(r1 + 0xc) == 0x99999999u);
            // n1 left the source list (n2 first, its previous the sentinel) and is the only node of the target list
            GA2T_CHECK(R32(t5 + 0) == n2 && R32(n2 + 4) == t5 && R32(t5 + 0x18) == 1);
            GA2T_CHECK(R32(n1 + 4) == t5 + 0xc && R32(n1 + 0) == t5 + 0xc && R32(t5 + 0xc) == n1 && R32(t5 + 0x10) == n1);
            // a second acquisition puts n2 in front of n1
            W32(out, 0);
            GA2T_CHECK(Common_PoolAcquireEntry(gptr<void>(mgr), gptr<void>(out), 1, 2, 3, 4, 5) == 1);
            GA2T_CHECK(R32(out) == r2 && R32(t5 + 0x18) == 0);
            GA2T_CHECK(R32(t5 + 0xc) == n2 && R32(n2 + 0) == n1 && R32(n2 + 4) == t5 + 0xc && R32(n1 + 4) == n2);
            // no more nodes: the word at out is cleared, 0
            GA2T_CHECK(Common_PoolAcquireEntry(gptr<void>(mgr), gptr<void>(out), 1, 2, 3, 4, 5) == 0);
            GA2T_CHECK(R32(out) == 0u);
            // a manager without the word at +4
            setup();
            W32(mgr + 4, 0);
            GA2T_CHECK(Common_PoolAcquireEntry(gptr<void>(mgr), gptr<void>(out), 1, 2, 3, 4, 5) == 0);
            GA2T_CHECK(R32(out) == 0u && R32(t5 + 0x18) == 2 && R32(t5) == n1);

            // Common_AcquireEntryAngle: the manager is the object of kData_VectorPtr_2b6950
            W32(kData_VectorPtr_2b6950, mgr);
            const int32_t angles[] = {0, 1, 359, 360, 361, 720, 1000, 100000, -1, -359, -360, -361, -1000, -100000};
            for (const int32_t a : angles)
            {
                setup();
                W32(out, 0x777);
                const int32_t r = Common_AcquireEntryAngle(gptr<void>(out), 9, 8, a, 6, 5);
                GA2T_CHECK(r == 1 && R32(out) == r1);
                int32_t w = a % 360;
                if (w < 0)
                    w += 360;
                GA2T_CHECK(R32(r1 + 0x10) == 9 && R32(r1 + 0x14) == 8 && R32(r1 + 0x18) == static_cast<uint32_t>(w) && R32(r1 + 0x1c) == 6 && R32(r1 + 0x20) == 5);
            }
            setup();
            W32(out, 0x777);
            GA2T_CHECK(Common_AcquireEntryAngle(gptr<void>(out), -1, 8, 5, 6, 5) == -1);
            GA2T_CHECK(R32(out) == 0u && R32(t5 + 0x18) == 2);
            W32(mgr + 4, 0);
            W32(out, 0x777);
            GA2T_CHECK(Common_AcquireEntryAngle(gptr<void>(out), 1, 8, 5, 6, 5) == 0);
            GA2T_CHECK(R32(out) == 0u);
        }

        void testQueuePath()
        {
            begin();
            const uint32_t freeL = kData_NodeListFree_4e8898, usedL = kData_NodeListUsed_4e8888;
            const uint32_t n1 = kHeap + 0x1000, n2 = kHeap + 0x1100, n3 = kHeap + 0x1200;
            const uint32_t text = kHeap + 0x2000;
            auto setup = [&]() {
                clear(kHeap + 0x1000, 0x400);
                W32(freeL, 3);
                W32(freeL + 4, n1);
                W32(freeL + 8, n3);
                W32(n1 + 0xb8, n2);
                W32(n2 + 0xb8, n3);
                W32(n3 + 0xb8, 0);
                W32(usedL, 0);
                W32(usedL + 4, 0);
                W32(usedL + 8, 0);
                W32(n1, 0x00027fffu | 0x80000000u);
                W32(n2, 0x7fff0001u);
                for (uint32_t i = 0x10; i < 0x90; ++i)
                    W8(n1 + i, 0xee);
            };
            setup();
            putStr(text, "Dir\\File.BIN");
            const int32_t r = Common_QueuePathEntry(gptr<const char>(text), 0x111, 0x222, 0x333, 0x444, 0x555);
            const uint32_t flags = (0x00027fffu | 0x80000000u);
            const uint32_t wantFlags = (flags & 0x8000ffffu) | ((0x10000u + (flags & 0x7fff0000u)) & 0x7fff0000u);
            GA2T_CHECK(static_cast<uint32_t>(r) == wantFlags && R32(n1) == wantFlags);
            GA2T_CHECK(getStr(n1 + 0x10) == "dir/file.bin" && R8(n1 + 0x8f) == 0);
            GA2T_CHECK(R32(n1 + 4) == 1 && R32(n1 + 8) == 0x444 && R32(n1 + 0xc) == 0x555);
            GA2T_CHECK(R32(n1 + 0x90) == 0 && R32(n1 + 0x94) == 1 && R32(n1 + 0x98) == 0xffffffffu && R32(n1 + 0x9c) == 0x222 && R32(n1 + 0xa0) == 0x333);
            GA2T_CHECK(R32(n1 + 0xa4) == 0 && R32(n1 + 0xa8) == 0 && R32(n1 + 0xac) == 0 && R32(n1 + 0xb0) == 0x111 && R32(n1 + 0xb4) == 0 && R32(n1 + 0xb8) == 0);
            // the free list lost n1; the used list holds it
            GA2T_CHECK(R32(freeL) == 2 && R32(freeL + 4) == n2 && R32(freeL + 8) == n3);
            GA2T_CHECK(R32(usedL) == 1 && R32(usedL + 4) == n1 && R32(usedL + 8) == n1);
            // a second one appends after the first
            putStr(text, "a.txt");
            const int32_t r2 = Common_QueuePathEntry(gptr<const char>(text), 1, 2, 3, 4, 5);
            GA2T_CHECK(static_cast<uint32_t>(r2) == R32(n2));
            GA2T_CHECK(R32(n2) == ((0x7fff0001u & 0x8000ffffu) | ((0x10000u + (0x7fff0001u & 0x7fff0000u)) & 0x7fff0000u)));
            GA2T_CHECK(getStr(n2 + 0x10) == "a.txt");
            GA2T_CHECK(R32(n1 + 0xb8) == n2 && R32(usedL) == 2 && R32(usedL + 4) == n1 && R32(usedL + 8) == n2);
            GA2T_CHECK(R32(freeL) == 1 && R32(freeL + 4) == n3 && R32(freeL + 8) == n3);
            // the last free node empties the list (head and tail cleared)
            putStr(text, "b");
            Common_QueuePathEntry(gptr<const char>(text), 1, 2, 3, 4, 5);
            GA2T_CHECK(R32(freeL) == 0 && R32(freeL + 4) == 0 && R32(freeL + 8) == 0 && R32(usedL) == 3 && R32(usedL + 8) == n3);
            // a path that ends in a separator: -1, the node is taken from the free list and lost
            setup();
            putStr(text, "some/dir/");
            GA2T_CHECK(Common_QueuePathEntry(gptr<const char>(text), 1, 2, 3, 4, 5) == -1);
            GA2T_CHECK(R32(freeL) == 2 && R32(freeL + 4) == n2 && R32(usedL) == 0 && R32(n1 + 4) == 0);
            W32(freeL, 0);
            W32(freeL + 4, 0);
            W32(freeL + 8, 0);
        }

        void testFindByName()
        {
            std::vector<std::string> names = {"alpha", "Beta", "gamma", "DELTA", "epsilon", "Zeta", "eta", "theta", "iota"};
            std::sort(names.begin(), names.end(), [](const std::string &a, const std::string &b) {
                std::string x = a, y = b;
                for (char &c : x) c = static_cast<char>(std::tolower(c));
                for (char &c : y) c = static_cast<char>(std::tolower(c));
                return x < y;
            });
            const uint32_t table = kHeap + 0x4000, entries = kHeap + 0x4400, strs = kHeap + 0x5000;
            uint32_t sp = strs;
            for (size_t i = 0; i < names.size(); ++i)
            {
                W32(table + 4 * static_cast<uint32_t>(i), entries + 0x10u * static_cast<uint32_t>(i));
                W32(entries + 0x10u * static_cast<uint32_t>(i), sp);
                W32(entries + 0x10u * static_cast<uint32_t>(i) + 4, 0x1000u + static_cast<uint32_t>(i));
                sp = putStr(sp, names[i]);
            }
            W32(kData_SortedNames_2b6518, table);
            // the program's ctype table (the entry of character 0 is _ctype_ + 1): class bit 0 for the upper case letters
#if GA2_DISC_IS(ZETTAI)
            const uint32_t ctype = 0x004e51e9u;
#elif GA2_DISC_IS(MUGEN_1)
            const uint32_t ctype = 0x00502db9u;
#elif GA2_DISC_IS(MUGEN_2)
            const uint32_t ctype = 0x004e6e89u;
#elif GA2_DISC_IS(EIGOU_1)
            const uint32_t ctype = 0x00511629u;
#else
            const uint32_t ctype = 0x00504249u;
#endif
            for (uint32_t c = 0; c < 256; ++c)
                W8(ctype + c, (c >= 'A' && c <= 'Z') ? 1 : 0);
            for (uint32_t n = 0; n <= names.size(); ++n)
            {
                W32(kData_SortedNames_2b6518 + 4, n);
                for (size_t i = 0; i < names.size(); ++i)
                {
                    std::string q = names[i];
                    for (char &c : q)
                        c = static_cast<char>(((i + n) & 1) ? std::toupper(c) : std::tolower(c));
                    putStr(kHeap + 0x6000, q);
                    const gptr<void> r = Common_FindEntryByName(gptr<const char>(kHeap + 0x6000));
                    if (i < n)
                        GA2T_CHECK(r.addr == entries + 0x10u * static_cast<uint32_t>(i));
                    else
                        GA2T_CHECK(r.addr == 0u);
                }
                putStr(kHeap + 0x6000, "nothing");
                GA2T_CHECK(Common_FindEntryByName(gptr<const char>(kHeap + 0x6000)).addr == 0u);
                putStr(kHeap + 0x6000, "");
                GA2T_CHECK(Common_FindEntryByName(gptr<const char>(kHeap + 0x6000)).addr == 0u);
            }
            W32(kData_SortedNames_2b6518, 0);
            GA2T_CHECK(Common_FindEntryByName(gptr<const char>(kHeap + 0x6000)).addr == 0u);
        }

        void testActiveEntry()
        {
            const uint32_t list = kObj, e1 = kObj + 0x100, e2 = kObj + 0x200;
            clear(kObj, 0x300);
            // the current entry is the sentinel itself: nothing happens
            W32(list + 0x20, list);
            W16(e1 + 8, 0xffff);
            Common_ClearActiveEntry(gptr<void>(list));
            GA2T_CHECK(R32(list + 0x20) == list && R16(e1 + 8) == 0xffff);
            // current entry e1, whose +0x1c names e2
            W32(list + 0x20, e1);
            W32(e1 + 0x1c, e2);
            W16(e1 + 8, 0xffff);
            W32(list + 0x24, 0x55);
            Common_ClearActiveEntry(gptr<void>(list));
            GA2T_CHECK(R32(list + 0x20) == e2 && R16(e1 + 8) == 0xfffe && R32(list + 0x24) == 0x55u);
            // current entry e2, whose +0x1c names the sentinel: its +0x24 is cleared
            W16(e2 + 8, 0x0003);
            W32(e2 + 0x1c, list);
            Common_ClearActiveEntry(gptr<void>(list));
            GA2T_CHECK(R32(list + 0x20) == list && R16(e2 + 8) == 0x0002 && R32(list + 0x24) == 0u);
        }

        // ------------------------------------------------------------------------------------ slots
        void testSlots()
        {
            const uint32_t tabs[4] = {kData_SlotTableA_2cf970, kData_SlotTableB_2cf9b0, kData_SlotTableC_2cf9d0, kData_SlotTableD_2cf9f0};
            for (uint32_t a = 0; a < 4; ++a)
                for (uint32_t b = 0; b < 6; ++b)
                {
                    // fill the tables and the byte table with markers
                    for (uint32_t t = 0; t < 4; ++t)
                        for (uint32_t i = 0; i < 8; ++i)
                            W32(tabs[t] + 4 * i, 0x77000000u + t * 0x100 + i);
                    for (uint32_t i = 0; i < 0x80; ++i)
                        W8(kData_SlotBytes_7fea75 - 0x20 + i, 0x55);
                    Axl_ClearSlotEntry(a, b);
                    const bool ok = a < 2 && b < 4;
                    for (uint32_t t = 0; t < 4; ++t)
                        for (uint32_t i = 0; i < 8; ++i)
                        {
                            uint32_t want = 0x77000000u + t * 0x100 + i;
                            if (ok && i == a * 4 + b)
                                want = (t == 2) ? 0xffffffffu : 0u;
                            GA2T_CHECK(R32(tabs[t] + 4 * i) == want);
                        }
                    // the six bytes ending at SlotBytes + (a * 12 + b * 3) * 2
                    const uint32_t last = kData_SlotBytes_7fea75 + (a * 12 + b * 3) * 2;
                    for (uint32_t i = 0; i < 0x80; ++i)
                    {
                        const uint32_t addr = kData_SlotBytes_7fea75 - 0x20 + i;
                        const bool cleared = ok && addr <= last && addr + 6 > last;
                        GA2T_CHECK(R8(addr) == (cleared ? 0u : 0x55u));
                    }
                }
        }

        // ------------------------------------------------------------------------------------ text entries
        void testText()
        {
            begin();
            // Game_ParseTextToScratch against the parser called into a buffer of the test's own
            putStr(kHeap + 0x100, "Hello world");
            const int32_t n = Game_ParseTextToScratch(gptr<const uint8_t>(kHeap + 0x100));
            const int32_t want = Game_ParseTextToGlyphEntries(gptr<void>(kOut), gptr<const uint8_t>(kHeap + 0x100), 0x200, 0x12u, 0x80000000u, gptr<uint16_t>(0u));
            GA2T_CHECK(n == want && n > 0);
            putStr(kHeap + 0x100, "");
            GA2T_CHECK(Game_ParseTextToScratch(gptr<const uint8_t>(kHeap + 0x100)) == Game_ParseTextToGlyphEntries(gptr<void>(kOut), gptr<const uint8_t>(kHeap + 0x100), 0x200, 0x12u, 0x80000000u, gptr<uint16_t>(0u)));

            // Game_SetupTextEntries: the model parses into a second block with the same call and applies the rest by hand
            for (int k = 0; k < 4; ++k)
            {
                const uint32_t obj = kHeap + 0x8000, model = kHeap + 0x12000;
                const float f18[] = {-1.0f, 5.0f, 0.0f, bf(0x7fc00000u)}; // le against 0.0: -1 yes, 5 no, 0 yes, NaN no
                for (const uint32_t base : {obj, model})
                {
                    clear(base, 0x2000);
                    for (uint32_t i = 0x1000; i < 0x1400; i += 4)
                        W32(base + i, 0xddddddddu);
                    WF(base + 0x1c10, 2.5f);
                    WF(base + 0x1c14, 99.0f);
                    WF(base + 0x1c18, f18[k]);
                }
                putStr(kHeap + 0x100, k == 3 ? "" : "Hi there");
                Game_SetupTextEntries(gptr<void>(obj), gptr<const uint8_t>(kHeap + 0x100), 0x12u, 0x80000000u, 0x31u, 0x42u);
                const int32_t count = Game_ParseTextToGlyphEntries(gptr<void>(model), gptr<const uint8_t>(kHeap + 0x100), 0x200, 0x12u, 0x80000000u, gptr<uint16_t>(model + 0x1800));
                for (int32_t i = 0; i < count; ++i)
                    W32(model + 0x1000 + 4u * static_cast<uint32_t>(i), 0);
                W32(model + 0x1c14, 0);
                W32(model + 0x1c00, 0x42);
                W32(model + 0x1c04, 0x31);
                W32(model + 0x1c08, static_cast<uint32_t>(count));
                W32(model + 0x1c0c, 0);
                W32(model + 0x1c1c, 0);
                W32(model + 0x1c20, 0);
                if (f18[k] <= 0.0f)
                {
                    W32(model + 0x1c0c, static_cast<uint32_t>(count));
                    for (int32_t i = 0; i < count; ++i)
                    {
                        W32(model + 0x1000 + 4u * static_cast<uint32_t>(i), fb(2.5f));
                        W32(model + 8u * static_cast<uint32_t>(i) + 4, (R32(model + 8u * static_cast<uint32_t>(i) + 4) & 0x00ffffffu) | 0x80000000u);
                    }
                }
                GA2T_CHECK(same(obj, model, 0x2000));
            }
            // Game_ResetTextEntries with no entries only copies the count
            clear(kObj, 0x2000);
            W32(kObj + 0x1c08, 0);
            W32(kObj + 0x1c0c, 9);
            Game_ResetTextEntries(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x1c0c) == 0u);
            W32(kObj + 0x1c08, 0xffffffffu);
            Game_ResetTextEntries(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0x1c0c) == 0xffffffffu && R32(kObj + 0x1000) == 0u);
        }

        void testFixStrings()
        {
            begin();
            const uint32_t obj = kObj, ref = kOut;
            for (uint32_t i = 0; i < 0x200; ++i)
            {
                W8(obj + i, 0xa1);
                W8(ref + i, 0xa1);
            }
            Game_InitFixStrings8(gptr<void>(obj));
            for (uint32_t i = 0; i < 8; ++i)
            {
                Common_FixString30_Init(gptr<void>(ref + 0x28u * i));
                GA2T_CHECK(same(obj + 0x28u * i, ref + 0x28u * i, 0x28));
            }
            const uint32_t zeros[] = {0x144, 0x148, 0x14c, 0x154, 0x158, 0x15c};
            for (const uint32_t z : zeros)
                GA2T_CHECK(R32(obj + z) == 0u);
            GA2T_CHECK(R32(obj + 0x140) == 0xa1a1a1a1u && R32(obj + 0x150) == 0xa1a1a1a1u && R32(obj + 0x160) == 0xa1a1a1a1u);
            // the Cg path of Game_HideCgObjects needs the Cg manager: only the early return here
            clear(kObj, 0x100);
            GA2T_CHECK(Game_HideCgObjects(gptr<void>(kObj), 0) == 0u && Game_HideCgObjects(gptr<void>(kObj), 1) == 0u);
            W32(kObj + 0x58, 0);
            GA2T_CHECK(R32(kObj + 0x58) == 0u);
        }

        [[maybe_unused]] void testBlitUpload()
        {
            // The kick path (word +0x1a8 == 1) stores to the DMA registers and is lockstep-only; here the other path: the packets
            // are those Gs_EmitImageUploadPackets builds for the same arguments in the same buffer.
            const uint32_t st = kData_BlitState_2cfa28, buf = kData_UploadBuffer_7febc0;
            for (uint32_t i = 0; i < 0x1e0; i += 4)
                W32(st + i, 0);
            W32(st + 0x1cc, 64);
            W32(st + 0x1d0, 0);
            W32(st + 0x1d4, 64);
            W32(st + 0x1d8, 0);
            W32(st + 0x1a8, 0);
            for (int k = 0; k < 3; ++k)
            {
                const uint32_t rows = 16u * static_cast<uint32_t>(k + 1);
                const uint32_t cols = k == 0 ? 16u : 32u;
                W32(st + 8, rows);
                W32(st + 0xc, cols);
#if GA2_DISC_IS(EIGOU_1)
                W32(st + 0x60, 0x01800000u);
                W32(st + 0x5c, 0x0badf00du);
#else
                W32(st + 0x5c, 0x01800000u);
                W32(st + 0x60, 0x0badf00du);
#endif
                clear(buf, 0x1000);
                Gs_EmitImageUploadPackets(buf, 0x1234u + static_cast<uint32_t>(k), 0x01800000u, 0x400, 0, 0, static_cast<int32_t>(rows), static_cast<int32_t>(cols));
                std::vector<uint8_t> want(mem(buf), mem(buf) + 0x1000);
                clear(buf, 0x1000);
                GA2T_CHECK(Gs_UploadBlitImage(0x1234u + static_cast<uint32_t>(k)) == 1);
                GA2T_CHECK(std::memcmp(mem(buf), want.data(), 0x1000) == 0);
            }
        }
    } // namespace

    int runN6A()
    {
        installArena();
        const int before = counters().failures;
        begin();
        testSetMatrixSource();
        testUpdateMatrixSource();
        testCamera();
        testGetRef0();
        testStrcat();
        testCopyRange();
        testSmall();
        testSearches();
        testPackedBit();
        testPool();
        testQueuePath();
        testFindByName();
        testActiveEntry();
        testSlots();
        testText();
        testFixStrings();
        // testBlitUpload(): the packets go through the uncached view (0x20000000), which the test arena does not map: L1 only
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
