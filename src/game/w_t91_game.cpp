// Small game-area routines of wave t91 (no symbols, so the names are descriptive): the reset of the sixteen slot objects of a table
// C03924 (a sibling of C03925), the slot header reset C04197, the node-chain push onto the pool free list C01736 (the push of the
// pop C01735), the state-gated projected-items filter C02224 (a sibling of C06925), the release of the two-vector singleton C01870
// (a sibling of C01733), the keyed slot lookup C03463, the int-map payload lookup C03882 and the page step C04160 (a sibling of
// C04159 / C04161). Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t91.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001f5288, mugen-1 0x0020e6c8, mugen-2 0x001f6d40, eigou-1 0x0021acf0, eigou-2 0x0020f428; cluster C03924
// Descriptive name: for each of the sixteen pointers at +0x18 .. +0x54 of self that is not 0, stores -1 at +0x12c of the object
// and then 0 at +0x124; the next pointer is read after those stores.
void Game_ClearSlotObjects_C03924(gptr<void> self)
{
    uint32_t cursor = self.addr + 0x18u;
    uint32_t count = 0u;
    uint32_t slot = at<uint32_t>(cursor);
    do
    {
        cursor += 4u;
        if (slot != 0u)
        {
            field<int32_t>(gptr<void>(slot), 0x12C) = -1;
            field<uint32_t>(gptr<void>(slot), 0x124) = 0u;
        }
        ++count;
        if (count >= 0x10u)
            break;
        slot = at<uint32_t>(cursor);
    } while (true);
}

// orig zettai 0x00205ee8, mugen-1 0x0021f618, mugen-2 0x00207990, eigou-1 0x0022c2d0, eigou-2 0x00220688; cluster C04197
// Descriptive name: clears the words +4, +8 and +0xc, then stores -1 at +0x30 and at +0x10 (in that order).
void Game_ResetSlotHeader_C04197(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0xC) = 0u;
    uint32_t cursor = self.addr + 0x30u;
    int32_t remaining = 1;
    do
    {
        --remaining;
        at<int32_t>(cursor) = -1;
        cursor -= 0x20u;
    } while (remaining >= 0);
}

// orig zettai 0x00165b50, mugen-1 0x00170150, mugen-2 0x001675f0, eigou-1 0x00173e20, eigou-2 0x00170c70; cluster C01736
// Descriptive name: pushes the node chain `node` (links through the word +0x74, a whole register, 0 does nothing) onto the free
// list headed by the word at pool + kFreeHead: the last node of the chain gets the old head as its link and `node` becomes the head.
// The other half of Game_PopFreeNodes_C01735.
void Game_PushFreeNodeChain_C01736(gptr<void> pool, uint64_t node)
{
    // offset of the free-list head word in the pool object
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFreeHead = 0xCCCu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFreeHead = 0xEB8u;
#else
    constexpr uint32_t kFreeHead = 0x814u; // zettai, mugen-2
#endif
    if (node == 0u)
        return;
    const uint32_t first = static_cast<uint32_t>(node);
    uint32_t last = first;
    uint32_t next = field<uint32_t>(gptr<void>(first), 0x74);
    while (next != 0u)
    {
        last = next;
        next = field<uint32_t>(gptr<void>(next), 0x74);
    }
    field<uint32_t>(gptr<void>(last), 0x74) = field<uint32_t>(pool, kFreeHead);
    field<uint32_t>(pool, kFreeHead) = first;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001929a8, eigou-1 0x00198030, eigou-2 0x00193508; cluster C02224
// Descriptive name: only when the word +0x16c of self is 10 (0x14 on eigou-1): Game_FilterProjectedItems_C02338 on the object at
// self + 0x6b0 (+0x790 on eigou-1) with the radius and the other arguments passed through. A sibling of
// Game_FilterProjectedItemsInRange10_C06925 (zettai, mugen-2), which gates on the range base instead.
void Game_FilterProjectedItemsInState_C02224(float radius, gptr<void> self, gptr<uint32_t> items, int32_t count,
                                             gptr<float> bounds, gptr<float> point)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kState = 0x14;
    constexpr uint32_t kObject = 0x790u;
#else
    constexpr int32_t kState = 0xA;
    constexpr uint32_t kObject = 0x6B0u;
#endif
    if (field<int32_t>(self, 0x16C) != kState)
        return;
    Game_FilterProjectedItems_C02338(radius, gptr<void>(self.addr + kObject), items, count, bounds, point);
}
#endif

// orig zettai 0x0016c298, mugen-1 0x00176c58, mugen-2 0x0016dd38, eigou-1 0x0017a918, eigou-2 0x00177778; cluster C01870
// Descriptive name: when the object pointer in the global word is not 0, destroys it (Common_DestroyTwoVectorObject_C00926 with
// flags 3, so it is deleted) and clears the word.
void Game_ReleaseTwoVectorSingleton_C01870()
{
    const uint32_t object = at<uint32_t>(kData_TwoVectorObjectPtr_2ccfac_t91);
    if (object == 0u)
        return;
    (void)Common_DestroyTwoVectorObject_C00926(gptr<void>(object), 3u);
    at<uint32_t>(kData_TwoVectorObjectPtr_2ccfac_t91) = 0u;
}

// orig zettai 0x001d8518, mugen-1 0x001f0b30, mugen-2 0x001d9fc0, eigou-1 0x001fad28, eigou-2 0x001f1710; cluster C03463
// Descriptive name: looks the key (a whole register against the sign-extended word) up in the pointers at self + 0x50, 8 bytes
// apart: the result is the word +0xc of the first object whose word +8 equals it, or -1. A null pointer is skipped; only the first
// kLimit pointers are looked at (3 on zettai and mugen-2, 4 on mugen-1 and eigou-2, 6 on eigou-1).
int32_t Game_LookupSlotValueByKey_C03463(gptr<void> self, int64_t key)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kLimit = 6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int32_t kLimit = 4;
#else
    constexpr int32_t kLimit = 3; // zettai, mugen-2
#endif
    uint32_t cursor = self.addr + 0x50u;
    int32_t count = 0;
    uint32_t entry = at<uint32_t>(cursor);
    for (;;)
    {
        cursor += 8u;
        if (entry != 0u && static_cast<int64_t>(field<int32_t>(gptr<void>(entry), 8)) == key)
            return field<int32_t>(gptr<void>(entry), 0xC);
        ++count;
        if (!(count < kLimit))
            return -1;
        entry = at<uint32_t>(cursor);
    }
}

// orig zettai 0x001f0a18, mugen-1 0x00209e40, mugen-2 0x001f24d0, eigou-1 0x00216468, eigou-2 0x0020aba0; cluster C03882
// Descriptive name: looks the int key (low | high << 16) up with Game_IntMapFindNode_C06599 on the tree object `self` (the key
// goes through a word of the frame); 0 when that returns the header (the word self + 4), else the node + 0x14. The original also
// stores the found node in its own frame (dead stack). Only the low word of the key is stored, so the halves are 32 bit.
gptr<void> Game_FindIntMapPayload_C03882(gptr<void> self, uint32_t low, uint32_t high)
{
    ::ga2::GuestFrame frame(0x20);
    field<uint32_t>(frame.ptr<void>(), 0) = low | (high << 16);
    const gptr<void> node = Game_IntMapFindNode_C06599(self, frame.ptr<const int32_t>());
    field<uint32_t>(frame.ptr<void>(), 4) = node.addr;
    if (node.addr == field<uint32_t>(self, 4))
        return gptr<void>(0u);
    return gptr<void>(node.addr + 0x14u);
}

// orig zettai 0x00203898, mugen-1 0x0021cfc8, mugen-2 0x00205340, eigou-1 0x00229c80, eigou-2 0x0021e038; cluster C04160
// Descriptive name: a sibling of C04159 / C04161: when the page word +0xb8 is below the count +0xb4 (signed), steps +0xb8, clears
// +0xc8, sets +0xc4 to 1 and updates the slot references (Game_UpdateSlotReferences_C04153); otherwise nothing happens.
void Game_NextSlotPage_C04160(gptr<void> self)
{
    const int32_t page = field<int32_t>(self, 0xB8);
    const int32_t count = field<int32_t>(self, 0xB4);
    if (!(page < count))
        return;
    field<int32_t>(self, 0xB8) = page + 1;
    field<uint32_t>(self, 0xC8) = 0u;
    field<uint32_t>(self, 0xC4) = 1u;
    Game_UpdateSlotReferences_C04153(self);
}

GA2_END_DISC_NS
