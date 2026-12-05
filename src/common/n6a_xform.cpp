// Matrix-source helpers on VU0 macro mode and MMI (N6, group A): the inverse of a rigid matrix's translation, used by the
// camera and by two sibling helpers. The three rows of the matrix are transposed through the MMI word interleaves (pextlw,
// pextuw, pcpyld, pcpyud) and the negated translation is built from the transposed rows by the VU0 multiply-accumulate.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <emmintrin.h>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
using vu0::Vec;
using vu0::bc;
using vu0::lqc2;
using vu0::sqc2;

namespace
{
    // What the instruction sequence common to C00455, C00860 and C00913 leaves: the transposed 3x3 (c0, c1, c2: the columns
    // of the matrix at m, each with the w word of the translation row's xyz-cleared copy in lane w), the translation
    // vf4 = 0 - (c0*x + c1*y + c2*z) (xyz; w = the matrix's w of row 3), and the VU0 registers the sequence writes.
    struct Inverse
    {
        __m128i c0, c1, c2;
        Vec vf4, vf5, vf6, vf7, vf8, vf9, acc;
    };

    // lq t0..t2 (rows 0-2), lqc2 vf4 (row 3); vmove vf5, vf4; vsub.xyz vf4 = vf4 - vf4; vmove vf9, vf4; qmfc2 t3 = vf4;
    // pextlw/pextuw (t4..t7); pcpyld/pcpyud (t0..t2); qmtc2 vf6..vf8; vmulax/vmadday/vmaddz; vsub.xyz vf4 = vf9 - vf4.
    Inverse rigidInverse(uint32_t m)
    {
        Inverse r;
        const __m128i t0 = ::ga2::load128(m);
        const __m128i t1 = ::ga2::load128(m + 0x10u);
        const __m128i t2 = ::ga2::load128(m + 0x20u);
        Vec vf4 = lqc2(m + 0x30u);
        r.vf5 = vf4;
        vf4 = vu0::sub<vu0::XYZ>(vf4, vf4, vf4);
        r.vf9 = vf4;
        const __m128i t3 = vu0::qmfc2(vf4);
        const __m128i t4 = _mm_unpacklo_epi32(t0, t1); // pextlw t4, t1, t0
        const __m128i t5 = _mm_unpackhi_epi32(t0, t1); // pextuw t5, t1, t0
        const __m128i t6 = _mm_unpacklo_epi32(t2, t3); // pextlw t6, t3, t2
        const __m128i t7 = _mm_unpackhi_epi32(t2, t3); // pextuw t7, t3, t2
        r.c0 = _mm_unpacklo_epi64(t4, t6);             // pcpyld t0, t6, t4
        r.c1 = _mm_unpackhi_epi64(t4, t6);             // pcpyud t1, t4, t6
        r.c2 = _mm_unpacklo_epi64(t5, t7);             // pcpyld t2, t7, t5
        r.vf6 = vu0::qmtc2(r.c0);
        r.vf7 = vu0::qmtc2(r.c1);
        r.vf8 = vu0::qmtc2(r.c2);
        Vec acc = vu0::acc();
        acc = vu0::mula<vu0::XYZ>(acc, r.vf6, bc<vu0::x>(r.vf5));
        acc = vu0::madda<vu0::XYZ>(acc, r.vf7, bc<vu0::y>(r.vf5));
        vf4 = vu0::madd<vu0::XYZ>(vf4, acc, r.vf8, bc<vu0::z>(r.vf5));
        vf4 = vu0::sub<vu0::XYZ>(vf4, r.vf9, vf4);
        r.acc = acc;
        r.vf4 = vf4;
        return r;
    }

    void writeBack(const Inverse &r)
    {
        vu0::set(4, r.vf4);
        vu0::set(5, r.vf5);
        vu0::set(6, r.vf6);
        vu0::set(7, r.vf7);
        vu0::set(8, r.vf8);
        vu0::set(9, r.vf9);
        vu0::setAcc(r.acc);
    }
} // namespace

// orig zettai 0x00119068, mugen-1 0x001191c0, mugen-2 0x001190e8, eigou-1 0x001191c0, eigou-2 0x001191c0; cluster 455
// CCamera::vfn_3 (RTTI vtable slot 3 of CCamera, db/vtables.tsv): builds the view matrix at +0x20 from the position at +0
// (a unit matrix from vf0.w, TransMatrix by -position, then the rotations about Y, X and Z by the negated angles at +0x14,
// +0x10 and +0x18), then the inverse (transposed rotation, translation = -(columns * translation row)) at +0x60.
void CCamera_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the negated position is at sp + 0
    const gptr<float> neg = frame.ptr<float>(0);
    const gptr<float> s0(self.addr + 0x20u);
    // vsub.xyzw vf4 = vf0 - vf0; vadd.w vf4 += vf0; vmr32 vf5, vf6, vf7: the unit matrix rows with vf0.w on the diagonal
    const Vec vf0 = vu0::reg(0);
    Vec vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    const Vec vf5 = vu0::mr32<vu0::XYZW>(vu0::reg(5), vf4);
    const Vec vf6 = vu0::mr32<vu0::XYZW>(vu0::reg(6), vf5);
    const Vec vf7 = vu0::mr32<vu0::XYZW>(vu0::reg(7), vf6);
    sqc2(s0.addr + 0x30u, vf4);
    sqc2(s0.addr + 0x20u, vf5);
    sqc2(s0.addr + 0x10u, vf6);
    sqc2(s0.addr + 0x00u, vf7);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    Vu0_ScaleVector(neg, gptr<float>(self.addr), ::ga2::floatFromBits(0xbf800000u));
    sceVu0TransMatrix(s0, s0, neg);
    sceVu0RotMatrixY(s0, s0, -field<float>(self, 0x14));
    sceVu0RotMatrixX(s0, s0, -field<float>(self, 0x10));
    sceVu0RotMatrixZ(s0, s0, -field<float>(self, 0x18));
    const uint32_t out = self.addr + 0x60u;
    const Inverse r = rigidInverse(s0.addr);
    ::ga2::store128(out, r.c0);
    ::ga2::store128(out + 0x10u, r.c1);
    ::ga2::store128(out + 0x20u, r.c2);
    sqc2(out + 0x30u, r.vf4);
    writeBack(r);
}

// orig zettai 0x00131568, mugen-1 0x00131ee8, mugen-2 0x00131c28, eigou-1 0x00132048, eigou-2 0x00131ee8; cluster 860
// An object with a position vector at +0, a second vector at +0x10, a matrix pointer at +0x20 and a mode word at +0x24:
// the position becomes the inverse translation of the matrix (rigidInverse). With mode 0 the new position first goes
// to +0x10, from which the old position is subtracted (all four lanes) and the result is multiplied componentwise by
// 1/dt: the second vector is the velocity ((new - old) / dt; f12 = dt). The position at +0 is stored last.
void Common_UpdateMatrixSource(gptr<void> self, float dt)
{
    const uint32_t m = field<uint32_t>(self, 0x20);
    Inverse r = rigidInverse(m);
    const __m128i position = vu0::qmfc2(r.vf4); // the original keeps it in a stack quadword and copies it twice
    const uint32_t a1 = self.addr + 0x10u;
    if (field<uint32_t>(self, 0x24) == 0u)
    {
        ::ga2::store128(a1, position);
        r.vf4 = lqc2(a1);
        r.vf5 = lqc2(self.addr);
        r.vf4 = vu0::sub<vu0::XYZW>(r.vf4, r.vf4, r.vf5);
        sqc2(a1, r.vf4);
        const float f1 = ::ga2::fdivS(::ga2::floatFromBits(0x3f800000u), dt);
        float f4 = field<float>(gptr<void>(a1), 0);
        float f2 = field<float>(gptr<void>(a1), 4);
        float f3 = field<float>(gptr<void>(a1), 8);
        float f0 = field<float>(gptr<void>(a1), 0xc);
        f4 = f4 * f1;
        f0 = f0 * f1;
        f2 = f2 * f1;
        f3 = f3 * f1;
        field<float>(gptr<void>(a1), 0) = f4;
        field<float>(gptr<void>(a1), 0xc) = f0;
        field<float>(gptr<void>(a1), 4) = f2;
        field<float>(gptr<void>(a1), 8) = f3;
    }
    ::ga2::store128(self.addr, position);
    writeBack(r);
}

// orig zettai 0x001327d0, mugen-1 0x00133168, mugen-2 0x00132e90, eigou-1 0x001332c8, eigou-2 0x00133168; cluster 913
// Stores the matrix pointer (+0x20) and the mode word (+0x24) of the object that Common_UpdateMatrixSource updates; when
// the mode is 0 the position at +0 is the inverse translation of the matrix and the three words at +0x10, +0x14, +0x18 are
// cleared (the velocity of a fresh source). The mode is tested as the whole 64-bit register in the original.
void Common_SetMatrixSource(gptr<void> self, gptr<void> matrix, uint32_t mode)
{
    field<uint32_t>(self, 0x20) = matrix.addr;
    field<uint32_t>(self, 0x24) = mode;
    if (mode != 0u)
        return;
    const Inverse r = rigidInverse(matrix.addr);
    ::ga2::store128(self.addr, vu0::qmfc2(r.vf4));
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    writeBack(r);
}
GA2_END_DISC_NS
