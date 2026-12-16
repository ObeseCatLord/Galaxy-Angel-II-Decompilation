// Wave t35, game: approach test of a unit towards its link target in the state machine (cluster C02083).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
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
}

// orig zettai 0x0017b2d0, mugen-1 0x00185fe0, mugen-2 0x0017cd70, eigou-1 0x00189f00, eigou-2 0x00186b00; cluster C02083
// descriptive name: when the record at +0x9b8 (+0xaa8 mugen-1/eigou-2, +0xba8 eigou-1) has the word 4 at +4, the link target
// (+0x2fc; +0x340; +0x360) must still be usable (the words +0x364 / +0x3bc / +0x3ec and +0x1d0 / +0x204 / +0x208 as in
// C02644; on eigou-1 also the word +0x184), pass Game_CheckRange168Transition (zettai, mugen-2) or Game_IsSlotFlagA for its
// word +0x168 and the word +0x1dc (+0x210, +0x21c) of the object must not be below the word +0x18 of the record's +8 block;
// otherwise the words +0x9b4 / +0x9b0 become 0 / 5 (+0xaa4 / +0xaa0, +0xba4 / +0xba0). Then the distance (VU0 vsqrt) to the target
// less a radius (the float of Game_GetFloatByRange168 / Game_GetFloatByState16C of the target times the float at +0x7f0, +0x860,
// +0x968) must lie between kData_Float_2cd16c and kData_Float_2cd168; the unit vectors from the other object (+0x9c4;
// +0xab4; +0xbb4, its position at +0xa0 and its direction at +0x90) to the target and of that direction have a dot product that
// is clamped to [-1, 1] and must reach cos(angle * 0.01745329) for the angle float at +0 of the record's +8 block; finally,
// when Game_FindCrossingMapSegmentOfWord510 finds nothing between the target and the other object (their x and z in thousandths)
// the state words are set (+0x338 = 1, +0x5ec = 0x37, +0x9b0 = 2, +0x9b4 = 0, +0x1e8 = 0; per disc offsets in the source).
// vf4 .. vf6, Q and $t9 are left as the original leaves them.
void Game_UpdateApproachState_C02083(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOffRecord = 0x9b8u, kOffLink = 0x2fcu, kOffA = 0x364u, kOffB = 0x1d0u, kOffW1DC = 0x1dcu, kOffPos = 0x180u,
                       kOffRadius = 0x7f0u, kOffOther = 0x9c4u, kOffS338 = 0x338u, kOffS5EC = 0x5ecu, kOffState = 0x9b0u,
                       kOffSub = 0x9b4u, kOffS1E8 = 0x1e8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffRecord = 0xba8u, kOffLink = 0x360u, kOffA = 0x3ecu, kOffB = 0x208u, kOffW1DC = 0x21cu, kOffPos = 0x190u,
                       kOffRadius = 0x968u, kOffOther = 0xbb4u, kOffS338 = 0x398u, kOffS5EC = 0x720u, kOffState = 0xba0u,
                       kOffSub = 0xba4u, kOffS1E8 = 0x228u;
#else
    constexpr uint32_t kOffRecord = 0xaa8u, kOffLink = 0x340u, kOffA = 0x3bcu, kOffB = 0x204u, kOffW1DC = 0x210u, kOffPos = 0x190u,
                       kOffRadius = 0x860u, kOffOther = 0xab4u, kOffS338 = 0x378u, kOffS5EC = 0x648u, kOffState = 0xaa0u,
                       kOffSub = 0xaa4u, kOffS1E8 = 0x21cu;
#endif
    const gptr<void> record(field<uint32_t>(self, kOffRecord));
    if (field<uint32_t>(record, 4) != 4u)
        return;
    const gptr<void> block(record.addr + 8u);
    const gptr<void> link(field<uint32_t>(self, kOffLink));
    bool failed = false;
    if (link.addr == 0u)
        failed = true;
#if GA2_DISC_IS(EIGOU_1)
    else if (field<uint32_t>(link, 0x184) == 0u)
        failed = true;
#endif
    else if (field<uint32_t>(link, kOffA) == 0u)
        failed = true;
    else if (!(field<int32_t>(link, kOffB) > 0))
        failed = true;
    else
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const int32_t ok = Game_CheckRange168Transition(self, field<int32_t>(link, 0x168));
#else
        const int32_t ok = Game_IsSlotFlagA(self, field<int32_t>(link, 0x168));
#endif
        if (ok == 0)
            failed = true;
        else if (field<int32_t>(self, kOffW1DC) < field<int32_t>(block, 0x18))
            failed = true;
    }
    if (failed)
    {
        field<uint32_t>(self, kOffSub) = 0u;
        field<uint32_t>(self, kOffState) = 5u;
        return;
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const float radius = Game_GetFloatByRange168(gptr<void>(field<uint32_t>(self, kOffLink)));
#else
    const float radius = Game_GetFloatByState16C(gptr<void>(field<uint32_t>(self, kOffLink)));
#endif
    const gptr<void> target(field<uint32_t>(self, kOffLink));
    vu::Vec vf4 = vu::lqc2(self.addr + kOffPos);
    vu::Vec vf5 = vu::lqc2(target.addr + kOffPos);
    vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
    vf5 = t35vu::squaredLength(vf5, vf5);
    const float distance = vu::sqrt(vu::lane<vu::x>(vf5));
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::setQ(distance);
    float f3 = distance;
    const float scale = field<float>(target, kOffRadius);
    const float lower = at<float>(kData_Float_2cd16c);
    f3 = f3 - radius * scale;
    if (!(lower < f3))
        return;
    if (!(f3 < at<float>(kData_Float_2cd168)))
        return;
    const gptr<void> other(field<uint32_t>(self, kOffOther));
    const float angle = field<float>(block, 0);
    // the unit vector from the other object's position to the target
    vf4 = vu::lqc2(target.addr + kOffPos);
    vf5 = vu::lqc2(other.addr + 0xa0u);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::Vec vf6 = vu::reg(6);
    vf5 = t35vu::squaredLength(vf5, vf4);
    const vu::Vec d1 = t35vu::normalise(vf4, vf5, vf6);
    // the other object's direction (a 16 byte copy), normalised as well
    const __m128i copy = ::ga2::load128(other.addr + 0x90u);
    ::ga2::setGpr128(25, copy);
    vf4 = vu::qmtc2(copy);
    vf5 = t35vu::squaredLength(vf5, vf4);
    const vu::Vec d2 = t35vu::normalise(vf4, vf5, vf6);
    vf4 = d1;
    vf5 = d2;
    vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
    ::ga2::setGpr128(25, vu::qmfc2(vf4));
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    float f20 = vu::lane<vu::x>(vf4);
    const float minusOne = floatFromBits(0xBF800000u);
    if (f20 < minusOne)
        f20 = minusOne;
    const float one = floatFromBits(0x3F800000u);
    if (one < f20)
        f20 = one;
    const float f0 = Libc_cosf(angle * floatFromBits(0x3C8EFA34u));
    if (!(f0 <= f20))
        return;
    const gptr<void> target2(field<uint32_t>(self, kOffLink));
    const float thousandth = floatFromBits(0x3A83126Eu);
    const float f13 = field<float>(target2, kOffPos + 8u) * thousandth;
    const float f15 = field<float>(other, 0xa8u) * thousandth;
    const float f12 = field<float>(target2, kOffPos) * thousandth;
    const float f14 = field<float>(other, 0xa0u) * thousandth;
    if (Game_FindCrossingMapSegmentOfWord510(f12, f13, f14, f15, gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), gptr<float>(0u)) != 0)
        return;
    field<uint32_t>(self, kOffS338) = 1u;
    field<uint32_t>(self, kOffS5EC) = 0x37u;
    field<uint32_t>(self, kOffState) = 2u;
    field<uint32_t>(self, kOffSub) = 0u;
    field<uint32_t>(self, kOffS1E8) = 0u;
}
GA2_END_DISC_NS
