// Slot routines of the game proper (wave t65): three per-disc copies of the "slot named by the first indexed byte of self" family
// (C02792, C02799, C02825; see w_t45_small.cpp for C02826 of the same family) and the loop that links the five slots of the game
// holder (C06820). Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's
// instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t65.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHolderIndexOffset = 0x5FCu, kHolderCurrentOffset = 0x5C4u;
#else
    constexpr uint32_t kHolderIndexOffset = 0x554u, kHolderCurrentOffset = 0x524u; // mugen-1, eigou-2
#endif

    // The first lines of C02792 / C02799: the signed byte Common_GetIndexedByte2(self, 0) (the eigou-1 copy
    // Common_GetIndexedByte2B) names a slot of the game holder's table; a negative byte takes the holder word +0x554 (+0x5fc on
    // eigou-1) instead, and no slot when that is not positive. Returns the slot (0 for none).
    uint32_t slotOfFirstByte(gptr<void> self)
    {
#if GA2_DISC_IS(EIGOU_1)
        const int32_t byte = Common_GetIndexedByte2B(self, 0u);
#else
        const int32_t byte = Common_GetIndexedByte2(self, 0u);
#endif
        const gptr<void> holder(at<uint32_t>(kData_Holder_t65));
        int32_t index = byte;
        if (byte < 0)
        {
            index = field<int32_t>(holder, kHolderIndexOffset);
            if (index <= 0)
                return 0u;
        }
#if GA2_DISC_IS(EIGOU_1)
        return Game_GetTableWord174(holder, index);
#else
        return Game_GetTableWord178(holder, index);
#endif
    }
}

// orig mugen-1 0x001be3d0, eigou-1 0x001c3ef8, eigou-2 0x001bef68; cluster C02792
// The slot named by the first indexed byte of self (see slotOfFirstByte) must exist, have a non-zero word +0x3bc (+0x3ec on
// eigou-1), a positive word +0x204 (+0x208) and be the slot the word +0x28 of the holder's record (holder word +0x524, +0x5c4 on
// eigou-1; the holder is read again) names; then self is sought to its first table word (Common_SeekStream(self,
// Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamIfSlotIsCurrent_C02792(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x3ECu, kCount = 0x208u;
#else
    constexpr uint32_t kFlag = 0x3BCu, kCount = 0x204u;
#endif
    const uint32_t slot = slotOfFirstByte(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kFlag) == 0)
        return 0u;
    if (field<int32_t>(s, kCount) <= 0)
        return 0u;
    const gptr<void> holder(at<uint32_t>(kData_Holder_t65));
    const gptr<void> record(field<uint32_t>(holder, kHolderCurrentOffset));
    if (slot != field<uint32_t>(record, 0x28))
        return 0u;
    const gptr<uint32_t> stream(self.addr);
    Common_SeekStream(stream, static_cast<int32_t>(Common_GetTableWord(stream, 0)));
    return 0u;
}

// orig mugen-1 0x001be988, eigou-1 0x001c44b0, eigou-2 0x001bf520; cluster C02799
// Same lookup as C02792 (the slot of the first indexed byte); the slot needs a non-zero word +0x3bc (+0x3ec on eigou-1), a
// positive word +0x204 (+0x208) and the word +0x218 not above the word +0x21c (+0x224 / +0x228 on eigou-1); then self is sought to
// its first table word (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamIfSlotProgressReached_C02799(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x3ECu, kCount = 0x208u, kLow = 0x224u, kHigh = 0x228u;
#else
    constexpr uint32_t kFlag = 0x3BCu, kCount = 0x204u, kLow = 0x218u, kHigh = 0x21Cu;
#endif
    const uint32_t slot = slotOfFirstByte(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kFlag) == 0)
        return 0u;
    if (field<int32_t>(s, kCount) <= 0)
        return 0u;
    const int32_t low = field<int32_t>(s, kLow);
    const int32_t high = field<int32_t>(s, kHigh);
    if (high < low) // slt v0, high, low
        return 0u;
    const gptr<uint32_t> stream(self.addr);
    Common_SeekStream(stream, static_cast<int32_t>(Common_GetTableWord(stream, 0)));
    return 0u;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c6f20; cluster C02825
// The slot named by Common_GetIndexedByte2B(self, 0) (a negative byte takes the holder word +0x5f4, no slot when that is not
// positive; Game_GetTableWord174 of the holder) needs a non-zero word +0x3ec and a positive word +0x208; then its word +0x17c gains
// the bits Common_GetByte2OfTableAtWord8(self, 1) (read after the call). Returns 0.
uint32_t Game_OrSlotFlagsFromTableByte_C02825(gptr<void> self)
{
    const int32_t byte = Common_GetIndexedByte2B(self, 0u);
    const gptr<void> holder(at<uint32_t>(kData_Holder_t65));
    uint32_t slot = 0u;
    int32_t index = byte;
    bool call = true;
    if (byte < 0)
    {
        index = field<int32_t>(holder, 0x5F4u);
        call = index > 0;
    }
    if (call)
        slot = Game_GetTableWord174(holder, index);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, 0x3ECu) == 0)
        return 0u;
    if (field<int32_t>(s, 0x208u) <= 0)
        return 0u;
    const uint32_t bits = Common_GetByte2OfTableAtWord8(self, 1);
    field<uint32_t>(s, 0x17Cu) = field<uint32_t>(s, 0x17Cu) | bits;
    return 0u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00165260, mugen-2 0x00166d00; cluster C06820
// For i = 1 .. 5 the slot word i of the table at +0x174 of the game holder (kData_Holder_t65; read again every turn) is taken; a
// slot with a non-zero word +0x364 and a zero word +0x338 gets Game_SetSelectionLink_C06890(slot, flag, target). With flag 3 the
// slot that is the target itself is skipped. flag is the low word of a1 (the listing stores and reloads it as a word), target a
// whole 64-bit register (compared with the sign-extended slot word).
void Game_SetSelectionLinkOnSlots_C06820(gptr<void> self, int32_t flag, int64_t target)
{
    (void)self;
    for (int32_t i = 1; i <= 5; ++i)
    {
        const gptr<void> holder(at<uint32_t>(kData_Holder_t65));
        const uint32_t slot = field<uint32_t>(holder, 0x174u + static_cast<uint32_t>(i) * 4u);
        if (slot == 0u)
            continue;
        const gptr<void> s(slot);
        if (field<int32_t>(s, 0x364u) == 0)
            continue;
        if (field<int32_t>(s, 0x338u) != 0)
            continue;
        if (flag == 3)
        {
            if (static_cast<int64_t>(static_cast<int32_t>(slot)) == target)
                continue;
        }
        Game_SetSelectionLink_C06890(s, flag, target);
    }
}
#endif
GA2_END_DISC_NS
