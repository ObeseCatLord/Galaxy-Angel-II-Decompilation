// t205: range cell panel, three-part effect model update and the camera mode dispatcher.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t205.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void saveFloatE205(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00182cc0, mugen-2 0x00184760; cluster C06908
// Adds four points of the fixed table to the holder's display list (kind 5, key 0x17B6), white or, for one unit kind
// (or while the holder's word +0x54C is not zero, for two other kinds), tinted, and appends the entry to the object's
// word list at +0x940. Frame 0x80: points +0, s0..s7/fp +0x30..+0x70, ra +0x78.
void Game_AddRangeCellPanel_C06908(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x60u, 22u);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x78u, w114::kRa);
    w114::save(frame, 0x38u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x48u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x58u, w114::kS5);
    w114::save(frame, 0x68u, 23u);
    w114::save(frame, 0x70u, 30u);
    const uint32_t sp = frame.addr();
    constexpr uint32_t kTint = 0xc08060f0u, kWhite = 0xfffffff0u;
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t holder = load<uint32_t>(kData_Ptr_Holder_t205);
        const uint32_t x = load<uint32_t>(kData_Tbl_RangeCells_t205 + i * 8u);
        const uint32_t y = load<uint32_t>(kData_Tbl_RangeCells_t205 + i * 8u + 4u);
        const uint32_t mode = load<uint32_t>(holder + 0x54cu);
        store<uint32_t>(sp + i * 0xcu, x);
        store<uint32_t>(sp + i * 0xcu + 4u, y);
        uint32_t color;
        if (mode != 0u)
        {
            if (Game_RangeBaseOfWord168(self) == 0x33)
                color = kTint;
            else
                color = Game_RangeBaseOfWord168(self) == 0x32 ? kTint : kWhite;
        }
        else
            color = Game_RangeBaseOfWord168(self) == 0xa ? kTint : kWhite;
        store<uint32_t>(sp + i * 0xcu + 8u, color);
    }
    const uint32_t list = Game_GetWord458(gptr<void>(load<uint32_t>(kData_Ptr_Holder_t205)));
    const gptr<void> entry = Common_InsertSortedDisplayList_C00548(gptr<void>(list), 5, 4, gptr<const void>(sp), 0x17b6u);
    Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr + 0x940u), entry.addr);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#define T205_EFFECT_NAME Game_UpdateEffectParts_C06993
#else
#define T205_EFFECT_NAME Game_UpdateEffectParts_C02418
#endif
// orig zettai 0x00198500, mugen-2 0x00199fa0; cluster C06993
// orig mugen-1 0x001a6538, eigou-1 0x001abad8, eigou-2 0x001a70c0; cluster C02418
// Updates the object's three effect models (+0x64..+0x6C): unit matrix, then position and scale from +0x70..+0x78
// (scaled by 0.001 and placed on the diagonal while the holder word copied to +0x7C is zero), animation and frames.
// Afterwards, when the model at +0x64 has finished (bit 0 of the word it points at is clear), the object is queued for
// removal (tail call). Frame 0x40: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20, f20 +0x28, f21 +0x30.
void T205_EFFECT_NAME(gptr<void> self, float delta)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        saveFloatE205(frame, 0x30u, 21);
        saveFloatE205(frame, 0x28u, 20);
        w114::save(frame, 0x20u, w114::kRa);
        const uint32_t part = object + 0x60u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t word = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_Holder_t205)));
#elif GA2_DISC_IS(EIGOU_1)
        const uint32_t word = load<uint32_t>(load<uint32_t>(kData_Ptr_Holder_t205) + 0x4f0u);
#else
        const uint32_t word = load<uint32_t>(load<uint32_t>(kData_Ptr_Holder_t205) + 0x450u);
#endif
        store<uint32_t>(part + 0x1cu, word);
        const float scale = ::ga2::floatFromBits(0x3a83126eu);
        for (uint32_t slot = object + 0x64u; slot != object + 0x70u; slot += 4u)
        {
            uint32_t model = load<uint32_t>(slot);
            if (model == 0u)
                continue;
            sceVu0UnitMatrix(gptr<float>(model + 0x10u));
            if (load<uint32_t>(part + 0x1cu) == 0u)
            {
                model = load<uint32_t>(slot);
                store<uint32_t>(model + 0x10u, 0x3a83126eu);
                store<uint32_t>(model + 0x24u, 0x3a83126eu);
                store<uint32_t>(model + 0x38u, 0x3a83126eu);
                const float x = ::ga2::floatFromBits(load<uint32_t>(part + 0x10u));
                store<uint32_t>(model + 0x44u, 0u);
                store<uint32_t>(model + 0x40u, ::ga2::bitsOfFloat(x * scale));
                const float z = ::ga2::floatFromBits(load<uint32_t>(part + 0x18u));
                store<uint32_t>(model + 0x48u, ::ga2::bitsOfFloat(z * scale));
            }
            else
            {
                const uint32_t x = load<uint32_t>(part + 0x10u);
                model = load<uint32_t>(slot);
                store<uint32_t>(model + 0x40u, x);
                store<uint32_t>(model + 0x44u, load<uint32_t>(part + 0x14u));
                store<uint32_t>(model + 0x48u, load<uint32_t>(part + 0x18u));
            }
            EffectModelAnimUpdate(gptr<void>(load<uint32_t>(slot)), delta);
            Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(slot)));
        }
        const uint32_t model = load<uint32_t>(part + 4u);
        if (model == 0u)
            return;
        if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model + 4u))) != 0u)
            return;
    }
    Common_QueueTreeOfWord30_C00090(self);
}
#undef T205_EFFECT_NAME

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001ba650, eigou-1 0x001c00b8, eigou-2 0x001bb1e8; cluster C02721
// Camera mode step: counts the timer at +0x194 down (not while the holder's bit 2 of +0x700 is set) and picks a new
// mode (+0x190) every 4 units, then runs the handler of mode 0..4; in scene state 3 the view object is applied.
// Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
void Game_StepCameraMode_C02721(float delta, gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x4f0u;
#else
    constexpr uint32_t kState = 0x450u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    const uint32_t object = self.addr;
    const uint32_t holder = load<uint32_t>(kData_Ptr_Holder_t205);
    saveFloatE205(frame, 0x18u, 20);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t held = Game_TestWord700Bit2(gptr<void>(holder));
    float timer = ::ga2::floatFromBits(load<uint32_t>(object + 0x194u));
    const float step = held != 0u ? 0.0f : delta;
    timer = timer - step;
    store<uint32_t>(object + 0x194u, ::ga2::bitsOfFloat(timer));
    int32_t mode = 0;
    bool choose = timer < 0.0f;
    if (!choose)
    {
        mode = static_cast<int32_t>(load<uint32_t>(object + 0x190u));
        choose = mode < 0;
    }
    if (choose)
    {
        store<uint32_t>(object + 0x194u, 0x40800000u);
        Game_StepUntilStateAccepts_C02720(self);
        mode = static_cast<int32_t>(load<uint32_t>(object + 0x190u));
    }
    switch (static_cast<uint32_t>(mode))
    {
    case 0u:
        Game_UpdateOrbitPosition_C02723(step, self);
        break;
    case 1u:
        Game_C02730(self);
        break;
    case 2u:
        Game_FrameTwoUnits_C02725(self);
        break;
    case 3u:
        Game_OrbitAroundTarget_C02727(self, step);
        break;
    case 4u:
        Game_BuildEntryVectors_C02728(self);
        break;
    default:
        break;
    }
    if (load<uint32_t>(load<uint32_t>(kData_Ptr_Holder_t205) + kState) == 3u)
        Common_ApplyViewObject_C00448(self);
}
#endif
GA2_END_DISC_NS
