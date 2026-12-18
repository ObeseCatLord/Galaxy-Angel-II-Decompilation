// Wave t94, game, VU0 macro mode: the inverse view setters C02751 (CHyperWeaponCamera::vfn_3 in the Ghidra database) and C02946
// (CDemoViewCamera::vfn_3). Both are the same code, the tail of C02733 (see w_t52_vu.cpp) without the camera matrix call.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;

    // The common body: the matrix at self + 0x20 (rows 0 .. 2 and the translation row 3) is transposed in its upper 3x3 part into
    // self + 0x60 .. 0x80 (the w lanes 0) and the translation row (self + 0x90) becomes the negated product of the transposed rows
    // with the translation of row 3 of the matrix, its w lane kept. vf4 .. vf9, ACC and $t0 .. $t7 are left as the original
    // leaves them ($v0 = self + 0x20 and $a0 = self + 0x60 are not visible to a C++ caller).
    void storeInverseView(::ga2::gptr<void> self)
    {
        const uint32_t s1 = self.addr + 0x20u;
        const uint32_t s0 = self.addr + 0x60u;
        const __m128i t0 = ::ga2::load128(s1);
        const __m128i t1 = ::ga2::load128(s1 + 0x10u);
        const __m128i t2 = ::ga2::load128(s1 + 0x20u);
        vu::Vec vf4 = vu::lqc2(s1 + 0x30u);
        const vu::Vec vf5 = vu::move<vu::XYZW>(vu::reg(5), vf4);
        vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf4);
        const vu::Vec vf9 = vu::move<vu::XYZW>(vu::reg(9), vf4);
        const __m128i t3 = vu::qmfc2(vf4);
        const __m128i t4 = _mm_unpacklo_epi32(t0, t1); // pextlw t4, t1, t0
        const __m128i t5 = _mm_unpackhi_epi32(t0, t1); // pextuw t5, t1, t0
        const __m128i t6 = _mm_unpacklo_epi32(t2, t3); // pextlw t6, t3, t2
        const __m128i t7 = _mm_unpackhi_epi32(t2, t3); // pextuw t7, t3, t2
        const __m128i c0 = _mm_unpacklo_epi64(t4, t6); // pcpyld t0, t6, t4
        const __m128i c1 = _mm_unpackhi_epi64(t4, t6); // pcpyud t1, t4, t6
        const __m128i c2 = _mm_unpacklo_epi64(t5, t7); // pcpyld t2, t7, t5
        const vu::Vec vf6 = vu::qmtc2(c0);
        const vu::Vec vf7 = vu::qmtc2(c1);
        const vu::Vec vf8 = vu::qmtc2(c2);
        vu::Vec acc = vu::mula<vu::XYZ>(vu::acc(), vf6, vu::bc<vu::x>(vf5));
        acc = vu::madda<vu::XYZ>(acc, vf7, vu::bc<vu::y>(vf5));
        vf4 = vu::madd<vu::XYZ>(vf4, acc, vf8, vu::bc<vu::z>(vf5));
        vf4 = vu::sub<vu::XYZ>(vf4, vf9, vf4);
        ::ga2::store128(s0, c0);
        ::ga2::store128(s0 + 0x10u, c1);
        ::ga2::store128(s0 + 0x20u, c2);
        vu::sqc2(s0 + 0x30u, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
        ::ga2::setGpr128(8, c0);
        ::ga2::setGpr128(9, c1);
        ::ga2::setGpr128(10, c2);
        ::ga2::setGpr128(11, t3);
        ::ga2::setGpr128(12, t4);
        ::ga2::setGpr128(13, t5);
        ::ga2::setGpr128(14, t6);
        ::ga2::setGpr128(15, t7);
    }
} // namespace

// orig zettai 0x001acc68, mugen-1 0x001bc3a0, mugen-2 0x001ae708, eigou-1 0x001c1e08, eigou-2 0x001bcf38; cluster C02751
// descriptive name (CHyperWeaponCamera::vfn_3 in the Ghidra database): the inverse of the matrix at self + 0x20 into self + 0x60 .. 0xa0
// (see storeInverseView).
void Game_StoreInverseView_C02751(::ga2::gptr<void> self)
{
    storeInverseView(self);
}

// orig zettai 0x001be9d0, mugen-1 0x001c2538, mugen-2 0x001c0470, eigou-1 0x001c9b38, eigou-2 0x001c30d0; cluster C02946
// descriptive name (CDemoViewCamera::vfn_3 in the Ghidra database): the same instructions as C02751.
void Game_StoreInverseView_C02946(::ga2::gptr<void> self)
{
    storeInverseView(self);
}
GA2_END_DISC_NS
