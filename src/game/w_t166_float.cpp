// Wave t166, game: two float routines of the slg_sys_modelcol .. rescache gap (mugen-1, eigou-1, eigou-2 only).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    uint32_t word166f(uint32_t at) { return ::ga2::load<uint32_t>(at); }
    float float166f(uint32_t at) { return ::ga2::load<float>(at); }
    void storeFloat166f(uint32_t at, float value) { ::ga2::store<float>(at, value); }
}

// orig mugen-1 0x001ba780, eigou-1 0x001c01e8, eigou-2 0x001bb318; cluster C02722
// descriptive name: with no battle object stores -1 at out + 0x190 and returns 0. Else takes a size from the object's
// part at +0x684 (+0x764 on eigou-1): its +0x30 when the object's +0x16c is 10 (20 on eigou-1), else +0x24 of the block
// at +0x20 of what vtable slot +0xa8 returns. The angle is the signed angle (acos of z, negated for x < 0) of the
// direction at +0x1a0 of the object, normalised in VU0, or 0 when x and z are both below 0.0001. One of four table rows
// (random) then gives the fields +0x198, +0x19c (plus the angle), +0x1a0, +0x1a4 and the size fields +0x15c, +0x1a8;
// returns 1.
int32_t Game_SetupRandomBurst_C02722(gptr<void> out)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t battle = word166f(kData_Ptr_Battle_C02722_t166);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t self = out.addr;
    const uint32_t sp = frame.addr();
    if (battle == 0u)
    {
        ::ga2::store<uint32_t>(self + 0x190u, 0xffffffffu);
        return 0;
    }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14u, kPart = 0x764u;
#else
    constexpr uint32_t kState = 0xau, kPart = 0x684u;
#endif
    const uint32_t state = word166f(battle + 0x16cu);
    const uint32_t part = word166f(battle + kPart);
    float size;
    if (state == kState)
        size = float166f(part + 0x30u);
    else
    {
        const uint32_t slot = word166f(part) + 0xa8u;
        const int32_t adjust = static_cast<int16_t>(::ga2::load<uint16_t>(slot));
        const uint32_t method = word166f(slot + 4u);
        const uint32_t found = ::ga2::call<uint32_t(uint32_t)>(method, part + static_cast<uint32_t>(adjust));
        size = float166f(word166f(found + 0x20u) + 0x24u);
    }
    ::ga2::store<uint32_t>(self + 0x190u, 0u);
    // lq $t9, 0(battle + 0x1a0); sq $t9, 0($sp)
    const __m128i direction = ::ga2::load128(battle + 0x1a0u);
    ::ga2::setGpr128(25, direction);
    ::ga2::store128(sp, direction);

    const float limit = floatFromBits(0x38D1B717u);
    float angle = 0.0f;
    bool measure = true;
    if (float166f(sp) < limit)
        measure = !(float166f(sp + 8u) < limit);
    if (measure)
    {
        ::ga2::store<uint32_t>(sp + 4u, 0u);
        vu::Vec vf4 = vu::lqc2(sp);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        const vu::Vec unit = t35vu::normalise(vf4, vf5, vf6);
        vu::sqc2(sp, unit);
        (void)Libc_memset(gptr<void>(sp + 0x10u), 0, 0x10u);
        ::ga2::store<uint32_t>(sp + 0x18u, 0x3F800000u);
        vf4 = vu::lqc2(sp);
        vf5 = vu::lqc2(sp + 0x10u);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        const float cosine = vu::lane<vu::x>(vf4);
        const bool positive = 0.0f <= float166f(sp);
        const float acosine = Libc_acosf_C05483(cosine);
        angle = positive ? acosine : -acosine;
    }
    const uint32_t row = kData_Tab_Burst_C02722_t166 + ((Common_RandomNext31() & 3u) << 4);
    float height = size * floatFromBits(0x3FC00000u);
    storeFloat166f(self + 0x198u, float166f(row + 8u));
    height = height + floatFromBits(0x43AF0000u);
    const float yaw = angle + float166f(row);
    height = height * floatFromBits(0x3E800000u);
    float width = size * floatFromBits(0x3F4CCCCCu);
    width = width * floatFromBits(0x3E800000u);
    storeFloat166f(self + 0x19cu, yaw);
    storeFloat166f(self + 0x15cu, height);
    storeFloat166f(self + 0x1a0u, float166f(row + 0xcu));
    const float fourth = float166f(row + 4u);
    storeFloat166f(self + 0x1a8u, width);
    storeFloat166f(self + 0x1a4u, fourth);
    return 1;
}

// orig mugen-1 0x001c1fc0, eigou-1 0x001c95c0, eigou-2 0x001c2b58; cluster C02940
// descriptive name: advances the step counter +0x1a4 towards +0x1a0 and blends three values from the start (+0x180..0x188)
// to the end (+0x190..0x198) with t = (total - step) / total: (radius, yaw, pitch), the angles scaled by the two doubles.
// Stores radius * cos(yaw) * cos(pitch), radius * sin(yaw), radius * cos(yaw) * sin(pitch) at +0x170..0x178 (all the
// arithmetic of the sums in libgcc doubles); at the last step both counters become 0.
void Game_StepPolarOffset_C02940(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kS4);
    w114::save(frame, 0x38, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t a = self.addr;
    const uint64_t scale = ::ga2::load<uint64_t>(kData_Dbl_AngleScale_C02940_t166);
    const uint32_t step = word166f(a + 0x1a4u) + 1u;
    const uint32_t total = word166f(a + 0x1a0u);
    const float startRadius = float166f(a + 0x180u);
    const float totalF = static_cast<float>(static_cast<int32_t>(total));
    const float leftF = static_cast<float>(static_cast<int32_t>(total - step));
    ::ga2::store<uint32_t>(a + 0x1a4u, step);
    const uint64_t divisor = ::ga2::load<uint64_t>(kData_Dbl_AngleDivisor_C02940_t166);
    const float t = ::ga2::fdivS(leftF, totalF);

    const uint64_t first = Libgcc_extendsfdf2(t * startRadius);
    const uint64_t rest = Libgcc_subdf3(0x3FF0000000000000ull, Libgcc_extendsfdf2(t));
    const auto blend = [rest](uint64_t weighted, float end) {
        const uint64_t tail = Libgcc_muldf3(rest, Libgcc_extendsfdf2(end));
        return Libgcc_truncdfsf2(Libgcc_adddf3(weighted, tail));
    };
    const float radius = blend(first, float166f(a + 0x190u));
    const float startYaw = float166f(a + 0x184u);
    storeFloat166f(sp, radius);
    const float yawDegrees = blend(Libgcc_extendsfdf2(t * startYaw), float166f(a + 0x194u));
    const float startPitch = float166f(a + 0x188u);
    const float pitchDegrees = blend(Libgcc_extendsfdf2(t * startPitch), float166f(a + 0x198u));

    const auto convert = [scale, divisor](float value) {
        return Libgcc_truncdfsf2(Libgcc_divdf3(Libgcc_muldf3(Libgcc_extendsfdf2(value), scale), divisor));
    };
    const float yaw = convert(yawDegrees);
    storeFloat166f(sp + 4u, yaw);
    storeFloat166f(sp + 8u, convert(pitchDegrees));

    // the first product keeps the values the listing still holds in f23 and f20; later ones reload them from the frame
    uint64_t wide = Libgcc_extendsfdf2(radius);
    wide = Libgcc_muldf3(wide, Libc_cos(Libgcc_extendsfdf2(yaw)));
    wide = Libgcc_muldf3(wide, Libc_cos(Libgcc_extendsfdf2(float166f(sp + 8u))));
    storeFloat166f(a + 0x170u, Libgcc_truncdfsf2(wide));

    wide = Libgcc_extendsfdf2(float166f(sp));
    wide = Libgcc_muldf3(wide, Libc_sin(Libgcc_extendsfdf2(float166f(sp + 4u))));
    storeFloat166f(a + 0x174u, Libgcc_truncdfsf2(wide));

    wide = Libgcc_extendsfdf2(float166f(sp));
    wide = Libgcc_muldf3(wide, Libc_cos(Libgcc_extendsfdf2(float166f(sp + 4u))));
    wide = Libgcc_muldf3(wide, Libc_sin(Libgcc_extendsfdf2(float166f(sp + 8u))));
    const float z = Libgcc_truncdfsf2(wide);
    const int32_t stepNow = static_cast<int32_t>(word166f(a + 0x1a4u));
    const int32_t totalNow = static_cast<int32_t>(word166f(a + 0x1a0u));
    storeFloat166f(a + 0x178u, z);
    if (!(stepNow < totalNow))
    {
        ::ga2::store<uint32_t>(a + 0x1a0u, 0u);
        ::ga2::store<uint32_t>(a + 0x1a4u, 0u);
    }
}
#endif
GA2_END_DISC_NS
