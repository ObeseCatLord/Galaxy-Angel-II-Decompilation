// Wave t45, game: the angle set-up of a slot ring (cluster C01298). Families: A = zettai + mugen-2, B = mugen-1 + eigou-2, C = eigou-1.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0014d740, mugen-1 0x00150c68, mugen-2 0x0014dfa8, eigou-1 0x001524d8, eigou-2 0x00151880; cluster C01298
// descriptive name: the table of ids at self + 0xe0 (0xf0, 0x100 on eigou-1) has count words (word +0x15c, +0x184, +0x194 on eigou-1).
// The first index i whose id equals key (a 64 bit register against the sign extended word) is stored (+0x174; +0x19c, +0x1ac),
// the word before it (+0x170, +0x198, +0x1a8) cleared, and the angle -i * 2pi / count (single precision, 2pi = 0x40c90fda) is
// wrapped into [0, 2pi] by repeated adds and subtracts and stored at the angle word (+0x160, +0x188, +0x198) and the two words
// after it (+0x164, +0x168 and so on) with 1.0f stored between (+0x16c, ...). With flag (a 64 bit register) zero the slot
// refresh function of the family is called with self: C06762 (zettai, mugen-2), C07287 (mugen-1, eigou-2), C01279 (eigou-1).
// Nothing is changed when the count is not positive or no id matches.
void Game_SetSlotAngle_C01298(gptr<void> self, int64_t key, int64_t flag)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kCount = 0x194u, kIds = 0x100u, kIndex = 0x1acu, kClear = 0x1a8u, kAngle = 0x198u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kCount = 0x184u, kIds = 0xf0u, kIndex = 0x19cu, kClear = 0x198u, kAngle = 0x188u;
#else
    constexpr uint32_t kCount = 0x15cu, kIds = 0xe0u, kIndex = 0x174u, kClear = 0x170u, kAngle = 0x160u;
#endif
    const int32_t count = field<int32_t>(self, kCount);
    if (count <= 0)
        return;
    const float twoPi = ::ga2::floatFromBits(0x40c90fdau);
    int32_t i = 0;
    for (;;)
    {
        if (static_cast<int64_t>(field<int32_t>(self, kIds + static_cast<uint32_t>(i) * 4u)) == key)
            break;
        i += 1;
        if (!(i < count))
            return;
    }
    const float fCount = static_cast<float>(count);
    const float fNeg = static_cast<float>(static_cast<int32_t>(0u - static_cast<uint32_t>(i)));
    field<int32_t>(self, kIndex) = i;
    float f = fNeg * twoPi;
    f = ::ga2::fdivS(f, fCount);
    field<uint32_t>(self, kClear) = 0u;
    if (f < 0.0f)
    {
        do
        {
            f = f + twoPi;
        } while (f < 0.0f);
    }
    if (twoPi < f) // UNVERIFIED: after one add the angle -i * 2pi / count (i < count) is already within [0, 2pi]
    {
        do
        {
            f = f - twoPi;
        } while (twoPi < f);
    }
    field<float>(self, kAngle) = f;
    field<float>(self, kAngle + 0xcu) = 1.0f;
    field<float>(self, kAngle + 4u) = f;
    field<float>(self, kAngle + 8u) = f;
    if (flag != 0)
        return;
#if GA2_FAMILY_IS(C)
    Game_RefreshEntryReference_C01279(self);
#elif GA2_FAMILY_IS(B)
    Game_LoadAxisScalesForSlot_C07287(self);
#else
    Game_RefreshSlotDisplay_C06762(self);
#endif
}
GA2_END_DISC_NS
