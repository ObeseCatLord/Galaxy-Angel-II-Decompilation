// Small game-area routines of wave t86 (no symbols, so the names are descriptive): the reset of the sixteen slot objects of a
// table C03925, the parent-chain search for a node of kind 0x9d C01879, the empty range walk C02214, the release of the tree
// vector singleton C01733 and the target step of the gauge at +0x3c / +0x44 C01215. Every number that differs between the discs
// is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t86.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / lw) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x001f52c8, mugen-1 0x0020e708, mugen-2 0x001f6d80, eigou-1 0x0021ad30, eigou-2 0x0020f468; cluster C03925
// Descriptive name: for each of the sixteen pointers at +0x18 .. +0x54 of self that is not 0, stores 0 (the float zero bits, swc1)
// at +0x128 of the object and then 1 at +0x124; the next pointer is read after those stores.
void Game_ResetSlotObjects_C03925(gptr<void> self)
{
    uint32_t cursor = self.addr + 0x18u;
    uint32_t count = 0u;
    uint64_t slot = widen(at<uint32_t>(cursor));
    do
    {
        cursor += 4u;
        if (static_cast<uint32_t>(slot) != 0u)
        {
            field<uint32_t>(gptr<void>(static_cast<uint32_t>(slot)), 0x128u) = 0u;
            field<uint32_t>(gptr<void>(static_cast<uint32_t>(slot)), 0x124u) = 1u;
        }
        ++count;
        if (count >= 0x10u)
            break;
        slot = widen(at<uint32_t>(cursor));
    } while (true);
}

// orig zettai 0x0016c4f8, mugen-1 0x00176ef0, mugen-2 0x0016df98, eigou-1 0x0017abb0, eigou-2 0x00177a10; cluster C01879
// Descriptive name: returns the first node of the chain that starts at the word +0x10 of `node` (and follows the word +0 of every
// node) whose word +0x34 is 0x9d, or 0 when there is none or `node` (a whole register) is 0.
gptr<void> Game_FindLinkedNodeOfKind9D_C01879(uint64_t node)
{
    if (node == 0u)
        return gptr<void>(0u);
    uint32_t current = field<uint32_t>(gptr<void>(static_cast<uint32_t>(node)), 0x10u);
    if (current == 0u)
        return gptr<void>(0u);
    if (field<uint32_t>(gptr<void>(current), 0x34u) == 0x9Du)
        return gptr<void>(current);
    for (;;)
    {
        current = field<uint32_t>(gptr<void>(current), 0u);
        if (current == 0u)
            return gptr<void>(0u);
        if (field<uint32_t>(gptr<void>(current), 0x34u) == 0x9Du)
            return gptr<void>(current);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00192708, eigou-1 0x00197d90, eigou-2 0x00193268; cluster C02214 (absent on zettai and mugen-2)
// Descriptive name: reads the word range [+4, +8) of the member at +0x390 (+0x3c0 on eigou-1) and steps through it four bytes at a
// time (once to look at the end, once again) without touching anything; the loops compare the sign-extended words and wrap in
// 32 bits like the addiu. Returns the end word (v0).
int32_t Game_WalkWordRange_C02214(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMember = 0x3C0u;
#else
    constexpr uint32_t kMember = 0x390u;
#endif
    const uint32_t member = self.addr + kMember;
    uint64_t a1 = widen(at<uint32_t>(member + 4u));
    uint64_t v0 = widen(at<uint32_t>(member + 8u));
    if (a1 != v0)
    {
        const uint64_t a3 = v0;
        a1 = widen(static_cast<uint32_t>(a1) + 4u);
        while (a1 != a3)
            a1 = widen(static_cast<uint32_t>(a1) + 4u);
    }
    const uint64_t v1 = widen(at<uint32_t>(member + 8u));
    v0 = widen(at<uint32_t>(member + 4u));
    if (v0 != v1)
    {
        v0 = widen(static_cast<uint32_t>(v0) + 4u);
        while (v0 != v1)
            v0 = widen(static_cast<uint32_t>(v0) + 4u);
    }
    return static_cast<int32_t>(v0);
}
#endif

// orig zettai 0x00165a88, mugen-1 0x00170088, mugen-2 0x00167528, eigou-1 0x00173d58, eigou-2 0x00170ba8; cluster C01733
// Descriptive name: when the object pointer in the global word is not 0, destroys it (Game_DestroyTreeVectorObject_C01807 with
// flags 3, so it is deleted) and clears the word.
void Game_ReleaseTreeVectorSingleton_C01733()
{
    const uint32_t object = at<uint32_t>(kData_TreeVectorObjectPtr_2cca70);
    if (object == 0u)
        return;
    Game_DestroyTreeVectorObject_C01807(gptr<void>(object), 3u);
    at<uint32_t>(kData_TreeVectorObjectPtr_2cca70) = 0u;
}

// orig zettai 0x001477c8, mugen-1 0x0014a540, mugen-2 0x00148070, eigou-1 0x0014b870, eigou-2 0x0014b108; cluster C01215
// Descriptive name: moves the word `current` toward the word `target` (signed): a target below it is taken at once, one at
// least `margin` above it is followed to target - (margin - 1), one in between leaves everything alone. Then, with `force` (a whole
// register) set, the four float words after `current` are written (+0x54 of the zettai layout gets 0.25f first, then +0x48, +0x4c and
// +0x50 the float of current * factor) and Game_LayoutRowSlots_C01220(self) runs; without it +0x48 is copied to +0x50, +0x54 is
// cleared and +0x4c gets the float of current * factor. (zettai and mugen-2: target +0x3c, current +0x44, margin 7, factor 50;
// mugen-1 and eigou-2: +0xbc / +0xc4, margin 4, factor 46; eigou-1: +0xdc / +0xe4, margin 4, factor 46. The listing's shift and
// add chain is current * 50 (current * 46) in 32 bits.)
void Game_StepGaugeTarget_C01215(gptr<void> self, uint64_t force)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTarget = 0x3Cu, kCurrent = 0x44u, kMargin = 7u, kBack = 0x6u, kFactor = 50u;
    constexpr uint32_t kFloat0 = 0x48u, kFloat1 = 0x4Cu, kFloat2 = 0x50u, kFloat3 = 0x54u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTarget = 0xDCu, kCurrent = 0xE4u, kMargin = 4u, kBack = 0x3u, kFactor = 46u;
    constexpr uint32_t kFloat0 = 0xE8u, kFloat1 = 0xECu, kFloat2 = 0xF0u, kFloat3 = 0xF4u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kTarget = 0xBCu, kCurrent = 0xC4u, kMargin = 4u, kBack = 0x3u, kFactor = 46u;
    constexpr uint32_t kFloat0 = 0xC8u, kFloat1 = 0xCCu, kFloat2 = 0xD0u, kFloat3 = 0xD4u;
#endif
    const int32_t target = field<int32_t>(self, kTarget);
    const int32_t current = field<int32_t>(self, kCurrent);
    const int32_t limit = static_cast<int32_t>(static_cast<uint32_t>(current) + kMargin);
    if (target < current)
    {
        field<int32_t>(self, kCurrent) = target;
    }
    else
    {
        if (target < limit)
            return;
        field<int32_t>(self, kCurrent) = static_cast<int32_t>(static_cast<uint32_t>(target) - kBack);
    }
    if (force != 0u)
    {
        const uint32_t now = field<uint32_t>(self, kCurrent);
        field<uint32_t>(self, kFloat3) = 0x3E800000u;
        const float value = static_cast<float>(static_cast<int32_t>(now * kFactor));
        field<float>(self, kFloat0) = value;
        field<float>(self, kFloat1) = value;
        field<float>(self, kFloat2) = value;
        Game_LayoutRowSlots_C01220(self);
        return;
    }
    const uint32_t now = field<uint32_t>(self, kCurrent);
    const uint32_t held = field<uint32_t>(self, kFloat0);
    field<uint32_t>(self, kFloat3) = 0u;
    field<uint32_t>(self, kFloat2) = held;
    field<float>(self, kFloat1) = static_cast<float>(static_cast<int32_t>(now * kFactor));
}
GA2_END_DISC_NS
