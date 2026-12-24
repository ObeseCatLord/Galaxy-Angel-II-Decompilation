// t238: the sound effect manager's channel update, start and stop, and three music switches of the scenes. Names are descriptive
// except AdvMode::CAdvSeMgr::vfn_2 (RTTI).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    int64_t sx238(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

    // The slot +0x20 of the vtable at +0x18 (halfword this adjustment, function word): a0 only; the whole v0 is tested.
    uint64_t queryScene238(uint32_t object)
    {
        const uint32_t slot = at<uint32_t>(object + 0x18u) + 0x20u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
        return ::ga2::call<uint64_t(uint32_t)>(at<uint32_t>(slot + 4u), object + adjust);
    }

    // Frame 0x10: s0 +0, ra +8. When the word `active` is set: in state `state` (word +stateAt) and the scene query true, the
    // track +trackAt is switched to at once, played once; otherwise the music is stopped over 0.5 s.
    void switchSceneBgm238(uint32_t object, uint32_t activeAt, uint32_t stateAt, uint32_t state, uint32_t trackAt)
    {
        if (at<uint32_t>(object + activeAt) == 0u)
            return;
        if (at<uint32_t>(object + stateAt) == state && queryScene238(object) != 0u)
        {
            const uint32_t index = at<uint32_t>(object + trackAt);
            (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(at<uint32_t>(kData_Ptr_Bgm_t238)), sx238(index), 1u, 0.0f, 0.0f);
            return;
        }
#if GA2_DISC_IS(ZETTAI)
        Game_FadeOutBgm_C06709(gptr<void>(at<uint32_t>(kData_Ptr_Bgm_t238)), ::ga2::floatFromBits(0x3f000000u));
#else
        Common_BgmMgrStop_C00705(gptr<void>(at<uint32_t>(kData_Ptr_Bgm_t238)), ::ga2::floatFromBits(0x3f000000u));
#endif
    }
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x00140ea0, eigou-1 0x00140ab0, eigou-2 0x00141cd0; cluster C01080
void Game_SwitchSceneBgm_C01080(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    switchSceneBgm238(self.addr, 0x11cu, 0xf8u, 3u, 0x118u);
}

// orig mugen-1 0x00141228, eigou-1 0x00140e38, eigou-2 0x00142058; cluster C01090
void Game_SwitchSceneBgm_C01090(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    switchSceneBgm238(self.addr, 0xf4u, 0xd4u, 3u, 0xf0u);
}
#else
// orig zettai 0x0013e898, mugen-2 0x0013f448; cluster C06729
void Game_SwitchSceneBgm_C06729(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    switchSceneBgm238(self.addr, 0x158u, 0x12cu, 5u, 0x154u);
}
#endif

// orig zettai 0x001dc3e0, mugen-1 0x001f4a80, mugen-2 0x001dde88, eigou-1 0x001fedb8, eigou-2 0x001f5660; cluster C03541
// AdvMode::CAdvSeMgr::vfn_2 (RTTI): advances the 16 channels (0x18 bytes each: state +0xa8, level +0xac, target +0xb0, start
// +0xb4, total +0xb8, elapsed +0xbc; voice slots at +0x68). Channels without state bit 1 are skipped. An active channel whose
// slot is not busy any more is stopped at once. With state bit 4 (fade out) the channel is stopped when the time is over, else
// the level moves; with state bit 2 (fade) the level ends at the target and the bit is cleared. The level between is
// `start + (target - start) * elapsed / total`. Frame 0x50: s0..s6 +0..+0x30, ra +0x38, f20 +0x40.
void AdvMode_CAdvSeMgr_vfn_2(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 7u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x38u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x40u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t object = self.addr;
    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint32_t channel = object + 0xa8u + 0x18u * i;
        const uint32_t slot = object + 0x68u + 4u * i;
        const uint32_t level = channel + 4u, target = channel + 8u, start = channel + 0xcu, total = channel + 0x10u,
                       elapsed = channel + 0x14u;
        if ((at<uint32_t>(channel) & 1u) == 0u)
            continue;
        if (Common_IsReady(gptr<uint32_t>(slot)) == 0u)
        {
            Game_FadeOutVoiceChannel_C03543(self, i, 0.0f);
            continue;
        }
        const uint32_t state = at<uint32_t>(channel);
        const auto interpolate = [&](float now) {
            const uint32_t first = at<uint32_t>(start);
            const float base = static_cast<float>(static_cast<int32_t>(first));
            const float span = static_cast<float>(static_cast<int32_t>(at<uint32_t>(target) - first));
            return ::ga2::cvtWS(::ga2::fdivS(span * now, at<float>(total)) + base);
        };
        if ((state & 4u) != 0u)
        {
            const float now = at<float>(elapsed) + dt;
            at<float>(elapsed) = now;
            if (at<float>(total) <= now)
            {
                Game_FadeOutVoiceChannel_C03543(self, i, 0.0f);
                continue;
            }
            const int32_t value = interpolate(now);
            at<int32_t>(level) = value;
            Game_SetVoiceClip_C00837(gptr<void>(slot), value, 1u);
        }
        else if ((state & 2u) != 0u)
        {
            const float now = at<float>(elapsed) + dt;
            at<float>(elapsed) = now;
            if (at<float>(total) <= now)
            {
                at<uint32_t>(level) = at<uint32_t>(target);
                at<uint32_t>(channel) = at<uint32_t>(channel) & ~2u;
            }
            else
                at<int32_t>(level) = interpolate(now);
            Game_SetVoiceClip_C00837(gptr<void>(slot), static_cast<int64_t>(at<int32_t>(level)), 1u);
        }
    }
}

// orig zettai 0x001dc5d0, mugen-1 0x001f4c70, mugen-2 0x001de078, eigou-1 0x001fefa8, eigou-2 0x001f5850; cluster C03542
// Starts the sound `clip` on channel `index` (0..15, whole register): with a time above 0 the channel fades in to `level`
// (state 3, target = level, start and level 0), else it is at `level` at once (state 1); then C00814 starts the voice slot with the
// channel's level word and `angle`. Frame 0x10: ra +0.
void Game_StartSoundChannel_C03542(gptr<void> self, uint64_t index, int64_t clip, uint64_t level, int64_t angle, float time)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (!(index < 16u))
        return;
    const uint32_t object = self.addr;
    const uint32_t channel = object + 0xa8u + static_cast<uint32_t>(index) * 0x18u;
    const uint32_t value = static_cast<uint32_t>(level);
    if (0.0f < time)
    {
        at<uint32_t>(channel) = 3u;
        at<uint32_t>(channel + 0x14u) = 0u;
        at<uint32_t>(channel + 8u) = value;
        at<float>(channel + 0x10u) = time;
        at<uint32_t>(channel + 0xcu) = 0u;
        at<uint32_t>(channel + 4u) = 0u;
    }
    else
    {
        at<uint32_t>(channel) = 1u;
        at<uint32_t>(channel + 0x14u) = 0u;
        at<uint32_t>(channel + 8u) = value;
        at<uint32_t>(channel + 0x10u) = 0u;
        at<uint32_t>(channel + 0xcu) = value;
        at<uint32_t>(channel + 4u) = value;
    }
    const uint32_t slot = object + static_cast<uint32_t>(index) * 4u + 0x68u;
    (void)Game_StartVoiceSlot_C00814(gptr<void>(slot), clip, static_cast<uint64_t>(sx238(at<uint32_t>(channel + 4u))), angle, 0u,
                                     0u);
}

// orig zettai 0x001dcc88, mugen-1 0x001f5328, mugen-2 0x001de730, eigou-1 0x001ff6a0, eigou-2 0x001f5f08; cluster C03550
// Starts the sound on the first idle one of the eight slots at +0x48 (none: nothing). Frame 0x30: s0..s4 +0..+0x20, ra +0x28.
void Game_PlaySoundOnIdleSlot_C03550(gptr<void> self, int64_t clip, uint64_t a2, int64_t angle)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    uint32_t slot = self.addr + 0x48u;
    for (uint32_t i = 0; i < 8u; ++i, slot += 4u)
    {
        if (Common_IsReady(gptr<uint32_t>(slot)) != 0u)
            continue;
        (void)Game_StartVoiceSlot_C00814(gptr<void>(slot), clip, a2, angle, 0u, 0u);
        return;
    }
}

// orig zettai 0x001dcd28, mugen-1 0x001f53c8, mugen-2 0x001de7d0, eigou-1 0x001ff740, eigou-2 0x001f5fa8; cluster C03552
// Stops the 16 channels at once and releases the eight voice slots at +0x48. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_StopAllSounds_C03552(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    for (uint32_t i = 0; i < 16u; ++i)
        Game_FadeOutVoiceChannel_C03543(self, i, 0.0f);
    for (uint32_t i = 0; i < 8u; ++i)
        (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(self.addr + 0x48u + 4u * i));
}
GA2_END_DISC_NS
