// t170: two VU0 macro-mode view matrix builders: a rolled look-at of the common library (the sibling of
// Vu0_BuildLookAtBasisMatrix_C00770) and the cockpit camera's.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t170.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    namespace vu = ::ga2::vu0;

    // vsub.xyzw vf4, vf0, vf0; vadd.w vf4, vf4, vf0; three vmr32 into vf5..vf7; four SQC2 to base + 0x30 .. base.
    void identityT170(uint32_t base)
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
    void multiplyT170(uint32_t rows, uint32_t from, uint32_t to)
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
    // t0..t7 are left as the listing leaves them: a later mfc1/qmtc2 through t0 keeps its upper half.
    void invertRigidT170(uint32_t dest, uint32_t source)
    {
        const __m128i row0 = ::ga2::load128(source);
        const __m128i row1 = ::ga2::load128(source + 0x10u);
        const __m128i row2 = ::ga2::load128(source + 0x20u);
        vu::Vec moved = vu::lqc2(source + 0x30u);
        const vu::Vec translation = vu::move<vu::XYZW>(vu::reg(5), moved);
        moved = vu::sub<vu::XYZ>(moved, moved, moved);
        const vu::Vec kept = vu::move<vu::XYZW>(vu::reg(9), moved);
        const __m128i row3 = vu::qmfc2(moved);
        const __m128i low01 = _mm_unpacklo_epi32(row0, row1);   // pextlw t4, t1, t0
        const __m128i high01 = _mm_unpackhi_epi32(row0, row1);  // pextuw t5, t1, t0
        const __m128i low23 = _mm_unpacklo_epi32(row2, row3);   // pextlw t6, t3, t2
        const __m128i high23 = _mm_unpackhi_epi32(row2, row3);  // pextuw t7, t3, t2
        const __m128i column0 = _mm_unpacklo_epi64(low01, low23);   // pcpyld t0, t6, t4
        const __m128i column1 = _mm_unpackhi_epi64(low01, low23);   // pcpyud t1, t4, t6
        const __m128i column2 = _mm_unpacklo_epi64(high01, high23); // pcpyld t2, t7, t5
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
}

// orig zettai 0x12ad90, mugen-1 0x12b608, mugen-2 0x12b450, eigou-1 0x12b768, eigou-2 0x12b608; cluster C00749
// Builds a 4x4 matrix at out from eye, target and a roll angle: the orthonormal rows of target - eye with up = (0, 1, 0)
// (C00750), multiplied by Rz(angle) (sceVu0RotMatrixZ on an identity), the 3x3 part transposed (the words +4/+0x10,
// +8/+0x20 and +0x18/+0x24 swap), and the x, y and z words of eye at +0x30, +0x34 and +0x38. The name is descriptive.
void Vu0_BuildRolledViewMatrix_C00749(uint64_t out, gptr<float> eye, gptr<float> target, float angle)
{
    T37Entry g(kAddr_Vu0_BuildRolledViewMatrix_C00749, 0xf0);
    ::ga2::GuestFrame frame(0xf0u); // locals: direction +0 and +0x10, up +0x20, two matrices +0x30 and +0x70
    const uint32_t o = static_cast<uint32_t>(out);
    const uint32_t local = frame.addr();
    const uint32_t up = local + 0x20u, product = local + 0x30u, roll = local + 0x70u;

    vu::Vec vf4 = vu::lqc2(target.addr);
    const vu::Vec vf5 = vu::lqc2(eye.addr);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::sqc2(local + 0x10u, vf4);
    const uint64_t low = ::ga2::load<uint64_t>(local + 0x10u);
    const uint64_t high = ::ga2::load<uint64_t>(local + 0x18u);
    ::ga2::store<uint64_t>(local, low);
    ::ga2::store<uint64_t>(local + 8u, high);
    ::ga2::store<uint32_t>(up, 0u);
    ::ga2::store<uint32_t>(up + 4u, 0x3f800000u);
    ::ga2::store<uint32_t>(up + 0xcu, 0u);
    ::ga2::store<uint32_t>(up + 8u, 0u);
    identityT170(o);

    if (g)
    {
        g.reg(A1, sext(local));
        g.reg(A2, sext(up));
    }
    uint64_t ep = g.begin(0x90u, kAddr_Vu0_BuildOrthonormalBasis_C00750, 0x98u);
    Vu0_BuildOrthonormalBasis_C00750(out, gptr<float>(local), sext(up));
    if (!g.resume(ep))
        return;

    identityT170(product);
    identityT170(roll);
    if (g)
    {
        g.reg(A0, sext(roll));
        g.reg(A1, sext(roll));
        g.ctx()->f[12] = angle;
    }
    ep = g.begin(0xf0u, kAddr_sceVu0RotMatrixZ, 0xf8u);
    sceVu0RotMatrixZ(gptr<float>(roll), gptr<float>(roll), angle);
    if (!g.resume(ep))
        return;

    multiplyT170(product, roll, product);
    multiplyT170(product, o, o);

    const uint32_t f0 = field<uint32_t>(gptr<void>(o), 0x10);
    const uint32_t f1 = field<uint32_t>(gptr<void>(o), 0x20);
    const uint32_t f3 = field<uint32_t>(gptr<void>(o), 4);
    const uint32_t f4 = field<uint32_t>(gptr<void>(o), 8);
    const uint32_t f5 = field<uint32_t>(gptr<void>(o), 0x18);
    const uint32_t f2 = field<uint32_t>(gptr<void>(o), 0x24);
    field<uint32_t>(gptr<void>(o), 4) = f0;
    field<uint32_t>(gptr<void>(o), 8) = f1;
    field<uint32_t>(gptr<void>(o), 0x18) = f2;
    field<uint32_t>(gptr<void>(o), 0x10) = f3;
    field<uint32_t>(gptr<void>(o), 0x20) = f4;
    field<uint32_t>(gptr<void>(o), 0x24) = f5;
    const uint32_t x = field<uint32_t>(eye, 0);
    field<uint32_t>(gptr<void>(o), 0x30) = x;
    const uint32_t y = field<uint32_t>(eye, 4);
    field<uint32_t>(gptr<void>(o), 0x34) = y;
    const uint32_t z = field<uint32_t>(eye, 8);
    field<uint32_t>(gptr<void>(o), 0x38) = z;
    g.leave(0x238u);
}

// orig zettai 0x1a7350, mugen-1 0x1b4c88, mugen-2 0x1a8df0, eigou-1 0x1ba740, eigou-2 0x1b5820; cluster C02666
// CCockpitViewCamera::vfn_3 (RTTI vtable slot 3): the rigid inverse of (the view's mount matrix * the matrix at +0xd0),
// its translation cleared when the view's mode word is 7, multiplied with the translation by minus the position at +0,
// written to +0x20; the rigid inverse of that to +0x60.
void CCockpitViewCamera_vfn_3(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x5fcu, kMount = 0x870u, kMode = 0x720u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kIndex = 0x554u, kMount = 0x780u, kMode = 0x648u;
#else
    constexpr uint32_t kIndex = 0x544u, kMount = 0x710u, kMode = 0x5ecu;
#endif
    T37Entry g(kAddr_CCockpitViewCamera_vfn_3, 0x70);
    ::ga2::GuestFrame frame(0x70u); // locals: the vector at sp + 0, the matrix at sp + 0x10
    const uint32_t vec = frame.addr(), mount = frame.addr() + 0x10u;
    const uint32_t o = self.addr;

    const uint32_t holder = ::ga2::at<uint32_t>(kData_Ptr_Scene_C02666);
    const int32_t index = ::ga2::at<int32_t>(holder + kIndex);
    if (g)
    {
        g.reg(A0, sext(holder));
        g.reg(A1, sext(static_cast<uint32_t>(index)));
    }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    uint64_t ep = g.begin(0x20u, kAddr_Game_GetTableWord178, 0x28u);
    const uint32_t view = Game_GetTableWord178(gptr<void>(holder), index);
#else
    uint64_t ep = g.begin(0x20u, kAddr_Game_GetTableWord174, 0x28u);
    const uint32_t view = Game_GetTableWord174(gptr<void>(holder), index);
#endif
    if (!g.resume(ep))
        return;

    identityT170(mount);
    const __m128i t0 = ::ga2::load128(view + kMount);
    const __m128i t1 = ::ga2::load128(view + kMount + 0x10u);
    const __m128i t2 = ::ga2::load128(view + kMount + 0x20u);
    const __m128i t3 = ::ga2::load128(view + kMount + 0x30u);
    ::ga2::store128(mount, t0);
    ::ga2::store128(mount + 0x10u, t1);
    ::ga2::store128(mount + 0x20u, t2);
    ::ga2::store128(mount + 0x30u, t3);
    multiplyT170(mount, o + 0xd0u, mount);
    invertRigidT170(mount, mount);
    const uint32_t outView = o + 0x20u;
    identityT170(outView);

    const int32_t mode = ::ga2::at<int32_t>(view + kMode);
    if (mode == 7)
    {
        ::ga2::store<uint32_t>(vec + 0x40u, 0u);
        ::ga2::store<uint32_t>(vec + 0x44u, 0u);
        ::ga2::store<uint32_t>(vec + 0x48u, 0u);
    }
    if (g)
    {
        g.reg(A0, sext(vec));
        g.reg(A1, sext(o));
        g.ctx()->f[12] = -1.0f;
    }
    ep = g.begin(0x1a0u, kAddr_Vu0_ScaleVector, 0x1a8u);
    Vu0_ScaleVector(gptr<float>(vec), gptr<float>(o), -1.0f);
    if (!g.resume(ep))
        return;
    if (g)
    {
        g.reg(A0, sext(outView));
        g.reg(A1, sext(outView));
        g.reg(A2, sext(vec));
    }
    ep = g.begin(0x1b0u, kAddr_sceVu0TransMatrix, 0x1b8u);
    sceVu0TransMatrix(gptr<float>(outView), gptr<float>(outView), gptr<float>(vec));
    if (!g.resume(ep))
        return;
    multiplyT170(mount, outView, outView);
    invertRigidT170(o + 0x60u, outView);
    g.leave(0x2a4u);
}

GA2_END_DISC_NS
