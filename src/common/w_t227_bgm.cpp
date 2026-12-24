// t227: the background music manager: start of a stereo entry, switch to an entry with a fade and the per-frame fade
// update. zettai has its own copies of the three (C06702, C06701, C06699); the other discs share C00697, C00696, C00687.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The manager's fields follow its entry table, whose length differs per disc.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kObj227 = 0x7810u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kObj227 = 0x8350u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kObj227 = 0xd850u;
#else
    constexpr uint32_t kObj227 = 0xab50u;
#endif

    uint64_t sx227b(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    float f227b(uint32_t address) { return ::ga2::floatFromBits(load<uint32_t>(address)); }
    void storeF227b(uint32_t address, float value) { store<uint32_t>(address, ::ga2::bitsOfFloat(value)); }

    void startEntry227(gptr<void> self, int32_t index, uint32_t left, uint32_t right, uint64_t once, float fade)
    {
#if GA2_DISC_IS(ZETTAI)
        (void)Game_StartBgmEntry_C06698(self, index, left, right, once, fade);
#else
        (void)Game_StartBgmEntry_C00686(self, index, left, right, once, fade);
#endif
    }

    // True when `index` names an entry of the table whose kind is 2.
    bool stereoEntry227(gptr<void> self, int64_t index)
    {
        if (index < 0 || !(index < static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(self.addr + 8u)))))
            return false;
        const uint32_t entry = self.addr + static_cast<uint32_t>(index) * 0xa0u + 0xcu;
        return Common_GetWord9C(gptr<void>(entry)) == 2u;
    }

    int32_t playEntry227(gptr<void> self, int64_t index, uint32_t left, uint32_t right, uint64_t once)
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kRa);
        if (!stereoEntry227(self, index))
            return 0;
        const uint32_t object = self.addr + kObj227;
        startEntry227(self, static_cast<int32_t>(index), left, right, once, 0.0f);
        (void)C04324(static_cast<int64_t>(sx227b(load<uint32_t>(object))));
        store<uint32_t>(object + 0x68u, load<uint32_t>(object + 0x68u) | 4u);
        return 1;
    }

    int32_t switchEntry227(gptr<void> self, int64_t index, uint32_t left, uint32_t right, uint64_t once, float fadeOut,
                           float fadeIn)
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        store<uint32_t>(frame.addr() + 0x38u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
        store<uint32_t>(frame.addr() + 0x30u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
        w114::save(frame, 0x28u, w114::kRa);
        if (!stereoEntry227(self, index))
            return 0;
        const uint32_t object = self.addr + kObj227;
        const uint32_t state = load<uint32_t>(object + 0x68u);
        if ((state & 4u) != 0u)
            fadeOut = 0.0f;
        if (static_cast<int32_t>(load<uint32_t>(object + 0x30u)) < 0 || !(0.0f < fadeOut))
        {
            startEntry227(self, static_cast<int32_t>(index), left, right, once, fadeIn);
            return 1;
        }
        if ((state & 1u) == 0u)
        {
            const uint32_t volumeLeft = load<uint32_t>(object + 0x38u);
            const uint32_t volumeRight = load<uint32_t>(object + 0x3cu);
            store<uint32_t>(object + 0x68u, 1u);
            storeF227b(object + 0x70u, fadeOut);
            store<uint32_t>(object + 0x40u, volumeLeft);
            store<uint32_t>(object + 0x44u, volumeRight);
            store<uint32_t>(object + 0x6cu, 0u);
            store<uint32_t>(object + 0x4cu, 0u);
            store<uint32_t>(object + 0x48u, 0u);
        }
        store<uint32_t>(object + 0x54u, static_cast<uint32_t>(index));
        store<uint32_t>(object + 0x58u, left);
        store<uint32_t>(object + 0x5cu, right);
        store<uint32_t>(object + 0x60u, static_cast<uint32_t>(once));
        storeF227b(object + 0x64u, 0.0f < fadeIn ? fadeIn : 0.0f);
        return 1;
    }

    void setPair227(uint32_t voice, int32_t first, int32_t second)
    {
        (void)Game_SoundSetVoicePair_C04228(voice, static_cast<int16_t>(first), static_cast<int16_t>(second));
    }

    void updateFade227(gptr<void> self, float dt)
    {
        ::ga2::GuestFrame frame(0xd0u);
        w114::save(frame, 0xa0u, w114::kS0);
        store<uint32_t>(frame.addr() + 0xc8u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
        w114::save(frame, 0xa8u, w114::kS1);
        w114::save(frame, 0xb0u, w114::kS2);
        w114::save(frame, 0xb8u, w114::kS3);
        w114::save(frame, 0xc0u, w114::kRa);
        const uint32_t object = self.addr + kObj227;
        if (static_cast<int32_t>(load<uint32_t>(object + 0x30u)) < 0)
            return;
        const uint32_t info = frame.addr();
        (void)Game_SoundGetStreamInfo_C04258(static_cast<int64_t>(sx227b(load<uint32_t>(object))), gptr<void>(info));
        bool ended = false;
        if (load<uint8_t>(info + 0x11u) == 0u)
        {
            store<uint32_t>(object + 0x34u, 0u);
            store<uint32_t>(object + 0x30u, 0xffffffffu);
            ended = true;
            store<uint32_t>(object + 0x68u, 0u);
        }
        const uint32_t state = load<uint32_t>(object + 0x68u);
        if ((state & 4u) != 0u)
        {
            if ((state & 8u) != 0u)
                return;
            const uint32_t second = frame.addr() + 0x50u;
            (void)Game_SoundGetStreamInfo_C04258(static_cast<int64_t>(sx227b(load<uint32_t>(object))), gptr<void>(second));
            if (load<uint8_t>(frame.addr() + 0x62u) == 0u)
                return;
            store<uint32_t>(object + 0x68u, load<uint32_t>(object + 0x68u) | 8u);
            return;
        }
        if ((state & 3u) != 0u && load<uint32_t>(object + 0x34u) == 0u)
        {
            const float elapsed = f227b(object + 0x6cu) + dt;
            float ratio = ::ga2::fdivS(elapsed, f227b(object + 0x70u));
            storeF227b(object + 0x6cu, elapsed);
            if (1.0f < ratio)
                ratio = 1.0f;
            const float rest = 1.0f - ratio;
            const auto number = [object](uint32_t offset)
            { return static_cast<float>(static_cast<int32_t>(load<uint32_t>(object + offset))); };
            const float targetLeft = number(0x48u) * ratio;
            const float startLeft = number(0x40u) * rest;
            const float targetRight = number(0x4cu) * ratio;
            const float startRight = number(0x44u) * rest;
            const int32_t volumeLeft = ::ga2::cvtWS(targetLeft + startLeft);
            const int32_t volumeRight = ::ga2::cvtWS(targetRight + startRight);
            store<uint32_t>(object + 0x38u, static_cast<uint32_t>(volumeLeft));
            store<uint32_t>(object + 0x3cu, static_cast<uint32_t>(volumeRight));
            const bool finished = ratio == 1.0f;
            if (finished && (state & 1u) != 0u)
            {
                (void)Game_SoundStopVoice_C04230(static_cast<int64_t>(sx227b(load<uint32_t>(object))));
                ended = true;
                store<uint32_t>(object + 0x30u, 0xffffffffu);
                const uint32_t file = load<uint32_t>(object - 4u);
                store<uint32_t>(object + 0x34u, 0u);
                if (file != 0u)
                {
                    (void)AxlMsFileClose(sx227b(file));
                    store<uint32_t>(object - 4u, 0u);
                }
                store<uint32_t>(object + 0x68u, 0u);
            }
            else
            {
                const uint32_t whole = load<uint32_t>(self.addr);
                const uint32_t first = load<uint32_t>(object + 8u);
                const uint32_t second = load<uint32_t>(object + 0x20u);
                if (whole != 0u)
                {
                    setPair227(first, volumeLeft, 0);
                    setPair227(second, 0, volumeRight);
                }
                else
                {
                    setPair227(first, volumeLeft / 2, 0);
                    setPair227(second, volumeRight / 2, 0);
                }
                if (finished)
                    store<uint32_t>(object + 0x68u, 0u);
            }
        }
        if (ended)
        {
            const uint32_t pending = load<uint32_t>(object + 0x54u);
            if (static_cast<int32_t>(pending) >= 0)
                startEntry227(self, static_cast<int32_t>(pending), load<uint32_t>(object + 0x58u),
                              load<uint32_t>(object + 0x5cu), sx227b(load<uint32_t>(object + 0x60u)),
                              f227b(object + 0x64u));
        }
    }
}

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x00128530; cluster C06702
// Starts entry `index` at once (no fade) when it is a stereo entry (kind 2): then C04324 on the stream and bit 2 of the
// state word. Returns 1, else 0. Frame 0x30: s0..s4 +0..0x20, ra +0x28.
int32_t Game_PlayBgmEntryOnce_C06702(gptr<void> self, int64_t index, uint32_t left, uint32_t right, uint64_t once)
{
    return playEntry227(self, index, left, right, once);
}

// orig zettai 0x001283e0; cluster C06701
// Switches to entry `index` of kind 2: at once (with the fade-in time) when nothing plays or the fade-out time is not
// positive, else the current entry fades out over that time and the request is kept. Returns 1, else 0. Frame 0x40:
// s0..s4 +0..0x20, ra +0x28, f20 +0x30, f21 +0x38.
int32_t Game_SwitchBgmEntry_C06701(gptr<void> self, int64_t index, uint32_t left, uint32_t right, uint64_t once,
                                   float fadeOut, float fadeIn)
{
    return switchEntry227(self, index, left, right, once, fadeOut, fadeIn);
}

// orig zettai 0x00127d08; cluster C06699
// Per-frame update of the music fade: drops the stream when it has ended, waits for a one-shot entry, or ramps the two
// volumes from the start to the target values; at the end of a fade-out it stops the stream and starts the kept
// request. Frame 0xD0: two stream infos +0 and +0x50, s0..s3 +0xA0, ra +0xC0, f20 +0xC8.
void Game_UpdateBgmFade_C06699(gptr<void> self, float dt)
{
    updateFade227(self, dt);
}
#else
// orig mugen-1 0x00128b70, mugen-2 0x00128a00, eigou-1 0x00128cd0, eigou-2 0x00128b70; cluster C00697
// As C06702 on zettai.
int32_t Game_PlayBgmEntryOnce_C00697(gptr<void> self, int64_t index, uint32_t left, uint32_t right, uint64_t once)
{
    return playEntry227(self, index, left, right, once);
}

// orig mugen-1 0x00128980, mugen-2 0x00128810, eigou-1 0x00128ae0, eigou-2 0x00128980; cluster C00696
// As C06701 on zettai.
int32_t Game_SwitchBgmEntry_C00696(gptr<void> self, int64_t index, uint32_t left, uint32_t right, uint64_t once,
                                   float fadeOut, float fadeIn)
{
    return switchEntry227(self, index, left, right, once, fadeOut, fadeIn);
}

// orig mugen-1 0x00128020, mugen-2 0x00127eb0, eigou-1 0x00128180, eigou-2 0x00128020; cluster C00687
// As C06699 on zettai.
void Game_UpdateBgmFade_C00687(gptr<void> self, float dt)
{
    updateFade227(self, dt);
}
#endif
GA2_END_DISC_NS
