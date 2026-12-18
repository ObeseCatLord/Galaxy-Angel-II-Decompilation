// Vector helper of the game proper (wave t75, mugen-1 / eigou-1 / eigou-2): a z-rotation row scaled in x and y. The original builds
// the unit matrix on its stack through VU0 macro mode (vf4..vf7, like CCamera_vfn_3), rotates it about Z (sceVu0RotMatrixZ) and
// copies the second row out. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <emmintrin.h>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00195590, eigou-1 0x0019ac40, eigou-2 0x001960f0; cluster C02250
// The second row of the matrix sceVu0RotMatrixZ(unit, unit, angle) gives, with x and y multiplied by scale (vmulx.xyz by the
// float's bits) and its word +8 replaced by z, stored at out (a quadword: the 16 byte copy and reload ignore the low address
// bits, the store of z does not).
void Game_RotatedAxisScaled_C02250(::ga2::gptr<float> out, float angle, float scale, float z)
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x60);
    const uint32_t F = frame.addr();
    const vu0::Vec vf0 = vu0::reg(0);
    vu0::Vec vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    const vu0::Vec vf5 = vu0::mr32<vu0::XYZW>(vu0::reg(5), vf4);
    const vu0::Vec vf6 = vu0::mr32<vu0::XYZW>(vu0::reg(6), vf5);
    const vu0::Vec vf7 = vu0::mr32<vu0::XYZW>(vu0::reg(7), vf6);
    vu0::sqc2(F + 0x30u, vf4);
    vu0::sqc2(F + 0x20u, vf5);
    vu0::sqc2(F + 0x10u, vf6);
    vu0::sqc2(F, vf7);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    sceVu0RotMatrixZ(gptr<float>(F), gptr<float>(F), angle);
    const __m128i row = ::ga2::load128(F + 0x10u); // lq $t9, 0x10($sp)
    ::ga2::store128(out.addr, row);                // sq $t9, 0($s0)
    // mfc1 $t9, scale: the low 64 bits are the sign-extended bits, the high 64 bits remain those of the row loaded into $t9
    const __m128i lo = _mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(vu0::bits(scale))));
    const vu0::Vec factor = vu0::qmtc2(_mm_unpacklo_epi64(lo, _mm_unpackhi_epi64(row, row)));
    vu0::Vec v = vu0::lqc2(out.addr);
    v = vu0::mul<vu0::XYZ>(v, v, vu0::bc<vu0::x>(factor));
    vu0::sqc2(out.addr, v);
    vu0::set(4, v);
    vu0::set(5, factor);
    field<float>(gptr<void>(out.addr), 8) = z;
}
#endif
GA2_END_DISC_NS
