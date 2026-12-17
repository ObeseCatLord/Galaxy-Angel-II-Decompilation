// Slot routines of the game proper (wave t59) that work on the table slot named by the signed bytes of the script stream
// (Common_GetIndexedByte2B on eigou-1, Common_GetIndexedByte2 on mugen-1 / eigou-2; a negative byte takes the holder word of
// kData_Holder_t59 instead, no slot when that is not positive): the percentage reducers of the slot words (C02811 and
// C07303 reduce the +0x208 / +0x204 word by a percentage of +0x200; C02812 and C02813 do the same for word pairs +0x218 / +0x21c
// and +0x224 / +0x228 on eigou-1), the link of a slot to the slot of byte 1 (C02808) and the link of every other slot to the
// slot of byte 0 (C02818, eigou-1). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t59.h"
#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // lw into a 64-bit register: the sign-extended word (the register arguments the selection link tests as 64 bits)
    [[maybe_unused]] inline int64_t sext(uint32_t w) { return static_cast<int64_t>(static_cast<int32_t>(w)); }

#if GA2_DISC_IS(EIGOU_1)
    [[maybe_unused]] constexpr uint32_t kHolderIdx = 0x5FC, kAlive = 0x3EC, kCapWord = 0x208, kLinkedWord = 0x398;
    inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2B(self, index); }
    inline uint32_t tableSlot(gptr<void> holder, int32_t idx) { return Game_GetTableWord174(holder, idx); }
#else
    [[maybe_unused]] constexpr uint32_t kHolderIdx = 0x554, kAlive = 0x3BC, kCapWord = 0x204, kLinkedWord = 0x378;
    inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2(self, index); }
    inline uint32_t tableSlot(gptr<void> holder, int32_t idx) { return Game_GetTableWord178(holder, idx); }
#endif

    // The slot of the script byte b0: the table word b0 of the holder when b0 >= 0, else of the holder word at kHolderIdx
    // when that is positive, else none (0). The holder pointer is read once, after the byte.
    [[maybe_unused]] uint32_t slotOfByte0(gptr<void> self)
    {
        const int32_t b0 = scriptByte(self, 0u);
        const gptr<void> holder(at<uint32_t>(kData_Holder_t59));
        if (b0 >= 0)
            return tableSlot(holder, b0);
        uint32_t slot = 0u;
        const int32_t idx = field<int32_t>(holder, kHolderIdx);
        if (idx > 0)
            slot = tableSlot(holder, idx);
        return slot;
    }

    // dst = max(0, dst - (src * percent) / 100): mult (low 32 bits of the product), signed div by 100 (the zero-divisor break
    // is dead), subu, negative -> 0 (slti / movn).
    [[maybe_unused]] void reduceByPercentOf(gptr<void> slot, uint32_t srcOff, uint32_t dstOff, int32_t percent)
    {
        const int32_t src = field<int32_t>(slot, srcOff);
        const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(src) * static_cast<uint32_t>(percent));
        const int32_t dst = field<int32_t>(slot, dstOff);
        const int32_t quotient = product / 100;
        int32_t reduced = static_cast<int32_t>(static_cast<uint32_t>(dst) - static_cast<uint32_t>(quotient));
        if (reduced < 0)
            reduced = 0;
        field<int32_t>(slot, dstOff) = reduced;
    }
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c63a8; cluster C02811
// The slot of byte 0 (see slotOfByte0). With its word +0x3ec non-zero and +0x208 positive, the percentage byte 1 reduces the word
// +0x208 by that percentage of the word +0x200 (not below 0). Returns 0.
uint32_t Game_ReduceSlotCapByPercentOfWord200_C02811(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kAlive) == 0)
        return 0u;
    if (field<int32_t>(s, kCapWord) <= 0)
        return 0u;
    const int32_t percent = scriptByte(self, 1u);
    reduceByPercentOf(s, 0x200u, kCapWord, percent);
    return 0u;
}

// orig eigou-1 0x001c6478; cluster C02812
// The same slot and guards as C02811 (word +0x3ec set, +0x208 positive), but the percentage of the word +0x218 reduces the
// word +0x21c. Returns 0.
uint32_t Game_ReduceSlotWord21CByPercentOfWord218_C02812(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kAlive) == 0)
        return 0u;
    if (field<int32_t>(s, kCapWord) <= 0)
        return 0u;
    const int32_t percent = scriptByte(self, 1u);
    reduceByPercentOf(s, 0x218u, 0x21Cu, percent);
    return 0u;
}

// orig eigou-1 0x001c6540; cluster C02813
// As C02812 for the words +0x224 (percentage base) and +0x228 (reduced). Returns 0.
uint32_t Game_ReduceSlotWord228ByPercentOfWord224_C02813(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kAlive) == 0)
        return 0u;
    if (field<int32_t>(s, kCapWord) <= 0)
        return 0u;
    const int32_t percent = scriptByte(self, 1u);
    reduceByPercentOf(s, 0x224u, 0x228u, percent);
    return 0u;
}

// orig eigou-1 0x001c6990; cluster C02818
// With a non-negative byte 0, slot A = table word byte 0 of the holder; then for the table words 0..98 (Game_GetTableWord174
// with the holder read afresh for each) every existing slot B != A with the word +0x3ec set and with Game_IsWord16COneOrConst
// equal to 1 gets its word +0x398 cleared and Game_SetSelectionLink_C02147(B, 3, A, 1, 1) called. A negative byte 0 does
// nothing. Returns 0.
uint32_t Game_LinkOtherSlotsToSlot_C02818(gptr<void> self)
{
    const int32_t b0 = scriptByte(self, 0u);
    if (b0 < 0)
        return 0u;
    const uint32_t slotA = tableSlot(gptr<void>(at<uint32_t>(kData_Holder_t59)), b0);
    int32_t i = 0;
    do
    {
        const uint32_t slotB = tableSlot(gptr<void>(at<uint32_t>(kData_Holder_t59)), i);
        i = i + 1;
        if (slotB != 0u && field<int32_t>(gptr<void>(slotB), kAlive) != 0 && slotA != slotB)
        {
            if (Game_IsWord16COneOrConst(gptr<void>(slotB)) == 1u)
            {
                field<uint32_t>(gptr<void>(slotB), kLinkedWord) = 0u;
                Game_SetSelectionLink_C02147(gptr<void>(slotB), 3, sext(slotA), 1, 1);
            }
        }
    } while (i < 0x63);
    return 0u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bf7d0, eigou-2 0x001c0368; cluster C07303
// The mugen-1 / eigou-2 form of Game_ReduceSlotCapByPercentOfWord200_C02811 (Common_GetIndexedByte2, Game_GetTableWord178,
// holder word +0x554, slot words +0x3bc and +0x204). Returns 0.
uint32_t Game_ReduceSlotCapByPercentOfWord200_C07303(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kAlive) == 0)
        return 0u;
    if (field<int32_t>(s, kCapWord) <= 0)
        return 0u;
    const int32_t percent = scriptByte(self, 1u);
    reduceByPercentOf(s, 0x200u, kCapWord, percent);
    return 0u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bf2f0, eigou-1 0x001c4e28, eigou-2 0x001bfe88; cluster C02808
// Slot A of byte 0 (see slotOfByte0), then, for a non-negative byte 1, slot B (table word byte 1 of the holder; looked up before A is
// checked). With A existing, its word +0x3bc (+0x3ec) non-zero and +0x204 (+0x208) positive, A's word +0x378 (+0x398 on eigou-1) is
// cleared and the selection link of A is set to B with flag 3 (Game_SetSelectionLink_C07299(A, 3, B); on eigou-1
// Game_SetSelectionLink_C02147(A, 3, B, 1, 1)). Returns 0.
uint32_t Game_LinkSlotToSlotOfByte1_C02808(gptr<void> self)
{
    const uint32_t slotA = slotOfByte0(self);
    const int32_t b1 = scriptByte(self, 1u);
    if (b1 < 0)
        return 0u;
    const uint32_t slotB = tableSlot(gptr<void>(at<uint32_t>(kData_Holder_t59)), b1);
    if (slotA == 0u)
        return 0u;
    const gptr<void> a(slotA);
    if (field<int32_t>(a, kAlive) == 0)
        return 0u;
    if (field<int32_t>(a, kCapWord) <= 0)
        return 0u;
    field<uint32_t>(a, kLinkedWord) = 0u;
#if GA2_DISC_IS(EIGOU_1)
    Game_SetSelectionLink_C02147(a, 3, sext(slotB), 1, 1);
#else
    Game_SetSelectionLink_C07299(a, 3, sext(slotB));
#endif
    return 0u;
}
#endif
GA2_END_DISC_NS
