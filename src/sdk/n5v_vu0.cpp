// libvu0, the SDK's VU0 macro-mode matrix and vector library (N5). Hand-written COP2 assembly in the original: every
// function is translated instruction by instruction with the helpers of ga2/vu0.h (the reference's own SSE
// expressions), so results are bit-equal to the recompiled code, NaN and denormal lanes included; and every VU0
// register the original leaves changed (vf, ACC, Q) is written back to the context at the end, as the original leaves
// it (the lockstep harness compares that state). Names: the analyzer's SDK symbol database (analysis/<disc>/
// analyzer.toml) where it matched; the unmatched small ones are named for what they do (Vu0_...).
// Matrices are 4 rows of 4 floats (sceVu0FMATRIX), vectors 4 floats; lqc2/sqc2/lq/sq ignore the low four address bits.
#include "ga2gen.h"

#include "ga2/data_addr_n5_v.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
using vu0::Vec;
using vu0::X;
using vu0::XY;
using vu0::XYZ;
using vu0::XYZW;
using vu0::Y;
using vu0::YZW;
using vu0::Z;
using vu0::ZW;
using vu0::W;
using vu0::bc;
using vu0::lqc2;
using vu0::sqc2;

namespace
{
    // the `vmulax; vmadday; vmaddaz; vmaddw` product of a matrix (columns c0..c3) and a vector, as ACC and result
    struct MulOut
    {
        Vec acc, res;
    };
    inline MulOut matVec(Vec c0, Vec c1, Vec c2, Vec c3, Vec v, Vec acc, Vec res)
    {
        acc = vu0::mula<XYZW>(acc, c0, bc<vu0::x>(v));
        acc = vu0::madda<XYZW>(acc, c1, bc<vu0::y>(v));
        acc = vu0::madda<XYZW>(acc, c2, bc<vu0::z>(v));
        res = vu0::madd<XYZW>(res, acc, c3, bc<vu0::w>(v));
        return {acc, res};
    }
} // namespace

// orig zettai 0x00249308, mugen-1 0x00262f08, mugen-2 0x0024adb8, eigou-1 0x0026fc80, eigou-2 0x00263f78; cluster 5144
// out = m * v (vf4..vf7 the rows of m used as columns, vf8 = v, the result in vf9).
void sceVu0ApplyMatrix(gptr<float> out, gptr<float> m, gptr<float> v)
{
    const Vec vf4 = lqc2(m.addr + 0x00), vf5 = lqc2(m.addr + 0x10), vf6 = lqc2(m.addr + 0x20), vf7 = lqc2(m.addr + 0x30);
    const Vec vf8 = lqc2(v.addr);
    const MulOut r = matVec(vf4, vf5, vf6, vf7, vf8, vu0::acc(), vu0::reg(9));
    sqc2(out.addr, r.res);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, r.res);
    vu0::setAcc(r.acc);
}

// orig zettai 0x00249338, mugen-1 0x00262f38, mugen-2 0x0024ade8, eigou-1 0x0026fcb0, eigou-2 0x00263fa8; cluster 5145
// out = a * b, row by row: out[i] = a * b[i] (as ApplyMatrix with a's rows in vf4..vf7). out may be b (each row is
// read before it is written).
void sceVu0MulMatrix(gptr<float> out, gptr<float> a, gptr<float> b)
{
    const Vec vf4 = lqc2(a.addr + 0x00), vf5 = lqc2(a.addr + 0x10), vf6 = lqc2(a.addr + 0x20), vf7 = lqc2(a.addr + 0x30);
    Vec vf8 = vu0::reg(8);
    MulOut r{vu0::acc(), vu0::reg(9)};
    uint32_t dst = out.addr, src = b.addr;
    for (int32_t i = 4; i != 0; --i)
    {
        vf8 = lqc2(src);
        r = matVec(vf4, vf5, vf6, vf7, vf8, r.acc, r.res);
        sqc2(dst, r.res);
        src += 0x10u;
        dst += 0x10u;
    }
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, r.res);
    vu0::setAcc(r.acc);
}

// orig zettai 0x00249380, mugen-1 0x00262f80, mugen-2 0x0024ae30, eigou-1 0x0026fcf8, eigou-2 0x00263ff0; cluster 5146
// out = a x b (vopmula/vopmsub), w = vf6.w - vf6.w of the register's old w (0, or NaN for an infinite/NaN old w).
// (libvu0's sceVu0OuterProduct by its body; the symbol database did not match it.)
void Vu0_OuterProduct(gptr<float> out, gptr<float> a, gptr<float> b)
{
    const Vec vf4 = lqc2(a.addr), vf5 = lqc2(b.addr);
    const Vec acc = vu0::opmula(vu0::acc(), vf4, vf5);
    Vec vf6 = vu0::opmsub(vu0::reg(6), acc, vf5, vf4);
    vf6 = vu0::sub<W>(vf6, vf6, vf6);
    sqc2(out.addr, vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::setAcc(acc);
}

// orig zettai 0x002493a0, mugen-1 0x00262fa0, mugen-2 0x0024ae50, eigou-1 0x0026fd18, eigou-2 0x00264010; cluster 5147
// The dot product of the xyz parts: ((a.x*b.x) + (a.y*b.y)) + (a.z*b.z) as vaddy/vaddz sum it.
float sceVu0InnerProduct(gptr<float> a, gptr<float> b)
{
    const Vec vf4 = lqc2(a.addr);
    Vec vf5 = lqc2(b.addr);
    vf5 = vu0::mul<XYZ>(vf5, vf4, vf5);
    vf5 = vu0::add<X>(vf5, vf5, bc<vu0::y>(vf5));
    vf5 = vu0::add<X>(vf5, vf5, bc<vu0::z>(vf5));
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    return vu0::lane<vu0::x>(vf5);
}

// orig zettai 0x002493c8, mugen-1 0x00262fc8, mugen-2 0x0024ae78, eigou-1 0x0026fd40, eigou-2 0x00264038; cluster 5148
// out.xyz = v.xyz * (1 / sqrt(|v.xyz|^2)) (vsqrt, then vdiv of vf0.w by it), out.w = vf0.w - vf0.w.
void sceVu0Normalize(gptr<float> out, gptr<float> v)
{
    const Vec vf0 = vu0::reg(0);
    const Vec vf4 = lqc2(v.addr);
    Vec vf5 = vu0::mul<XYZ>(vu0::reg(5), vf4, vf4);
    vf5 = vu0::add<X>(vf5, vf5, bc<vu0::y>(vf5));
    vf5 = vu0::add<X>(vf5, vf5, bc<vu0::z>(vf5));
    float q = vu0::sqrt(vu0::lane<vu0::x>(vf5));
    vf5 = vu0::addq<X>(vf5, vf0, q);
    q = vu0::div(vu0::lane<vu0::w>(vf0), vu0::lane<vu0::x>(vf5));
    Vec vf6 = vu0::sub<XYZW>(vu0::reg(6), vf0, vf0);
    vf6 = vu0::mulq<XYZ>(vf6, vf4, q);
    sqc2(out.addr, vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::setQ(q);
}

// orig zettai 0x00249408, mugen-1 0x00263008, mugen-2 0x0024aeb8, eigou-1 0x0026fd80, eigou-2 0x00264078; cluster 5149
// out = transpose(m) by MMI word interleaves of the four rows (lq/pextlw/pextuw/pcpyld/pcpyud/sq; the GPRs it uses are
// temporaries). All four rows are read before the first is written: out may be m.
void sceVu0TransposeMatrix(gptr<float> out, gptr<float> m)
{
    const __m128i t0 = ::ga2::load128(m.addr + 0x00), t1 = ::ga2::load128(m.addr + 0x10);
    const __m128i t2 = ::ga2::load128(m.addr + 0x20), t3 = ::ga2::load128(m.addr + 0x30);
    const __m128i t4 = _mm_unpacklo_epi32(t0, t1); // pextlw t4, t1, t0
    const __m128i t5 = _mm_unpackhi_epi32(t0, t1); // pextuw t5, t1, t0
    const __m128i t6 = _mm_unpacklo_epi32(t2, t3); // pextlw t6, t3, t2
    const __m128i t7 = _mm_unpackhi_epi32(t2, t3); // pextuw t7, t3, t2
    ::ga2::store128(out.addr + 0x00, _mm_unpacklo_epi64(t4, t6)); // pcpyld t0, t6, t4
    ::ga2::store128(out.addr + 0x10, _mm_unpackhi_epi64(t4, t6)); // pcpyud t1, t4, t6
    ::ga2::store128(out.addr + 0x20, _mm_unpacklo_epi64(t5, t7)); // pcpyld t2, t7, t5
    ::ga2::store128(out.addr + 0x30, _mm_unpackhi_epi64(t5, t7)); // pcpyud t3, t5, t7
}

// orig zettai 0x00249450, mugen-1 0x00263050, mugen-2 0x0024af00, eigou-1 0x0026fdc8, eigou-2 0x002640c0; cluster 5150
// The inverse of a rotation + translation matrix: the transposed 3x3 part (its w column from row 3's xyz minus
// themselves: 0, or NaN for an infinite or NaN element), row 3 = -(R^T * t) in xyz (as vf9 - ..., vf9.xyz = 0 the same
// way) and m's row 3 w. out may be m.
void sceVu0InversMatrix(gptr<float> out, gptr<float> m)
{
    const __m128i t0 = ::ga2::load128(m.addr + 0x00), t1 = ::ga2::load128(m.addr + 0x10), t2 = ::ga2::load128(m.addr + 0x20);
    Vec vf4 = lqc2(m.addr + 0x30);
    const Vec vf5 = vf4;                       // vmove.xyzw vf5, vf4
    vf4 = vu0::sub<XYZ>(vf4, vf4, vf4);        // vsub.xyz vf4, vf4, vf4
    const Vec vf9 = vf4;                       // vmove.xyzw vf9, vf4
    const __m128i t3 = vu0::qmfc2(vf4);
    const __m128i t4 = _mm_unpacklo_epi32(t0, t1), t5 = _mm_unpackhi_epi32(t0, t1);
    const __m128i t6 = _mm_unpacklo_epi32(t2, t3), t7 = _mm_unpackhi_epi32(t2, t3);
    const __m128i r0 = _mm_unpacklo_epi64(t4, t6), r1 = _mm_unpackhi_epi64(t4, t6), r2 = _mm_unpacklo_epi64(t5, t7);
    const Vec vf6 = vu0::qmtc2(r0), vf7 = vu0::qmtc2(r1), vf8 = vu0::qmtc2(r2);
    Vec acc = vu0::mula<XYZ>(vu0::acc(), vf6, bc<vu0::x>(vf5));
    acc = vu0::madda<XYZ>(acc, vf7, bc<vu0::y>(vf5));
    vf4 = vu0::madd<XYZ>(vf4, acc, vf8, bc<vu0::z>(vf5));
    vf4 = vu0::sub<XYZ>(vf4, vf9, vf4);
    ::ga2::store128(out.addr + 0x00, r0);
    ::ga2::store128(out.addr + 0x10, r1);
    ::ga2::store128(out.addr + 0x20, r2);
    sqc2(out.addr + 0x30, vf4);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
}

// orig zettai 0x00249528, mugen-1 0x00263128, mugen-2 0x0024afd8, eigou-1 0x0026fea0, eigou-2 0x00264198; cluster 5151
// out = a + b (all four lanes). (libvu0's sceVu0AddVector by its body; not matched by the symbol database.)
void Vu0_AddVector(gptr<float> out, gptr<float> a, gptr<float> b)
{
    const Vec vf4 = lqc2(a.addr), vf5 = lqc2(b.addr);
    const Vec vf6 = vu0::add<XYZW>(vu0::reg(6), vf4, vf5);
    sqc2(out.addr, vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
}

// orig zettai 0x00249558, mugen-1 0x00263158, mugen-2 0x0024b008, eigou-1 0x0026fed0, eigou-2 0x002641c8; cluster 5152
// out = a * b per lane. (sceVu0MulVector by its body; not matched by the symbol database.)
void Vu0_MulVector(gptr<float> out, gptr<float> a, gptr<float> b)
{
    const Vec vf4 = lqc2(a.addr), vf5 = lqc2(b.addr);
    const Vec vf6 = vu0::mul<XYZW>(vu0::reg(6), vf4, vf5);
    sqc2(out.addr, vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
}

// orig zettai 0x00249570, mugen-1 0x00263170, mugen-2 0x0024b020, eigou-1 0x0026fee8, eigou-2 0x002641e0; cluster 5153
// out = v * s (all four lanes). The scale reaches vf5 by mfc1/qmtc2 through t0 (vf5's other lanes: the sign extension
// and t0's upper half). (sceVu0ScaleVector by its body; not matched by the symbol database.)
void Vu0_ScaleVector(gptr<float> out, gptr<float> v, float s)
{
    const Vec vf4 = lqc2(v.addr);
    const Vec vf5 = vu0::qmtc2AfterMfc1(s, 8);
    const Vec vf6 = vu0::mul<XYZW>(vu0::reg(6), vf4, bc<vu0::x>(vf5));
    sqc2(out.addr, vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
}

// orig zettai 0x00249588, mugen-1 0x00263188, mugen-2 0x0024b038, eigou-1 0x0026ff00, eigou-2 0x002641f8; cluster 5154
// out = m with row 3's xyz moved by v's xyz (rows 0-2 copied as quadwords).
void sceVu0TransMatrix(gptr<float> out, gptr<float> m, gptr<float> v)
{
    const Vec vf4 = lqc2(v.addr);
    Vec vf5 = lqc2(m.addr + 0x30);
    const __m128i a3 = ::ga2::load128(m.addr + 0x00), t0 = ::ga2::load128(m.addr + 0x10), t1 = ::ga2::load128(m.addr + 0x20);
    vf5 = vu0::add<XYZ>(vf5, vf5, vf4);
    ::ga2::store128(out.addr + 0x00, a3);
    ::ga2::store128(out.addr + 0x10, t0);
    ::ga2::store128(out.addr + 0x20, t1);
    sqc2(out.addr + 0x30, vf5);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
}

// orig zettai 0x002495b8, mugen-1 0x002631b8, mugen-2 0x0024b068, eigou-1 0x0026ff30, eigou-2 0x00264228; cluster 5155
// out = v (one quadword). (sceVu0CopyVector by its body; not matched by the symbol database.)
void Vu0_CopyVector(gptr<float> out, gptr<float> v)
{
    ::ga2::store128(out.addr, ::ga2::load128(v.addr));
}

// orig zettai 0x00249630, mugen-1 0x00263230, mugen-2 0x0024b0e0, eigou-1 0x0026ffa8, eigou-2 0x002642a0; cluster 5157
// out = the unit matrix built from vf0 (row 3 first, row 0 last, as the original stores them).
void sceVu0UnitMatrix(gptr<float> out)
{
    const Vec vf0 = vu0::reg(0);
    Vec vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<W>(vf4, vf4, vf0);
    const Vec vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
    const Vec vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
    const Vec vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
    sqc2(out.addr + 0x30, vf4);
    sqc2(out.addr + 0x20, vf5);
    sqc2(out.addr + 0x10, vf6);
    sqc2(out.addr + 0x00, vf7);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
}

namespace
{
    // _sceVu0ecossin (orig zettai 0x00249658, cluster 5158): the VU0-register subroutine of the three RotMatrix
    // functions (input vf6.x = t, a3 = which sign the cosine gets; output vf4.x = +-sqrt(1 - s*s), vf4.y = s = the odd
    // polynomial in t with the four coefficients at kData_Vu0SinCoefs; vf5 = 0, vf6..vf8 and Q as it leaves them).
    // No thunk: its inputs and outputs are VU0 registers, which no native signature carries; the RotMatrix natives call
    // it directly and write the registers back.
    struct EcosSin
    {
        Vec vf4, vf5, vf6, vf7, vf8;
        float q;
    };
    EcosSin ecossin(Vec vf6, uint32_t a3)
    {
        const Vec vf0 = vu0::reg(0);
        Vec vf5 = lqc2(kData_Vu0SinCoefs);
        vf6 = vu0::mr32<W>(vf6, vf6);
        Vec vf4 = vu0::add<X>(vu0::reg(4), vf0, bc<vu0::x>(vf6));
        vf6 = vu0::mul<X>(vf6, vf6, vf6);
        vf4 = vu0::mul<YZW>(vf4, vf4, bc<vu0::x>(vf0));
        Vec vf8 = vu0::mul<XYZW>(vu0::reg(8), vf5, bc<vu0::w>(vf6));
        vf5 = vu0::sub<XYZW>(vf5, vf0, vf0);
        vf8 = vu0::mul<XYZW>(vf8, vf8, bc<vu0::x>(vf6));
        vf8 = vu0::mul<XYZ>(vf8, vf8, bc<vu0::x>(vf6));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::w>(vf8));
        vf8 = vu0::mul<XY>(vf8, vf8, bc<vu0::x>(vf6));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::z>(vf8));
        vf8 = vu0::mul<X>(vf8, vf8, bc<vu0::x>(vf6));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::y>(vf8));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::x>(vf8));
        vf4 = vu0::add<XY>(vf4, vf5, bc<vu0::x>(vf4));
        Vec vf7 = vu0::mul<X>(vu0::reg(7), vf4, vf4);
        vf7 = vu0::sub<W>(vf7, vf0, bc<vu0::x>(vf7));
        const float q = vu0::sqrt(vu0::lane<vu0::w>(vf7));
        vf7 = vu0::addq<X>(vf7, vf0, q);
        if (a3 != 0u)
            vf4 = vu0::sub<X>(vf4, vf5, bc<vu0::x>(vf7));
        else
            vf4 = vu0::add<X>(vf4, vf5, bc<vu0::x>(vf7));
        return {vf4, vf5, vf6, vf7, vf8, q};
    }

    // The common part of sceVu0RotMatrixX/Y/Z: angle to the ecossin argument (t = pi/2 + angle with the cosine
    // negated for a negative angle, else pi/2 - angle), then out[i] = R * m[i] for the four rows, R's columns in
    // vf6..vf9 built from the sine and cosine by `build`.
    template <class Build>
    void rotMatrix(gptr<float> out, gptr<float> m, float angle, Build build)
    {
        const float halfPi = ::ga2::floatFromBits(0x3fc90fdbu);
        uint32_t a3;
        float t;
        if (angle < 0.0f)
        {
            t = halfPi + angle;
            a3 = 1u;
        }
        else
        {
            t = halfPi - angle;
            a3 = 0u;
        }
        const EcosSin e = ecossin(vu0::qmtc2AfterMfc1(t, 8), a3);
        Vec vf6, vf7, vf8, vf9;
        Vec vf4 = e.vf4;
        build(e, vf4, vf6, vf7, vf8, vf9);
        MulOut r{vu0::acc(), e.vf5};
        uint32_t dst = out.addr, src = m.addr;
        for (int32_t i = 4; i != 0; --i)
        {
            vf4 = lqc2(src);
            r = matVec(vf6, vf7, vf8, vf9, vf4, r.acc, r.res);
            sqc2(dst, r.res);
            src += 0x10u;
            dst += 0x10u;
        }
        vu0::set(4, vf4);
        vu0::set(5, r.res);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(r.acc);
        vu0::setQ(e.q);
    }
} // namespace

// orig zettai 0x002496d0, mugen-1 0x002632d0, mugen-2 0x0024b180, eigou-1 0x00270048, eigou-2 0x00264340; cluster 5159
// out = Rz(angle) * m.
void sceVu0RotMatrixZ(gptr<float> out, gptr<float> m, float angle)
{
    rotMatrix(out, m, angle, [](const EcosSin &e, Vec &vf4, Vec &vf6, Vec &vf7, Vec &vf8, Vec &vf9) {
        const Vec vf0 = vu0::reg(0);
        const Vec vf5 = e.vf5;
        vf6 = vf5;
        vf7 = vf5;
        vf9 = vf0;
        vf9 = vu0::sub<XYZ>(vf9, vf9, vf9);
        vf8 = vu0::mr32<XYZW>(e.vf8, vf9);
        vf4 = vu0::sub<ZW>(vf4, vf4, vf4);
        vf6 = vu0::add<Y>(vf6, vf5, bc<vu0::x>(vf4));
        vf6 = vu0::add<X>(vf6, vf5, bc<vu0::y>(vf4));
        vf7 = vu0::sub<X>(vf7, vf5, bc<vu0::x>(vf4));
        vf7 = vu0::add<Y>(vf7, vf5, bc<vu0::y>(vf4));
    });
}

// orig zettai 0x00249778, mugen-1 0x00263378, mugen-2 0x0024b228, eigou-1 0x002700f0, eigou-2 0x002643e8; cluster 5160
// out = Rx(angle) * m.
void sceVu0RotMatrixX(gptr<float> out, gptr<float> m, float angle)
{
    rotMatrix(out, m, angle, [](const EcosSin &e, Vec &vf4, Vec &vf6, Vec &vf7, Vec &vf8, Vec &vf9) {
        const Vec vf0 = vu0::reg(0);
        const Vec vf5 = e.vf5;
        vf6 = vf5;
        vf7 = vf5;
        vf8 = vf5;
        vf9 = vf5;
        vf6 = vu0::add<X>(vf6, vf5, bc<vu0::w>(vf0));
        vf9 = vu0::add<W>(vf9, vf5, bc<vu0::w>(vf0));
        vf4 = vu0::sub<ZW>(vf4, vf4, vf4);
        vf7 = vu0::add<Z>(vf7, vf5, bc<vu0::x>(vf4));
        vf7 = vu0::add<Y>(vf7, vf5, bc<vu0::y>(vf4));
        vf8 = vu0::sub<Y>(vf8, vf5, bc<vu0::x>(vf4));
        vf8 = vu0::add<Z>(vf8, vf5, bc<vu0::y>(vf4));
    });
}

// orig zettai 0x00249820, mugen-1 0x00263420, mugen-2 0x0024b2d0, eigou-1 0x00270198, eigou-2 0x00264490; cluster 5161
// out = Ry(angle) * m.
void sceVu0RotMatrixY(gptr<float> out, gptr<float> m, float angle)
{
    rotMatrix(out, m, angle, [](const EcosSin &e, Vec &vf4, Vec &vf6, Vec &vf7, Vec &vf8, Vec &vf9) {
        const Vec vf0 = vu0::reg(0);
        const Vec vf5 = e.vf5;
        vf6 = vf5;
        vf7 = vf5;
        vf8 = vf5;
        vf9 = vf5;
        vf7 = vu0::add<Y>(vf7, vf5, bc<vu0::w>(vf0));
        vf9 = vu0::add<W>(vf9, vf5, bc<vu0::w>(vf0));
        vf4 = vu0::sub<ZW>(vf4, vf4, vf4);
        vf6 = vu0::sub<Z>(vf6, vf5, bc<vu0::x>(vf4));
        vf6 = vu0::add<X>(vf6, vf5, bc<vu0::y>(vf4));
        vf8 = vu0::add<X>(vf8, vf5, bc<vu0::x>(vf4));
        vf8 = vu0::add<Z>(vf8, vf5, bc<vu0::y>(vf4));
    });
}

// orig zettai 0x002498c8, mugen-1 0x002634c8, mugen-2 0x0024b378, eigou-1 0x00270240, eigou-2 0x00264538; cluster 5162
// out = Rx(rot.x) * Ry(rot.y) * Rz(rot.z) * m (Z first, then Y on out, then X on out).
void sceVu0RotMatrix(gptr<float> out, gptr<float> m, gptr<float> rot)
{
    sceVu0RotMatrixZ(out, m, rot[2]);
    sceVu0RotMatrixY(out, out, rot[1]);
    sceVu0RotMatrixX(out, out, rot[0]);
}
GA2_END_DISC_NS
