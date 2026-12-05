// Axl trigonometry on VU0 macro mode (N5, group D): the engine's own sine and cosine (a range reduction on the FPU, then an
// odd polynomial evaluated by VU0 macro instructions with the four coefficients at kData_AxlSinCoefs), and the two
// quaternion builders that evaluate it inline (Euler angles and axis/angle). Every VU0 instruction is the vu0.h helper that
// is literally the recompiled code's expression; the VU0 registers the originals leave changed (vf4..vf7) are written back.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
using vu0::Vec;
using vu0::W;
using vu0::X;
using vu0::XY;
using vu0::XYZ;
using vu0::XYZW;
using vu0::bc;
using vu0::lqc2;

namespace
{
    inline float fbits(uint32_t b) { return ::ga2::floatFromBits(b); }

    // The inline range reduction every sine evaluation starts with: an angle outside [-pi/2, pi/2] loses whole turns
    // (the quotient by 2 pi truncated, cvt.w.s semantics), is folded once more if it is still more than 3 pi/2 (or less than
    // -3 pi/2) out, and is then reflected into [-pi/2, pi/2] as pi - x (or -pi - x). Comparisons are ordered (a NaN takes
    // the "inside" path and is left as it is).
    float reduceToHalfPi(float x)
    {
        const float halfPi = fbits(0x3fc90fdau);
        if (halfPi < x)
        {
            const float twoPi = fbits(0x40c90fdau);
            const float threeHalfPi = fbits(0x4096cbe3u);
            const float k = static_cast<float>(::ga2::cvtWS(::ga2::fdivS(x, twoPi)));
            x = x - k * twoPi;
            if (threeHalfPi < x)
                x = x - twoPi;
            if (halfPi < x)
                x = fbits(0x40490fdau) - x;
            return x;
        }
        const float negHalfPi = fbits(0xbfc90fdau);
        if (x < negHalfPi)
        {
            const float twoPi = fbits(0x40c90fdau);
            const float negThreeHalfPi = fbits(0xc096cbe3u);
            const float k = static_cast<float>(::ga2::cvtWS(::ga2::fdivS(x, twoPi)));
            x = x - k * twoPi;
            if (x < negThreeHalfPi)
                x = x + twoPi;
            if (x < negHalfPi)
                x = fbits(0xc0490fdau) - x;
        }
        return x;
    }

    struct Poly
    {
        Vec vf4, vf5, vf6, vf7;
    };

    // The 13 VU0 instructions after the reduction: sin(t) = t + c.w t^3 + c.z t^5 + c.y t^7 + c.x t^9, summed in that order
    // into vf4.x (vf4's other lanes keep their value). t reaches vf6 through `mfc1 $t0, $fN; qmtc2 $t0, $vf6`: the low 64
    // bits of t0 are the float's bits sign-extended, its upper 64 bits are what t0 held before (t0 = 128 bit value `t0`:
    // the entry value for the first evaluation, vf4 of the previous one afterwards, as `qmfc2 $t0, $vf4` leaves it).
    Poly polyEval(float t, __m128i t0, Vec vf4)
    {
        const Vec vf0 = vu0::reg(0);
        const __m128i lo = _mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(::ga2::bitsOfFloat(t))));
        Vec vf6 = vu0::qmtc2(_mm_unpacklo_epi64(lo, _mm_unpackhi_epi64(t0, t0)));
        const Vec vf5 = lqc2(kData_AxlSinCoefs);
        vf6 = vu0::mr32<W>(vf6, vf6);
        vf4 = vu0::add<X>(vf4, vf0, bc<vu0::x>(vf6));
        vf6 = vu0::mul<X>(vf6, vf6, vf6);
        Vec vf7 = vu0::mul<XYZW>(vu0::reg(7), vf5, bc<vu0::w>(vf6));
        vf7 = vu0::mul<XYZW>(vf7, vf7, bc<vu0::x>(vf6));
        vf7 = vu0::mul<XYZ>(vf7, vf7, bc<vu0::x>(vf6));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::w>(vf7));
        vf7 = vu0::mul<XY>(vf7, vf7, bc<vu0::x>(vf6));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::z>(vf7));
        vf7 = vu0::mul<X>(vf7, vf7, bc<vu0::x>(vf6));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::y>(vf7));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::x>(vf7));
        return {vf4, vf5, vf6, vf7};
    }

    // Several evaluations in a row (the quaternion builders inline them): t0 carries the previous vf4 (`qmfc2 $t0, $vf4`),
    // vf4 itself carries on (only its x lane is written, so y/z/w stay the entry value).
    struct Chain
    {
        Vec vf4;
        __m128i t0;
        Poly p;
        Chain() : vf4(vu0::reg(4)), t0(::ga2::gpr128(8)), p{vf4, vu0::reg(5), vu0::reg(6), vu0::reg(7)} {}
        float eval(float t)
        {
            p = polyEval(t, t0, vf4);
            vf4 = p.vf4;
            t0 = vu0::qmfc2(p.vf4);
            return vu0::lane<vu0::x>(p.vf4);
        }
        void writeBack() const
        {
            vu0::set(4, p.vf4);
            vu0::set(5, p.vf5);
            vu0::set(6, p.vf6);
            vu0::set(7, p.vf7);
            // the original's last `qmfc2 $t0, $vf4` leaves t0 = vf4 (128 bits) for the caller; the next trig call reads it
            // (found by L0 replay: Game_BuildRingVertices calls Axl_Cos then Axl_Sin with nothing in between)
            ::ga2::setGpr128(8, t0);
        }
    };
} // namespace

// orig zettai 0x00234750, mugen-1 0x0024e1b0, mugen-2 0x00236200, eigou-1 0x0025aeb0, eigou-2 0x0024f220; cluster 4808
// sin(x) (x in radians): the range reduction above, then the polynomial of VU0 macro mode (see polyEval). Leaves vf4..vf7
// as the original does (vf4.x = the result).
float Axl_Sin(float x)
{
    Chain c;
    const float r = c.eval(reduceToHalfPi(x));
    c.writeBack();
    return r;
}

// orig zettai 0x002348a0, mugen-1 0x0024e300, mugen-2 0x00236350, eigou-1 0x0025b000, eigou-2 0x0024f370; cluster 4809
// cos(x) = the sine of x + pi/2 (the sum in single precision, then the same reduction and polynomial as Axl_Sin).
float Axl_Cos(float x)
{
    Chain c;
    const float t = x + fbits(0x3fc90fdau);
    const float r = c.eval(reduceToHalfPi(t));
    c.writeBack();
    return r;
}

// orig zettai 0x00233520, mugen-1 0x0024cf80, mugen-2 0x00234fd0, eigou-1 0x00259c80, eigou-2 0x0024dff0; cluster 4804
// Quaternion (x, y, z, w) from three Euler angles (in[0..2], radians) as the product of three half-angle rotations, with
// c = cos(angle / 2) and s = sin(angle / 2) of each angle evaluated inline (x first): out[0] = sx cy cz + cx sy sz,
// out[1] = cx sy cz - sx cy sz, out[2] = cx cy sz - sx sy cz, out[3] = cx cy cz + sx sy sz (products and sums in the order of
// the original). The cosines are sines of angle/2 + pi/2.
void Axl_EulerToQuat(gptr<float> out, gptr<float> in)
{
    const float half = fbits(0x3f000000u);
    const float halfPi = fbits(0x3fc90fdau);
    Chain c;
    const float a = in[0];
    float cx = c.eval(reduceToHalfPi(a * half + halfPi));
    float sx = c.eval(reduceToHalfPi(a * half));
    const float b = in[1];
    float cy = c.eval(reduceToHalfPi(b * half + halfPi));
    float sy = c.eval(reduceToHalfPi(b * half));
    const float g = in[2];
    float cz = c.eval(reduceToHalfPi(g * half + halfPi));
    float sz = c.eval(reduceToHalfPi(g * half));
    const float f2 = sx * cy;
    const float f4 = cx * sy;
    float f1 = cx * cy;
    float f0 = sx * sy;
    const float t7 = f2 * sz;
    float t3 = f4 * cz;
    float t5 = f1 * sz;
    const float t6 = f0 * cz;
    f1 = f1 * cz;
    f0 = f0 * sz;
    const float f2z = f2 * cz;
    const float f4z = f4 * sz;
    t3 = t3 - t7;
    f1 = f1 + f0;
    t5 = t5 - t6;
    const float t2 = f2z + f4z;
    out[1] = t3;
    out[3] = f1;
    out[2] = t5;
    out[0] = t2;
    c.writeBack();
}

// orig zettai 0x00233d70, mugen-1 0x0024d7d0, mugen-2 0x00235820, eigou-1 0x0025a4d0, eigou-2 0x0024e840; cluster 4805
// Quaternion (x, y, z, w) of a rotation by `angle` around the axis axis[0..2]: out.xyz = axis * sin(angle / 2), out.w =
// cos(angle / 2) (the sine evaluated inline, the cosine as the sine of angle/2 + pi/2). out may be the axis: the original
// reads axis[2] after it stored out[0] and out[1], and stores out[3] before out[2].
void Axl_AxisAngleToQuat(gptr<float> out, gptr<float> axis, float angle)
{
    const float half = fbits(0x3f000000u);
    const float halfPi = fbits(0x3fc90fdau);
    Chain c;
    const float h = angle * half;
    const float s = c.eval(reduceToHalfPi(h));
    const float cs = c.eval(reduceToHalfPi(h + halfPi));
    float f0 = axis[0] * s;
    out[0] = f0;
    const float f1 = axis[1] * s;
    out[1] = f1;
    f0 = axis[2];
    out[3] = cs;
    f0 = f0 * s;
    out[2] = f0;
    c.writeBack();
}
GA2_END_DISC_NS
