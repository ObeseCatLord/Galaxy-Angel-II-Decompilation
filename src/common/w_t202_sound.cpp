// t202: the timed voices of an effect object, and the play-or-stop request of one sound.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxSound202(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x00125f38, mugen-1 0x00126108, mugen-2 0x00125fb8, eigou-1 0x001261e0, eigou-2 0x00126108; cluster C00650
// The four voice slots (0x48 bytes each: flags +0, time left +0xc, voice to stop +0x24, id +0x2c) of `self`. A slot in
// use (bit 0) whose id has gone is freed; a timed one (bit 1) counts `dt` down, stops its voice when it runs out and
// else sends the voice's pair. The pair is taken from the slot under the flag word of `self`. Frame 0x50.
void Common_UpdateTimedSounds_C00650(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, w114::kS2);
    store<float>(frame.addr() + 0x40u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x28u, w114::kS3);
    store<float>(frame.addr() + 0x38u, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlots = 0xd0u;
#else
    constexpr uint32_t kSlots = 0xa8u;
#endif
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0u; i < 4u; ++i)
    {
        const uint32_t slot = self.addr + kSlots + 0x48u * i;
        if ((load<uint32_t>(slot) & 1u) == 0u)
            continue;
        if (Common_LookupMaskedByte48(sxSound202(load<uint32_t>(slot + 0x2cu))) == 0)
        {
            store<uint32_t>(slot, 0u);
            continue;
        }
        if ((load<uint32_t>(slot) & 2u) == 0u)
            continue;
        const float left = load<float>(slot + 0xcu) - dt;
        store<float>(slot + 0xcu, left);
        if (left <= 0.0f)
        {
            (void)Game_SoundStopVoice_C04230(static_cast<int64_t>(load<int32_t>(slot + 0x24u)));
            store<uint32_t>(slot, 0u);
            continue;
        }
        (void)Common_GetScaledPair(gptr<void>(slot), load<int32_t>(self.addr), gptr<int32_t>(sp), gptr<int32_t>(sp + 4u));
        const uint32_t id = load<uint32_t>(slot + 0x2cu);
        uint32_t first = load<uint32_t>(sp), second = load<uint32_t>(sp + 4u);
        if (static_cast<int32_t>(first) < 0)
            first += 0x7fffu;
        if (static_cast<int32_t>(second) < 0)
            second += 0x7fffu;
        (void)Game_SoundSetVoicePair_C04228(id, static_cast<int16_t>(first), static_cast<int16_t>(second));
    }
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x00126f78, mugen-1 0x00127148, mugen-2 0x00126ff8, eigou-2 0x00127148; cluster C06696
// `play` != 0 queues the sound on slot 0, else sound command 0x14 is queued for it; `flush` != 0 then sends the queue.
// zettai and mugen-2 take (unused, play, flush) and queue the fixed sound 4 / 0xf5c; mugen-1 and eigou-2 take
// (unused, play, entry, value, arg4, arg5, flush). v0 is the last callee's. Frame 0x10.
int32_t Common_PlayOrStopSound_C06696(uint64_t unused, int64_t play, int64_t entry, uint64_t value, uint64_t arg4,
                                      uint64_t arg5, int64_t flush)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    int32_t result = 0;
#if GA2_FAMILY_IS(A)
    (void)value;
    (void)arg4;
    (void)arg5;
    (void)flush;
    const int64_t send = entry;
    if (play != 0)
        result = C04242(0u, 4, 0xf5cu, 0xf5cu, 0u, 0u);
    else
        result = Game_SoundCommand14_C04307(0u);
#else
    const int64_t send = flush;
    if (play != 0)
        result = C04242(0u, entry, value, value, arg4, arg5);
    else
        result = Game_SoundCommand14_C04307(0u);
#endif
    if (send != 0)
        result = Game_SoundFlushIOPCommand_C04241(0u);
    return result;
}
#endif
GA2_END_DISC_NS
