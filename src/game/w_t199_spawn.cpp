// t199: the salvo of mugen-1 and the Eigou Kaiki discs: 64 projectile tasks at once (C03073).
#include "ga2gen.h"

#include "game/w_t199_object.h"
#include "ga2/vu0.h"

#include <cstdint>

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // the target list of a unit of the listing kind; the index into it carries over from projectile to projectile
    void aim199(uint32_t list, int32_t &index, uint32_t out, uint32_t data)
    {
#if GA2_DISC_IS(EIGOU_1)
        const int32_t size = Game_CountWordsBetweenOffsets_C02351(gptr<void>(list));
        const bool single = size < 2;
        const int32_t others = static_cast<int32_t>(static_cast<uint32_t>(size) - 1u);
        const auto advance = [&](uint32_t breakPc, uint32_t branchPc) {
            index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
            if (single)
                index = 0;
            else
                index = static_cast<int32_t>(w199::remainder(index, others, breakPc, branchPc));
        };
        for (int32_t tries = 0;; tries = static_cast<int32_t>(static_cast<uint32_t>(tries) + 1u))
        {
            if (tries == Game_CountWordsBetweenOffsets_C02351(gptr<void>(list)) ||
                Game_GetIndexedWordA8_C02354(gptr<void>(list), index) == 0)
                break;
            advance(0x1d7c38u, 0x1d7c34u);
        }
        const int32_t chosen = index;
        index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
        const int64_t target = Game_TransformByEntryMatrix_C02352(gptr<void>(list), gptr<void>(out), chosen);
        w199::sw(data + 0xc0u, static_cast<uint32_t>(target));
        if (single)
            index = 0;
        else
            index = static_cast<int32_t>(w199::remainder(index, others, 0x1d7c9cu, 0x1d7c98u));
#else
        constexpr uint32_t kBreak = w199::pick(0u, 0x1d0510u, 0u, 0u, 0x1d10a8u);
        constexpr uint32_t kBreakLast = w199::pick(0u, 0x1d056cu, 0u, 0u, 0x1d1104u);
        for (int32_t tries = 0;;)
        {
            if (tries == Game_CountWordsBetweenOffsets_C02351(gptr<void>(list)) ||
                Game_GetIndexedWordA8_C02354(gptr<void>(list), index) == 0)
                break;
            index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
            const uint32_t others = static_cast<uint32_t>(Game_CountWordsBetweenOffsets_C02351(gptr<void>(list))) - 1u;
            tries = static_cast<int32_t>(static_cast<uint32_t>(tries) + 1u);
            index = static_cast<int32_t>(w199::remainder(index, static_cast<int32_t>(others), kBreak, kBreak - 4u));
        }
        const int32_t chosen = index;
        index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
        const int64_t target = Game_TransformByEntryMatrix_C02352(gptr<void>(list), gptr<void>(out), chosen);
        w199::sw(data + 0xc0u, static_cast<uint32_t>(target));
        const uint32_t others = static_cast<uint32_t>(Game_CountWordsBetweenOffsets_C02351(gptr<void>(list))) - 1u;
        index = static_cast<int32_t>(w199::remainder(index, static_cast<int32_t>(others), kBreakLast, kBreakLast - 4u));
#endif
    }
}

// orig mugen-1 0x1d02c8, eigou-1 0x1d79e8, eigou-2 0x1d0e60; cluster C03073
// Unless `owner` is busy: marks it busy, takes the attack's word +0x2c (times the owner's rate) off its counter and
// starts 64 projectile tasks of group 0x82 for `unit` and `info`, a unit of the listing kind (0xa; eigou-1 0x14) giving
// each a target of its list. Then resets the salvo's counters and calls the owner's effect object (virtual slot +0x28)
// with 4. Returns 0. Frame 0x80: the target vector at +0, s0..s7 +0x20, fp +0x60, ra +0x68, f20 +0x70.
int32_t Game_StartSalvo_C03073(uint32_t owner, uint32_t unit, uint32_t info)
{
    ::ga2::GuestFrame frame(0x80u);
    w199::saveRegisters(frame, 9u, 0x68u, 0x20u);
    w199::saveFloats(frame, 1u, 0x70u);
    const uint32_t sp = frame.addr();
#if GA2_DISC_IS(EIGOU_1)
    w199::sw(sp + 0x10u, info);
#endif
    if (w199::lw(owner + w199::kBusy) == 1u)
        return 0;
    w199::sw(owner + w199::kReady, 0u);
#if GA2_DISC_IS(EIGOU_1)
    w199::sw(sp + 0x14u, unit + 0x16cu);
#else
    w199::sw(sp + 0x10u, unit + 0x16cu);
#endif
    (void)w199::countDown(owner + w199::kCount, info + 0x2cu, owner + w199::kRate);
    w199::sw(owner + w199::kBusy, 1u);
    const uint32_t counter = kData_SpawnCounter_t199;
    w199::sw(counter, 0u);

    int32_t index = 0;
    for (uint32_t i = 0u; i < 64u; ++i)
    {
        const uint32_t object = w199::newObject(0x82u, w199::pick(0u, 0x1ceff8u, 0u, 0x1d66a8u, 0x1cfb90u),
                                                w199::pick(0u, 0x1d01c8u, 0u, 0x1d78b0u, 0x1d0d60u));
        const uint32_t record = w199::newRecord(object);
        const uint32_t data = object + 0x60u;
        w199::sw(data + 4u, owner);
        w199::sw(record + 0x24u, object);
        w199::sw(record + 0x20u, w199::pick(0u, 0x1d0758u, 0u, 0x1d7ea0u, 0x1d12f0u));
        w199::sw(data + 8u, unit);
        w199::sw(data + 0xcu, 0u);
        ::ga2::vu0::sqc2(object + 0x110u, ::ga2::vu0::reg(0));
        w199::sf(data + 0xd4u, 1.0f);
        w199::sf(data + 0xa0u, 4.0f);
        w199::sf(data + 0xa4u, 100.0f);
        w199::sw(data + 0x10u, info);
        w199::sw(data + 0x14u, i);
        w199::sf(data + 0x18u, 0.0f);
        w199::sf(data + 0x1cu, 0.0f);
        w199::sf(data + 0xd0u, 0.0f);
        const float size = Game_GetFloatByState16C(gptr<void>(unit));
        w199::sw(data + 0xc0u, 0u);
        w199::sf(data + 0xd8u, size / 224.0f);
        const uint32_t word = w199::lw(kData_SpawnWord_t199);
        w199::sw(data + 0xccu, 0u);
        w199::sw(data + 0xe0u, word);
        w199::sw(data + 0xdcu, 0u);
        if (w199::lw(unit + 0x16cu) == w199::pick(0u, 0xau, 0u, 0x14u, 0xau))
        {
#if GA2_DISC_IS(EIGOU_1)
            aim199(w199::lw(unit + 0x764u), index, sp, data);
#else
            aim199(w199::lw(unit + 0x684u), index, sp, data);
#endif
        }
        w199::sw(counter, w199::lw(counter) + 1u);
    }

    const uint32_t made = w199::lw(counter);
    w199::sw(kData_SpawnWord_t199 + 8u, w199::lw(kData_SpawnWord_t199));
    w199::sw(counter - 8u, made);
    w199::sw(counter - 4u, made);
    w199::sw(counter + 8u, 0u);
    w199::sw(counter + 4u, 0u);
    w199::sw(counter + 0xcu, 0u);
    w199::sw(counter + 0x10u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t effect = w199::lw(owner + 0x764u);
#else
    const uint32_t effect = w199::lw(owner + 0x684u);
#endif
    const uint32_t slot = w199::lw(effect) + 0x28u;
    const int32_t adjust = ::ga2::load<int16_t>(slot);
    const uint32_t function = w199::lw(slot + 4u);
    ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(function, effect + static_cast<uint32_t>(adjust), 4u, effect);
    return 0;
}
GA2_END_DISC_NS
#endif
