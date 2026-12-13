// Art-free tests of the wave t21 natives (compiled once per disc): memclr, the MPEG/sif/fs/DMA-free SDK helpers,
// _sceVu0ecossin, sceGsSetDefTexEnv, the RPC queue functions (DIntr/EIntr as the reference has them), sceMpegAddStrCallback
// and the common slot classifier. The functions that touch DMA hardware registers (setD4_CHCR, sceDmaPutEnv) need the
// runtime's hardware path and are checked by the lockstep harness only. Per-disc data addresses are written out below from
// each disc's instruction listing (lui/addiu pairs); expected values are computed here by hand or by small models.
#include "ga2gen.h"

#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t21.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint8_t R8(uint32_t a) { return *mem(a); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        void fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }
        bool allEqual(uint32_t a, uint32_t n, uint8_t v)
        {
            for (uint32_t i = 0; i < n; ++i)
                if (R8(a + i) != v)
                    return false;
            return true;
        }
        uint32_t bitsOf(float f) { uint32_t v; std::memcpy(&v, &f, 4); return v; }

        // data addresses from each disc's listing (lui << 16 plus the signed immediate)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kW2518 = 0x2d2518u, kW251c = 0x2d251cu, kW25bc = 0x2d25bcu, kW25d8 = 0x2d25d8u, kW25dc = 0x2d25dcu;
        constexpr uint32_t kM833ba8 = 0x833ba8u, kM834068 = 0x834068u, kTab19c8 = 0x2d19c8u, kObj = 0x832400u;
        constexpr uint32_t kNode = 0x836100u, kHead = 0x836500u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kW2518 = 0x2f0000u - 0x14e8u, kW251c = 0x2f0000u - 0x14e4u, kW25bc = 0x2f0000u - 0x1444u;
        constexpr uint32_t kW25d8 = 0x2f0000u - 0x1428u, kW25dc = 0x2f0000u - 0x1424u;
        constexpr uint32_t kM833ba8 = 0x550000u + 0x16e8u, kM834068 = 0x550000u + 0x1ba8u, kTab19c8 = 0x2f0000u - 0x2038u;
        constexpr uint32_t kObj = 0x550000u - 0xc0u, kNode = 0x550000u + 0x3c40u, kHead = 0x550000u + 0x4040u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kW2518 = 0x2d0000u + 0x4018u, kW251c = 0x2d0000u + 0x401cu, kW25bc = 0x2d0000u + 0x40bcu;
        constexpr uint32_t kW25d8 = 0x2d0000u + 0x40d8u, kW25dc = 0x2d0000u + 0x40dcu;
        constexpr uint32_t kM833ba8 = 0x830000u + 0x5828u, kM834068 = 0x830000u + 0x5ce8u, kTab19c8 = 0x2d0000u + 0x34c8u;
        constexpr uint32_t kObj = 0x830000u + 0x4080u, kNode = 0x830000u + 0x7d80u, kHead = 0x840000u - 0x7e80u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kW2518 = 0x300000u - 0x33e8u, kW251c = 0x300000u - 0x33e4u, kW25bc = 0x300000u - 0x3344u;
        constexpr uint32_t kW25d8 = 0x300000u - 0x3328u, kW25dc = 0x300000u - 0x3324u;
        constexpr uint32_t kM833ba8 = 0x560000u - 0x98u, kM834068 = 0x560000u + 0x428u, kTab19c8 = 0x300000u - 0x3f38u;
        constexpr uint32_t kObj = 0x560000u - 0x1840u, kNode = 0x560000u + 0x24c0u, kHead = 0x560000u + 0x28c0u;
#else // EIGOU_2
        constexpr uint32_t kW2518 = 0x2f0000u - 0x428u, kW251c = 0x2f0000u - 0x424u, kW25bc = 0x2f0000u - 0x384u;
        constexpr uint32_t kW25d8 = 0x2f0000u - 0x368u, kW25dc = 0x2f0000u - 0x364u;
        constexpr uint32_t kM833ba8 = 0x550000u + 0x2b68u, kM834068 = 0x550000u + 0x3028u, kTab19c8 = 0x2f0000u - 0xf78u;
        constexpr uint32_t kObj = 0x550000u + 0x13c0u, kNode = 0x550000u + 0x50c0u, kHead = 0x550000u + 0x54c0u;
#endif
        static_assert(kW2518 == kData_Word_2d2518 && kW251c == kData_Word_2d251c && kW25bc == kData_Word_2d25bc, "data");
        static_assert(kW25d8 == kData_Word_2d25d8 && kW25dc == kData_Word_2d25dc && kM833ba8 == kData_Word_833ba8, "data");
        static_assert(kM834068 == kData_Word_834068 && kTab19c8 == kData_Table_2d19c8 && kObj == kData_Obj_832400, "data");
        static_assert(kNode == kData_Node_836100 && kHead == kData_Word_836500, "data");

        constexpr uint32_t kA = 0x00900000u;
        constexpr uint32_t kB = 0x00901000u;
        constexpr uint32_t kC = 0x00902000u;
        constexpr uint32_t kD = 0x00903000u;
    } // namespace

    int runW21Small()
    {
        installArena();
        const int before = counters().failures;

        // memclr: do-while on the low word, the whole register tested for zero
        fill(kA, 64, 0xaa);
        memclr(gptr<void>(kA + 4), 5);
        GA2T_CHECK(allEqual(kA, 4, 0xaa) && allEqual(kA + 4, 5, 0) && allEqual(kA + 9, 55, 0xaa));
        fill(kA, 64, 0xaa);
        memclr(gptr<void>(kA), 0);
        GA2T_CHECK(allEqual(kA, 64, 0xaa));
        memclr(gptr<void>(kA + 8), 1);
        GA2T_CHECK(R8(kA + 8) == 0 && R8(kA + 9) == 0xaa && R8(kA + 7) == 0xaa);
        memclr(gptr<void>(kA + 16), INT64_C(0x100000003)); // upper bits non-zero: 3 bytes
        GA2T_CHECK(allEqual(kA + 16, 3, 0) && R8(kA + 19) == 0xaa);
        memclr(gptr<void>(kA + 32), INT64_C(-4294967280)); // 0xffffffff00000010: low word 0x10 with upper bits set
        GA2T_CHECK(allEqual(kA + 32, 16, 0) && R8(kA + 48) == 0xaa);

        // Sce_Mpeg_IsWord4Clear
        W32(kA + 0x40, kB);
        W32(kB + 4, 0);
        GA2T_CHECK(Sce_Mpeg_IsWord4Clear(gptr<void>(kA)) == 1);
        W32(kB + 4, 0x80000000u);
        GA2T_CHECK(Sce_Mpeg_IsWord4Clear(gptr<void>(kA)) == 0);
        W32(kB + 4, 1);
        GA2T_CHECK(Sce_Mpeg_IsWord4Clear(gptr<void>(kA)) == 0);

        // sceMpegAddCallback: record stride 12, function at +0xc, data +0x10, gp +0x14; the caller's gp
        {
            R5900Context &ctx = installContext();
            ctx.r[28] = _mm_cvtsi64_si128(0x2a9c30);
            fill(kA, 0x100, 0);
            W32(kA + 0x40, kB);
            fill(kB, 0x100, 0x11);
            W32(kB + 0xc + 36, 0x80000001u);
            const int32_t old = sceMpegAddCallback(gptr<void>(kA), 3, 0x1234u, 0x5678u);
            GA2T_CHECK(old == static_cast<int32_t>(0x80000001u));
            GA2T_CHECK(R32(kB + 0xc + 36) == 0x1234u && R32(kB + 0x10 + 36) == 0x5678u && R32(kB + 0x14 + 36) == 0x2a9c30u);
            GA2T_CHECK(R32(kB + 0x18 + 36) == 0x11111111u && R32(kB + 0x8 + 36) == 0x11111111u);
            // a negative type wraps in 32 bits: record = ctx - 12
            W32(kB + 0xc - 12, 0xfeedu);
            GA2T_CHECK(sceMpegAddCallback(gptr<void>(kA), -1, 7u, 8u) == 0xfeed);
            GA2T_CHECK(R32(kB + 0) == 7u && R32(kB + 4) == 8u && R32(kB + 8) == 0x2a9c30u);
            // a gp with the sign bit set is stored as its low word
            ctx.r[28] = _mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(0x8012a000u)));
            sceMpegAddCallback(gptr<void>(kA), 0, 1u, 2u);
            GA2T_CHECK(R32(kB + 0x14) == 0x8012a000u);
        }

        // sceMpegClearRefBuff: six pointers, each non-null one gets +0x28 cleared; returns 1
        {
            fill(kA, 0x100, 0);
            fill(kB, 0x400, 0);
            W32(kA + 0x40, kB);
            fill(kC, 0x400, 0x55);
            W32(kB + 0x1c8, kC);
            W32(kB + 0x1ec, kC + 0x100);
            W32(kB + 0x1dc, kC + 0x200);
            GA2T_CHECK(sceMpegClearRefBuff(gptr<void>(kA)) == 1);
            GA2T_CHECK(R32(kC + 0x28) == 0 && R32(kC + 0x128) == 0 && R32(kC + 0x228) == 0);
            GA2T_CHECK(R8(kC + 0x27) == 0x55 && R8(kC + 0x2c) == 0x55 && R8(kC + 0x2c + 0x100) == 0x55);
            // the order is 1c8, 1d8, 1e8, 1cc, 1dc, 1ec: clearing +0x28 of the first buffer wipes the later pointer 0x1cc
            fill(kB, 0x400, 0);
            fill(kC, 0x400, 0x55);
            W32(kB + 0x1c8, kB + 0x1cc - 0x28);
            W32(kB + 0x1cc, kC);
            GA2T_CHECK(sceMpegClearRefBuff(gptr<void>(kA)) == 1);
            GA2T_CHECK(R32(kB + 0x1cc) == 0 && R32(kC + 0x28) == 0x55555555u);
        }

        // ring word helpers
        fill(kA, 0x40, 0xcc);
        Sce_SetWords0_8_C_And4(gptr<void>(kA), 0x11u, 0x22u);
        GA2T_CHECK(R32(kA) == 0x11 && R32(kA + 4) == 0x22 && R32(kA + 8) == 0x11 && R32(kA + 0xc) == 0x11 && R8(kA + 0x10) == 0xcc);
        W32(kA + 8, 0x1111u);
        W32(kA + 0xc, 0x2222u);
        Sce_CopyWord8ToC(gptr<void>(kA));
        GA2T_CHECK(R32(kA + 8) == 0x1111u && R32(kA + 0xc) == 0x1111u);
        W32(kA + 0xc, 0x3333u);
        Sce_CopyWordCTo8(gptr<void>(kA));
        GA2T_CHECK(R32(kA + 8) == 0x3333u && R32(kA + 0xc) == 0x3333u && R32(kA) == 0x11u);

        // Sce_ClearWord_2d251c touches that word only
        W32(kW2518, 0xdeadbeefu);
        W32(kW251c, 0xdeadbeefu);
        Sce_ClearWord_2d251c();
        GA2T_CHECK(R32(kW251c) == 0 && R32(kW2518) == 0xdeadbeefu);

        // constants
        GA2T_CHECK(Sce_ReturnsOne(gptr<void>(0)) == 1);
        fill(kA, 0x80, 0xff);
        GA2T_CHECK(Sce_StoreWord4_2000_Clear48(gptr<void>(0), gptr<void>(kA)) == 0);
        GA2T_CHECK(allEqual(kA + 0x48, 8, 0) && R32(kA + 4) == 0x2000u && R8(kA + 0x50) == 0xff && R8(kA + 3) == 0xff && R8(kA + 8) == 0xff);

        // sceFsReset / sceSifLoadFileReset
        fill(kM833ba8, 8, 0xaa);
        W32(kW25bc, 0x55u);
        GA2T_CHECK(sceFsReset() == 0);
        GA2T_CHECK(R32(kW25bc) == 0 && allEqual(kM833ba8, 4, 0) && allEqual(kM833ba8 + 4, 4, 0xaa));
        fill(kM834068, 8, 0xbb);
        W32(kW25d8, 0x55u);
        GA2T_CHECK(sceSifLoadFileReset() == 0);
        GA2T_CHECK(R32(kW25d8) == 0xffffffffu && allEqual(kM834068, 4, 0) && allEqual(kM834068 + 4, 4, 0xbb));

        // Sce_ThreeWordsAllDiffer
        W32(kM834068, 0x11111111u);
        W32(kW2518, 0x11111111u);
        W32(kW25dc, kD);
        W32(kD, 0x22222222u);
        GA2T_CHECK(Sce_ThreeWordsAllDiffer() == 0); // first pair equal
        W32(kW2518, 0x33333333u);
        W32(kD, 0x11111111u);
        GA2T_CHECK(Sce_ThreeWordsAllDiffer() == 0); // second pair equal
        W32(kD, 0x33333333u);
        W32(kM834068, 0x44444444u);
        GA2T_CHECK(Sce_ThreeWordsAllDiffer() == 0); // third pair equal
        W32(kD, 0x55555555u);
        GA2T_CHECK(Sce_ThreeWordsAllDiffer() == 1); // all distinct
        W32(kD, 0x33333300u);
        GA2T_CHECK(Sce_ThreeWordsAllDiffer() == 1); // differs in one byte only

        // Sce_InitNodeList64
        fill(kNode, 0x420, 0xcc);
        GA2T_CHECK(Sce_InitNodeList64() == 0);
        bool ok = R32(kHead) == kNode;
        for (uint32_t i = 0; i < 63; ++i)
            ok = ok && R32(kNode + 16 * i) == kNode + 16 * (i + 1);
        ok = ok && R32(kNode + 16 * 63) == 0;
        for (uint32_t i = 0; i < 64; ++i)
            ok = ok && allEqual(kNode + 16 * i + 4, 12, 0xcc);
        GA2T_CHECK(ok);

        return counters().failures - before;
    }
    GA2T_REGISTER(runW21Small);

    int runW21Vu0()
    {
        installArena();
        const int before = counters().failures;
        R5900Context &ctx = installContext();
        // coefficients (x: t^9, y: t^7, z: t^5, w: t^3) of the sine series, one quadword
        const float coef[4] = {1.0f / 362880.0f, -1.0f / 5040.0f, 1.0f / 120.0f, -1.0f / 6.0f};
        constexpr uint32_t kCoefs =
#if GA2_DISC_IS(ZETTAI)
            0x2cfcd0u;
#elif GA2_DISC_IS(MUGEN_1)
            0x2f0000u - 0x3d30u;
#elif GA2_DISC_IS(MUGEN_2)
            0x2d0000u + 0x17d0u;
#elif GA2_DISC_IS(EIGOU_1)
            0x300000u - 0x5c30u;
#else
            0x2f0000u - 0x2c70u;
#endif
        static_assert(kCoefs == kData_Vu0SinCoefs, "coefficient address");
        std::memcpy(mem(kCoefs), coef, 16);
        const float tValues[3] = {0.5f, 1.25f, -0.75f};
        const uint64_t a3Values[4] = {0u, 1u, UINT64_C(0x100000000), UINT64_C(0x8000000000000000)};
        for (float t : tValues)
        {
            for (uint64_t a3 : a3Values)
            {
                ctx.vu0_vf[6] = _mm_set_ps(9.0f, 8.0f, 7.0f, t);
                ctx.vu0_vf[4] = _mm_set_ps(14.0f, 13.0f, 12.0f, 11.0f);
                ctx.vu0_vf[7] = _mm_set_ps(24.0f, 23.0f, 22.0f, 21.0f);
                ctx.vu0_vf[8] = _mm_set_ps(34.0f, 33.0f, 32.0f, 31.0f);
                ctx.vu0_q = 3.0f;
                ctx.r[8] = _mm_set_epi64x(INT64_C(0x1234567890abcdef), INT64_C(-5));
                _sceVu0ecossin(1, 2, 3, static_cast<int64_t>(a3));
                // model: plain float arithmetic in the order of the original
                const float t2 = t * t;
                float p[4];
                for (int i = 0; i < 4; ++i)
                    p[i] = coef[i] * t;
                for (int i = 0; i < 4; ++i)
                    p[i] = p[i] * t2;
                for (int i = 0; i < 3; ++i)
                    p[i] = p[i] * t2;
                float s = t;
                s = s + p[3];
                for (int i = 0; i < 2; ++i)
                    p[i] = p[i] * t2;
                s = s + p[2];
                p[0] = p[0] * t2;
                s = s + p[1];
                s = s + p[0];
                const float s2 = s * s;
                const float w7 = 1.0f - s2;
                const float q = std::sqrt(std::fabs(w7));
                const float c = (a3 != 0u) ? (0.0f - q) : (0.0f + q);
                float v4[4], v5[4], v6[4], v7[4], v8[4];
                _mm_storeu_ps(v4, ctx.vu0_vf[4]);
                _mm_storeu_ps(v5, ctx.vu0_vf[5]);
                _mm_storeu_ps(v6, ctx.vu0_vf[6]);
                _mm_storeu_ps(v7, ctx.vu0_vf[7]);
                _mm_storeu_ps(v8, ctx.vu0_vf[8]);
                GA2T_CHECK(bitsOf(v4[0]) == bitsOf(c) && bitsOf(v4[1]) == bitsOf(s) && v4[2] == 0.0f && v4[3] == 0.0f);
                GA2T_CHECK(v5[0] == 0.0f && v5[1] == 0.0f && v5[2] == 0.0f && v5[3] == 0.0f);
                GA2T_CHECK(bitsOf(v6[0]) == bitsOf(t2) && v6[1] == 7.0f && v6[2] == 8.0f && bitsOf(v6[3]) == bitsOf(t));
                GA2T_CHECK(bitsOf(v7[0]) == bitsOf(q) && v7[1] == 22.0f && v7[2] == 23.0f && bitsOf(v7[3]) == bitsOf(w7));
                GA2T_CHECK(bitsOf(v8[0]) == bitsOf(p[0]) && bitsOf(v8[1]) == bitsOf(p[1]) && bitsOf(v8[2]) == bitsOf(p[2]) &&
                           bitsOf(v8[3]) == bitsOf(p[3]));
                GA2T_CHECK(bitsOf(ctx.vu0_q) == bitsOf(q));
                // t0 = the coefficient address (lui/addiu of this disc), upper 64 bits untouched
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[8]) == static_cast<int64_t>(kCoefs));
                GA2T_CHECK(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[8], ctx.r[8])) == INT64_C(0x1234567890abcdef));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW21Vu0);

    int runW21Sif()
    {
        installArena();
        const int before = counters().failures;
        R5900Context &ctx = installContext();
        constexpr uint32_t kEie = 0x10000u;

        // sceSifSetRpcQueue: empty chain, then a second queue appended behind the first, then a third
        {
            ctx.cop0_status |= kEie;
            fill(kA, 0x40, 0xcc);
            fill(kB, 0x40, 0xcc);
            fill(kC, 0x40, 0xcc);
            W32(kObj + 0x28, 0);
            // interrupts end enabled; DIntr cleared them, so EIntr reports "were disabled" (0)
            GA2T_CHECK(sceSifSetRpcQueue(gptr<void>(kA), 0x77u) == 0);
            GA2T_CHECK((ctx.cop0_status & kEie) != 0u);
            GA2T_CHECK(R32(kA) == 0x77u && allEqual(kA + 4, 0x14, 0) && R8(kA + 0x18) == 0xcc && R32(kObj + 0x28) == kA);
            sceSifSetRpcQueue(gptr<void>(kB), 0x88u);
            GA2T_CHECK(R32(kObj + 0x28) == kA && R32(kA + 0x14) == kB && R32(kB) == 0x88u && R32(kB + 0x14) == 0);
            sceSifSetRpcQueue(gptr<void>(kC), 0x99u);
            GA2T_CHECK(R32(kA + 0x14) == kB && R32(kB + 0x14) == kC && R32(kC + 0x14) == 0 && R32(kC) == 0x99u);
            // interrupts initially disabled: still enabled on return
            ctx.cop0_status &= ~kEie;
            sceSifSetRpcQueue(gptr<void>(kD), 1u);
            GA2T_CHECK((ctx.cop0_status & kEie) != 0u && R32(kC + 0x14) == kD);
        }

        // sceSifRegisterRpc: serve record fields, queue word +8, chain through +0x38
        {
            ctx.cop0_status |= kEie;
            fill(kA, 0x80, 0xcc); // serve 1
            fill(kB, 0x80, 0xcc); // serve 2
            fill(kC, 0x80, 0xcc); // serve 3
            fill(kD, 0x80, 0);    // queue
            GA2T_CHECK(sceSifRegisterRpc(gptr<void>(kA), 0x11u, 0x22u, 0x33u, 0x44u, 0x55u, gptr<void>(kD)) == 0);
            GA2T_CHECK((ctx.cop0_status & kEie) != 0u);
            GA2T_CHECK(R32(kA) == 0x11u && R32(kA + 4) == 0x22u && R32(kA + 8) == 0x33u && R32(kA + 0x10) == 0x44u &&
                       R32(kA + 0x14) == 0x55u && R32(kA + 0x38) == 0 && R32(kA + 0x3c) == 0 && R32(kA + 0x40) == kD);
            GA2T_CHECK(R8(kA + 0xc) == 0xcc && R8(kA + 0x44) == 0xcc && R32(kD + 8) == kA);
            sceSifRegisterRpc(gptr<void>(kB), 1u, 2u, 3u, 4u, 5u, gptr<void>(kD));
            GA2T_CHECK(R32(kD + 8) == kA && R32(kA + 0x38) == kB && R32(kB + 0x40) == kD && R32(kB) == 1u);
            sceSifRegisterRpc(gptr<void>(kC), 6u, 7u, 8u, 9u, 10u, gptr<void>(kD));
            GA2T_CHECK(R32(kA + 0x38) == kB && R32(kB + 0x38) == kC && R32(kC + 0x38) == 0);
        }

        // sceSifGetNextRequest
        {
            ctx.cop0_status |= kEie;
            fill(kA, 0x80, 0);
            fill(kB, 0x80, 0);
            W32(kB + 0x3c, kC);
            W32(kA + 0xc, kB);
            W32(kA + 4, 0x99u);
            GA2T_CHECK(sceSifGetNextRequest(gptr<void>(kA)).addr == kB);
            GA2T_CHECK(R32(kA + 4) == 1u && R32(kA + 0xc) == kC && (ctx.cop0_status & kEie) != 0u);
            W32(kB + 0x3c, 0);
            W32(kA + 0xc, kB);
            GA2T_CHECK(sceSifGetNextRequest(gptr<void>(kA)).addr == kB);
            GA2T_CHECK(R32(kA + 4) == 1u && R32(kA + 0xc) == 0u);
            GA2T_CHECK(sceSifGetNextRequest(gptr<void>(kA)).addr == 0u);
            GA2T_CHECK(R32(kA + 4) == 0u && R32(kA + 0xc) == 0u);
            ctx.cop0_status &= ~kEie;
            W32(kA + 4, 0x99u);
            GA2T_CHECK(sceSifGetNextRequest(gptr<void>(kA)).addr == 0u && R32(kA + 4) == 0u && (ctx.cop0_status & kEie) != 0u);
        }

        // sceGsSetDefTexEnv: model by multiplication modulo 2^64 of the sign-extended halfwords
        {
            struct Case
            {
                int16_t flag, a2, a3, a4, a5, a6, a7, s0, s1, s2, s3;
            };
            const Case cases[] = {
                {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0},
                {1, 0x123, 0x10, 0x3f, 0x8, 0x9, 0x1, 0x1, 0x40, 0x7, 1},
                {static_cast<int16_t>(0x4000), -1, -2, -3, -4, -5, -6, -7, -8, -9, -1},
                {0, static_cast<int16_t>(0x8000), 0x7fff, static_cast<int16_t>(0x8001), 0x7ffe, static_cast<int16_t>(0xc000), 0x4000,
                 static_cast<int16_t>(0xffff), 0x1000, 3, 2},
                {0x100, 5, 6, 7, 8, 9, 10, 11, 12, 2, 0x7fff},
            };
            for (const Case &c : cases)
            {
                fill(kA, 0x80, 0xee);
                const int32_t r = sceGsSetDefTexEnv(gptr<void>(kA), c.flag, c.a2, c.a3, c.a4, c.a5, c.a6, c.a7, c.s0, c.s1, c.s2, c.s3);
                auto sx = [](int16_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); };
                // fields: a2 at bit 0, a3 at 14, a4 at 20, a5 at 26, a6 at 30, a7 at 35, bit 34 set, s0 at 37, s1 at 51, s2 at 61
                // (sign extension of every field is kept: the original ORs 64-bit sign-extended values)
                const uint64_t expected = sx(c.a2) | (sx(c.a3) * (UINT64_C(1) << 14)) | (sx(c.a4) * (UINT64_C(1) << 20)) |
                                          (sx(c.a5) * (UINT64_C(1) << 26)) | (sx(c.a6) * (UINT64_C(1) << 30)) |
                                          (UINT64_C(1) << 34) | (sx(c.a7) * (UINT64_C(1) << 35)) |
                                          (sx(c.s0) * (UINT64_C(1) << 37)) | (sx(c.s1) * (UINT64_C(1) << 51)) |
                                          (sx(c.s2) * (UINT64_C(1) << 61));
                const uint64_t last = ((sx(c.s3) & 1u) * 32u) | (sx(c.s3) * 64u);
                GA2T_CHECK(r == 4);
                GA2T_CHECK(R64(kA + 8) == ((static_cast<uint16_t>(c.flag) == 0) ? 0x7fu : 0x3fu));
                GA2T_CHECK(R64(kA + 0x28) == 6u && R64(kA + 0x30) == 5u && R64(kA + 0x18) == 0x14u && R64(kA + 0x38) == 8u && R64(kA) == 0u);
                GA2T_CHECK(R64(kA + 0x20) == expected);
                GA2T_CHECK(R64(kA + 0x10) == last);
                GA2T_CHECK(R8(kA + 0x40) == 0xee);
            }
        }

        // sceMpegAddStrCallback
        {
            ctx.r[28] = _mm_cvtsi64_si128(0x2b0000);
            const uint32_t kEntries = 0x00a00000u;
            // type records: key base at +0, selector at +8
            fill(kTab19c8, 0xc0, 0);
            const uint64_t base[6] = {0x1000u, 0x2000u, 0x3000u, 0x4000u, 0x5000u, 0x6000u};
            const uint64_t selector[6] = {UINT64_C(0xffff000000), UINT64_C(0xffffffffff), UINT64_C(0xff00000000), 7u,
                                          UINT64_C(0xffff000001), UINT64_C(0xff00000001)};
            for (uint32_t i = 0; i < 6; ++i)
            {
                W64(kTab19c8 + 16 * i, base[i]);
                W64(kTab19c8 + 16 * i + 8, selector[i]);
            }
            W64(kTab19c8 + 16 * 10 + 8, UINT64_C(0xabcdef0123456789)); // read for strType 10 (table[10]'s doubleword)
            auto reset = [&](int32_t count) {
                fill(kA, 0x100, 0);
                fill(kB, 0x100, 0);
                fill(kEntries, 0x800, 0xcc);
                W32(kA + 0x40, kB);
                W32(kB + 0x60, kEntries);
                W32(kB + 0x64, static_cast<uint32_t>(count));
            };
            // new entry with the 0x18 shift
            reset(0);
            GA2T_CHECK(sceMpegAddStrCallback(gptr<void>(kA), 0, 0x55, 0xf1u, 0xd1u) == 0);
            GA2T_CHECK(R64(kEntries) == (base[0] | (UINT64_C(0x55) << 0x18)) && R64(kEntries + 8) == selector[0] &&
                       R32(kEntries + 0x10) == 0xf1u && R32(kEntries + 0x14) == 0xd1u && R32(kEntries + 0x18) == 0x2b0000u &&
                       R32(kB + 0x64) == 1u);
            GA2T_CHECK(R8(kEntries + 0x1c) == 0xcc && R8(kEntries + 0x20) == 0xcc);
            // shift 0 and shift 0x20 (ch with upper bits set is shifted as a whole register)
            reset(0);
            sceMpegAddStrCallback(gptr<void>(kA), 1, 0x3, 1u, 2u);
            GA2T_CHECK(R64(kEntries) == (base[1] | 3u));
            reset(0);
            sceMpegAddStrCallback(gptr<void>(kA), 2, UINT64_C(0x300000055), 1u, 2u);
            GA2T_CHECK(R64(kEntries) == (base[2] | (UINT64_C(0x300000055) << 0x20)));
            // selectors that match no case: key 0 (but the record's selector is still copied)
            for (uint32_t type = 3; type < 6; ++type)
            {
                reset(0);
                sceMpegAddStrCallback(gptr<void>(kA), type, 0x77, 1u, 2u);
                GA2T_CHECK(R64(kEntries) == 0u && R64(kEntries + 8) == selector[type]);
            }
            // strType >= 10: key 0, the record read is table + (type << 4) + 8
            reset(0);
            sceMpegAddStrCallback(gptr<void>(kA), 10, 0x77, 1u, 2u);
            GA2T_CHECK(R64(kEntries) == 0u && R64(kEntries + 8) == UINT64_C(0xabcdef0123456789));
            // the whole register is compared: 2^32 + 0 is not < 10, the record read uses the low word (record 0)
            reset(0);
            sceMpegAddStrCallback(gptr<void>(kA), UINT64_C(0x100000000), 0x77, 1u, 2u);
            GA2T_CHECK(R64(kEntries) == 0u && R64(kEntries + 8) == selector[0]);
            // an existing key is found: returns the old function, overwrites, and the count still increases
            reset(2);
            W64(kEntries, 0x9999u);
            W64(kEntries + 32, base[0] | (UINT64_C(0x55) << 0x18));
            W32(kEntries + 32 + 0x10, 0x80000042u);
            GA2T_CHECK(sceMpegAddStrCallback(gptr<void>(kA), 0, 0x55, 0xf2u, 0xd2u) == static_cast<int32_t>(0x80000042u));
            GA2T_CHECK(R32(kEntries + 32 + 0x10) == 0xf2u && R32(kEntries + 32 + 0x14) == 0xd2u && R64(kEntries) == 0x9999u &&
                       R32(kB + 0x64) == 3u && R64(kEntries + 64) == 0xccccccccccccccccull);
            // a match at entry 0
            reset(1);
            W64(kEntries, base[1] | 4u);
            W32(kEntries + 0x10, 0x31u);
            GA2T_CHECK(sceMpegAddStrCallback(gptr<void>(kA), 1, 4, 5u, 6u) == 0x31 && R32(kEntries + 0x10) == 5u && R32(kB + 0x64) == 2u);
            // no match with count 2: appended at index 2
            reset(2);
            W64(kEntries, 1u);
            W64(kEntries + 32, 2u);
            GA2T_CHECK(sceMpegAddStrCallback(gptr<void>(kA), 0, 0x66, 5u, 6u) == 0 && R64(kEntries + 64) == (base[0] | (UINT64_C(0x66) << 0x18)) &&
                       R32(kB + 0x64) == 3u);
            // a count of 0x40: index 0x40 is not stored and the count is not changed
            reset(0x40);
            for (uint32_t i = 0; i < 0x40; ++i)
                W64(kEntries + 32 * i, 0x70000u + i);
            fill(kEntries + 0x800, 0x40, 0xcc);
            GA2T_CHECK(sceMpegAddStrCallback(gptr<void>(kA), 0, 0x66, 5u, 6u) == 0 && R32(kB + 0x64) == 0x40u &&
                       allEqual(kEntries + 0x800, 0x40, 0xcc));
            // a negative count: the search is skipped, entry 0 is overwritten and the count becomes 0
            reset(-1);
            W32(kEntries + 0x10, 0x31u);
            GA2T_CHECK(sceMpegAddStrCallback(gptr<void>(kA), 0, 0, 5u, 6u) == 0 && R64(kEntries) == base[0] && R32(kEntries + 0x10) == 5u &&
                       R32(kB + 0x64) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW21Sif);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        struct ClassifyCheckpoint
        {
            uint32_t pc = 0, branchPc = 0, sp = 0;
            uint64_t v0 = 0, v1 = 0, a0 = 0, a1 = 0, a2 = 0, ra = 0, cycles = 0;
            uint64_t highSp = 0;
            bool inDelaySlot = true;
        } g_classifyCheckpoint;

        bool observeClassifyCheckpoint(PS2Runtime &runtime, R5900Context *ctx)
        {
            g_classifyCheckpoint = {ctx->pc, ctx->branch_pc, static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])),
                                   static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])),
                                   static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[3])),
                                   static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4])),
                                   static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[5])),
                                   static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[6])),
                                   static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31])),
                                   runtime.eeScheduler().eeCycleCount(),
                                   static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx->r[29], ctx->r[29]))),
                                   ctx->in_delay_slot};
            return true;
        }
    }

    int runW21Common()
    {
        const int before = counters().failures;
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        struct RestoreArena
        {
            uint8_t *previous;
            ~RestoreArena() { ::ga2::g_arena = previous; }
        } restore{::ga2::g_arena};
        ::ga2::g_arena = runtime.memory().getRDRAM();
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        PS2Runtime *const oldRuntime = ::ga2::g_env.runtime;
        auto oldCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &observeClassifyCheckpoint;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagOff = 0xd0u, kIdOff = 0xd8u, kIdxOff = 0xfcu;
        constexpr uint32_t kDoubleBase = 0xd0u;
#else
        constexpr uint32_t kFlagOff = 0xa8u, kIdOff = 0xb0u, kIdxOff = 0xd4u;
        constexpr uint32_t kDoubleBase = 0xa0u;
#endif
        // Common_LookupMaskedByte48 data (wave t18): bit 0 and bit 2 of the first mask, table[0] = 1, table[2] = 7
        const uint32_t kMask0 = kData_Word_2ce400, kTable = kData_Table_2ce130;
        W32(kMask0, 0x5u);
        W8(kTable + 0, 1);
        W8(kTable + 2, 7);
        const uint32_t self = 0x00a00000u;
        const uint32_t entrySp = 0x80100000u;
        constexpr uint64_t kSpHigh = 0x1bc00000feed0000ull;
        ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(kSpHigh), entrySp);
        constexpr uint64_t kGprHigh = 0x2bc00000feed0000ull;
        for (unsigned reg = 2; reg <= 6; ++reg)
            ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kGprHigh + reg), 0);
        ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(kGprHigh + 31u), 0x00123456u);
        ::ga2::abi::setScalarReg(ctx.r[4], self);
        auto slot = [&](uint32_t n, uint32_t flags, uint32_t id, uint32_t idx) {
            W32(self + n * 0x48 + kFlagOff, flags);
            W32(self + n * 0x48 + kIdOff, id);
            W32(self + n * 0x48 + kIdxOff, idx);
            // Distinguish the delay-slot address self + slot*0x48 + kIdxOff from a double-added slot base.
            W32(self + n * 0x48 + kDoubleBase + kIdxOff, idx == 0u ? 2u : 0u);
        };
        slot(0, 1, 0x100, 0);
        slot(1, 1, 0x80000001u, 2);
        slot(2, 1, 0x00000002, 1);
        slot(3, 2, 0x103, 0);
        auto call = [&](int64_t id) {
            ::ga2::abi::setScalarReg(ctx.r[4], self);
            ::ga2::abi::setScalarReg(ctx.r[5], static_cast<uint64_t>(id));
            return Common_ClassifySlot(gptr<void>(self), id);
        };
        GA2T_CHECK(call(0) == 0);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[6]) == 1); // beqz still executes sltiu's delay slot
        runtime.eeScheduler().requestStop();
        const uint64_t checkpointStart = runtime.eeScheduler().eeCycleCount();
        GA2T_CHECK(call(0x100) == 2);                                  // slot 0 (low byte 0), id word 0x100, lookup returned 1
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == checkpointStart + ::EeScheduler::kGuestDispatchCycles);
        GA2T_CHECK(g_classifyCheckpoint.pc == kAddr_Common_LookupMaskedByte48 &&
                   g_classifyCheckpoint.branchPc == kAddr_Common_ClassifySlot + 0x5cu &&
                   !g_classifyCheckpoint.inDelaySlot &&
                   g_classifyCheckpoint.sp == entrySp - 0x10u &&
                   g_classifyCheckpoint.highSp == kSpHigh &&
                   g_classifyCheckpoint.v0 == self && g_classifyCheckpoint.v1 == 0u &&
                   g_classifyCheckpoint.a0 == 0u && g_classifyCheckpoint.a1 == 1u &&
                   g_classifyCheckpoint.a2 == 0u &&
                   g_classifyCheckpoint.ra == kAddr_Common_ClassifySlot + 0x64u &&
                   g_classifyCheckpoint.cycles == checkpointStart + ::EeScheduler::kGuestDispatchCycles);
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == 2 && _mm_cvtsi128_si64(ctx.r[3]) == 1 &&
                   _mm_cvtsi128_si64(ctx.r[4]) == 0 && _mm_cvtsi128_si64(ctx.r[5]) == 0 &&
                   _mm_cvtsi128_si64(ctx.r[6]) == 0 &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[29])) ==
                       static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(entrySp))) &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[29], ctx.r[29]))) == kSpHigh &&
                   _mm_cvtsi128_si64(ctx.r[31]) == 0x00123456u);
        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[2], ctx.r[2]))) == kGprHigh + 2u &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[3], ctx.r[3]))) == kGprHigh + 3u &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[4], ctx.r[4]))) == kGprHigh + 4u &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[5], ctx.r[5]))) == kGprHigh + 5u &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[6], ctx.r[6]))) == kGprHigh + 6u &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[31], ctx.r[31]))) == kGprHigh + 31u);
        GA2T_CHECK(call(INT64_C(0xffffffff80000001)) == 1);           // slot 1, sign-extended id word, lookup returned 7
        GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == 1 && _mm_cvtsi128_si64(ctx.r[3]) == 1 &&
                   _mm_cvtsi128_si64(ctx.r[4]) == 6 && _mm_cvtsi128_si64(ctx.r[5]) == 2 &&
                   _mm_cvtsi128_si64(ctx.r[6]) == 0x48);
        GA2T_CHECK(call(INT64_C(0x80000001)) == 0);                   // the id word is sign-extended: no match with the unsigned value
        GA2T_CHECK(call(INT64_C(0x100000001)) == 0);                  // upper bits set: slot 1's word differs
        GA2T_CHECK(call(2) == 1);                                      // slot 2: index 1 is masked out (-1): not 1 -> 1
        GA2T_CHECK(call(0x103) == 3);                                  // slot 3: flag bit 1
        GA2T_CHECK(call(4) == 0 && call(0x104) == 0 && call(-1) == 0); // slot number >= 4
        GA2T_CHECK(call(0x101) == 0);                                  // slot 1, id word differs
        slot(0, 0, 0x100, 0);
        GA2T_CHECK(call(0x100) == 0);                                  // neither flag set
        slot(0, 3, 0x100, 0);
        GA2T_CHECK(call(0x100) == 3);                                  // bit 1 wins over bit 0
        slot(0, 0x1, 0x100, 0xffffffffu);                              // index word -1: sign-extended, out of range
        GA2T_CHECK(call(0x100) == 1);
        ::ga2::abi::g_checkpointService = oldCheckpoint;
        ::ga2::g_env.runtime = oldRuntime;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW21Common);
#endif
} // namespace tests
GA2_END_DISC_NS
