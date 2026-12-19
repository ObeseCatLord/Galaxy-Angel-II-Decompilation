// t124, game (d): C02128 (the rotation matrix of an object built from three axis angles).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }

    // vsub.xyzw vfA, vf0, vf0; vadd.w vfA, vfA, vf0; three vmr32 into the following registers; the four rows stored from the
    // last to the first at `base` (+0x30 .. +0): the identity matrix, with the VU0 registers vf4 .. vf7 as the listing leaves them.
    void identity(uint32_t base)
    {
        Vec vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), vu0::reg(0), vu0::reg(0));
        vf4 = vu0::add<vu0::W>(vf4, vf4, vu0::reg(0));
        vu0::set(4, vf4);
        const Vec vf5 = vu0::mr32<vu0::XYZW>(vu0::reg(5), vf4);
        vu0::set(5, vf5);
        const Vec vf6 = vu0::mr32<vu0::XYZW>(vu0::reg(6), vf5);
        vu0::set(6, vf6);
        const Vec vf7 = vu0::mr32<vu0::XYZW>(vu0::reg(7), vf6);
        vu0::set(7, vf7);
        sqc2(base + 0x30u, vf4);
        sqc2(base + 0x20u, vf5);
        sqc2(base + 0x10u, vf6);
        sqc2(base + 0u, vf7);
    }

    // The unit vector of the quad at `vec` (the xyz lanes): vf4 = the quad, vf5.x = x*x + y*y + z*z, Q = its root, vf5.x = Q,
    // Q = 1 / vf5.x (vdiv of vf0.w), vf6 = 0 then vf6.xyz = vf4 * Q stored back.
    void normalize(uint32_t vec)
    {
        const Vec vf4 = lqc2(vec);
        vu0::set(4, vf4);
        Vec vf5 = vu0::mul<vu0::XYZ>(vu0::reg(5), vf4, vf4);
        vf5 = vu0::add<vu0::X>(vf5, vf5, bc<vu0::y>(vf5));
        vf5 = vu0::add<vu0::X>(vf5, vf5, bc<vu0::z>(vf5));
        vu0::setQ(vu0::sqrt(vu0::lane<vu0::x>(vf5)));
        vf5 = vu0::addq<vu0::X>(vf5, vu0::reg(0), vu0::q());
        vu0::set(5, vf5);
        vu0::setQ(vu0::div(vu0::lane<vu0::w>(vu0::reg(0)), vu0::lane<vu0::x>(vf5)));
        Vec vf6 = vu0::sub<vu0::XYZW>(vu0::reg(6), vu0::reg(0), vu0::reg(0));
        vf6 = vu0::mulq<vu0::XYZ>(vf6, vf4, vu0::q());
        vu0::set(6, vf6);
        sqc2(vec, vf6);
    }

    // Four rows at `rows` multiplied in place by the matrix at `matrix` (vf4 .. vf7 loaded from it; per row vf8 = the row,
    // ACC = vf4*x; ACC += vf5*y; ACC += vf6*z; vf9 = ACC + vf7*w).
    void multiplyRows(uint32_t rows, uint32_t matrix)
    {
        const Vec vf4 = lqc2(matrix);
        const Vec vf5 = lqc2(matrix + 0x10u);
        const Vec vf6 = lqc2(matrix + 0x20u);
        const Vec vf7 = lqc2(matrix + 0x30u);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        Vec acc = vu0::acc();
        Vec vf8 = vu0::reg(8);
        Vec vf9 = vu0::reg(9);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            vf8 = lqc2(rows + 0x10u * row);
            acc = vu0::mula<vu0::XYZW>(acc, vf4, bc<vu0::x>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf5, bc<vu0::y>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf6, bc<vu0::z>(vf8));
            vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
            sqc2(rows + 0x10u * row, vf9);
        }
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
    }
}

// orig zettai 0x0017d4f0, mugen-1 0x00187e08, mugen-2 0x0017ef90, eigou-1 0x0018cbf8, eigou-2 0x00188928; cluster C02128
// descriptive name (gap range slg_sys_modelcol_to_rescache, owner game): out (a1, a 4x4 matrix of 0x40 bytes) = the matrix at
// self + 0x710 (+0x780 on mugen-1 and eigou-2, +0x870 on eigou-1) times the rotation built from the three angles of the quad
// at self + index * 16 + 0xa00 (+0xae0, +0xbe0), the index being the word at +0x974 (+0xa54, +0xb54). The three axes are the unit
// vectors (the xyz lanes normalised through Q) that Game_CopyQuadFromChildVfn78_C02176, Game_CopyQuadFromObjectVfn_C02177 and
// Game_CopySubObjectQuad_C02178 give (self, a 16 byte buffer each); for each axis a quaternion (Axl_QuatIdentity first, then
// Axl_AxisAngleToQuat(quat, axis, the angle word x, y, z of the quad; the index is read again each time)) becomes a matrix
// (Axl_QuatToMatrix) that multiplies the running matrix (identity at first) row by row; finally the copy of the self matrix is
// multiplied by it and written to out. The locals live in the 0x160 byte frame (self matrix copy +0, running matrix +0x40,
// rotation +0x80, quad copy +0xc0, quaternion +0xd0, axes +0xe0 / +0xf0 / +0x100); s0 .. s7 at +0x110 .. +0x148, ra at +0x150.
void Game_BuildObjectRotation_C02128(gptr<void> self, gptr<void> out)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kMatrix = 0x780u, kIndex = 0xa54u, kAngles = 0xae0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMatrix = 0x870u, kIndex = 0xb54u, kAngles = 0xbe0u;
#else
    constexpr uint32_t kMatrix = 0x710u, kIndex = 0x974u, kAngles = 0xa00u;
#endif
    ::ga2::GuestFrame frame(0x160u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x120u, gpr(18));
    ::ga2::store<uint64_t>(sp + 0x148u, gpr(23));
    ::ga2::store<uint64_t>(sp + 0x110u, gpr(16));
    ::ga2::store<uint64_t>(sp + 0x118u, gpr(17));
    ::ga2::store<uint64_t>(sp + 0x128u, gpr(19));
    ::ga2::store<uint64_t>(sp + 0x130u, gpr(20));
    ::ga2::store<uint64_t>(sp + 0x138u, gpr(21));
    ::ga2::store<uint64_t>(sp + 0x140u, gpr(22));
    ::ga2::store<uint64_t>(sp + 0x150u, gpr(31));
    const uint32_t s2 = self.addr;
    for (uint32_t i = 0; i < 4u; ++i)
        ::ga2::store128(sp + 0x10u * i, ::ga2::load128(s2 + kMatrix + 0x10u * i));
    const uint32_t s0 = sp + 0x40u, s4 = sp + 0x80u, s5 = sp + 0xd0u, s1 = sp + 0xe0u, s3 = sp + 0xf0u, s6 = sp + 0x100u;
    identity(s0);
    identity(s4);
    const uint32_t quad = s2 + (field<uint32_t>(gptr<void>(s2), kIndex) << 4) + kAngles;
    ::ga2::store128(sp + 0xc0u, ::ga2::load128(quad));
    Axl_QuatIdentity(gptr<float>(s5));
    Game_CopyQuadFromChildVfn78_C02176(self, gptr<void>(s1));
    Game_CopyQuadFromObjectVfn_C02177(self, gptr<void>(s3));
    Game_CopySubObjectQuad_C02178(self, gptr<void>(s6));
    normalize(s1);
    normalize(s3);
    normalize(s6);
    const uint32_t axes[3] = {s1, s3, s6};
    for (uint32_t k = 0; k < 3u; ++k)
    {
        const uint32_t at = s2 + (field<uint32_t>(gptr<void>(s2), kIndex) << 4) + kAngles + 4u * k;
        const float angle = field<float>(gptr<void>(at), 0);
        Axl_AxisAngleToQuat(gptr<float>(s5), gptr<float>(axes[k]), angle);
        Axl_QuatToMatrix(gptr<float>(s4), gptr<float>(s5));
        multiplyRows(s0, s4);
    }
    multiplyRows(sp, s0);
    for (uint32_t i = 0; i < 4u; ++i)
        ::ga2::store128(out.addr + 0x10u * i, ::ga2::load128(sp + 0x10u * i));
}

GA2_END_DISC_NS
