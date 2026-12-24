#pragma once
// VU0 macro mode (COP2) exactly as the recompiled code computes it: every helper is the expression the recompiler's
// COP2 translator emits (see the generated program; PS2_VADD/PS2_VMUL... are plain SSE in ps2_runtime_macros.h). That
// is plain IEEE single precision per lane, round to nearest, denormals and infinities as SSE has them: NOT the PS2's
// VU float rules, because the reference is the recompiled program, not the console. Operand order is kept (it decides
// which NaN an SSE operation returns), and so is the blend of the destination field.
//
// The registers are those of the call being served (ga2::g_env.ctx): a native function reads the ones its original
// reads before writing them, computes on __m128 values, and writes back every register its original leaves changed
// (vf, ACC, Q), so that the machine state after the call is the original's (the lockstep harness compares it).
// vf0 is read from the context too: the reference keeps it in the context like any other register (and a thread
// started by StartThread begins with all of it zero, w included).
//
//   dest field   template argument D: X=1 Y=2 Z=4 W=8, combined (XYZW = 15); lanes not in D keep the old value
//   broadcast    bc<L>(v) with L = 0..3 (x..w): the "vaddx"/"vmuly"... forms pass bc<..>(ft) as ft
#include "ga2/ee.h"

#include <cmath>
#include <cstdint>

namespace ga2::vu0
{
    using Vec = __m128;

    enum : unsigned
    {
        X = 1u,
        Y = 2u,
        Z = 4u,
        W = 8u,
        XY = X | Y,
        XYZ = X | Y | Z,
        ZW = Z | W,
        YZW = Y | Z | W,
        XYZW = 15u
    };
    enum Lane : int
    {
        x = 0,
        y = 1,
        z = 2,
        w = 3
    };

    // ------------------------------------------------------------------ registers of the call being served
    inline Vec reg(unsigned n) { return g_env.ctx->vu0_vf[n]; }
    inline void set(unsigned n, Vec v) { g_env.ctx->vu0_vf[n] = v; }
    inline Vec acc() { return g_env.ctx->vu0_acc; }
    inline void setAcc(Vec v) { g_env.ctx->vu0_acc = v; }
    inline float q() { return g_env.ctx->vu0_q; }
    inline void setQ(float v) { g_env.ctx->vu0_q = v; }

    // ------------------------------------------------------------------ fields and lanes
    template <unsigned D>
    inline Vec mask()
    {
        return _mm_castsi128_ps(_mm_set_epi32((D & W) ? -1 : 0, (D & Z) ? -1 : 0, (D & Y) ? -1 : 0, (D & X) ? -1 : 0));
    }
    // The destination after an operation with field D: res in D's lanes, old elsewhere (_mm_blendv_ps as generated).
    template <unsigned D>
    inline Vec blend(Vec old, Vec res)
    {
        static_assert(D >= 1u && D <= 15u, "dest field");
        if constexpr (D == XYZW)
            return res;
        else
            return _mm_blendv_ps(old, res, mask<D>());
    }
    // ft broadcast from one lane (the bc field of vaddx/vmuly/...)
    template <int L>
    inline Vec bc(Vec v)
    {
        return _mm_shuffle_ps(v, v, _MM_SHUFFLE(L, L, L, L));
    }
    // One lane as a float (vdiv/vsqrt operands, qmfc2 of a lane, ...)
    template <int L>
    inline float lane(Vec v)
    {
        return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(0, 0, 0, L)));
    }
    inline uint32_t bits(float f)
    {
        uint32_t b;
        std::memcpy(&b, &f, 4);
        return b;
    }

    // ------------------------------------------------------------------ memory and GPR moves
    inline Vec lqc2(uint32_t address) { return _mm_castsi128_ps(load128(address)); } // address & ~15
    inline void sqc2(uint32_t address, Vec v) { store128(address, _mm_castps_si128(v)); }
    inline Vec qmtc2(__m128i gpr) { return _mm_castsi128_ps(gpr); }
    inline __m128i qmfc2(Vec v) { return _mm_castps_si128(v); }
    // "mfc1 $gpr, $fN; qmtc2 $gpr, $vfM": the GPR's low 64 bits are the float's bits sign-extended (SET_GPR_U32), the
    // upper 64 bits are what the GPR held at the call's entry (no instruction before wrote them).
    inline Vec qmtc2AfterMfc1(float f, unsigned gpr)
    {
        uint32_t b;
        std::memcpy(&b, &f, 4);
        const __m128i lo = _mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(b)));
        const __m128i hi = gpr128(gpr);
        return _mm_castsi128_ps(_mm_unpacklo_epi64(lo, _mm_unpackhi_epi64(hi, hi)));
    }

    // ------------------------------------------------------------------ FMAC operations (fd, fs, ft as written)
    template <unsigned D>
    inline Vec add(Vec fd, Vec fs, Vec ft) { return blend<D>(fd, _mm_add_ps(fs, ft)); }
    template <unsigned D>
    inline Vec sub(Vec fd, Vec fs, Vec ft) { return blend<D>(fd, _mm_sub_ps(fs, ft)); }
    template <unsigned D>
    inline Vec mul(Vec fd, Vec fs, Vec ft) { return blend<D>(fd, _mm_mul_ps(fs, ft)); }
    // vaddq/vsubq/vmulq: ft is Q in every lane
    template <unsigned D>
    inline Vec addq(Vec fd, Vec fs, float q) { return blend<D>(fd, _mm_add_ps(fs, _mm_set1_ps(q))); }
    template <unsigned D>
    inline Vec subq(Vec fd, Vec fs, float q) { return blend<D>(fd, _mm_sub_ps(fs, _mm_set1_ps(q))); }
    template <unsigned D>
    inline Vec mulq(Vec fd, Vec fs, float q) { return blend<D>(fd, _mm_mul_ps(fs, _mm_set1_ps(q))); }
    // vmadd/vmsub: acc + fs*ft, acc - fs*ft (two roundings, no fused multiply-add)
    template <unsigned D>
    inline Vec madd(Vec fd, Vec acc, Vec fs, Vec ft) { return blend<D>(fd, _mm_add_ps(acc, _mm_mul_ps(fs, ft))); }
    template <unsigned D>
    inline Vec msub(Vec fd, Vec acc, Vec fs, Vec ft) { return blend<D>(fd, _mm_sub_ps(acc, _mm_mul_ps(fs, ft))); }
    // the ACC-destination forms return the new ACC
    template <unsigned D>
    inline Vec mula(Vec acc, Vec fs, Vec ft) { return blend<D>(acc, _mm_mul_ps(fs, ft)); }
    template <unsigned D>
    inline Vec adda(Vec acc, Vec fs, Vec ft) { return blend<D>(acc, _mm_add_ps(fs, ft)); }
    template <unsigned D>
    inline Vec madda(Vec acc, Vec fs, Vec ft) { return blend<D>(acc, _mm_add_ps(acc, _mm_mul_ps(fs, ft))); }
    template <unsigned D>
    inline Vec msuba(Vec acc, Vec fs, Vec ft) { return blend<D>(acc, _mm_sub_ps(acc, _mm_mul_ps(fs, ft))); }
    // vopmula.xyz ACC, fs, ft / vopmsub.xyz fd, fs, ft: the cross-product pair
    inline Vec opmula(Vec acc, Vec fs, Vec ft)
    {
        const Vec fsYzx = _mm_shuffle_ps(fs, fs, _MM_SHUFFLE(3, 0, 2, 1));
        const Vec ftZxy = _mm_shuffle_ps(ft, ft, _MM_SHUFFLE(3, 1, 0, 2));
        return blend<XYZ>(acc, _mm_mul_ps(fsYzx, ftZxy));
    }
    inline Vec opmsub(Vec fd, Vec acc, Vec fs, Vec ft)
    {
        const Vec fsYzx = _mm_shuffle_ps(fs, fs, _MM_SHUFFLE(3, 0, 2, 1));
        const Vec ftZxy = _mm_shuffle_ps(ft, ft, _MM_SHUFFLE(3, 1, 0, 2));
        return blend<XYZ>(fd, _mm_sub_ps(acc, _mm_mul_ps(fsYzx, ftZxy)));
    }
    // vmax/vmini compare the raw bits as sign-magnitude integers and copy one operand unchanged (integers, denormals and NaNs
    // included), like the runtime's PS2_VMAX/PS2_VMINI
    inline __m128i magnitudeOrder(Vec v)
    {
        const __m128i bits = _mm_castps_si128(v);
        return _mm_xor_si128(bits, _mm_srli_epi32(_mm_srai_epi32(bits, 31), 1));
    }
    inline Vec greater(Vec a, Vec b) { return _mm_castsi128_ps(_mm_cmpgt_epi32(magnitudeOrder(a), magnitudeOrder(b))); }
    template <unsigned D>
    inline Vec max(Vec fd, Vec fs, Vec ft) { return blend<D>(fd, _mm_blendv_ps(ft, fs, greater(fs, ft))); }
    template <unsigned D>
    inline Vec mini(Vec fd, Vec fs, Vec ft) { return blend<D>(fd, _mm_blendv_ps(fs, ft, greater(fs, ft))); }

    // ------------------------------------------------------------------ moves
    template <unsigned D>
    inline Vec move(Vec fd, Vec fs) { return blend<D>(fd, fs); }
    // vmr32: fd = (fs.y, fs.z, fs.w, fs.x) in D's lanes
    template <unsigned D>
    inline Vec mr32(Vec fd, Vec fs) { return blend<D>(fd, _mm_shuffle_ps(fs, fs, _MM_SHUFFLE(0, 3, 2, 1))); }

    // ------------------------------------------------------------------ conversions
    // vftoiN: truncation of fs * 2^N; values >= 2^31 give 0x7fffffff (the xor with the compare mask), NaN and values
    // below -2^31 give 0x80000000 (cvttps)
    template <unsigned D, int N>
    inline Vec ftoi(Vec fd, Vec fs)
    {
        constexpr float kScale = N == 0 ? 1.0f : N == 4 ? 16.0f : N == 12 ? 4096.0f : 32768.0f;
        const Vec src = _mm_mul_ps(fs, _mm_set1_ps(kScale));
        const __m128i r = _mm_xor_si128(_mm_cvttps_epi32(src), _mm_castps_si128(_mm_cmpge_ps(src, _mm_set1_ps(2147483648.0f))));
        return blend<D>(fd, _mm_castsi128_ps(r));
    }
    // vitofN: the lanes as int32, converted, times 2^-N
    template <unsigned D, int N>
    inline Vec itof(Vec fd, Vec fs)
    {
        constexpr float kScale = N == 0 ? 1.0f : N == 4 ? 0.0625f : N == 12 ? 1.0f / 4096.0f : 1.0f / 32768.0f;
        const Vec r = _mm_mul_ps(_mm_cvtepi32_ps(_mm_castps_si128(fs)), _mm_set1_ps(kScale));
        return blend<D>(fd, r);
    }

    // ------------------------------------------------------------------ the Q unit
    // vdiv Q, fs.fsf, ft.ftf: a zero divisor gives the largest float with the sign of the quotient
    inline float div(float fs, float ft)
    {
        return (ft != 0.0f) ? (fs / ft) : std::copysign(3.402823466e+38f, (std::signbit(fs) != std::signbit(ft)) ? -1.0f : 1.0f);
    }
    // vsqrt Q, ft.ftf: the root of the magnitude
    inline float sqrt(float ft) { return sqrtf(fabsf(ft)); }
} // namespace ga2::vu0
