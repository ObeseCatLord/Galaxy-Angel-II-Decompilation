// Wave t35, game: camera set-up that frames two unit positions (cluster C02725).
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t35.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // mfc1 $t9, $fN: the low 64 bits of $t9 become the sign-extended word, the upper half stays
    void setT9Low(uint32_t bits)
    {
        const __m128i t9 = ::ga2::gpr128(25);
        ::ga2::setGpr128(25, _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(static_cast<int32_t>(bits))),
                                              _mm_unpackhi_epi64(t9, t9)));
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bac70, eigou-1 0x001c06d8, eigou-2 0x001bb808; cluster C02725
// descriptive name: when the object kData_Word_2e9ad8 names has Game_GetWord2F4 2 or 3 and a link (+0x340; +0x360 eigou-1),
// the camera object self frames both positions (vectors at +0x190): +0x1c0 gets their midpoint, the eye (+0) the midpoint
// plus the perpendicular of the connecting line (the x and z of the difference rotated, y zero) scaled to the larger of the
// horizontal and the vertical reach by the field of view (Common_GetFloatA0 of the camera object kData_ObjPtr_2b6640's chain,
// halved, Libc_tanf / Libc_atanf) times 1.2; the up vector (+0x1b0) becomes (0, 1, 0, 1). Otherwise only the word +0x190
// becomes -1. vf4 .. vf6, Q and $t9 are left as the original leaves them.
void Game_FrameTwoUnits_C02725(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffLink = 0x360u;
#else
    constexpr uint32_t kOffLink = 0x340u;
#endif
    const gptr<void> unit(at<uint32_t>(kData_Word_2e9ad8));
    const uint32_t kind = Game_GetWord2F4(unit);
    if (unit.addr == 0u || (kind != 2u && kind != 3u) || field<uint32_t>(unit, kOffLink) == 0u)
    {
        field<uint32_t>(self, 0x190) = 0xffffffffu;
        return;
    }
    const uint32_t link = field<uint32_t>(unit, kOffLink);
    const __m128i regA = ::ga2::load128(unit.addr + 0x190u); // lq $t9; sq: $t9 holds the two copied vectors in turn
    ::ga2::setGpr128(25, regA);
    const __m128i regB = ::ga2::load128(link + 0x190u);
    ::ga2::setGpr128(25, regB);
    const vu::Vec vecA = _mm_castsi128_ps(regA);
    const vu::Vec vecB = _mm_castsi128_ps(regB);

    const float half = floatFromBits(0x3F000000u);
    const uint32_t camera = at<uint32_t>(kData_ObjPtr_2b6640);
    const uint32_t inner = field<uint32_t>(gptr<void>(camera), 0xc);
    const float fieldOfView = Common_GetFloatA0(gptr<void>(field<uint32_t>(gptr<void>(inner), 0xc)));
    const float f23 = fieldOfView * half;
    float f0 = Libc_tanf(f23);
    f0 = Libc_atanf(f0 * floatFromBits(0x3FAAAAAAu));
    f0 = f0 + f0;

    // midpoint of the two positions, stored at +0x1c0
    vu::Vec vf4 = vu::add<vu::XYZW>(vecA, vecA, vecB);
    vu::Vec vf5 = vu::qmtc2AfterMfc1(half, 25);
    setT9Low(vu::bits(half));
    vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<0>(vf5));
    const vu::Vec midpoint = vf4;
    vu::sqc2(self.addr + 0x1c0u, midpoint);

    // the perpendicular of the connecting line in the x z plane
    vf4 = vu::sub<vu::XYZW>(vecB, vecB, vecA);
    vf5 = vecA;
    float diff[4];
    _mm_storeu_ps(diff, vf4);
    const float perpendicular[4] = {-diff[2], 0.0f, diff[0], 0.0f};
    vu::Vec perp = _mm_loadu_ps(perpendicular);
    vf4 = perp;
    vf4 = t35vu::squaredLength(vf4, vf4);
    const float length = vu::sqrt(vu::lane<vu::x>(vf4));
    vu::setQ(length);
    setT9Low(vu::bits(length));
    float f21 = length;
    const float f12 = f0 * half;
    f21 = f21 * half;
    const float f0b = Libc_tanf(f12);
    float f20 = vu::lane<vu::y>(vecB) - vu::lane<vu::y>(vecA); // the copies' y lanes (sp + 0x24 and sp + 0x14)
    f21 = ::ga2::fdivS(f21, f0b);
    f20 = _mm_cvtss_f32(_mm_castsi128_ps(_mm_and_si128(_mm_castps_si128(_mm_set_ss(f20)), _mm_set1_epi32(0x7fffffff))));
    f20 = f20 * half;
    const float f0c = Libc_tanf(f23);
    f20 = ::ga2::fdivS(f20, f0c);
    if (!(f20 < f21))
        f21 = f20;
    f21 = f21 * floatFromBits(0x3F999999u);

    // normalise the perpendicular and scale it by f21
    vf4 = perp;
    vf5 = t35vu::squaredLength(vf5, vf4);
    vu::Vec vf6 = vu::reg(6);
    const vu::Vec unit4 = t35vu::normalise(vf4, vf5, vf6);
    setT9Low(vu::bits(f21));
    vf4 = unit4;
    vf5 = vu::qmtc2AfterMfc1(f21, 25);
    vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<0>(vf5));
    const vu::Vec scaled = vf4;
    vf4 = vu::lqc2(self.addr + 0x1c0u);
    vf5 = scaled;
    vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(self.addr, vf4);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::sqc2(self.addr + 0x1b0u, vu::reg(0));
    field<float>(self, 0x1b4) = floatFromBits(0x3F800000u);
}
#endif
GA2_END_DISC_NS
