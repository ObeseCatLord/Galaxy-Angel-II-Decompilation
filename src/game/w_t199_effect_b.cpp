// t199: three task constructors that only mugen-1 and the Eigou Kaiki discs have: an attack of a unit starts its effect
// task.
#include "ga2gen.h"

#include "game/w_t199_object.h"
#include "ga2/vu0.h"

#include <cstdint>

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig mugen-1 0x1dcd60, eigou-1 0x1e4738, eigou-2 0x1dd8f8; cluster C03153
// A task of group 0x82 for `owner`, which is marked busy and not ready; the game's word +0x450 is kept at +0x78.
// Frame 0x30: s0..s3 +0, ra +0x20, f20 +0x28.
gptr<void> Game_CreateBusyEffect_C03153(uint32_t owner)
{
    ::ga2::GuestFrame frame(0x30u);
    w199::saveRegisters(frame, 4u, 0x20u);
    w199::saveFloats(frame, 1u, 0x28u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0u, 0x1dc490u, 0u, 0x1e3e68u, 0x1dd028u),
                                            w199::pick(0u, 0x1dccf0u, 0u, 0x1e46c8u, 0x1dd888u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::armRecord(record, object, w199::pick(0u, 0x1dca80u, 0u, 0x1e4458u, 0x1dd618u));
    const uint32_t value = w199::lw(w199::lw(kData_GamePtr_t199) + w199::kGameValue);
    w199::sw(data + 0xcu, 0u);
    w199::sf(data + 0x10u, 0.0f);
    w199::sw(owner + w199::kBusy, 1u);
    w199::sw(owner + w199::kReady, 0u);
    w199::sw(data + 8u, owner);
    w199::sw(data + 0x18u, value);
    w199::sw(data + 0x1cu, 1u);
    w199::sw(data + 4u, 0u);
    w199::sw(data + 0x14u, 0u);
    return gptr<void>(object);
}

// orig mugen-1 0x1dec50, eigou-1 0x1e6730, eigou-2 0x1df7e8; cluster C03165
// A task of group 0x87 for `owner`: unit at +0x6c, info at +0x70; the owner is marked busy and its counter goes down by
// the info's word +0x2c scaled with the owner's rate. Frame 0x40: s0..s5 +0, ra +0x30.
gptr<void> Game_CreateCounterEffect_C03165(uint32_t owner, uint32_t unit, uint32_t info)
{
    ::ga2::GuestFrame frame(0x40u);
    w199::saveRegisters(frame, 6u, 0x30u);
    const uint32_t object = w199::newObject(0x87u, w199::pick(0u, 0x1ddba8u, 0u, 0x1e5590u, 0x1de740u),
                                            w199::pick(0u, 0x1debd0u, 0u, 0x1e6670u, 0x1df768u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::armRecord(record, object, w199::pick(0u, 0x1de830u, 0u, 0x1e62d0u, 0x1df3c8u));
    w199::sw(data + 0x18u, 0u);
    w199::sw(owner + w199::kReady, 0u);
    w199::sw(owner + w199::kBusy, 1u);
    w199::sw(data + 0xcu, unit);
    w199::sw(data + 8u, owner);
    w199::sw(data + 0x10u, info);
    w199::sw(data + 0x14u, 0u);
    (void)w199::countDown(owner + w199::kCount, info + 0x2cu, owner + w199::kRate);
    w199::sw(data + 0x34u, 1u);
    w199::sw(data + 0x2cu, 0u);
    w199::sw(data + 0x30u, 1u);
    w199::sw(data + 0x20u, 0u);
    w199::sw(data + 0x24u, 0u);
    w199::sw(data + 0x28u, 0u);
    return gptr<void>(object);
}

// orig mugen-1 0x1dc0d8, eigou-1 0x1e3a90, eigou-2 0x1dcc70; cluster C03147
// A task of group 0x82 for `owner`, firing `unit` and the attack `info`: a model clone placed with the attack's
// position and matrix, its size from the unit's state, a random target of the unit's list for a unit of the listing
// kind (0xa; eigou-1 0x14, which draws no number for a list of one), the flight time and delay, the owner's counter.
// Frame 0x50: s0..s7 +0, ra +0x40, f20 +0x48.
gptr<void> Game_CreateShotEffect_C03147(uint32_t owner, uint32_t unit, uint32_t info)
{
    ::ga2::GuestFrame frame(0x50u);
    w199::saveRegisters(frame, 8u, 0x40u);
    w199::saveFloats(frame, 1u, 0x48u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0u, 0x1dab08u, 0u, 0x1e2448u, 0x1db6a0u),
                                            w199::pick(0u, 0x1dc050u, 0u, 0x1e39d8u, 0x1dcbe8u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::armRecord(record, object, w199::pick(0u, 0x1db8e8u, 0u, 0x1e3270u, 0x1dc480u));

    w199::sw(data + 4u, w199::cloneModel(0x98u));
    w199::copyQuad(object + 0x80u, w199::lw(info + 8u) + 0x30u);
    w199::copyQuad(object + 0x90u, w199::lw(info + 8u) + 0x20u);
    w199::sf(data + 0xc0u, 0.0f);
    const float size = Game_GetFloatByState16C(gptr<void>(unit));
    const uint32_t shot = w199::lw(info + 8u);
    w199::sf(data + 0xc4u, (size + size) / 100.0f);
    const auto row0 = ::ga2::load128(shot), row1 = ::ga2::load128(shot + 0x10u);
    const auto row2 = ::ga2::load128(shot + 0x20u), row3 = ::ga2::load128(shot + 0x30u);
    ::ga2::store128(object + 0xb0u, row0);
    ::ga2::store128(object + 0xc0u, row1);
    ::ga2::store128(object + 0xd0u, row2);
    ::ga2::store128(object + 0xe0u, row3);
    ::ga2::vu0::sqc2(object + 0xe0u, ::ga2::vu0::reg(0));
    const uint32_t model = w199::lw(data + 4u);
    w199::sw(data + 0xa4u, 0u);
    w199::copyQuad(model + 0x40u, object + 0x80u);
    EffectModelAnimUpdate(gptr<void>(w199::lw(data + 4u)), 0.0f);
    Common_UpdateObjectFrames(gptr<void>(w199::lw(data + 4u)));
    w199::sw(data + 0xa0u, 0u);

    constexpr uint32_t kKind = w199::pick(0u, 0xau, 0u, 0x14u, 0xau);
    if (w199::lw(unit + 0x16cu) == kKind)
    {
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t list = w199::lw(unit + 0x764u);
        const int32_t count = Game_CountWordsBetweenOffsets_C02351(gptr<void>(list));
        uint32_t index = 0u;
        if (count >= 2)
        {
            const int32_t random = static_cast<int32_t>(Common_RandomNext31());
            index = w199::remainder(random, static_cast<int32_t>(static_cast<uint32_t>(count) - 1u), 0x1e3cc8u, 0x1e3cc4u);
        }
#else
        const uint32_t list = w199::lw(unit + 0x684u);
        const int32_t random = static_cast<int32_t>(Common_RandomNext31());
        const int32_t count = Game_CountWordsBetweenOffsets_C02351(gptr<void>(list));
        const uint32_t index =
            w199::remainder(random, static_cast<int32_t>(static_cast<uint32_t>(count) - 1u),
                            w199::pick(0u, 0x1dc300u, 0u, 0u, 0x1dce98u), w199::pick(0u, 0x1dc2fcu, 0u, 0u, 0x1dce94u));
#endif
        const int64_t target = Game_TransformByEntryMatrix_C02352(gptr<void>(list), gptr<void>(object + 0xf0u),
                                                                  static_cast<int32_t>(index));
        w199::sw(data + 0xa0u, static_cast<uint32_t>(target));
    }

    // the flight time: the attack's +0x24, or four of it scaled by the size over 5 when that is longer
    const float base = w199::lf(info + 0x24u);
    float time = base * 4.0f * w199::lf(data + 0xc4u) / 5.0f;
    w199::sw(data + 0x1cu, unit);
    w199::sw(data + 0xcu, info);
    w199::sw(data + 0x18u, owner);
    if (!(base < time))
        time = base;
    const float delay = static_cast<float>(static_cast<int32_t>(w199::lw(info + 4u) - 0x23f0u));
    w199::sf(data + 0x40u, time);
    w199::sf(data + 0x10u, delay * w199::floatOf(0x3d088888u) + w199::floatOf(0x3dccccccu));
    w199::sw(kData_ClearC_t199, 0u);
    w199::sw(kData_ClearD_t199, 0u);
    w199::sw(owner + w199::kBusy, 1u);
    w199::sw(owner + w199::kReady, 0u);
    const int32_t left = w199::countDown(owner + w199::kCount, info + 0x2cu, owner + w199::kRate);
    w199::sw(data + 0xc8u, (left <= 0 || w199::lw(info + 4u) == 0x240fu) ? 1u : 0u);
    w199::sw(data + 0xa8u, 0u);
    w199::sw(data + 0x14u, 0u);
    w199::sw(data + 0xacu, 0u);
    w199::sw(data + 8u, 0u);
    w199::sw(data + 0xccu, w199::lw(w199::lw(kData_GamePtr_t199) + w199::kGameValue));
    w199::sw(data + 0xd0u, w199::lw(kData_ExtraWord_t199));
    return gptr<void>(object);
}
GA2_END_DISC_NS
#endif
