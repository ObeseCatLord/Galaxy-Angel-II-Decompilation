// t218: the per-frame update of a view-gated model object.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/field.h"
#include "game/w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    using ::ga2::at;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu = ::ga2::vu0;

    constexpr unsigned kS3_218u = 19u, kT9_218u = 25u;

    // lwc1 the matrix diagonal, multiply by the factor, swc1 it back
    void scaleDiagonal218(uint32_t matrix, float factor)
    {
        const float x = load<float>(matrix + 0x00u);
        const float y = load<float>(matrix + 0x14u);
        const float z = load<float>(matrix + 0x28u);
        store<float>(matrix + 0x00u, x * factor);
        store<float>(matrix + 0x14u, y * factor);
        store<float>(matrix + 0x28u, z * factor);
    }

    // lq/sq of one quadword; the value also stays in t9
    void copyQuadT9_218(uint32_t destination, uint32_t source)
    {
        const vu::Vec value = vu::lqc2(source);
        ::ga2::setGpr128(kT9_218u, _mm_castps_si128(value));
        vu::sqc2(destination, value);
    }

    // lqc2 vf4; mfc1 t9, f20; qmtc2.ni t9, vf5; vmulx.xyz vf4, vf4, vf5x; sqc2 vf4
    void scaleTranslation218(uint32_t vector, float factor)
    {
        vu::Vec vf4 = vu::lqc2(vector);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(kT9_218u, factor);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
        vu::sqc2(vector, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kViewWord_218u = 0x4f0u, kEntryModel_218u = 0x764u;
#else
    constexpr uint32_t kViewWord_218u = 0x450u, kEntryModel_218u = 0x684u;
#endif

    // the object's virtual call: vtable at +0 of the object at `holder`, slot +0x78 (adjustment, function)
    uint32_t matrixOf218(uint32_t holder)
    {
        const uint32_t object = at<uint32_t>(holder + kEntryModel_218u);
        const uint32_t slot = at<uint32_t>(object) + 0x78u;
        const int32_t adjust = load<int16_t>(slot);
        const uint32_t function = at<uint32_t>(slot + 4u);
        const uint32_t self = object + static_cast<uint32_t>(adjust);
        return static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t)>(
            function, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self)))));
    }
#endif
}

// orig zettai 0x001885c0, mugen-1 0x00195ab0, mugen-2 0x0018a060, eigou-1 0x0019b160, eigou-2 0x00196610; cluster C02262
// Descriptive name. The object's record at +0x60 is {+0 model, +4 state, +0xc visibility flags, +0x10 table index}. In
// state 1 the model's timer (+0xd4) counts down by `dt` and hides it at zero. The holder's view (0: flag bit 0, 2: bit 1,
// else bit 2) then decides whether the model is shown (+0xd0); a shown model gets its matrix (+0x90) rebuilt: identity,
// scaled diagonal, the rotation at +0x80, the scaled translation at +0x70. Three discs can instead attach it to the
// object the table entry holds: its matrix multiplies the model's and its translation replaces +0x70. The motion is
// then advanced.
void Game_UpdateGatedViewModel_C02262(gptr<void> self, float dt)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS0);
    store<float>(frame.addr() + 0x38u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    store<float>(frame.addr() + 0x30u, ::ga2::g_env.ctx->f[20]);
    const uint32_t record = self.addr + 0x60u;
    const uint32_t first = at<uint32_t>(record);
    if (first == 0u)
        return;
    bool shown = true;
    if (at<uint32_t>(record + 4u) == 1u)
    {
        const float left = load<float>(first + 0xd4u) - dt;
        store<float>(first + 0xd4u, left);
        if (left <= 0.0f)
        {
            store<float>(first + 0xd4u, 0.0f);
            shown = false;
        }
    }
    float scale = 1.0f;
    const uint32_t view = Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189)));
    const uint32_t flags = at<uint32_t>(record + 0xcu);
    if (view == 0u)
    {
        scale = ::ga2::floatFromBits(0x3a83126eu);
        if ((flags & 1u) == 0u)
            shown = false;
    }
    else if (view == 2u)
    {
        if ((flags & 2u) == 0u)
            shown = false;
    }
    else if ((flags & 4u) == 0u)
        shown = false;
    if (!shown)
    {
        at<uint32_t>(at<uint32_t>(record) + 0xd0u) = 0u;
        return;
    }
    const uint32_t model = at<uint32_t>(record);
    at<uint32_t>(model + 0xd0u) = 1u;
    t35vu::makeIdentity(model + 0x90u);
    const uint32_t posed = at<uint32_t>(record);
    const uint32_t matrix = posed + 0x90u;
    scaleDiagonal218(matrix, scale);
    sceVu0RotMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(posed + 0x80u));
    copyQuadT9_218(frame.addr(), at<uint32_t>(record) + 0x70u);
    scaleTranslation218(frame.addr(), scale);
    const uint32_t placed = at<uint32_t>(record) + 0x90u;
    sceVu0TransMatrix(gptr<float>(placed), gptr<float>(placed), gptr<float>(frame.addr()));
    const uint32_t after = Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_t189)));
    const uint32_t moving = at<uint32_t>(record);
    if (after == 0u)
        at<uint32_t>(moving + 0xc4u) = 0u;
    Common_UpdateModelMotion_C00398(gptr<void>(moving), dt);
#else
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x58u, w114::kS1);
    store<float>(frame.addr() + 0x80u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x68u, kS3_218u);
    w114::save(frame, 0x70u, w114::kRa);
    store<float>(frame.addr() + 0x78u, ::ga2::g_env.ctx->f[20]);
    const uint32_t record = self.addr + 0x60u;
    const uint32_t first = at<uint32_t>(record);
    if (first == 0u)
        return;
    bool shown = true;
    if (at<uint32_t>(record + 4u) == 1u)
    {
        const float left = load<float>(first + 0xd4u) - dt;
        store<float>(first + 0xd4u, left);
        if (left <= 0.0f)
        {
            store<float>(first + 0xd4u, 0.0f);
            shown = false;
        }
    }
    float scale = 1.0f;
    const uint32_t view = at<uint32_t>(at<uint32_t>(kData_GamePtr_t189) + kViewWord_218u);
    const uint32_t flags = at<uint32_t>(record + 0xcu);
    if (view == 0u)
    {
        scale = ::ga2::floatFromBits(0x3a83126eu);
        if ((flags & 1u) == 0u)
            shown = false;
    }
    else if (view == 2u)
    {
        if ((flags & 2u) == 0u)
            shown = false;
    }
    else if ((flags & 4u) == 0u)
        shown = false;
    if (!shown)
    {
        at<uint32_t>(first + 0xd0u) = 0u;
        return;
    }
    const int32_t index = at<int32_t>(record + 0x10u);
    uint32_t entry = 0u;
    if (index >= 0)
    {
        const gptr<void> holder(at<uint32_t>(kData_GamePtr_t189));
#if GA2_DISC_IS(EIGOU_1)
        entry = Game_GetTableWord174(holder, index);
#else
        entry = Game_GetTableWord178(holder, index);
#endif
    }
    const uint32_t model = at<uint32_t>(record);
    at<uint32_t>(model + 0xd0u) = 1u;
    t35vu::makeIdentity(model + 0x90u);
    const uint32_t posed = at<uint32_t>(record);
    const uint32_t matrix = posed + 0x90u;
    scaleDiagonal218(matrix, scale);
    if (entry != 0u)
    {
        const uint32_t attached = frame.addr() + 0x10u;
        const uint32_t source = matrixOf218(entry);
        for (uint32_t row = 0; row < 4u; ++row)
            vu::sqc2(attached + 0x10u * row, vu::lqc2(source + 0x10u * row));
        vu::sqc2(frame.addr() + 0x40u, vu::reg(0));
        const uint32_t target = at<uint32_t>(record) + 0x90u;
        t35vu::multiplyRows(target, attached, target, 4u);
        const uint32_t moved = matrixOf218(entry);
        copyQuadT9_218(frame.addr(), moved + 0x30u);
    }
    else
    {
        sceVu0RotMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(posed + 0x80u));
        copyQuadT9_218(frame.addr(), at<uint32_t>(record) + 0x70u);
    }
    scaleTranslation218(frame.addr(), scale);
    const uint32_t placed = at<uint32_t>(record) + 0x90u;
    sceVu0TransMatrix(gptr<float>(placed), gptr<float>(placed), gptr<float>(frame.addr()));
    const uint32_t after = at<uint32_t>(at<uint32_t>(kData_GamePtr_t189) + kViewWord_218u);
    const uint32_t moving = at<uint32_t>(record);
    if (after == 0u)
        at<uint32_t>(moving + 0xc4u) = 0u;
    Common_UpdateModelMotion_C00398(gptr<void>(moving), dt);
#endif
}
GA2_END_DISC_NS
