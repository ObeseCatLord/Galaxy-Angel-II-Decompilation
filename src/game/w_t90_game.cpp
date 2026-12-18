// Wave t90, small game routines: the six slot table lookups of the eigou-1 only pair C03467 / C03478, the file cache pair
// singleton C03241, the child count check C04006. Names are descriptive (no symbols); every number that differs between the
// discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t90.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001faf30; cluster C03467
// descriptive name: the object holds six slots of 8 bytes from +0x50 (the pointer is the first word of a slot). The first slot
// (in order) whose pointer is not 0 and whose word +8 equals key (the sign-extended word against the whole register) gets its
// word +0x70 set to 1; nothing happens when none matches. (The original's first load of +0x50 is dead.)
void Game_MarkSlotByKey_C03467(gptr<void> self, int64_t key)
{
    for (int32_t index = 0; index < 6; ++index)
    {
        const uint32_t entry = field<uint32_t>(self, 0x50u + static_cast<uint32_t>(index) * 8u);
        if (entry == 0u)
            continue;
        if (static_cast<int64_t>(field<int32_t>(gptr<void>(entry), 8)) != key)
            continue;
        field<uint32_t>(gptr<void>(entry), 0x70) = 1u;
        return;
    }
}

// orig eigou-1 0x001fb4a8; cluster C03478
// descriptive name: the same slot search as Game_MarkSlotByKey_C03467. On a match the floats +0x1c and +0x20 of the slot's
// object are stored to *outA and *outB (bit copies) and 1 is returned; otherwise 0.
int32_t Game_GetSlotPairByKey_C03478(gptr<void> self, int64_t key, gptr<float> outA, gptr<float> outB)
{
    int32_t found = -1;
    for (int32_t index = 0; index < 6; ++index)
    {
        const uint32_t entry = field<uint32_t>(self, 0x50u + static_cast<uint32_t>(index) * 8u);
        if (entry != 0u && static_cast<int64_t>(field<int32_t>(gptr<void>(entry), 8)) == key)
        {
            found = index;
            break;
        }
    }
    if (found < 0)
        return 0;
    const uint32_t object = field<uint32_t>(self, 0x50u + static_cast<uint32_t>(found) * 8u);
    field<uint32_t>(gptr<void>(outA.addr), 0) = field<uint32_t>(gptr<void>(object), 0x1C);
    field<uint32_t>(gptr<void>(outB.addr), 0) = field<uint32_t>(gptr<void>(object), 0x20);
    return 1;
}
#endif

// orig zettai 0x001cc328, mugen-1 0x001e3e30, mugen-2 0x001cddc8, eigou-1 0x001edd70, eigou-2 0x001e4a10; cluster C03241
// descriptive name: creates the file cache pair singleton on first use: when the pointer word kData_Word_2cd9a8_t90 is 0 an 8 byte
// block is taken from the default heap (C00059), filled by Game_AllocFileCachePair_C03243 and stored to the word.
void Game_EnsureFileCachePair_C03241()
{
    if (at<int32_t>(kData_Word_2cd9a8_t90) == 0)
    {
        const gptr<void> block = C00059(8u);
        Game_AllocFileCachePair_C03243(block);
        at<uint32_t>(kData_Word_2cd9a8_t90) = block.addr;
    }
}

// orig zettai 0x001fba40, mugen-1 0x00214ff0, mugen-2 0x001fd4e8, eigou-1 0x00221968, eigou-2 0x00215d50; cluster C04006
// descriptive name: the list at the word +4 (a circular list, Common_ListNodeAt / Common_ListNextOrNull) is walked from its first
// to its last node (count = Game_GetWord18, signed; nothing is walked for 0 or less). Per node by the halfword +0xa: 1 adds the
// signed halfword at the per-disc offset (+0x5e zettai / mugen-2, +0x6a mugen-1 / eigou-2, +0x9e eigou-1), 0 adds 0, 2 and 3 add 1,
// everything above adds 0. When the sum differs from the word +0x10, Game_WalkChildListFlagged_C04538 runs on the list.
void Game_CheckListValueSum_C04006(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kValueOffset = 0x9Eu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kValueOffset = 0x6Au;
#else
    constexpr uint32_t kValueOffset = 0x5Eu;
#endif
    int32_t sum = 0;
    const int32_t count = static_cast<int32_t>(Game_GetWord18(gptr<void>(field<uint32_t>(self, 4))));
    if (count > 0)
    {
        gptr<void> node = Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4)), 0u);
        const gptr<void> last = Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4)), static_cast<uint32_t>(count) - 1u);
        for (;;)
        {
            const uint16_t kind = field<uint16_t>(node, 0xA);
            int32_t add;
            if (kind == 1u)
                add = field<int16_t>(node, kValueOffset);
            else if (kind == 0u)
                add = 0;
            else if (kind < 4u)
                add = 1;
            else
                add = 0;
            sum = static_cast<int32_t>(static_cast<uint32_t>(sum) + static_cast<uint32_t>(add));
            if (node.addr == last.addr)
                break;
            node = Common_ListNextOrNull(gptr<void>(field<uint32_t>(self, 4)), gptr<gptr<void>>(node.addr));
        }
    }
    if (sum != field<int32_t>(self, 0x10))
        Game_WalkChildListFlagged_C04538(gptr<void>(field<uint32_t>(self, 4)));
}
GA2_END_DISC_NS
