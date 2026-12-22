#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "ga2/data_addr_wave_t179.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    namespace vu = ::ga2::vu0;

    // vsub.xyzw vf4, vf0, vf0; vadd.w vf4, vf4, vf0; three vmr32 into vf5..vf7; four SQC2 to base + 0x30 .. base.
    void identityT179(uint32_t base)
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(base + 0x30u, vf4);
        vu::sqc2(base + 0x20u, vf5);
        vu::sqc2(base + 0x10u, vf6);
        vu::sqc2(base, vf7);
    }

    // For each row of the matrix at from (vf8): vf9 = vf4 * vf8.x + vf5 * vf8.y + vf6 * vf8.z + vf7 * vf8.w, stored to
    // the same row of the matrix at to. vf4..vf7 are the rows of the matrix at rows, loaded first.
    void multiplyT179(uint32_t rows, uint32_t from, uint32_t to)
    {
        const vu::Vec vf4 = vu::lqc2(rows);
        const vu::Vec vf5 = vu::lqc2(rows + 0x10u);
        const vu::Vec vf6 = vu::lqc2(rows + 0x20u);
        const vu::Vec vf7 = vu::lqc2(rows + 0x30u);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        for (uint32_t row = 0u; row < 0x40u; row += 0x10u)
        {
            const vu::Vec vf8 = vu::lqc2(from + row);
            vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<vu::x>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
            acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
            const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
            vu::set(8, vf8);
            vu::set(9, vf9);
            vu::setAcc(acc);
            vu::sqc2(to + row, vf9);
        }
    }

    // The inline inverse of a rigid matrix at source into dest: lq the three rotation rows, lqc2 the translation t,
    // transpose the rows with a fourth row (t - t, t.w) (pextlw / pextuw / pcpyld / pcpyud), translation = -(Rt * t).
    // t0..t7 are left as the listing leaves them.
    void invertRigidT179(uint32_t dest, uint32_t source)
    {
        const __m128i row0 = ::ga2::load128(source);
        const __m128i row1 = ::ga2::load128(source + 0x10u);
        const __m128i row2 = ::ga2::load128(source + 0x20u);
        vu::Vec moved = vu::lqc2(source + 0x30u);
        const vu::Vec translation = vu::move<vu::XYZW>(vu::reg(5), moved);
        moved = vu::sub<vu::XYZ>(moved, moved, moved);
        const vu::Vec kept = vu::move<vu::XYZW>(vu::reg(9), moved);
        const __m128i row3 = vu::qmfc2(moved);
        const __m128i low01 = _mm_unpacklo_epi32(row0, row1);
        const __m128i high01 = _mm_unpackhi_epi32(row0, row1);
        const __m128i low23 = _mm_unpacklo_epi32(row2, row3);
        const __m128i high23 = _mm_unpackhi_epi32(row2, row3);
        const __m128i column0 = _mm_unpacklo_epi64(low01, low23);
        const __m128i column1 = _mm_unpackhi_epi64(low01, low23);
        const __m128i column2 = _mm_unpacklo_epi64(high01, high23);
        ::ga2::setGpr128(8, column0);
        ::ga2::setGpr128(9, column1);
        ::ga2::setGpr128(10, column2);
        ::ga2::setGpr128(11, row3);
        ::ga2::setGpr128(12, low01);
        ::ga2::setGpr128(13, high01);
        ::ga2::setGpr128(14, low23);
        ::ga2::setGpr128(15, high23);
        const vu::Vec a = vu::qmtc2(column0), b = vu::qmtc2(column1), c = vu::qmtc2(column2);
        vu::Vec acc = vu::mula<vu::XYZ>(vu::acc(), a, vu::bc<vu::x>(translation));
        acc = vu::madda<vu::XYZ>(acc, b, vu::bc<vu::y>(translation));
        moved = vu::madd<vu::XYZ>(moved, acc, c, vu::bc<vu::z>(translation));
        moved = vu::sub<vu::XYZ>(moved, kept, moved);
        vu::set(4, moved);
        vu::set(5, translation);
        vu::set(6, a);
        vu::set(7, b);
        vu::set(8, c);
        vu::set(9, kept);
        vu::setAcc(acc);
        ::ga2::store128(dest, column0);
        ::ga2::store128(dest + 0x10u, column1);
        ::ga2::store128(dest + 0x20u, column2);
        vu::sqc2(dest + 0x30u, moved);
    }

    // `mfc1 t9, f; qmtc2 t9, vf5; vmulx.xyzw vf4, vf4, vf5x`: t9 keeps its upper half.
    void scaleByT9(uint32_t source, uint32_t dest, float factor)
    {
        const vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = vu::qmtc2AfterMfc1(factor, 25);
        ::ga2::setGpr128(25, vu::qmfc2(vf5));
        const vu::Vec product = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<vu::x>(vf5));
        vu::set(4, product);
        vu::set(5, vf5);
        vu::sqc2(dest, product);
    }
    void addInto(uint32_t dest, uint32_t source)
    {
        const vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = vu::lqc2(dest);
        const vu::Vec sum = vu::add<vu::XYZW>(vf4, vf4, vf5);
        vu::set(4, sum);
        vu::set(5, vf5);
        vu::sqc2(dest, sum);
    }
}

// orig zettai 0x1a4c68, mugen-1 0x1b2640, mugen-2 0x1a6708, eigou-1 0x1b80f8, eigou-2 0x1b31d8; cluster C02632
// CRearViewCamera::vfn_3 (RTTI vtable slot 3): the eye point at +0 is the unit view's mounted position, moved by its
// eye offset scaled with (+0x164 - +0x160 - constant) and by row 1 of its mount matrix scaled with -(+0x168). The view
// matrix at +0x20 is built from the inverse of (mount matrix * the matrix at +0xd0), and its inverse written to +0x60.
// The fourth float of the local vector at sp + 0 is never written by the original: it is whatever the stack holds there
// and reaches +0xc (and +0x2c onwards), so the same frame is allocated and the same bytes are read.
void CRearViewCamera_vfn_3(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x5fcu, kMount = 0x870u, kEye = 0x190u, kOffset = 0x1a0u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kIndex = 0x554u, kMount = 0x780u, kEye = 0x190u, kOffset = 0x1a0u;
#else
    constexpr uint32_t kIndex = 0x544u, kMount = 0x710u, kEye = 0x180u, kOffset = 0x190u;
#endif
    ::ga2::GuestFrame frame(0x80u); // locals: the vector at sp + 0, the matrix at sp + 0x10, a vector at sp + 0x50
    const uint32_t vec = frame.addr(), mount = frame.addr() + 0x10u, offset = frame.addr() + 0x50u;
    const uint32_t o = self.addr;

    const uint32_t holder = at<uint32_t>(kData_Ptr_Scene_C02666);
    const int32_t index = at<int32_t>(holder + kIndex);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t view = Game_GetTableWord178(gptr<void>(holder), index);
#else
    const uint32_t view = Game_GetTableWord174(gptr<void>(holder), index);
#endif

    identityT179(mount);
    {
        const __m128i t0 = ::ga2::load128(view + kMount);
        const __m128i t1 = ::ga2::load128(view + kMount + 0x10u);
        const __m128i t2 = ::ga2::load128(view + kMount + 0x20u);
        const __m128i t3 = ::ga2::load128(view + kMount + 0x30u);
        ::ga2::store128(mount, t0);
        ::ga2::store128(mount + 0x10u, t1);
        ::ga2::store128(mount + 0x20u, t2);
        ::ga2::store128(mount + 0x30u, t3);
    }
    {
        const uint32_t x = at<uint32_t>(mount + 0x10u);
        const uint32_t y = at<uint32_t>(mount + 0x14u);
        const uint32_t z = at<uint32_t>(mount + 0x18u);
        at<uint32_t>(vec) = x;
        at<uint32_t>(vec + 4u) = y;
        at<uint32_t>(vec + 8u) = z;
    }
    {
        const __m128i eye = ::ga2::load128(view + kEye);
        ::ga2::setGpr128(25, eye);
        ::ga2::store128(o, eye);
    }
    const float end = at<float>(o + 0x164u);
    const float start = at<float>(o + 0x160u);
    const float distance = (end - start) - at<float>(kData_Float_RearViewOffset_t179);
    scaleByT9(view + kOffset, offset, distance);
    addInto(o, offset);
    const float back = FPU_NEG_S(at<float>(o + 0x168u));
    scaleByT9(vec, vec, back);
    addInto(o, vec);

    multiplyT179(mount, o + 0xd0u, mount);
    invertRigidT179(mount, mount);
    const uint32_t outView = o + 0x20u;
    identityT179(outView);

    // c.eq.s of the inverse's translation x with 0; the condition bit stays in FCR31
    const bool centred = FPU_C_EQ_S(at<float>(mount + 0x30u), 0.0f);
    if (auto *ctx = ::ga2::g_env.ctx)
        ctx->fcr31 = centred ? (ctx->fcr31 | 0x800000u) : (ctx->fcr31 & ~0x800000u);
    if (centred)
    {
        Vu0_ScaleVector(gptr<float>(vec), gptr<float>(o), -1.0f);
        sceVu0TransMatrix(gptr<float>(outView), gptr<float>(outView), gptr<float>(vec));
    }
    multiplyT179(mount, outView, outView);
    invertRigidT179(o + 0x60u, outView);
}

GA2_END_DISC_NS
