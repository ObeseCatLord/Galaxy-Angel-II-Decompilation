// Per-frame update functions of the unit objects of the game proper (wave t4): the CUnitCrest and CUnitEnemy virtual slots,
// two float steppers with per-disc layouts, a state-driven float set-up and a plane test of a unit position. Members are named
// by offset only; the offsets that differ between the discs are taken from the instruction listing of each disc.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

// orig zettai 0x001740c8, mugen-1 0x0017ec28, mugen-2 0x00175b68, eigou-1 0x00182aa8, eigou-2 0x0017f748; cluster C01967
// CUnitCrest vtable slot 7 (RTTI, db/vtables.tsv). When the float at +0x1a8 is not 0: the VU0 distance (vsqrt) between the
// vectors at +0x320 and +0x180 is added to the float at +0x330 when it is below 50.0; when that float reaches 1000.0, the word
// at +0x1dc (if above 0) is reduced by the word at +0x334 and the float is reduced by 1000.0. vf4, vf5 and Q are left as the
// original leaves them; v0 is not meaningful.
void CUnitCrest_vfn_7(gptr<void> self)
{
    // zettai and mugen-2 / mugen-1 and eigou-2 / eigou-1 (per-disc dossier lines)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kF1A8 = 0x1A8, kV320 = 0x320, kV180 = 0x180, kF330 = 0x330, kW1DC = 0x1DC, kW334 = 0x334;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kF1A8 = 0x1B8, kV320 = 0x380, kV180 = 0x190, kF330 = 0x390, kW1DC = 0x21C, kW334 = 0x394;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kF1A8 = 0x1B8, kV320 = 0x360, kV180 = 0x190, kF330 = 0x370, kW1DC = 0x210, kW334 = 0x374;
#endif
    const float zero = floatFromBits(0u);
    if (field<float>(self, kF1A8) == zero)
        return;
    ::ga2::vu0::Vec vf4 = ::ga2::vu0::lqc2(self.addr + kV320);
    ::ga2::vu0::Vec vf5 = ::ga2::vu0::lqc2(self.addr + kV180);
    vf5 = ::ga2::vu0::sub<::ga2::vu0::XYZ>(vf5, vf4, vf5);
    vf5 = ::ga2::vu0::mul<::ga2::vu0::XYZ>(vf5, vf5, vf5);
    vf5 = ::ga2::vu0::add<::ga2::vu0::X>(vf5, vf5, ::ga2::vu0::bc<1>(vf5));
    vf5 = ::ga2::vu0::add<::ga2::vu0::X>(vf5, vf5, ::ga2::vu0::bc<2>(vf5));
    const float q = ::ga2::vu0::sqrt(::ga2::vu0::lane<0>(vf5));
    ::ga2::vu0::set(4, vf4);
    ::ga2::vu0::set(5, vf5);
    ::ga2::vu0::setQ(q);
    const float f1 = q;
    const float f2 = floatFromBits(0x447A0000u); // 1000.0
    float f0 = field<float>(self, kF330);
    if (f1 < floatFromBits(0x42480000u)) // 50.0
    {
        f0 = f0 + f1;
        field<float>(self, kF330) = f0;
    }
    f0 = field<float>(self, kF330);
    if (!(f2 <= f0))
        return;
    const int32_t v1 = field<int32_t>(self, kW1DC);
    f0 = f0 - f2;
    if (v1 > 0)
    {
        const int32_t v0 = field<int32_t>(self, kW334);
        field<int32_t>(self, kW1DC) = v1 - v0;
    }
    field<float>(self, kF330) = f0;
}

// orig mugen-1 0x001883b8, eigou-1 0x0018d2d0, eigou-2 0x00188ed8; cluster C02133
// CUnitEnemy vtable slot 7 (RTTI, db/vtables.tsv; the cluster exists on mugen-1, eigou-1 and eigou-2 only): stores
// Game_GetWord90ViaLink14 of the object at +0x6b0 (+0x790 on eigou-1) at +0x200 and Game_GetWord8CViaLink14 of it at +0x204
// (+0x208 on eigou-1).
void CUnitEnemy_vfn_7(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSub = 0x790, kSecond = 0x208;
#else
    constexpr uint32_t kSub = 0x6B0, kSecond = 0x204;
#endif
    const gptr<void> sub(self.addr + kSub);
    field<uint32_t>(self, 0x200) = Game_GetWord90ViaLink14(sub);
    field<uint32_t>(self, kSecond) = Game_GetWord8CViaLink14(sub);
}

// orig mugen-1 0x0018a340, eigou-1 0x0018f938, eigou-2 0x0018ae60; cluster C02149
// (exists on mugen-1, eigou-1 and eigou-2 only.) Steps the float at +0x1b8 by (float at +0x248) * dt, then limits it. The float
// is set to 0 and the function returns when the word at +0x210 or +0x204 is 0. When the word at +0x168 equals the word at +0x554
// of the game object (kData_GamePtr_2cca6c) and the word at +0xc74 and the game object's word +0x450 are set and the latter is not
// 3, the float is cleared and so is the float at +0x1b8 of the object the word at +0x340 names. Otherwise, when the float is
// above the one at +0x258 or the float at +0x248 is not negative, nothing changes; if not, it becomes 0 or the float at +0x258
// by the words at +0x384, +0x334 and +0x648. It ends as the smaller of itself and the float at +0x250. (Offsets on eigou-1:
// 0x21c, 0x208, 0x254, 0x5fc, 0xd74, 0x4f0, 0x360, 0x264, 0x25c, 0x3a4, 0x354, 0x720.)
void Game_StepFloat1B8(float dt, gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kW210 = 0x21C, kW204 = 0x208, kF248 = 0x254, kG554 = 0x5FC, kWC74 = 0xD74, kG450 = 0x4F0, kW340 = 0x360,
                       kF258 = 0x264, kF250 = 0x25C, kW384 = 0x3A4, kW334 = 0x354, kW648 = 0x720;
#else
    constexpr uint32_t kW210 = 0x210, kW204 = 0x204, kF248 = 0x248, kG554 = 0x554, kWC74 = 0xC74, kG450 = 0x450, kW340 = 0x340,
                       kF258 = 0x258, kF250 = 0x250, kW384 = 0x384, kW334 = 0x334, kW648 = 0x648;
#endif
    if (field<uint32_t>(self, kW210) == 0u)
    {
        field<uint32_t>(self, 0x1B8) = 0u;
        return;
    }
    if (field<uint32_t>(self, kW204) == 0u)
    {
        field<uint32_t>(self, 0x1B8) = 0u;
        return;
    }
    const float f4 = field<float>(self, kF248);
    float f0 = field<float>(self, 0x1B8);
    const float f1s = f4 * dt;
    const uint32_t v1 = field<uint32_t>(self, 0x168);
    f0 = f0 + f1s;
    field<float>(self, 0x1B8) = f0;
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    uint32_t a2 = 0u;
    if (v1 == field<uint32_t>(game, kG554))
    {
        if (field<uint32_t>(self, kWC74) != 0u)
        {
            const uint32_t v0 = field<uint32_t>(game, kG450);
            if (v0 != 0u)
                a2 = (v0 ^ 3u) != 0u ? 1u : 0u;
        }
    }
    float f1;
    if (a2 != 0u)
    {
        const uint32_t v0 = field<uint32_t>(self, kW340);
        field<uint32_t>(self, 0x1B8) = 0u;
        field<uint32_t>(gptr<void>(v0), 0x1B8) = 0u;
        f1 = field<float>(self, 0x1B8);
    }
    else
    {
        f1 = field<float>(self, 0x1B8);
        const float f2 = field<float>(self, kF258);
        if (f1 <= f2)
        {
            const float f3 = floatFromBits(0u);
            if (f4 < f3)
            {
                const uint32_t w334 = field<uint32_t>(self, kW334);
                if (field<uint32_t>(self, kW384) != 0u)
                {
                    if (w334 != 0u)
                        f0 = f2;
                    else if (field<uint32_t>(self, kW648) == 3u)
                        f0 = f3;
                    else
                        f0 = f2;
                }
                else
                {
                    f0 = (w334 != 0u) ? f2 : f3;
                }
                field<float>(self, 0x1B8) = f0;
                f1 = f0;
            }
        }
    }
    f0 = field<float>(self, kF250);
    if (!(f0 < f1))
        f0 = f1;
    field<float>(self, 0x1B8) = f0;
}

// orig zettai 0x0017f910, mugen-2 0x001813b0; cluster C06893
// (exists on zettai and mugen-2 only.) As Game_StepFloat1B8 on the float at +0x1a8 (step float +0x20c, limits +0x21c and +0x214,
// partner object word +0x2fc, words +0x1dc and +0x1d0 as the two zero tests, word +0xaac, game object words +0x544; flags words
// +0x2f4 and +0x5ec, +0x168 == 4 as selector), with Game_GetWord448(game object) in place of the word +0x450. Differences: the
// upper limit is applied only when it is reached (the float is then set to it).
void Game_StepFloat1A8(float dt, gptr<void> self)
{
    if (field<uint32_t>(self, 0x1DC) == 0u)
    {
        field<uint32_t>(self, 0x1A8) = 0u;
        return;
    }
    if (field<uint32_t>(self, 0x1D0) == 0u)
    {
        field<uint32_t>(self, 0x1A8) = 0u;
        return;
    }
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    const float f1s = field<float>(self, 0x20C) * dt;
    float f0 = field<float>(self, 0x1A8);
    const uint32_t v1 = field<uint32_t>(self, 0x168);
    const uint32_t gword = field<uint32_t>(game, 0x544);
    f0 = f0 + f1s;
    field<float>(self, 0x1A8) = f0;
    uint32_t s1 = 0u;
    if (v1 == gword)
    {
        if (field<uint32_t>(self, 0xAAC) != 0u)
        {
            if (Game_GetWord448(game) != 0u)
            {
                const uint32_t v0 = Game_GetWord448(game);
                s1 = (v0 ^ 3u) != 0u ? 1u : 0u;
            }
        }
    }
    float f1;
    if (s1 != 0u)
    {
        const uint32_t v0 = field<uint32_t>(self, 0x2FC);
        field<uint32_t>(self, 0x1A8) = 0u;
        field<uint32_t>(gptr<void>(v0), 0x1A8) = 0u;
        f1 = field<float>(self, 0x1A8);
    }
    else
    {
        f1 = field<float>(self, 0x1A8);
        const float f2 = field<float>(self, 0x21C);
        if (f1 <= f2)
        {
            f0 = field<float>(self, 0x20C);
            const float f3 = floatFromBits(0u);
            if (f0 < f3)
            {
                const uint32_t sel = field<uint32_t>(self, 0x168);
                const uint32_t w2f4 = field<uint32_t>(self, 0x2F4);
                if (sel == 4u)
                {
                    if (w2f4 != 0u)
                        f0 = f2;
                    else if (field<uint32_t>(self, 0x5EC) == 3u)
                        f0 = f3;
                    else
                        f0 = f2;
                }
                else
                {
                    f0 = (w2f4 != 0u) ? f2 : f3;
                }
                field<float>(self, 0x1A8) = f0;
                f1 = f0;
            }
        }
    }
    f0 = field<float>(self, 0x214);
    if (f0 <= f1)
        field<float>(self, 0x1A8) = f0;
}

// orig mugen-1 0x0018c910, eigou-1 0x00191fc0, eigou-2 0x0018d430; cluster C02168
// (exists on mugen-1, eigou-1 and eigou-2 only; offsets as listed for mugen-1 and eigou-2, eigou-1 per the constants below.) Sets the floats at +0x244, +0x250 and +0x258 from the word at +0x16c (1 is the
// state that uses the table below): not 1 -> +0x244 = float +0x240, +0x250 = float +0x24c, +0x258 = float +0x254, word +0x380 = 0.
// With the word at +0xa50: 0 -> (+0x250, +0x258) = (+0x24c, +0x254); 1 and 3 -> (+0x264, +0x268); 2 -> when the word +0x384 and
// the word +0x378 are both set: (+0x264, +0x268) and the float +0x244 times 10.0, otherwise when the word +0x170 is 7 and the word
// +0x37c is 0 nothing, else (+0x264, +0x268); anything else nothing.
void Game_UpdateFloats244From16C(gptr<void> self)
{
    // eigou-1 moved the members (per-disc dossier lines): +0xc for the floats and +0x20 for the flag words
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kD1 = 0xC, kD2 = 0x20, kD3 = 0x100;
#else
    constexpr uint32_t kD1 = 0, kD2 = 0, kD3 = 0;
#endif
    const uint32_t a1 = field<uint32_t>(self, 0x16C);
    if (a1 != 1u)
    {
        const uint32_t f0 = field<uint32_t>(self, 0x240 + kD1);
        const uint32_t f1 = field<uint32_t>(self, 0x24C + kD1);
        const uint32_t f2 = field<uint32_t>(self, 0x254 + kD1);
        field<uint32_t>(self, 0x244 + kD1) = f0;
        field<uint32_t>(self, 0x250 + kD1) = f1;
        field<uint32_t>(self, 0x258 + kD1) = f2;
        field<uint32_t>(self, 0x380 + kD2) = 0u;
        return;
    }
    const int32_t v1 = field<int32_t>(self, 0xA50 + kD3);
    uint32_t f0, f1;
    if (v1 == static_cast<int32_t>(a1))
    {
        f0 = field<uint32_t>(self, 0x264 + kD1);
        f1 = field<uint32_t>(self, 0x268 + kD1);
    }
    else if (v1 < 2)
    {
        if (v1 != 0)
            return;
        f0 = field<uint32_t>(self, 0x24C + kD1);
        f1 = field<uint32_t>(self, 0x254 + kD1);
    }
    else if (v1 == 2)
    {
        if (field<uint32_t>(self, 0x384 + kD2) != 0u && field<uint32_t>(self, 0x378 + kD2) != 0u)
        {
            const float g0 = field<float>(self, 0x244 + kD1);
            const uint32_t g3 = field<uint32_t>(self, 0x264 + kD1);
            const uint32_t g2 = field<uint32_t>(self, 0x268 + kD1);
            field<uint32_t>(self, 0x250 + kD1) = g3;
            field<uint32_t>(self, 0x258 + kD1) = g2;
            field<float>(self, 0x244 + kD1) = g0 * floatFromBits(0x41200000u); // 10.0
            return;
        }
        if (field<uint32_t>(self, 0x170) == 7u)
        {
            if (field<uint32_t>(self, 0x37C + kD2) == 0u)
                return;
        }
        f0 = field<uint32_t>(self, 0x264 + kD1);
        f1 = field<uint32_t>(self, 0x268 + kD1);
    }
    else if (v1 == 3)
    {
        f0 = field<uint32_t>(self, 0x264 + kD1);
        f1 = field<uint32_t>(self, 0x268 + kD1);
    }
    else
    {
        return;
    }
    field<uint32_t>(self, 0x250 + kD1) = f0;
    field<uint32_t>(self, 0x258 + kD1) = f1;
}

// orig mugen-1 0x00192630, eigou-1 0x00197cb8, eigou-2 0x00193190; cluster C02213
// (exists on mugen-1, eigou-1 and eigou-2 only.) Tests the unit's position against the six planes at the game object
// (kData_GamePtr_2cca6c) + 0x470 (+0x510 on eigou-1) with Common_TestSixPlanes. The limit is the float at +0x6e0 (+0x7c0 on
// eigou-1) when the word at +0x16c is 10 (0x14 on eigou-1), else the float at +0x24 of the object the word at +0x20 of
// Common_CurrentRecordWord4(word +0x68c (+0x76c)) names. The point is Game_ComputeWorldPoint of the object at +0x6b0 (+0x790)
// in that state, else the sum of the vector at +0x190 and the vector at +0x18 of that object, w = 1.0. Returns the plane test's
// result (v0 is the callee's when the original returns; the original is void in the decompiler).
int32_t Game_TestUnitPointAgainstPlanes(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14, kFloatA = 0x7C0, kRecord = 0x76C, kSub = 0x790, kPlanes = 0x510;
#else
    constexpr uint32_t kState = 0xA, kFloatA = 0x6E0, kRecord = 0x68C, kSub = 0x6B0, kPlanes = 0x470;
#endif
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the point is at sp + 0
    const gptr<float> p = frame.ptr<float>(0);
    float f20;
    if (field<uint32_t>(self, 0x16C) == kState)
    {
        f20 = field<float>(self, kFloatA);
    }
    else
    {
        const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, kRecord)));
        const uint32_t o = field<uint32_t>(gptr<void>(rec), 0x20);
        f20 = field<float>(gptr<void>(o), 0x24);
    }
    if (field<uint32_t>(self, 0x16C) == kState)
    {
        Game_ComputeWorldPoint(gptr<void>(self.addr + kSub), gptr<void>(p.addr));
    }
    else
    {
        const uint32_t rec = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, kRecord)));
        const gptr<void> o(field<uint32_t>(gptr<void>(rec), 0x20));
        const float x = field<float>(self, 0x190) + field<float>(o, 0x18);
        const float y = field<float>(self, 0x194) + field<float>(o, 0x1C);
        const float one = floatFromBits(0x3F800000u);
        p[0] = x;
        p[1] = y;
        p[3] = one;
        const float z = field<float>(self, 0x198) + field<float>(o, 0x20);
        p[2] = z;
    }
    return Common_TestSixPlanes(gptr<float>(at<uint32_t>(kData_GamePtr_2cca6c) + kPlanes), p, f20);
}
GA2_END_DISC_NS
