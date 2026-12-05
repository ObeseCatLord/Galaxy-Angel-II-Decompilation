// A matrix builder of the common library on VU0 macro mode and the FPU (N6, group B). Leaf: no callees.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::gptr;
using vu0::Vec;
using vu0::XYZW;
using vu0::bc;

namespace
{
    // RSQRT.S fs, ft as the reference has it (FPU_RSQRT_S): fs / sqrt(|ft|), the largest float with the sign of fs when ft is 0.
    inline float rsqrtS(float a, float b)
    {
        return b == 0.0f ? copysignf(3.402823466e+38f, a) : a / sqrtf(fabsf(b));
    }
    inline void putF(uint32_t address, float v) { ::ga2::store<float>(address, v); }
    inline void putW(uint32_t address, uint32_t v) { ::ga2::store<uint32_t>(address, v); }
}

// orig zettai 0x001045d8, mugen-1 0x00104638, mugen-2 0x00104660, eigou-1 0x00104638, eigou-2 0x00104638; cluster 71
// Builds six rows (a 0x60 byte block, the first 0x5c bytes written as floats and words) from the five float arguments and
// multiplies each row by the matrix m used transposed. With h1 = f12 * 0.5 and h2 = f13 * 0.5 and the squared third value
// s = f14 * f14: A = f14 / sqrt(h1 * h1 + s), B = h1 / sqrt(h1 * h1 + s), C = f14 / sqrt(h2 * h2 + s), D = h2 / sqrt(h2 * h2 + s)
// (RSQRT.S); the block gets -A at +0x0, -B at +0x8 and +0x18, A at +0x10, -C at +0x24, -D at +0x28 and +0x38, C at +0x34,
// 1.0 at +0x48, -f16 at +0x4c, -1.0 at +0x58, f15 at +0x5c and zero words at +0x4, +0xc, +0x14, +0x1c, +0x20, +0x2c, +0x30,
// +0x3c, +0x40, +0x44, +0x50, +0x54. The matrix m is transposed through the MMI word interleaves (PEXTLW/PEXTUW/PCPYLD/PCPYUD) into
// vf4..vf7 (column j of m is vf(4+j)); every row r of the block then becomes vf4 * r.x + vf5 * r.y + vf6 * r.z + vf7 * r.w
// (vmulax, vmadday, vmaddaz, vmaddw) and is written back. Leaves vf4..vf9 and ACC as the original does.
void Common_BuildSixRowsMulTransposed(gptr<float> out, gptr<const float> m, float f12, float f13, float f14, float f15, float f16)
{
    const uint32_t o = out.addr;
    const float half = ::ga2::floatFromBits(0x3f000000u);
    const float f4s = f14 * f14;
    f12 = f12 * half;
    float f0 = f12 * f12;
    f0 = f0 + f4s;
    float f2 = rsqrtS(f14, f0);
    f0 = rsqrtS(f12, f0);
    f12 = f13 * half;
    float f1 = f12 * f12;
    f1 = f1 + f4s;
    f14 = rsqrtS(f14, f1);
    f1 = rsqrtS(f12, f1);
    float f3 = ::ga2::floatFromBits(0x3f800000u);
    f0 = -f0;
    putF(o + 0x10u, f2);
    f1 = -f1;
    putF(o + 0x34u, f14);
    f16 = -f16;
    const float f4 = ::ga2::floatFromBits(0xbf800000u);
    f2 = -f2;
    putF(o + 0x48u, f3);
    f14 = -f14;
    putF(o + 0x18u, f0);
    putF(o + 0x38u, f1);
    putF(o + 0x4cu, f16);
    putF(o + 0x0u, f2);
    putF(o + 0x24u, f14);
    putF(o + 0x58u, f4);
    putF(o + 0x5cu, f15);
    putW(o + 0x4u, 0u);
    putF(o + 0x8u, f0);
    putW(o + 0xcu, 0u);
    putW(o + 0x14u, 0u);
    putW(o + 0x1cu, 0u);
    putW(o + 0x20u, 0u);
    putF(o + 0x28u, f1);
    putW(o + 0x2cu, 0u);
    putW(o + 0x30u, 0u);
    putW(o + 0x3cu, 0u);
    putW(o + 0x40u, 0u);
    putW(o + 0x44u, 0u);
    putW(o + 0x50u, 0u);
    putW(o + 0x54u, 0u);

    const __m128i t0 = ::ga2::load128(m.addr);
    const __m128i t1 = ::ga2::load128(m.addr + 0x10u);
    const __m128i t2 = ::ga2::load128(m.addr + 0x20u);
    const __m128i t3 = ::ga2::load128(m.addr + 0x30u);
    const __m128i t4 = _mm_unpacklo_epi32(t0, t1); // pextlw t4, t1, t0
    const __m128i t5 = _mm_unpackhi_epi32(t0, t1); // pextuw t5, t1, t0
    const __m128i t6 = _mm_unpacklo_epi32(t2, t3); // pextlw t6, t3, t2
    const __m128i t7 = _mm_unpackhi_epi32(t2, t3); // pextuw t7, t3, t2
    const Vec vf4 = _mm_castsi128_ps(_mm_unpacklo_epi64(t4, t6)); // pcpyld t0, t6, t4
    const Vec vf5 = _mm_castsi128_ps(_mm_unpackhi_epi64(t4, t6)); // pcpyud t1, t4, t6
    const Vec vf6 = _mm_castsi128_ps(_mm_unpacklo_epi64(t5, t7)); // pcpyld t2, t7, t5
    const Vec vf7 = _mm_castsi128_ps(_mm_unpackhi_epi64(t5, t7)); // pcpyud t3, t5, t7

    Vec vf8 = vu0::reg(8);
    Vec vf9 = vu0::reg(9);
    Vec acc = vu0::acc();
    for (uint32_t row = 0; row < 6u; ++row)
    {
        const uint32_t a = o + row * 0x10u;
        vf8 = vu0::lqc2(a);
        acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
        acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
        acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
        vf9 = vu0::madd<XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
        vu0::sqc2(a, vf9);
    }
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
}
GA2_END_DISC_NS
