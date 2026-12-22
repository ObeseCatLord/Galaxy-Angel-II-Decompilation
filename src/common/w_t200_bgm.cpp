// t200: sets the target volumes of the background music pair, at once or over a time.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x127fa0; cluster C06700
// While the request bit 0 of +0x7878 is set and +0x7864 is not negative, only the pending request (+0x7874, +0x7868,
// +0x786C) is replaced. Otherwise, when the voices can take it: with a time, a fade from the current volumes (+0x7848,
// +0x784C) is started; without one the volumes are stored and sent to the two voices (+0x7818, +0x7830), split over
// both channels when the word at +0 is zero and halved. The unreferenced words behind the function's `jr` in the
// cluster's range are not part of it.
void Common_FadeBgmVolumePair_C06700(gptr<void> self, int32_t first, int32_t second, float seconds)
{
    const uint32_t base = self.addr;
    uint32_t stream2 = 0u;
    {
        ::ga2::GuestFrame frame(0x30u);
        R5900Context *const ctx = ::ga2::g_env.ctx;
        ::ga2::store<float>(frame.addr() + 0x28u, ctx->f[21]);
        ::ga2::store<float>(frame.addr() + 0x20u, ctx->f[20]);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        if (seconds < 0.0f)
            seconds = 0.0f;
        if ((::ga2::load<uint32_t>(base + 0x7878u) & 1u) != 0u)
        {
            if (::ga2::load<int32_t>(base + 0x7864u) < 0)
                return;
            ::ga2::store<float>(base + 0x7874u, seconds);
            ::ga2::store<int32_t>(base + 0x7868u, first);
            ::ga2::store<int32_t>(base + 0x786cu, second);
            return;
        }
        if (Common_GetNotSignBit7840_C06707(self) == 0u)
            return;
        if (0.0f < seconds)
        {
            const uint32_t flags = ::ga2::load<uint32_t>(base + 0x7878u) | 2u;
            const uint32_t from1 = ::ga2::load<uint32_t>(base + 0x7848u);
            const uint32_t from2 = ::ga2::load<uint32_t>(base + 0x784cu);
            ::ga2::store<uint32_t>(base + 0x7878u, flags);
            ::ga2::store<uint32_t>(base + 0x7850u, from1);
            ::ga2::store<uint32_t>(base + 0x7854u, from2);
            ::ga2::store<int32_t>(base + 0x7858u, first);
            ::ga2::store<int32_t>(base + 0x785cu, second);
            ::ga2::store<float>(base + 0x787cu, 0.0f);
            ::ga2::store<float>(base + 0x7880u, seconds);
            return;
        }
        const uint32_t split = ::ga2::load<uint32_t>(base);
        ::ga2::store<float>(base + 0x787cu, 0.0f);
        ::ga2::store<int32_t>(base + 0x7858u, first);
        ::ga2::store<int32_t>(base + 0x7850u, first);
        ::ga2::store<int32_t>(base + 0x7848u, first);
        ::ga2::store<int32_t>(base + 0x785cu, second);
        ::ga2::store<int32_t>(base + 0x7854u, second);
        ::ga2::store<int32_t>(base + 0x784cu, second);
        ::ga2::store<float>(base + 0x7880u, 0.0f);
        ::ga2::store<uint32_t>(base + 0x7878u, 0u);
        const uint32_t stream1 = ::ga2::load<uint32_t>(base + 0x7818u);
        stream2 = ::ga2::load<uint32_t>(base + 0x7830u);
        if (split == 0u)
        {
            const auto half = [](int32_t v) {
                return static_cast<int32_t>(static_cast<uint32_t>(v) + (static_cast<uint32_t>(v) >> 31)) >> 1;
            };
            (void)Game_SoundSetVoicePair_C04228(stream1, static_cast<int16_t>(half(first)), 0);
            (void)Game_SoundSetVoicePair_C04228(stream2, static_cast<int16_t>(half(second)), 0);
            return;
        }
        (void)Game_SoundSetVoicePair_C04228(stream1, static_cast<int16_t>(first), 0);
    }
    (void)Game_SoundSetVoicePair_C04228(stream2, 0, static_cast<int16_t>(second)); // j: a tail call
}
#endif

GA2_END_DISC_NS
