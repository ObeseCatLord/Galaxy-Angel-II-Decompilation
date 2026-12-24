// t242: the per-frame updates of the sound source controls (CSpaceSoundSourceControlKeep1/Keep2/Shot1/Shot2, vtable slot 4).
// The fields are those of the constructors (t237, C00865): +0x18 the start delay, +0x14 flags (bit 1: stop), +0x1c volume
// factor, +0x50 the audibility threshold of the kept sources, +0x60 the parameter block(s), the voice slot inside a block.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // Families B and C have 0x10 more bytes of parameters (the near distance at +0x20), so the slot and the second block
    // of a two-voice source lie further on.
    constexpr bool kNear242 = !GA2_FAMILY_IS(A);
    constexpr uint32_t kSlot242 = kNear242 ? 0x30u : 0x20u;   // the voice slot inside a parameter block
    constexpr uint32_t kSecond242 = kNear242 ? 0xa0u : 0x90u; // the second parameter block of a two-voice source

    int64_t sx242(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

    void saveFloat242(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }

    // The volume of one voice for the distance of the listener, as C00849 computes it: v = (c0 + c1 * d) + c2 * d * d of
    // the block's words +0x10 / +0x14 / +0x18 (on families B and C d is first less the word +0x20, not below 0),
    // 1024 / v (1024 when v is not positive) times self[+0x1c], at most 1024, cut to an integer; every bit that is clear
    // in word +0x14 of the handle list is set and a result of 0x401 or more (64-bit) is 0x400. The global is read before
    // the distance call.
    int64_t volume242(uint32_t self, uint32_t params)
    {
        const uint32_t handles = load<uint32_t>(kData_Ptr_HandleList_t237);
        float d = Common_DistanceToKeyedEntry_C00906(gptr<void>(self));
        if constexpr (kNear242)
        {
            const float rest = d - load<float>(params + 0x20u);
            d = rest < 0.0f ? 0.0f : rest;
        }
        const float scale = load<float>(self + 0x1cu);
        const float c1 = load<float>(params + 0x14u);
        const float c2 = load<float>(params + 0x18u);
        const float c0 = load<float>(params + 0x10u);
        const float v = (c0 + c1 * d) + (c2 * d) * d;
        float x = 1024.0f;
        if (Libgcc_cmpdf2(Libgcc_extendsfdf2(v), 0u) > 0)
            x = ::ga2::fdivS(x, v);
        x = x * scale;
        if (1024.0f < x)
            x = 1024.0f;
        const int64_t value = static_cast<int64_t>(::ga2::cvtWS(x)) | ~sx242(load<uint32_t>(handles + 0x14u));
        return value < 0x401 ? value : 0x400;
    }

    // The pitch word of a voice: 0 when the block's factor +0x1c is 0, else (-C00859(self)) * factor cut to an integer,
    // masked with word +0x1c of the handle list (read after the calls).
    int64_t pitch242(uint32_t self, uint32_t params)
    {
        int64_t raw = 0;
        if (!(load<float>(params + 0x1cu) == 0.0f))
        {
            const float length = Common_VectorLengthOrProjection_C00859(gptr<void>(self));
            const float factor = load<float>(params + 0x1cu);
            raw = ::ga2::cvtWS(-length * factor);
        }
        const uint32_t handles = load<uint32_t>(kData_Ptr_HandleList_t237);
        return raw & sx242(load<uint32_t>(handles + 0x1cu));
    }

    // One kept voice of the second phase: the slot released when the volume does not exceed the threshold +0x50, else the
    // playing voice changed (C00836) or started again (C00814).
    void keepVoice242(uint32_t self, uint32_t params)
    {
        const int64_t volume = volume242(self, params);
        const gptr<void> slot(params + kSlot242);
        if (!(sx242(load<uint32_t>(self + 0x50u)) < volume))
        {
            (void)Game_ReleaseVoiceSlot_C00829(slot);
            return;
        }
        if (Common_IsReady(gptr<uint32_t>(slot.addr)) != 0u)
        {
            const int64_t heading = Common_HeadingOfTransformedPoint_C00858(gptr<void>(self));
            const int64_t pitch = pitch242(self, params);
            Game_SetVoiceParameters_C00836(slot, 0xdu, volume, heading, pitch, 0, 1u);
        }
        else
        {
            const int64_t heading = Common_HeadingOfTransformedPoint_C00858(gptr<void>(self));
            const int64_t pitch = pitch242(self, params);
            (void)Game_StartVoiceSlot_C00814(slot, sx242(load<uint32_t>(params)), static_cast<uint64_t>(volume), heading,
                                             static_cast<uint64_t>(pitch), 0u);
        }
    }

    // Counts the start delay +0x18 down by dt; true when it runs out in this call, and then it is set to -1.
    bool delayEnds242(uint32_t self, float dt)
    {
        float left = load<float>(self + 0x18u);
        left = left - dt;
        store<float>(self + 0x18u, left);
        if (!(left <= 0.0f))
            return false;
        store<uint32_t>(self + 0x18u, 0xbf800000u);
        return true;
    }
}

// orig zettai 0x0012fc00, mugen-1 0x00130478, mugen-2 0x001302c0, eigou-1 0x001305d8, eigou-2 0x00130478; cluster C00847
// CSpaceSoundSourceControlKeep1::vfn_4 (vtable name). While the delay +0x18 is not negative: nothing when the stop bit
// (bit 1 of +0x14) is set, else the delay counts down and, when it ends, the voice of the block at +0x60 is started (a
// tail call). Afterwards (negative delay) the KeepBase update runs and the voice is released (stop bit set, or too quiet),
// changed or started again. Frame 0x60: s0..s6 +0..+0x30, ra +0x38, f20..f22 (f23) from +0x40.
void CSpaceSoundSourceControlKeep1_vfn_4(gptr<void> self, float dt)
{
    const uint32_t o = self.addr;
    const uint32_t params = o + 0x60u;
    int64_t sound = 0, volume = 0, heading = 0, pitch = 0;
    {
        ::ga2::GuestFrame frame(0x60u);
        for (uint32_t i = 0; i < 7u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x38u, w114::kRa);
        saveFloat242(frame, 0x40u, 20u);
        saveFloat242(frame, 0x48u, 21u);
        saveFloat242(frame, 0x50u, 22u);
        if constexpr (!kNear242)
            saveFloat242(frame, 0x58u, 23u);
        if (!(0.0f <= load<float>(o + 0x18u)))
        {
            CSpaceSoundSourceControlKeepBase_vfn_4(self, dt);
            if ((load<uint32_t>(o + 0x14u) & 2u) != 0u)
                (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(params + kSlot242));
            else
                keepVoice242(o, params);
            return;
        }
        if ((load<uint32_t>(o + 0x14u) & 2u) != 0u)
            return;
        if (!delayEnds242(o, dt))
            return;
        sound = sx242(load<uint32_t>(o + 0x60u));
        volume = volume242(o, params);
        heading = Common_HeadingOfTransformedPoint_C00858(self);
        pitch = pitch242(o, params);
    }
    (void)Game_StartVoiceSlot_C00814(gptr<void>(params + kSlot242), sound, static_cast<uint64_t>(volume), heading,
                                     static_cast<uint64_t>(pitch), 0u);
}

// orig zettai 0x0012ffc8, mugen-1 0x00130868, mugen-2 0x00130688, eigou-1 0x001309c8, eigou-2 0x00130868; cluster C00848
// CSpaceSoundSourceControlKeep2::vfn_4 (vtable name): as Keep1 for the two blocks at +0x60 and +0x90 (+0xa0 on families B
// and C), one after the other, both with the threshold +0x50. Frame 0x70: s0..s7 +0..+0x38, fp +0x40, ra +0x48, f20..f23
// +0x50..+0x68.
void CSpaceSoundSourceControlKeep2_vfn_4(gptr<void> self, float dt)
{
    const uint32_t o = self.addr;
    ::ga2::GuestFrame frame(0x70u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    saveFloat242(frame, 0x68u, 23u);
    saveFloat242(frame, 0x60u, 22u);
    saveFloat242(frame, 0x58u, 21u);
    saveFloat242(frame, 0x50u, 20u);
    const uint32_t blocks[2]{o + 0x60u, o + kSecond242};
    if (0.0f <= load<float>(o + 0x18u))
    {
        if ((load<uint32_t>(o + 0x14u) & 2u) != 0u)
            return;
        if (!delayEnds242(o, dt))
            return;
        for (const uint32_t params : blocks)
        {
            const int64_t volume = volume242(o, params);
            const int64_t heading = Common_HeadingOfTransformedPoint_C00858(self);
            const int64_t pitch = pitch242(o, params);
            (void)Game_StartVoiceSlot_C00814(gptr<void>(params + kSlot242), sx242(load<uint32_t>(params)),
                                             static_cast<uint64_t>(volume), heading, static_cast<uint64_t>(pitch), 0u);
        }
        return;
    }
    CSpaceSoundSourceControlKeepBase_vfn_4(self, dt);
    if ((load<uint32_t>(o + 0x14u) & 2u) != 0u)
    {
        for (const uint32_t params : blocks)
            (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(params + kSlot242));
        return;
    }
    for (const uint32_t params : blocks)
        keepVoice242(o, params);
}

// orig zettai 0x00131b58, mugen-1 0x001324d8, mugen-2 0x00132218, eigou-1 0x00132638, eigou-2 0x001324d8; cluster C00880
// CSpaceSoundSourceControlShot1::vfn_4 (vtable name): the delay counts down and, when it ends, the voice of the slot at
// +0x24 is started (C00831). Frame 0x10: ra +0.
void CSpaceSoundSourceControlShot1_vfn_4(gptr<void> self, float dt)
{
    const uint32_t o = self.addr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (!(0.0f <= load<float>(o + 0x18u)))
        return;
    if (!delayEnds242(o, dt))
        return;
    (void)Game_UpdateVoiceSlot_C00831(gptr<void>(o + 0x24u));
}

// orig zettai 0x00131c98, mugen-1 0x00132618, mugen-2 0x00132358, eigou-1 0x00132778, eigou-2 0x00132618; cluster C00885
// CSpaceSoundSourceControlShot2::vfn_4 (vtable name): as Shot1 for the slots at +0x24 and +0x28. Frame 0x10: s0 +0,
// ra +8.
void CSpaceSoundSourceControlShot2_vfn_4(gptr<void> self, float dt)
{
    const uint32_t o = self.addr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (!(0.0f <= load<float>(o + 0x18u)))
        return;
    if (!delayEnds242(o, dt))
        return;
    (void)Game_UpdateVoiceSlot_C00831(gptr<void>(o + 0x24u));
    (void)Game_UpdateVoiceSlot_C00831(gptr<void>(o + 0x28u));
}
GA2_END_DISC_NS
