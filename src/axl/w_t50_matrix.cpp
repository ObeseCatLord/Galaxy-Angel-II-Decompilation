// Axl projection matrix builders of wave t50 (cluster file gap/axl/axl_matrix_to_axl_pathutil_01): each fills a block of
// four-float rows from two angles and one or two scalars (sines and cosines through Axl_Cos / Axl_Sin), then multiplies every
// row of the block by the transpose of a 4x4 matrix with VU0 macro instructions. Names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
namespace
{
    using ::ga2::at;
    using vu0::Vec;
    using vu0::XYZW;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

    inline float fbits(uint32_t b) { return ::ga2::floatFromBits(b); }

    // The common tail: the original transposes the 4x4 matrix at `src` (lq, pextlw/pextuw, pcpyld/pcpyud, sq to its frame)
    // into vf4..vf7 (the frame copy is dead stack) and then multiplies `rows` consecutive rows at `out`, each as
    // ACC = vf4 * x; ACC += vf5 * y; ACC += vf6 * z; vf9 = ACC + vf7 * w, stored back over the row. The VU0 registers the
    // loop leaves (vf4..vf9, ACC) are written back.
    void transformRows(uint32_t out, uint32_t src, uint32_t rows)
    {
        const uint32_t r0 = src & ~15u; // lq ignores the low four bits
        uint32_t m[4][4];
        for (uint32_t k = 0; k < 4; ++k)
        {
            const uint32_t row = r0 + 0x10u * k;
            for (uint32_t l = 0; l < 4; ++l)
                m[k][l] = at<uint32_t>(row + 4u * l);
        }
        // vf4..vf7 are the columns of the source matrix: lane l of vf(4+k) is source row l, word k
        uint32_t col[4][4];
        for (uint32_t k = 0; k < 4; ++k)
            for (uint32_t l = 0; l < 4; ++l)
                col[k][l] = m[l][k];
        const Vec vf4 = _mm_castsi128_ps(_mm_loadu_si128(reinterpret_cast<const __m128i *>(col[0])));
        const Vec vf5 = _mm_castsi128_ps(_mm_loadu_si128(reinterpret_cast<const __m128i *>(col[1])));
        const Vec vf6 = _mm_castsi128_ps(_mm_loadu_si128(reinterpret_cast<const __m128i *>(col[2])));
        const Vec vf7 = _mm_castsi128_ps(_mm_loadu_si128(reinterpret_cast<const __m128i *>(col[3])));
        Vec acc = vu0::acc();
        Vec vf8 = vu0::reg(8);
        Vec vf9 = vu0::reg(9);
        uint32_t s0 = out;
        for (uint32_t i = 0; i < rows; ++i)
        {
            vf8 = lqc2(s0);
            acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
            acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
            acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
            vf9 = vu0::madd<XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
            sqc2(s0, vf9);
            s0 += 0x10u;
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
    }
}

// orig zettai 0x002309d0, mugen-1 0x0024a430, mugen-2 0x00232480, eigou-1 0x00257130, eigou-2 0x0024b4a0; cluster C04750
// Descriptive name: builds five rows (0x50 bytes) at `out` from the angles a (f12) and b (f13) and the scalar c (f14), with
// ca = Axl_Cos(a), sa = Axl_Sin(a), cb = Axl_Cos(b), sb = Axl_Sin(b) (called in that order):
//   row 0 = (-ca, 0, -sa, 0)  row 1 = (ca, 0, -sa, 0)  row 2 = (0, -cb, -sb, 0)  row 3 = (0, cb, -sb, 0)  row 4 = (0, 0, -1, c)
// then multiplies the five rows by the transpose of the matrix at `src` (vmulax / vmadday / vmaddaz / vmaddw): each row
// becomes src * row.
void Axl_BuildViewRows5_C04750(::ga2::gptr<void> out, ::ga2::gptr<void> src, float a, float b, float c)
{
    const float ca = Axl_Cos(a);
    const float sa = Axl_Sin(a);
    const float cb = Axl_Cos(b);
    const float sb = Axl_Sin(b);
    const float nca = -ca;
    const float nsa = -sa;
    const float one = fbits(0xbf800000u); // lui at, 0xBF80
    const float nsb = -sb;
    const uint32_t s0 = out.addr;
    at<float>(s0 + 0x10u) = ca;
    const float ncb = -cb;
    at<float>(s0 + 0x34u) = cb;
    at<float>(s0 + 0x00u) = nca;
    at<float>(s0 + 0x18u) = nsa;
    at<float>(s0 + 0x38u) = nsb;
    at<float>(s0 + 0x24u) = ncb;
    at<float>(s0 + 0x48u) = one;
    at<float>(s0 + 0x4cu) = c;
    at<uint32_t>(s0 + 0x04u) = 0u;
    at<float>(s0 + 0x08u) = nsa;
    at<uint32_t>(s0 + 0x0cu) = 0u;
    at<uint32_t>(s0 + 0x14u) = 0u;
    at<uint32_t>(s0 + 0x1cu) = 0u;
    at<uint32_t>(s0 + 0x20u) = 0u;
    at<float>(s0 + 0x28u) = nsb;
    at<uint32_t>(s0 + 0x2cu) = 0u;
    at<uint32_t>(s0 + 0x30u) = 0u;
    at<uint32_t>(s0 + 0x3cu) = 0u;
    at<uint32_t>(s0 + 0x40u) = 0u;
    at<uint32_t>(s0 + 0x44u) = 0u;
    transformRows(s0, src.addr, 5u);
}

// orig zettai 0x00230828, mugen-1 0x0024a288, mugen-2 0x002322d8, eigou-1 0x00256f88, eigou-2 0x0024b2f8; cluster C04749
// Descriptive name: as Axl_BuildViewRows5_C04750 with a second scalar d (f15) and six rows (0x60 bytes): rows 0..3 as there,
// row 4 = (0, 0, +1, -d) and row 5 = (0, 0, -1, c); all six rows are multiplied by the transpose of the matrix at `src`.
void Axl_BuildViewRows6_C04749(::ga2::gptr<void> out, ::ga2::gptr<void> src, float a, float b, float c, float d)
{
    const float ca = Axl_Cos(a);
    const float sa = Axl_Sin(a);
    const float cb = Axl_Cos(b);
    const float sb = Axl_Sin(b);
    const float nca = -ca;
    const float nsa = -sa;
    const float plusOne = fbits(0x3f800000u); // lui at, 0x3F80
    const float nsb = -sb;
    const float minusOne = fbits(0xbf800000u); // lui at, 0xBF80
    const float nd = -d;
    const uint32_t s0 = out.addr;
    at<float>(s0 + 0x10u) = ca;
    const float ncb = -cb;
    at<float>(s0 + 0x00u) = nca;
    at<float>(s0 + 0x18u) = nsa;
    at<float>(s0 + 0x34u) = cb;
    at<float>(s0 + 0x38u) = nsb;
    at<float>(s0 + 0x24u) = ncb;
    at<float>(s0 + 0x48u) = plusOne;
    at<float>(s0 + 0x4cu) = nd;
    at<float>(s0 + 0x58u) = minusOne;
    at<float>(s0 + 0x5cu) = c;
    at<uint32_t>(s0 + 0x04u) = 0u;
    at<float>(s0 + 0x08u) = nsa;
    at<uint32_t>(s0 + 0x0cu) = 0u;
    at<uint32_t>(s0 + 0x14u) = 0u;
    at<uint32_t>(s0 + 0x1cu) = 0u;
    at<uint32_t>(s0 + 0x20u) = 0u;
    at<float>(s0 + 0x28u) = nsb;
    at<uint32_t>(s0 + 0x2cu) = 0u;
    at<uint32_t>(s0 + 0x30u) = 0u;
    at<uint32_t>(s0 + 0x3cu) = 0u;
    at<uint32_t>(s0 + 0x40u) = 0u;
    at<uint32_t>(s0 + 0x44u) = 0u;
    at<uint32_t>(s0 + 0x50u) = 0u;
    at<uint32_t>(s0 + 0x54u) = 0u;
    transformRows(s0, src.addr, 6u);
}

GA2_END_DISC_NS
