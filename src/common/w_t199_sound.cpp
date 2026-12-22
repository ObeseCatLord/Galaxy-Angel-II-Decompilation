// t199: two settings of an object that are passed on to the sound voices: a switch over four channels (C00672) and a
// pair of volumes (C00709).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint32_t lw199s(uint32_t at) { return ::ga2::load<uint32_t>(at); }
    uint64_t sx199s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kChannel199 = 0xfcu, kSource199 = 0xd0u;
#else
    constexpr uint32_t kChannel199 = 0xd4u, kSource199 = 0xa8u;
#endif

    // the volume block of C00709: +0x18 and +0x30 the two voices, +0x40 the word that switches the output off when
    // negative, +0x48 and +0x4c the volumes
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kBlock199 = 0x7800u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBlock199 = 0x8340u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlock199 = 0xd840u;
#else
    constexpr uint32_t kBlock199 = 0xab40u;
#endif

    int32_t half199(uint32_t v) { return static_cast<int32_t>(v + (v >> 31u)) >> 1; }
    int32_t voice199(uint32_t id, uint32_t first, uint32_t second)
    {
        return Game_SoundSetVoicePair_C04228(id, static_cast<int16_t>(first), static_cast<int16_t>(second));
    }
}

// orig zettai 0x1271e8, mugen-1 0x1273d8, mugen-2 0x127268, eigou-1 0x127518, eigou-2 0x1273d8; cluster C00672
// A new value in the first word re-applies the scaled volume pair of each of the four channels (0x48 bytes apart) whose
// word -0x2c has bit 0 set. Frame 0x40: the two outputs at +0 and +4, s0..s3 +0x10..+0x28, ra +0x30.
int32_t Common_SetSoundSwitch_C00672(gptr<void> self, int64_t value)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t current = lw199s(object);
    if (sx199s(current) == static_cast<uint64_t>(value))
        return static_cast<int32_t>(current);
    ::ga2::store<uint32_t>(object, static_cast<uint32_t>(value));
    int32_t result = 0;
    uint32_t channel = object + kChannel199, source = object + kSource199;
    for (int i = 0; i < 4; ++i, channel += 0x48u, source += 0x48u)
    {
        result = static_cast<int32_t>(lw199s(channel - 0x2cu) & 1u);
        if (result == 0)
            continue;
        (void)Common_GetScaledPair(gptr<void>(source), static_cast<int32_t>(lw199s(object)), gptr<int32_t>(frame.addr()),
                                   gptr<int32_t>(frame.addr() + 4u));
        const uint32_t id = lw199s(channel);
        const uint32_t first = lw199s(frame.addr());
        const uint32_t second = lw199s(frame.addr() + 4u);
        result = voice199(id, first, second);
    }
    return result;
}

// orig zettai 0x128958, mugen-1 0x1291a8, mugen-2 0x128ff0, eigou-1 0x129308, eigou-2 0x1291a8; cluster C00709
// A new value in the first word, unless the output is switched off, sets the two voices: with a non-zero value the
// first gets (volume, 0) and the second (0, other volume), with zero each gets half its volume on the left only.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Common_SetStereoSwitch_C00709(gptr<void> self, int64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t current = lw199s(object);
    if (sx199s(current) == static_cast<uint64_t>(value))
        return static_cast<int32_t>(current);
    const uint32_t block = object + kBlock199;
    const int32_t off = static_cast<int32_t>(lw199s(block + 0x40u));
    ::ga2::store<uint32_t>(object, static_cast<uint32_t>(value));
    if (off < 0)
        return off;
    const uint32_t volume = lw199s(block + 0x48u);
    const uint32_t first = lw199s(block + 0x18u);
    const uint32_t other = lw199s(block + 0x4cu);
    const uint32_t second = lw199s(block + 0x30u);
    if (value != 0)
    {
        (void)voice199(first, volume, 0u);
        return voice199(second, 0u, other);
    }
    (void)voice199(first, static_cast<uint32_t>(half199(volume)), 0u);
    return voice199(second, static_cast<uint32_t>(half199(other)), 0u);
}
GA2_END_DISC_NS
