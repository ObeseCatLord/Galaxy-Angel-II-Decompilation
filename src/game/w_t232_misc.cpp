// t232: the event overlay draw callback, the fade of the sound manager's voice channels, two stick ramps and a texture strip.
// Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    void saveF20m232(const ::ga2::GuestFrame &frame, uint32_t offset)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    }

    // Channel words are 0x18 apart: state +0xa8, clip +0xac, previous +0xb0/+0xb4, time +0xb8, elapsed +0xbc; the voice
    // slots are words at +0x68.
    uint32_t voiceSlot232(uint32_t object, uint64_t index) { return object + 0x68u + 4u * static_cast<uint32_t>(index); }
}

// orig zettai 0x001e0be8, mugen-1 0x001f9250, mugen-2 0x001e2690, eigou-1 0x002039b8, eigou-2 0x001f9e30; cluster C03603
// Draw callback: the overlay object arrives as the fifth argument (t0) and goes to Game_DrawEventOverlay_C03589 (a1 also
// gets a3, which that function does not read). Frame 0x10: ra +0.
void Game_DrawEventOverlayFromArg4_C03603(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t unk_a3, gptr<void> self)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    (void)unk_a3;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    Game_DrawEventOverlay_C03589(self);
}

// orig zettai 0x001dc6d8, mugen-1 0x001f4d78, mugen-2 0x001de180, eigou-1 0x001ff0b0, eigou-2 0x001f5958; cluster C03543
// Stops voice channel `index` (0..15, whole register) when it is active (state bit 0): at once when time <= 0 (releases the
// voice slot and clears the channel), else starts a fade-out (state bit 2, not bit 1) over `time`. eigou-1 also writes the state
// before the test and, at once, first sets the slot's clip to 0 and starts it. Frame 0x40: s0..s4 +0..+0x20, ra +0x28, f20
// +0x30 (eigou-1 0x50: s0..s6 +0..+0x30, ra +0x38, f20 +0x40).
void Game_FadeOutVoiceChannel_C03543(gptr<void> self, uint64_t index, float time)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 7u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x38u, w114::kRa);
    saveF20m232(frame, 0x40u);
#else
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    saveF20m232(frame, 0x30u);
#endif
    if (!(index < 16u))
        return;
    const uint32_t object = self.addr;
    const uint32_t offset = static_cast<uint32_t>(index) * 0x18u;
    const uint32_t state = object + 0xa8u + offset;
    const uint32_t flags = at<uint32_t>(state);
    if ((flags & 1u) == 0u)
        return;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t first = object + 0xb0u + offset;
    at<uint32_t>(state) = (flags | 4u) & ~2u;
    at<uint32_t>(first) = 0u;
    if (time <= 0.0f)
    {
        const uint32_t slot = voiceSlot232(object, index);
        Game_SetVoiceClip_C00837(gptr<void>(slot), 0, 1u);
        (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(slot));
        at<uint32_t>(state) = 0u;
        at<uint32_t>(first) = 0u;
        at<uint32_t>(object + 0xbcu + offset) = 0u;
        at<uint32_t>(object + 0xb4u + offset) = 0u;
        at<uint32_t>(object + 0xb8u + offset) = 0u;
        at<uint32_t>(object + 0xacu + offset) = 0u;
    }
    else
    {
        at<uint32_t>(state) = (at<uint32_t>(state) | 4u) & ~2u;
        at<uint32_t>(first) = 0u;
        at<float>(object + 0xb8u + offset) = time;
        const uint32_t clip = at<uint32_t>(object + 0xacu + offset);
        at<uint32_t>(object + 0xbcu + offset) = 0u;
        at<uint32_t>(object + 0xb4u + offset) = clip;
    }
#else
    if (time <= 0.0f)
    {
        (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(voiceSlot232(object, index)));
        at<uint32_t>(state) = 0u;
        at<uint32_t>(object + 0xb0u + offset) = 0u;
        at<uint32_t>(object + 0xbcu + offset) = 0u;
        at<uint32_t>(object + 0xb4u + offset) = 0u;
        at<uint32_t>(object + 0xb8u + offset) = 0u;
        at<uint32_t>(object + 0xacu + offset) = 0u;
    }
    else
    {
        at<uint32_t>(state) = (flags | 4u) & ~2u;
        at<uint32_t>(object + 0xb0u + offset) = 0u;
        const uint32_t clip = at<uint32_t>(object + 0xacu + offset);
        at<float>(object + 0xb8u + offset) = time;
        at<uint32_t>(object + 0xb4u + offset) = clip;
        at<uint32_t>(object + 0xbcu + offset) = 0u;
    }
#endif
}

// orig zettai 0x001dc7e8, mugen-1 0x001f4e88, mugen-2 0x001de290, eigou-1 0x001ff1f8, eigou-2 0x001f5a68; cluster C03544
// Changes the clip of an active channel (state bit 0 set, bit 2 clear): at once when time <= 0 (state bit 1 cleared, all clip
// words set and the slot started with the clip), else as a fade (bit 1) over `time`, the old clip kept as the previous one.
// Frame 0x10: ra +0.
void Game_StartVoiceChannel_C03544(gptr<void> self, uint64_t index, int64_t clip, float time)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (!(index < 16u))
        return;
    const uint32_t object = self.addr;
    const uint32_t offset = static_cast<uint32_t>(index) * 0x18u;
    const uint32_t state = object + 0xa8u + offset;
    const uint32_t flags = at<uint32_t>(state);
    if ((flags & 1u) == 0u || (flags & 4u) != 0u)
        return;
    const uint32_t word = static_cast<uint32_t>(clip);
    if (time <= 0.0f)
    {
        at<uint32_t>(state) = flags & ~2u;
        at<uint32_t>(object + 0xb0u + offset) = word;
        at<uint32_t>(object + 0xbcu + offset) = 0u;
        at<uint32_t>(object + 0xb4u + offset) = word;
        at<uint32_t>(object + 0xb8u + offset) = 0u;
        at<uint32_t>(object + 0xacu + offset) = word;
        Game_SetVoiceClip_C00837(gptr<void>(voiceSlot232(object, index)), clip, 1u);
    }
    else
    {
        at<uint32_t>(state) = flags | 2u;
        at<uint32_t>(object + 0xb0u + offset) = word;
        const uint32_t old = at<uint32_t>(object + 0xacu + offset);
        at<float>(object + 0xb8u + offset) = time;
        at<uint32_t>(object + 0xb4u + offset) = old;
        at<uint32_t>(object + 0xbcu + offset) = 0u;
    }
}

// orig zettai 0x001a2db0, mugen-1 0x001b0848, mugen-2 0x001a4850, eigou-1 0x001b6310, eigou-2 0x001b13e0; cluster C02582
// The stick value `x` ramped around 0x80 (dead zone 0x28, step 0x10) from 0.12f to 3.1f (tail call). Frame 0x10: ra +0. The
// dossier's block goes on with three more routines behind the jump.
float Game_RampStickAxis_C02582(int32_t x)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
    return Common_RampAroundCentre(x, 0x28, 0x10, ::ga2::floatFromBits(0x3df5b5f9u), ::ga2::floatFromBits(0x4047a3dbu));
}

// orig zettai 0x001abd20, mugen-1 0x001b9fb8, mugen-2 0x001ad7c0, eigou-1 0x001bfa20, eigou-2 0x001bab50; cluster C02711
// As C02582 with the upper end 1.9f.
float Game_RampStickAxis_C02711(int32_t x)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
    return Common_RampAroundCentre(x, 0x28, 0x10, ::ga2::floatFromBits(0x3df5b5f9u), ::ga2::floatFromBits(0x3ff5b5f9u));
}

// orig zettai 0x0015b4f0, mugen-1 0x00161ea8, mugen-2 0x0015cf90, eigou-1 0x00163ef0, eigou-2 0x00162920; cluster C01616
// Draws the texture over the bottom of the screen (the texture's height, the screen height from the Axl state), alpha preset 3
// around it. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void Game_DrawTextureAtBottom_C01616(gptr<void> texture)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const gptr<void> state = Axl_GetStateMember();
    const uint32_t width = Axl_GetU16_54(texture);
    const uint32_t height = Axl_GetU16_56(texture);
    const uint32_t screenHeight = at<uint32_t>(state.addr + 0xcu);
    (void)Gs_SetAlphaPreset(0u, 3u);
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
    const uint32_t top = screenHeight - height;
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    Common_C04796(0, static_cast<int16_t>(top), static_cast<int16_t>(width), static_cast<int16_t>(screenHeight), 0xffffffu);
    (void)Axl_CopyRecordTail_C04798();
    (void)Gs_SetAlphaPreset(0u, 0u);
}
GA2_END_DISC_NS
