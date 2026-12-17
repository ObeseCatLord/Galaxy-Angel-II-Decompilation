// Wave t52, game: the camera matrix wrapper of the game proper (cluster C02733), VU0 macro mode.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu = ::ga2::vu0;

// orig mugen-1 0x001bb578, eigou-1 0x001c0fe0, eigou-2 0x001bc110; cluster C02733
// descriptive name: builds the view matrix of the object self. The vector from the position (self + 0) to the target
// (self + 0x1c0), all four lanes subtracted, is normalised (xyz times 1 / length, w = 0; a zero length gives the VU0 largest
// float for 1 / length) into a frame vector; sceVu0CameraMatrix(self + 0x20, self, frame vector, self + 0x1b0) fills the
// matrix at self + 0x20, then its upper 3x3 part is transposed into self + 0x60 .. 0x80 (the w lanes 0) and the translation
// row (self + 0x90) becomes the negated product of the transposed rows with the translation of self + 0x50, with w kept.
// vf4 .. vf9, ACC, Q and $t0 .. $t7 are left as the original leaves them.
void Game_BuildInverseView_C02733(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t zd = frame.addr();
    vu::Vec vf4 = vu::lqc2(self.addr + 0x1C0u);
    vu::Vec vf5 = vu::lqc2(self.addr);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(zd, vf4);
    vf4 = vu::lqc2(zd);
    vf5 = t35vu::squaredLength(vf5, vf4);
    vu::Vec vf6 = vu::reg(6);
    t35vu::normalise(vf4, vf5, vf6);
    vu::sqc2(zd, vf6);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);

    const uint32_t s1 = self.addr + 0x20u;
    const uint32_t s0 = self.addr + 0x60u;
    sceVu0CameraMatrix(::ga2::gptr<float>(s1), ::ga2::gptr<float>(self.addr), ::ga2::gptr<float>(zd), ::ga2::gptr<float>(self.addr + 0x1B0u));

    const __m128i t0 = ::ga2::load128(s1);
    const __m128i t1 = ::ga2::load128(s1 + 0x10u);
    const __m128i t2 = ::ga2::load128(s1 + 0x20u);
    vf4 = vu::lqc2(s1 + 0x30u);
    vf5 = vu::move<vu::XYZW>(vf5, vf4);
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
    vf6 = vu::qmtc2(c0);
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
GA2_END_DISC_NS
