// Small functions of the game proper (wave t87): the random direction wrapper C01720 (mugen-1, eigou-1, eigou-2), the sorted node
// holder initialiser C04177, the scene object sweep C01696 (the same three discs) and the timed transition setter C04199. Names are
// descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/guest.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0016fb88, eigou-1 0x00173858, eigou-2 0x001706a8; cluster C01720
// Tail wrapper of Game_RandomDirection_C01673: the same arguments, except that the fourth (b) is the word at +0x340 of the object
// a2 (+0x360 on eigou-1) and the original fourth argument moves to the fifth (the bias, a 32 bit value). The zettai / mugen-2
// counterpart is C06811, which reads its link itself. Descriptive name.
void Game_RandomDirectionFromLink_C01720(uint32_t unusedA0, gptr<void> out, gptr<void> a, int32_t bias)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLink = 0x360u;
#else
    constexpr uint32_t kLink = 0x340u;
#endif
    const uint32_t b = field<uint32_t>(a, kLink);
    Game_RandomDirection_C01673(unusedA0, out, a, gptr<void>(b), bias);
}
#endif

// orig zettai 0x002047c8, mugen-1 0x0021def8, mugen-2 0x00206270, eigou-1 0x0022abb0, eigou-2 0x0021ef68; cluster C04177
// Initialises a holder of one sorted node: the word +0x10 is `head` (a1), +4 is -1, +0x14 and +0 are 0, then the node is attached
// with the key (a2) through Game_AttachSortedNode_C04179 (a tail call). Descriptive name.
void Game_InitSortedNodeHolder_C04177(gptr<void> self, uint32_t head, uint32_t key)
{
    field<uint32_t>(self, 0x10) = head;
    field<uint32_t>(self, 4) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0) = 0u;
    Game_AttachSortedNode_C04179(self, key);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0016f5a8, eigou-1 0x00173270, eigou-2 0x001700c8; cluster C01696
// For the object slots 1 ..= N of the table at +0x178 of the game object (the word at kData_GamePtr_2cca6c, read again in every
// pass; N is 7 on mugen-1 and eigou-2, 13 on eigou-1): a slot that holds an object whose word +0x3bc is not 0, +0x204 is above 0
// (signed) and +0x174 and +0x378 are 0 gets the reset with (x, its float at +0x194, z) and the phase. Mugen-1 and eigou-2 call
// Game_ResetSceneStateWithVector_C07300, eigou-1 the C02172 form of the same arguments. Per-disc offsets: eigou-1 has +0x3ec,
// +0x208 and +0x398 for the three words above. Descriptive name.
void Game_ResetEligibleSceneObjects_C01696(uint32_t unusedA0, uint32_t phase, float x, float z)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLast = 13u, kOffA = 0x3ECu, kOffB = 0x208u, kOffC = 0x398u;
#else
    constexpr uint32_t kLast = 7u, kOffA = 0x3BCu, kOffB = 0x204u, kOffC = 0x378u;
#endif
    (void)unusedA0;
    uint32_t slot = 1u;
    for (;;)
    {
        const uint32_t game = ::ga2::at<uint32_t>(kData_GamePtr_2cca6c);
        const uint32_t object = ::ga2::at<uint32_t>(game + (slot << 2) + 0x178u);
        if (object != 0u && field<uint32_t>(gptr<void>(object), kOffA) != 0u &&
            static_cast<int32_t>(field<uint32_t>(gptr<void>(object), kOffB)) > 0 &&
            field<uint32_t>(gptr<void>(object), 0x174) == 0u && field<uint32_t>(gptr<void>(object), kOffC) == 0u)
        {
            const float y = field<float>(gptr<void>(object), 0x194);
#if GA2_DISC_IS(EIGOU_1)
            Game_ResetSceneObject_C02172(x, y, z, gptr<void>(object), phase);
#else
            Game_ResetSceneStateWithVector_C07300(gptr<void>(object), phase, x, y, z);
#endif
        }
        if (!(slot < kLast))
            break;
        ++slot;
    }
}
#endif

// orig zettai 0x00206008, mugen-1 0x0021f738, mugen-2 0x00207ab0, eigou-1 0x0022c3f0, eigou-2 0x002207a8; cluster C04199
// Starts a timed transition on the record `self` (its state is the words +0x10 .. +0x4c): `time` (f12) is the new duration, `lead`
// (f13) a second duration and `base` (f14) a float stored at +0x3c; `index` (a1, the whole register is tested for its sign) goes to
// +0x30 and, as an entry index (its low word), to Game_MaxElementExtent_C04194. With time <= 0 the record is reset (+0x34, +0x38,
// +0x4c = 0, +0x10 = -1, +0x30 = index). Otherwise the words +0x30 .. +0x4f are first copied to +0x10 .. +0x2f (four unaligned
// doublewords, all read before they are written); the progress ratio is +0x14 / +0x18 (1 when +0x18 is not above 0), the new +0x14
// is (1 - ratio) * time, +0x18 and +0x38 are `time`, +0x30 is index and +0x34 and +0x4c are 0. Then: with index >= 0 and lead > 0,
// +0x40 = 0, +0x44 = lead, +0x3c = base and +0x48 = extent(self, index) + base; otherwise +0x3c = base and +0x44, +0x48, +0x40 = 0.
// Descriptive name.
void Game_StartTimedTransition_C04199(float time, float lead, float base, gptr<void> self, int64_t index)
{
    if (time <= 0.0f)
    {
        field<uint32_t>(self, 0x34) = 0u;
        field<uint32_t>(self, 0x30) = static_cast<uint32_t>(index);
        field<uint32_t>(self, 0x38) = 0u;
        field<uint32_t>(self, 0x4C) = 0u;
        field<uint32_t>(self, 0x10) = 0xFFFFFFFFu;
    }
    else
    {
        uint8_t copy[32];
        std::memcpy(copy, &field<uint8_t>(self, 0x30), 8);
        std::memcpy(copy + 8, &field<uint8_t>(self, 0x38), 8);
        std::memcpy(copy + 16, &field<uint8_t>(self, 0x40), 8);
        std::memcpy(copy + 24, &field<uint8_t>(self, 0x48), 8);
        std::memcpy(&field<uint8_t>(self, 0x10), copy, 8);
        std::memcpy(&field<uint8_t>(self, 0x18), copy + 8, 8);
        std::memcpy(&field<uint8_t>(self, 0x20), copy + 16, 8);
        std::memcpy(&field<uint8_t>(self, 0x28), copy + 24, 8);
        float ratio = 1.0f;
        const float span = field<float>(self, 0x18);
        if (0.0f < span)
            ratio = ::ga2::fdivS(field<float>(self, 0x14), span);
        field<uint32_t>(self, 0x30) = static_cast<uint32_t>(index);
        const float rest = 1.0f - ratio;
        field<uint32_t>(self, 0x34) = 0u;
        field<float>(self, 0x38) = time;
        field<float>(self, 0x18) = time;
        field<uint32_t>(self, 0x4C) = 0u;
        field<float>(self, 0x14) = rest * time;
    }
    if (index < 0)
    {
        field<float>(self, 0x3C) = base;
    }
    else if (0.0f < lead)
    {
        const float extent = Game_MaxElementExtent_C04194(self, static_cast<uint32_t>(index));
        field<uint32_t>(self, 0x40) = 0u;
        field<float>(self, 0x44) = lead;
        field<float>(self, 0x3C) = base;
        field<float>(self, 0x48) = extent + base;
        return;
    }
    else
    {
        field<float>(self, 0x3C) = base;
    }
    field<uint32_t>(self, 0x44) = 0u;
    field<uint32_t>(self, 0x48) = 0u;
    field<uint32_t>(self, 0x40) = 0u;
}
GA2_END_DISC_NS
