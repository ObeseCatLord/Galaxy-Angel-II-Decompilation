#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001e7b28, mugen-1 0x00200208, mugen-2 0x001e95d0, eigou-1 0x0020abb0, eigou-2 0x00200e08; cluster C03714
// Hides the selected CG entry (state 0, or while the word +0xC of the pair is 1) or starts it using its color word, sorted-list key and per-state fade duration.
uint32_t Game_UpdateRamblingCgEntry_C03714(gptr<void> self, gptr<void> state)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pairOffset = 0x8Cu;
#else
    constexpr uint32_t pairOffset = 0x88u;
#endif
    const gptr<void> pair = gptr<void>(self.addr + pairOffset);
    const uint32_t manager = field<uint32_t>(pair, 0);
    const uint32_t entry = field<uint32_t>(pair, 4);
    const int32_t stateCode = field<int8_t>(state, 0xB);
    if (stateCode == 0)
    {
        const uint32_t result = Cg_SetVisible(gptr<void>(manager), gptr<void>(entry), 0);
        field<uint32_t>(pair, 0xC) = 0;
        return result;
    }

    const uint32_t color = field<uint32_t>(state, 0xC);
    const uint32_t mode = field<uint32_t>(pair, 0xC);
    const uint32_t duration = stateCode == 1 ? 0x76Cu : 0xFA0u;
    if (mode == 1u)
    {
        const uint32_t result = Cg_SetVisible(gptr<void>(manager), gptr<void>(entry), 0);
        field<uint32_t>(pair, 0xC) = 0;
        return result;
    }

    field<uint32_t>(pair, 0x10) = duration;
    field<float>(pair, 0x14) = ::ga2::floatFromBits(0x3F800000u);
    field<float>(pair, 0x18) = ::ga2::floatFromBits(0x3F800000u);
    field<uint32_t>(pair, 8) = color;
    field<uint32_t>(pair, 0xC) = 2u;
    Common_ReinsertSortedNodeIfAny(gptr<void>(manager), gptr<void>(entry), duration, 0u);
    Cg_SetColor(gptr<void>(manager), gptr<void>(entry), color & 0xFFu, (color >> 8) & 0xFFu,
                (color >> 16) & 0xFFu, color >> 24);
    return Cg_SetVisible(gptr<void>(manager), gptr<void>(entry), 1);
}

GA2_END_DISC_NS
