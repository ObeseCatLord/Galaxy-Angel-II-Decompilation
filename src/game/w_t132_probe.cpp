// Wave t132, game: the per-frame update of a screen-space probe record (C02273): a record at self + 0x60 holds an offset from a
// tracked point, the smoothed value fields +0x18 / +0x24, fade timers +0x30 / +0x34 and the output +0x2c; an attached object
// (word self + 0x10) receives a fade value and a screen position through the small setters of its class. Names are descriptive
// (no symbols); the record is described by offsets only.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x001889f0, mugen-1 0x00196028, mugen-2 0x0018a490, eigou-1 0x0019b6d8, eigou-2 0x00196b88; cluster C02273
// descriptive name. dt arrives in f12, self in a0; the record is self + 0x60 (floats +0xc .. +0x14 an offset added to the point of the
// world table entry the game object's index selects; the game object is the word kData_GamePtr_2cca6c). The point (x, y, z, 1) goes
// through Common_TestSixPlanes against the six planes of the game object (limit 1.0); when it is outside, +0x18 and +0x28 are cleared
// and the attached object (word +0x10, when not 0) fades out: when its float +0x68 is positive its +0x70 flag is set to 1, the float
// drops by dt * 100 (not below 0) and its word is set to 0xffffff, otherwise the flag and the float are set to 0. When inside, the point
// is transformed by Game_FieldAddr4C0(the game object) (vmulax / vmadday / vmaddaz / vmaddw, so vf4 .. vf9 and ACC are left as the
// listing leaves them) and projected to the screen (x / w - 2048 + 320, y / w - 2048 + 240; both -1000 when w is 0), `distance` being the
// pixel distance from the screen centre (sqrt.s, 0 when w is 0). With an attached object and the point on screen the position is stored
// in the game object (+0x7e0 / +0x7e4 on zettai; the flag +0x7e8 selects between fading in by dt * 5 up to 1.0 and fading out by dt down
// to 0.5), passed to the object's setter and the object's word is cleared. +0x18 is then (+0x20 or +0x1c, by +0x28 >= 0.3) * (400 -
// distance) / 400, and +0x28 grows by dt while +0x20 < +0x24. Finally +0x24 eases to 0.8 * itself + 0.2 * +0x18, and the pair +0x34 (a
// timer, up by dt when the word +0x38 is not 0 up to +0x30, else down to 0) / +0x30 gives +0x2c = timer / +0x30 * 255 (255 or 0 when
// +0x30 is 0). Frame 0x70: s0 .. s3 at +0x20 .. +0x38, ra +0x40, f20 .. f24 at +0x48 .. +0x68; no result.
void Game_UpdateProbeRecord_C02273(float dt, ::ga2::gptr<void> self)
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPlanes = 0x460u, kPosX = 0x7E0u, kPosFlag = 0x7E8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x4F0u, kPlanes = 0x510u, kPosX = 0xE84u, kPosFlag = 0xE8Cu;
#else
    constexpr uint32_t kIndex = 0x450u, kPlanes = 0x470u, kPosX = 0xC98u, kPosFlag = 0xCA0u; // mugen-1, eigou-2
#endif
    ::ga2::GuestFrame frame(0x70u);
    const auto freg = [](unsigned n) { return vu::bits(::ga2::g_env.ctx->f[n]); };
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x28, w114::kS1);
    ::ga2::store<uint32_t>(frame.addr() + 0x68u, freg(24u));
    ::ga2::store<uint32_t>(frame.addr() + 0x58u, freg(22u));
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x40, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x60u, freg(23u));
    ::ga2::store<uint32_t>(frame.addr() + 0x50u, freg(21u));
    ::ga2::store<uint32_t>(frame.addr() + 0x48u, freg(20u));

    const gptr<void> rec(self.addr + 0x60u); // s1
    const auto rf = [&](uint32_t offset) -> float & { return field<float>(rec, offset); };
    const auto rw = [&](uint32_t offset) -> uint32_t & { return field<uint32_t>(rec, offset); };
    const uint32_t sp = frame.addr();

    uint32_t obj; // s2: the attached object
    uint32_t index;
    uint32_t table;
    const uint32_t sceneWord = kData_GamePtr_2cca6c;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    table = field<uint32_t>(gptr<void>(at<uint32_t>(kData_Ptr_2b6640_t106)), 0xCu);
    obj = field<uint32_t>(self, 0x10u);
    index = Game_GetWord448(gptr<void>(at<uint32_t>(sceneWord)));
#else
    index = field<uint32_t>(gptr<void>(at<uint32_t>(sceneWord)), kIndex);
    table = field<uint32_t>(gptr<void>(at<uint32_t>(kData_Ptr_2b6640_t106)), 0xCu);
    obj = field<uint32_t>(self, 0x10u);
#endif
    const uint32_t entry = at<uint32_t>(table + (index << 2));
    const float one = floatFromBits(0x3f800000u); // f24
    float f1 = rf(0xC) + field<float>(gptr<void>(entry), 0);
    float f2 = rf(0x10) + field<float>(gptr<void>(entry), 4);
    float f3 = rf(0x14) + field<float>(gptr<void>(entry), 8);
    ::ga2::store<float>(sp + 0u, f1);
    ::ga2::store<float>(sp + 4u, f2);
    ::ga2::store<float>(sp + 0xCu, one);
    ::ga2::store<float>(sp + 8u, f3);
    const int32_t inside = Common_TestSixPlanes(gptr<float>(at<uint32_t>(sceneWord) + kPlanes), gptr<float>(sp), one);

    float f5; // the record's float +0x28 as the listing has it in f5 at the join
    float f4;
    float f23 = 0.0f; // the distance from the screen centre
    if (inside == 0)
    {
        rw(0x18) = 0u;
        rw(0x28) = 0u;
        if (obj != 0u)
        {
            const float zero = floatFromBits(0u); // f20
            float f0 = Game_GetFloat68(gptr<void>(obj));
            if (zero < f0)
            {
                Game_SetFloat70FromInt(gptr<void>(obj), 1);
                f0 = Game_GetFloat68(gptr<void>(obj));
                float f12 = f0 - dt * floatFromBits(0x42C80000u); // 100.0
                if (f12 < zero)
                    f12 = zero;
                Game_SetFloat68(gptr<void>(obj), f12);
                Game_SetWord_C02295(gptr<void>(obj), 0x00FFFFFFu);
            }
            else
            {
                Game_SetFloat70FromInt(gptr<void>(obj), 0);
                Game_SetFloat68(gptr<void>(obj), zero);
            }
        }
        f3 = rf(0x24);
    }
    else
    {
        const gptr<void> matrix = Game_FieldAddr4C0(gptr<void>(at<uint32_t>(sceneWord)));
        vu::Vec vf4 = vu::lqc2(matrix.addr + 0x00u);
        vu::Vec vf5 = vu::lqc2(matrix.addr + 0x10u);
        vu::Vec vf6 = vu::lqc2(matrix.addr + 0x20u);
        vu::Vec vf7 = vu::lqc2(matrix.addr + 0x30u);
        const vu::Vec vf8 = vu::lqc2(sp + 0u);
        vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<vu::x>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
        const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
        vu::sqc2(sp + 0x10u, vf9);
        const float w = field<float>(gptr<void>(sp), 0x1Cu);
        const float minus1000 = floatFromBits(0xC47A0000u);
        f1 = minus1000;
        f3 = minus1000;
        if (!(w == floatFromBits(0u)))
        {
            float f0 = ::ga2::fdivS(field<float>(gptr<void>(sp), 0x10u), w);
            f1 = ::ga2::fdivS(field<float>(gptr<void>(sp), 0x14u), w);
            const float f2048 = floatFromBits(0x45000000u);
            const float f240 = floatFromBits(0x43700000u);
            const float f320 = floatFromBits(0x43A00000u);
            f0 = f0 - f2048;
            f0 = f0 + f320;
            f1 = f1 - f2048;
            f3 = f0 - f320;
            f1 = f1 + f240;
            f0 = f3 * f3;
            f1 = f1 - f240;
            f2 = f1 * f1;
            f0 = f0 + f2;
            f23 = sqrtf(fabsf(f0)); // sqrt.s (FPU_SQRT_S)
        }
        bool placed = false;
        if (obj != 0u && minus1000 < f3 && minus1000 < f1)
        {
            const float f21 = f3 + floatFromBits(0x43A00000u);
            const float f20 = f1 + floatFromBits(0x43700000u);
            const gptr<void> scene(at<uint32_t>(sceneWord));
            const uint32_t flag = field<uint32_t>(scene, kPosFlag);
            field<float>(scene, kPosX) = f21;
            field<float>(scene, kPosX + 4u) = f20;
            Game_SetFloat70FromInt(gptr<void>(obj), 1);
            ShortC1_C02292(f21, f20, gptr<void>(obj));
            if (flag == 0u)
            {
                const float f0 = Game_GetFloat68(gptr<void>(obj));
                float f12 = f0 + dt * floatFromBits(0x40A00000u); // 5.0
                if (one < f12)
                    f12 = one;
                Game_SetFloat68(gptr<void>(obj), f12);
            }
            else
            {
                const float f0 = Game_GetFloat68(gptr<void>(obj));
                const float half = floatFromBits(0x3F000000u);
                float f12 = f0 - dt;
                if (f12 < half)
                    f12 = half;
                Game_SetFloat68(gptr<void>(obj), f12);
            }
            Game_SetWord_C02295(gptr<void>(obj), 0u);
            placed = true;
        }
        (void)placed;
        f5 = rf(0x28);
        const float f0 = floatFromBits(0x3E999999u); // 0.29999998
        float f1v;
        if (f0 <= f5)
        {
            const float f400 = floatFromBits(0x43C80000u);
            f4 = rf(0x20);
            float r = f400 - f23;
            r = f4 * r;
            r = ::ga2::fdivS(r, f400);
            rf(0x18) = r;
        }
        else
        {
            f1v = rf(0x1C);
            const float f400 = floatFromBits(0x43C80000u);
            const float f2c = f400 - f23;
            f4 = rf(0x20);
            f1v = f1v * f2c;
            f1v = ::ga2::fdivS(f1v, f400);
            rf(0x18) = f1v;
        }
        f3 = rf(0x24);
        if (f4 < f3)
            rf(0x28) = f5 + dt;
    }

    // the join (188d48): the easing of +0x24 and the timer
    float f0 = f3 * floatFromBits(0x3F4CCCCCu); // 0.79999995
    float f1b = rf(0x18);
    f1b = f1b * floatFromBits(0x3E4CCCCCu);      // 0.19999999
    const uint32_t timerUp = rw(0x38);
    f0 = f0 + f1b;
    rf(0x24) = f0;
    const float f255 = floatFromBits(0x437F0000u);
    if (timerUp == 0u)
    {
        float t = rf(0x34);
        t = t - dt;
        rf(0x34) = t;
        const float zero = floatFromBits(0u);
        if (t < zero)
            rf(0x34) = zero;
        const float limit = rf(0x30);
        if (limit == zero)
        {
            rf(0x2C) = zero;
            return;
        }
        float r = rf(0x34);
        r = ::ga2::fdivS(r, limit);
        r = r * f255;
        rf(0x2C) = r;
    }
    else
    {
        float t = rf(0x34);
        const float limit = rf(0x30);
        t = t + dt;
        rf(0x34) = t;
        if (limit < t)
            rf(0x34) = limit;
        const float zero = floatFromBits(0u);
        if (limit == zero)
        {
            rf(0x2C) = f255;
            return;
        }
        float r = rf(0x34);
        r = ::ga2::fdivS(r, limit);
        r = r * f255;
        rf(0x2C) = r;
    }
}

GA2_END_DISC_NS
