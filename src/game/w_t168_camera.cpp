// t168, game: the per-frame matrices of the unit view camera (C02708). The VU0 macro instructions are written on the
// registers of the call, one helper call per instruction; the 128-bit word shuffles of the inline matrix inversion act on
// registers loaded whole (LQ and QMFC2), so every lane of their results is known.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t168.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::field;
using ::ga2::gptr;
using vu0::Vec;
using vu0::XYZ;
using vu0::XYZW;
using vu0::x;
using vu0::y;
using vu0::z;
using vu0::w;

namespace
{
    void loadCam168(unsigned n, uint32_t address) { vu0::set(n, vu0::lqc2(address)); }
    void storeCam168(uint32_t address, unsigned n) { vu0::sqc2(address, vu0::reg(n)); }

    // The identity matrix as the original builds it (vsub, vadd.w, three vmr32), rows stored last row first.
    void identity168(uint32_t matrix)
    {
        vu0::set(4, vu0::sub<XYZW>(vu0::reg(4), vu0::reg(0), vu0::reg(0)));
        vu0::set(4, vu0::add<vu0::W>(vu0::reg(4), vu0::reg(4), vu0::reg(0)));
        vu0::set(5, vu0::mr32<XYZW>(vu0::reg(5), vu0::reg(4)));
        vu0::set(6, vu0::mr32<XYZW>(vu0::reg(6), vu0::reg(5)));
        vu0::set(7, vu0::mr32<XYZW>(vu0::reg(7), vu0::reg(6)));
        storeCam168(matrix + 0x30u, 4);
        storeCam168(matrix + 0x20u, 5);
        storeCam168(matrix + 0x10u, 6);
        storeCam168(matrix, 7);
    }

    // vf4..vf7 = the rows at a; then for each of `rows` vectors at b: out = vf4 * v.x + vf5 * v.y + vf6 * v.z + vf7 * v.w.
    void multiply168(uint32_t a, uint32_t b, uint32_t out, uint32_t rows)
    {
        for (unsigned row = 0; row < 4u; ++row)
            loadCam168(4u + row, a + 16u * row);
        for (uint32_t row = 0; row < rows; ++row)
        {
            loadCam168(8, b + 16u * row);
            vu0::setAcc(vu0::mula<XYZW>(vu0::acc(), vu0::reg(4), vu0::bc<x>(vu0::reg(8))));
            vu0::setAcc(vu0::madda<XYZW>(vu0::acc(), vu0::reg(5), vu0::bc<y>(vu0::reg(8))));
            vu0::setAcc(vu0::madda<XYZW>(vu0::acc(), vu0::reg(6), vu0::bc<z>(vu0::reg(8))));
            vu0::set(9, vu0::madd<XYZW>(vu0::reg(9), vu0::acc(), vu0::reg(7), vu0::bc<w>(vu0::reg(8))));
            storeCam168(out + 16u * row, 9);
        }
    }

    // The rigid inverse of the matrix at source into out: the rotation transposed, the translation as -(T R^t).
    void invert168(uint32_t source, uint32_t out)
    {
        const __m128i row0 = ::ga2::load128(source);
        const __m128i row1 = ::ga2::load128(source + 0x10u);
        const __m128i row2 = ::ga2::load128(source + 0x20u);
        loadCam168(4, source + 0x30u);
        vu0::set(5, vu0::move<XYZW>(vu0::reg(5), vu0::reg(4)));
        vu0::set(4, vu0::sub<XYZ>(vu0::reg(4), vu0::reg(4), vu0::reg(4)));
        vu0::set(9, vu0::move<XYZW>(vu0::reg(9), vu0::reg(4)));
        const __m128i row3 = vu0::qmfc2(vu0::reg(4));
        const __m128i low01 = _mm_unpacklo_epi32(row0, row1);   // pextlw t4, t1, t0
        const __m128i high01 = _mm_unpackhi_epi32(row0, row1);  // pextuw t5, t1, t0
        const __m128i low23 = _mm_unpacklo_epi32(row2, row3);   // pextlw t6, t3, t2
        const __m128i high23 = _mm_unpackhi_epi32(row2, row3);  // pextuw t7, t3, t2
        const __m128i column0 = _mm_unpacklo_epi64(low01, low23);   // pcpyld t0, t6, t4
        const __m128i column1 = _mm_unpackhi_epi64(low01, low23);   // pcpyud t1, t4, t6
        const __m128i column2 = _mm_unpacklo_epi64(high01, high23); // pcpyld t2, t7, t5
        vu0::set(6, vu0::qmtc2(column0));
        vu0::set(7, vu0::qmtc2(column1));
        vu0::set(8, vu0::qmtc2(column2));
        vu0::setAcc(vu0::mula<XYZ>(vu0::acc(), vu0::reg(6), vu0::bc<x>(vu0::reg(5))));
        vu0::setAcc(vu0::madda<XYZ>(vu0::acc(), vu0::reg(7), vu0::bc<y>(vu0::reg(5))));
        vu0::set(4, vu0::madd<XYZ>(vu0::reg(4), vu0::acc(), vu0::reg(8), vu0::bc<z>(vu0::reg(5))));
        vu0::set(4, vu0::sub<XYZ>(vu0::reg(4), vu0::reg(9), vu0::reg(4)));
        ::ga2::store128(out, column0);
        ::ga2::store128(out + 0x10u, column1);
        ::ga2::store128(out + 0x20u, column2);
        storeCam168(out + 0x30u, 4);
    }

    // modff of angle / 2 pi, back to radians and folded into (-pi, pi] (integral part at sp + 0x100).
    float wrapAngle168(float angle, uint32_t integral)
    {
        const float turn = ::ga2::floatFromBits(0x40C90FDAu);
        const float pi = ::ga2::floatFromBits(0x40490FDAu);
        const float minusPi = ::ga2::floatFromBits(0xC0490FDAu);
        float value = angle / turn;
        value = Libc_modff(value, gptr<float>(integral));
        value = value * turn;
        if (pi < value)
            value = value - turn;
        else if (value <= minusPi)
            value = value + turn;
        return value;
    }
}

// orig zettai 0x001ab3b0, mugen-1 0x001b9638, mugen-2 0x001ace50, eigou-1 0x001bf0a0, eigou-2 0x001ba1d0; cluster C02708
// CCameraViewCamera::vfn_3 (RTTI vtable slot 3). On the B and C discs a set word +0x184 takes C02733 and nothing else.
// Otherwise: the eye point (self +0) comes from the watched unit's record (by its kind: C02346, a child's frame 0x13ec, or
// the unit's position plus an offset from its virtual slot +0xa8), then the view matrices at +0x20 and +0x60 are built
// from the unit's matrix, the two look angles (+0x160, +0x164), the pull back (+0x15c) and the matrix at +0xd0.
void CCameraViewCamera_vfn_3(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kOwner = 0x514u, kUnitMatrix = 0x710u, kRecord = 0x624u, kPoint = 0x180u, kChild = 0x974u,
                       kOffset = 0x190u, kMode = 0x5ecu;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t kOwner = 0x5c4u, kUnitMatrix = 0x870u, kRecord = 0x764u, kPoint = 0x190u, kChild = 0xb54u,
                       kOffset = 0x1a0u, kMode = 0x720u;
#else
    constexpr uint32_t kOwner = 0x524u, kUnitMatrix = 0x780u, kRecord = 0x684u, kPoint = 0x190u, kChild = 0xa54u,
                       kOffset = 0x1a0u, kMode = 0x648u;
#endif
    ::ga2::GuestFrame frame(0x1a0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x160u, w114::kS2);
    w114::save(frame, 0x168u, w114::kS3);
    w114::save(frame, 0x188u, 23u);
    w114::save(frame, 0x150u, w114::kS0);
    w114::save(frame, 0x158u, w114::kS1);
    w114::save(frame, 0x170u, w114::kS4);
    w114::save(frame, 0x178u, w114::kS5);
    w114::save(frame, 0x180u, 22u);
    w114::save(frame, 0x190u, w114::kRa);
    ::ga2::store<float>(sp + 0x198u, ::ga2::g_env.ctx->f[20]);
    const auto word = [](uint32_t address) { return field<uint32_t>(gptr<void>(address), 0); };
    const uint32_t s2 = self.addr;
#if !GA2_FAMILY_IS(A)
    if (word(s2 + 0x184u) != 0u)
    {
        Game_BuildInverseView_C02733(self);
        return;
    }
#endif
    const uint32_t quat = sp + 0x50u, matrix = sp + 0x10u;
    const uint32_t manager = word(kData_Ptr_GameManager_t168);
    const uint32_t unit = word(word(manager + kOwner) + 0x28u);
    Axl_QuatIdentity(gptr<float>(quat));
    identity168(matrix);
    {
        __m128i rows[4];
        for (uint32_t row = 0; row < 4u; ++row)
            rows[row] = ::ga2::load128(unit + kUnitMatrix + 16u * row);
        for (uint32_t row = 0; row < 4u; ++row)
            ::ga2::store128(matrix + 16u * row, rows[row]);
    }
    {
        const float axisX = ::ga2::load<float>(sp + 0x20u);
        const float axisY = ::ga2::load<float>(sp + 0x24u);
        const float axisZ = ::ga2::load<float>(sp + 0x28u);
        ::ga2::store<float>(sp, axisX);
        ::ga2::store<float>(sp + 4u, axisY);
        ::ga2::store<float>(sp + 8u, axisZ);
        ::ga2::store<uint32_t>(sp + 0xcu, 0u);
    }
    const uint32_t offset = sp + 0x70u;
#if GA2_FAMILY_IS(A)
    const uint32_t record = word(unit + kRecord);
    const bool direct = Game_RangeBaseOfWord168(gptr<void>(unit)) == 0xa;
#else
    const uint32_t kind = word(unit + 0x16cu);
    const uint32_t record = word(unit + kRecord);
#if GA2_FAMILY_IS(C)
    const bool direct = kind == 0x14u;
#else
    const bool direct = kind == 0xau;
#endif
#endif
    if (direct)
        Game_ComputeWorldPoint(gptr<void>(record), self);
    else
    {
#if GA2_FAMILY_IS(A)
        bool child = Game_RangeBaseOfWord168(gptr<void>(unit)) == 1;
#else
        bool child = kind == 1u;
#endif
        if (!child)
        {
            const uint32_t state = word(unit + 0x168u);
#if GA2_FAMILY_IS(C)
            child = state == 0x41u || state == 0x42u;
#else
            child = state == 0x37u || state == 0x38u;
#endif
        }
        // the virtual slot +0xa8 of the record; v0 whole
        const auto slot = [&] {
            const uint32_t entry = word(record) + 0xa8u;
            const int16_t delta = field<int16_t>(gptr<void>(entry), 0);
            const uint32_t target = word(entry + 4u);
            return ::ga2::call<uint64_t(uint32_t)>(target, record + static_cast<uint32_t>(static_cast<int32_t>(delta)));
        };
        const auto copyPoint = [&](uint32_t from) {
            for (uint32_t at = 0; at < 12u; at += 4u)
                ::ga2::store<float>(s2 + at, ::ga2::load<float>(from + at));
        };
        if (child)
        {
            // UNVERIFIED: C01784 returns the constant 0, so the copy of the child's position is not reached
            if (ReturnConstant_C01784() != 0)
                copyPoint(word(unit + kChild) + 0x30u);
            else
            {
                const uint64_t clump = slot();
                Game_SaveCurrentRecordWord4_C01785(gptr<void>(record));
                if (clump != 0u)
                {
                    const gptr<void> found = AxlClumpGetFrameByUserId(clump, 0x13ecu);
                    if (found.addr != 0u)
                        copyPoint(found.addr + 0xa0u);
                }
            }
        }
        else
        {
            ::ga2::store128(s2, ::ga2::load128(unit + kPoint));
            const uint32_t local = sp + 0x60u;
            (void)Libc_memset(gptr<void>(local), 0, 0x10u);
            for (uint32_t axis = 0; axis < 3u; ++axis)
            {
                const uint32_t holder = static_cast<uint32_t>(slot());
                const uint32_t values = word(holder + 0x20u);
                ::ga2::store<float>(local + 4u * axis, ::ga2::load<float>(values + 0x18u + 4u * axis));
            }
            multiply168(matrix, local, local, 1u);
            loadCam168(4, local);
            loadCam168(5, s2);
            vu0::set(4, vu0::add<XYZW>(vu0::reg(4), vu0::reg(4), vu0::reg(5)));
            storeCam168(s2, 4);
        }
    }

    (void)Libc_memset(gptr<void>(offset), 0, 0x10u);
    {
        const float back = -::ga2::load<float>(s2 + 0x15cu);
        loadCam168(4, unit + kOffset);
        vu0::set(5, vu0::qmtc2AfterMfc1(back, 25)); // mfc1 $t9; qmtc2.ni $t9, $vf5
        vu0::set(4, vu0::mul<XYZW>(vu0::reg(4), vu0::reg(4), vu0::bc<x>(vu0::reg(5))));
        storeCam168(offset, 4);
    }
    const uint32_t first = sp + 0x80u, second = sp + 0xc0u, integral = sp + 0x100u, product = sp + 0x110u;
    identity168(first);
    identity168(second);
    {
        const float angle = wrapAngle168(::ga2::load<float>(s2 + 0x160u), integral);
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(sp), angle);
        Axl_QuatToMatrix(gptr<float>(first), gptr<float>(quat));
    }
    {
        const float source = ::ga2::load<float>(s2 + 0x164u);
        const float rowZ = ::ga2::load<float>(sp + 0x18u);
        const float rowX = ::ga2::load<float>(sp + 0x10u);
        const float rowY = ::ga2::load<float>(sp + 0x14u);
        ::ga2::store<float>(sp + 8u, rowZ);
        ::ga2::store<float>(sp, rowX);
        ::ga2::store<float>(sp + 4u, rowY);
        ::ga2::store<uint32_t>(sp + 0xcu, 0u);
        const float angle = wrapAngle168(source, integral);
        Axl_AxisAngleToQuat(gptr<float>(quat), gptr<float>(sp), angle);
        Axl_QuatToMatrix(gptr<float>(second), gptr<float>(quat));
    }
    multiply168(first, second, product, 4u);
    multiply168(product, offset, offset, 1u);
    ::ga2::store<uint32_t>(sp + 0x7cu, 0u);
    loadCam168(4, offset);
    loadCam168(5, s2);
    vu0::set(4, vu0::add<XYZW>(vu0::reg(4), vu0::reg(4), vu0::reg(5)));
    storeCam168(s2, 4);
    multiply168(product, matrix, matrix, 4u);
    multiply168(matrix, s2 + 0xd0u, matrix, 4u);
    invert168(matrix, matrix);
    const uint32_t view = s2 + 0x20u;
    identity168(view);
    // sp + 0x40 is row 3 of the local matrix: mode 7 drops its translation from the view
    if (word(unit + kMode) == 7u)
    {
        ::ga2::store<uint32_t>(sp + 0x40u, 0u);
        ::ga2::store<uint32_t>(sp + 0x44u, 0u);
        ::ga2::store<uint32_t>(sp + 0x48u, 0u);
    }
    Vu0_ScaleVector(gptr<float>(sp), gptr<float>(s2), ::ga2::floatFromBits(0xBF800000u));
    sceVu0TransMatrix(gptr<float>(view), gptr<float>(view), gptr<float>(sp));
    multiply168(matrix, view, view, 4u);
    invert168(view, s2 + 0x60u);
}
GA2_END_DISC_NS
