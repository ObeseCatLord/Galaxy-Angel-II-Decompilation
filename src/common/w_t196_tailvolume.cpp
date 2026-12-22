// Wave t196, common: setting the volume pair of the two voices kept at the tail of a 64 KiB sound object (the neighbour of
// C00702 and C00703). Name descriptive.
#include "ga2gen.h"

#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x001283e0, mugen-2 0x00128270, eigou-1 0x00128540, eigou-2 0x001283e0; cluster C00688 (no zettai)
//
// The tail block around the flag word F: F-0x60 and F-0x48 the two voice ids, F-0x30..F-0x24 the previous pairs, F-0x20,
// F-0x1c the target pair, F-0x14, F-0x10, F-0xc the deferred fade state, F-4 the deferred time, F+4 the elapsed time, F+8
// the fade time. A negative time counts as 0.
//
// The listing holds a second, unreferenced routine after this one (+0x248); it is not part of this function and stays
// recompiled.
void Common_SetTailVolume_C00688(gptr<void> self, int32_t first, int32_t second, float time)
{
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFlags = 0x83b8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlags = 0xd8b8u;
#else
    constexpr uint32_t kFlags = 0xabb8u;
#endif
    const uint32_t object = self.addr;
    const uint32_t flags = object + kFlags;
    if (time < 0.0f)
        time = 0.0f;
    const auto a = static_cast<uint32_t>(first), b = static_cast<uint32_t>(second);
    if ((::ga2::load<uint32_t>(flags) & 1u) != 0u)
    { // busy: remembered for later, unless that was turned off
        if (::ga2::load<int32_t>(flags - 0x14u) < 0)
            return;
        ::ga2::store<float>(flags - 4u, time);
        ::ga2::store<uint32_t>(flags - 0x10u, a);
        ::ga2::store<uint32_t>(flags - 0xcu, b);
        return;
    }
    if (Common_WordTailNonNegative(self) == 0u)
        return;
    if (0.0f < time)
    { // fade from the previous pair
        const uint32_t word = ::ga2::load<uint32_t>(flags);
        const uint32_t oldFirst = ::ga2::load<uint32_t>(flags - 0x30u);
        const uint32_t oldSecond = ::ga2::load<uint32_t>(flags - 0x2cu);
        ::ga2::store<uint32_t>(flags, word | 2u);
        ::ga2::store<uint32_t>(flags - 0x28u, oldFirst);
        ::ga2::store<uint32_t>(flags - 0x24u, oldSecond);
        ::ga2::store<uint32_t>(flags - 0x20u, a);
        ::ga2::store<uint32_t>(flags - 0x1cu, b);
        ::ga2::store<float>(flags + 4u, 0.0f);
        ::ga2::store<float>(flags + 8u, time);
        return;
    }
    const uint32_t separate = ::ga2::load<uint32_t>(object);
    ::ga2::store<float>(flags + 4u, 0.0f);
    ::ga2::store<uint32_t>(flags - 0x20u, a);
    ::ga2::store<uint32_t>(flags - 0x28u, a);
    ::ga2::store<uint32_t>(flags - 0x30u, a);
    ::ga2::store<uint32_t>(flags - 0x1cu, b);
    ::ga2::store<uint32_t>(flags - 0x24u, b);
    ::ga2::store<uint32_t>(flags - 0x2cu, b);
    ::ga2::store<float>(flags + 8u, 0.0f);
    ::ga2::store<uint32_t>(flags, 0u);
    const uint32_t voice = ::ga2::load<uint32_t>(flags - 0x60u);
    const uint32_t other = ::ga2::load<uint32_t>(flags - 0x48u);
    if (separate != 0u)
    {
        (void)Game_SoundSetVoicePair_C04228(voice, static_cast<int16_t>(first), 0);
        (void)Game_SoundSetVoicePair_C04228(other, 0, static_cast<int16_t>(second));
    }
    else
    { // each voice alone on the first side with half its volume (truncated towards 0)
        (void)Game_SoundSetVoicePair_C04228(voice, static_cast<int16_t>(static_cast<int32_t>(a + (a >> 31)) >> 1), 0);
        (void)Game_SoundSetVoicePair_C04228(other, static_cast<int16_t>(static_cast<int32_t>(b + (b >> 31)) >> 1), 0);
    }
}
#endif
GA2_END_DISC_NS
