// t199: four task constructors that only the Zettai Ryouiki pair (zettai, mugen-2) has: an attack of a unit starts its
// effect task.
#include "ga2gen.h"

#include "game/w_t199_object.h"
#include "ga2/vu0.h"

#include <cstdint>

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // the unit matrix at `at`, built in vf4..vf7 (vsub, vadd.w, three vmr32) and stored row by row
    void unitMatrix199(uint32_t at)
    {
        namespace vu0 = ::ga2::vu0;
        const vu0::Vec zero = vu0::reg(0);
        vu0::Vec vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), zero, zero);
        vf4 = vu0::add<vu0::W>(vf4, vf4, zero);
        const vu0::Vec vf5 = vu0::mr32<vu0::XYZW>(vu0::reg(5), vf4);
        const vu0::Vec vf6 = vu0::mr32<vu0::XYZW>(vu0::reg(6), vf5);
        const vu0::Vec vf7 = vu0::mr32<vu0::XYZW>(vu0::reg(7), vf6);
        vu0::sqc2(at + 0x30u, vf4);
        vu0::sqc2(at + 0x20u, vf5);
        vu0::sqc2(at + 0x10u, vf6);
        vu0::sqc2(at, vf7);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
    }
}

// orig zettai 0x1b5b68, mugen-2 0x1b7608; cluster C07088
// A task of group 0x82 for `owner`, which gets 1 at +0x338 and 0 at +0x1e8; the game's word +0x448 is kept at +0x78.
// Frame 0x30: s0..s3 +0, ra +0x20, f20 +0x28.
gptr<void> Game_CreateOwnerEffect_C07088(uint32_t owner)
{
    ::ga2::GuestFrame frame(0x30u);
    w199::saveRegisters(frame, 4u, 0x20u);
    w199::saveFloats(frame, 1u, 0x28u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x1b52c0u, 0u, 0x1b6d60u, 0u, 0u),
                                            w199::pick(0x1b5af8u, 0u, 0x1b7598u, 0u, 0u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::armRecord(record, object, w199::pick(0x1b5878u, 0u, 0x1b7318u, 0u, 0u));
    const uint32_t value = Game_GetWord448(gptr<void>(w199::lw(kData_GamePtr_t199)));
    w199::sw(data + 4u, 0u);
    w199::sw(data + 0xcu, 0u);
    w199::sw(data + 0x18u, value);
    w199::sw(owner + 0x338u, 1u);
    w199::sf(data + 0x10u, 0.0f);
    w199::sw(owner + 0x1e8u, 0u);
    w199::sw(data + 8u, owner);
    w199::sw(data + 0x14u, 0u);
    return gptr<void>(object);
}

// orig zettai 0x1b77f8, mugen-2 0x1b9298; cluster C07100
// A task of group 0x87 for `owner`: unit at +0x6c, info at +0x70; the owner's counter +0x1dc goes down by the info's
// word +0x28 scaled with the owner's rate +0x280. Frame 0x40: s0..s5 +0, ra +0x30.
gptr<void> Game_CreateCounterEffect_C07100(uint32_t owner, uint32_t unit, uint32_t info)
{
    ::ga2::GuestFrame frame(0x40u);
    w199::saveRegisters(frame, 6u, 0x30u);
    const uint32_t object = w199::newObject(0x87u, w199::pick(0x1b6c30u, 0u, 0x1b86d0u, 0u, 0u),
                                            w199::pick(0x1b7778u, 0u, 0x1b9218u, 0u, 0u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::armRecord(record, object, w199::pick(0x1b74b8u, 0u, 0x1b8f58u, 0u, 0u));
    w199::sw(data + 0x18u, 0u);
    w199::sw(owner + 0x338u, 1u);
    w199::sw(owner + 0x1e8u, 0u);
    w199::sw(data + 0xcu, unit);
    w199::sw(data + 8u, owner);
    w199::sw(data + 0x10u, info);
    w199::sw(data + 0x14u, 0u);
    (void)w199::countDown(owner + 0x1dcu, info + 0x28u, owner + 0x280u);
    w199::sw(data + 0x28u, 0u);
    w199::sw(data + 0x20u, 0u);
    w199::sw(data + 0x24u, 0u);
    return gptr<void>(object);
}

// orig zettai 0x1afac0, mugen-2 0x1b1560; cluster C07046
// A task of group 0x82 for `owner` and the attack `info`: the start point info->+8->+0x30 (twice), two model clones
// with unit matrices, the owner's counter taken down. Frame 0x40: s0..s4 +0, ra +0x28, f20 +0x30.
gptr<void> Game_CreatePairModelEffect_C07046(uint32_t owner, uint32_t info)
{
    ::ga2::GuestFrame frame(0x40u);
    w199::saveRegisters(frame, 5u, 0x28u);
    w199::saveFloats(frame, 1u, 0x30u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x1ae170u, 0u, 0x1afc10u, 0u, 0u),
                                            w199::pick(0x1afa38u, 0u, 0x1b14d8u, 0u, 0u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    const uint32_t shot = w199::lw(info + 8u);
    w199::sw(data + 0x28u, 1u);
    w199::sw(data + 0x38u, 0u);
    const uint32_t x = w199::lw(shot + 0x30u);
    w199::sw(data + 0xcu, x);
    w199::sw(data + 0x18u, x);
    w199::sw(owner + 0x338u, 1u);
    const uint32_t y = w199::lw(shot + 0x34u);
    w199::sw(owner + 0x1e8u, 0u);
    w199::sw(data + 0x10u, y);
    w199::sw(data + 0x1cu, y);
    const uint32_t z = w199::lw(shot + 0x38u);
    w199::sf(data + 0x24u, 5.0f);
    w199::sw(data + 0x14u, z);
    w199::sw(data + 0x20u, z);
    w199::sw(record + 0x20u, w199::pick(0x1ae730u, 0u, 0x1b01d0u, 0u, 0u));
    w199::sw(record + 0x24u, object);
    w199::sw(data + 0x2cu, owner);
    w199::sw(data + 0x34u, info);
    (void)w199::countDown(owner + 0x1dcu, info + 0x28u, owner + 0x280u);
    w199::sw(record + 0x18u, 1u);
    w199::sw(record + 0x10u, 1u);
    w199::sw(record + 0x14u, 0u);
    w199::sw(data + 0x3cu, 0u);
    w199::sw(data + 0x48u, 0u);
    w199::sw(data + 0x4cu, 0u);
    ::ga2::vu0::sqc2(object + 0xb0u, ::ga2::vu0::reg(0));

    w199::sw(data + 4u, w199::cloneModel(0x90u));
    w199::startModel(data + 4u);
    w199::sf(data + 0x44u, 0.0f);
    w199::sw(data + 8u, w199::cloneModel(0x94u));
    w199::startModel(data + 8u);
    unitMatrix199(w199::lw(data + 4u) + 0x10u);
    unitMatrix199(w199::lw(data + 8u) + 0x10u);
    w199::sw(data + 0x40u, 2u);
    return gptr<void>(object);
}

// orig zettai 0x1b4f48, mugen-2 0x1b69e8; cluster C07082
// A task of group 0x82 for `owner`, firing `unit` and the attack `info`: a model clone placed with the attack's
// position and matrix, its size from the unit's range, a random target of the unit's list unless the game word +0x54c
// is set, the delay and speed, the owner's counter. Frame 0x50: s0..s7 +0, ra +0x40, f20 +0x48.
gptr<void> Game_CreateShotEffect_C07082(uint32_t owner, uint32_t unit, uint32_t info)
{
    ::ga2::GuestFrame frame(0x50u);
    w199::saveRegisters(frame, 8u, 0x40u);
    w199::saveFloats(frame, 1u, 0x48u);
    const uint32_t object = w199::newObject(0x82u, w199::pick(0x1b39f8u, 0u, 0x1b5498u, 0u, 0u),
                                            w199::pick(0x1b4ec0u, 0u, 0x1b6960u, 0u, 0u));
    const uint32_t record = w199::newRecord(object);
    const uint32_t data = object + 0x60u;
    w199::armRecord(record, object, w199::pick(0x1b4710u, 0u, 0x1b61b0u, 0u, 0u));

    w199::sw(data + 4u, w199::cloneModel(0xacu));
    w199::copyQuad(object + 0x80u, w199::lw(info + 8u) + 0x30u);
    w199::copyQuad(object + 0x90u, w199::lw(info + 8u) + 0x20u);
    w199::sf(data + 0xc0u, 0.0f);
    const float range = Game_GetFloatByRange168(gptr<void>(unit));
    const uint32_t shot = w199::lw(info + 8u);
    w199::sf(data + 0xc4u, (range + range) / 100.0f);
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

    if (w199::lw(w199::lw(kData_GamePtr_t199) + 0x54cu) != 0u)
        w199::sw(data + 0xa0u, 0u);
    else
    {
        const uint32_t list = w199::lw(unit + 0x624u);
        const int32_t random = static_cast<int32_t>(Common_RandomNext31());
        const int32_t count = Game_CountWordsBetweenOffsets_C02351(gptr<void>(list));
        const uint32_t index =
            w199::remainder(random, static_cast<int32_t>(static_cast<uint32_t>(count) - 1u),
                            w199::pick(0x1b5170u, 0u, 0x1b6c10u, 0u, 0u), w199::pick(0x1b516cu, 0u, 0x1b6c0cu, 0u, 0u));
        const int64_t target = Game_TransformByEntryMatrix_C02352(gptr<void>(list), gptr<void>(object + 0xf0u),
                                                                  static_cast<int32_t>(index));
        w199::sw(data + 0xa0u, static_cast<uint32_t>(target));
    }

    const float kTenth = w199::floatOf(0x3dccccccu);
    const float delay = static_cast<float>(static_cast<int32_t>(w199::lw(info + 4u) - 0x23f0u));
    const float speed = w199::lf(info + 0x20u) * 4.0f;
    w199::sw(data + 0x1cu, unit);
    w199::sw(data + 0xcu, info);
    w199::sw(data + 0x18u, owner);
    w199::sf(data + 0x40u, speed);
    w199::sf(data + 0x10u, delay * kTenth + kTenth);
    w199::sw(kData_ClearB_t199, 0u);
    w199::sw(kData_ClearA_t199, 0u);
    w199::sw(owner + 0x338u, 1u);
    w199::sw(owner + 0x1e8u, 0u);
    const int32_t left = w199::countDown(owner + 0x1dcu, info + 0x28u, owner + 0x280u);
    w199::sw(data + 0xc8u, (left <= 0 || w199::lw(info + 4u) == 0x240fu) ? 1u : 0u);
    w199::sw(data + 0xa8u, 0u);
    w199::sw(data + 0x14u, 0u);
    w199::sw(data + 0xacu, 0u);
    w199::sw(data + 8u, 0u);
    w199::sw(data + 0xccu, Game_GetWord448(gptr<void>(w199::lw(kData_GamePtr_t199))));
    return gptr<void>(object);
}
GA2_END_DISC_NS
#endif
