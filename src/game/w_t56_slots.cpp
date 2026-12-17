// Three functions of the game proper (wave t56) that work on the table slot named by the signed bytes of the game holder object
// (kData_GameHolder_t56; a negative byte takes the holder word instead, no slot when that is not positive): the percentage
// reducer of the slot words +0x200 / +0x204 (+0x208) on eigou-1 (C02814) and on mugen-1 / eigou-2 (C07306), and the relink of
// a slot to a selected slot on mugen-1 / eigou-2 (C07311; the eigou-1 form is C02819). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t56.h"
#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The listings' "word - word * percent / 100, at least 0, and the cap word lowered to it": *wordA = max(0, a - a * pct / 100)
    // (mult low 32 bits, signed div1 by 100, subu), *wordB = min(*wordB, *wordA). The divisor 100 is never zero (the break is dead).
    [[maybe_unused]] void reduceByPercent(gptr<void> slot, uint32_t capOff, int32_t percent)
    {
        const int32_t a = field<int32_t>(slot, 0x200);
        const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(percent));
        const int32_t quotient = product / 100;
        int32_t reduced = static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(quotient));
        if (reduced < 0)
            reduced = 0;
        field<int32_t>(slot, 0x200) = reduced;
        const int32_t cap = field<int32_t>(slot, capOff);
        field<int32_t>(slot, capOff) = (cap < reduced) ? cap : reduced;
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c6608; cluster C02814
// The slot of byte 0 (Common_GetIndexedByte2B(self, 0); the table word Game_GetTableWord174 of the holder, or of the holder word
// +0x5fc when the byte is negative, none when that is not positive). With the slot's words +0x3ec non-zero and +0x208 positive,
// the percentage byte 1 reduces the slot word +0x200 (see reduceByPercent) and caps the word +0x208 by it. Returns 0.
uint32_t Game_ReduceSlotWordByPercent_C02814(gptr<void> self)
{
    const int32_t b0 = Common_GetIndexedByte2B(self, 0u);
    const gptr<void> holder(at<uint32_t>(kData_GameHolder_t56));
    uint32_t slot;
    if (b0 >= 0)
        slot = Game_GetTableWord174(holder, b0);
    else
    {
        slot = 0u;
        const int32_t idx = field<int32_t>(holder, 0x5FC);
        if (idx > 0)
            slot = Game_GetTableWord174(holder, idx);
    }
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, 0x3EC) == 0)
        return 0u;
    if (field<int32_t>(s, 0x208) <= 0)
        return 0u;
    const int32_t percent = Common_GetIndexedByte2B(self, 1u);
    reduceByPercent(s, 0x208u, percent);
    return 0u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bfa30, eigou-2 0x001c05c8; cluster C07306
// The mugen-1 / eigou-2 form of Game_ReduceSlotWordByPercent_C02814 (Common_GetIndexedByte2, Game_GetTableWord178, holder word
// +0x554, slot words +0x3bc and +0x204): the percentage byte 1 reduces the slot word +0x200 and caps the word +0x204 by it. Returns 0.
uint32_t Game_ReduceSlotWordByPercent_C07306(gptr<void> self)
{
    const int32_t b0 = Common_GetIndexedByte2(self, 0u);
    const gptr<void> holder(at<uint32_t>(kData_GameHolder_t56));
    uint32_t slot;
    if (b0 >= 0)
        slot = Game_GetTableWord178(holder, b0);
    else
    {
        slot = 0u;
        const int32_t idx = field<int32_t>(holder, 0x554);
        if (idx > 0)
            slot = Game_GetTableWord178(holder, idx);
    }
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, 0x3BC) == 0)
        return 0u;
    if (field<int32_t>(s, 0x204) <= 0)
        return 0u;
    const int32_t percent = Common_GetIndexedByte2(self, 1u);
    reduceByPercent(s, 0x204u, percent);
    return 0u;
}

// orig mugen-1 0x001bfe78, eigou-2 0x001c0a10; cluster C07311
// The mugen-1 / eigou-2 form of Game_RelinkSlotToSelected_C02819: slot A of byte 0 (holder word +0x554 for a negative byte) and,
// for a non-negative byte 1, slot B (Game_GetTableWord178; looked up before A is checked). When A exists with the words +0x3bc
// non-zero and +0x204 positive, is not the entry Game_GetEntryWord340 of the holder gives, and its word +0x340 is not B, A's word
// +0x378 is cleared and Game_SetSelectionLink_C07299(A, 2, B) is called. Returns 0.
uint32_t Game_RelinkSlotToSelected_C07311(gptr<void> self)
{
    const int32_t b0 = Common_GetIndexedByte2(self, 0u);
    const gptr<void> holder(at<uint32_t>(kData_GameHolder_t56));
    uint32_t slotA;
    if (b0 >= 0)
        slotA = Game_GetTableWord178(holder, b0);
    else
    {
        slotA = 0u;
        const int32_t idx = field<int32_t>(holder, 0x554);
        if (idx > 0)
            slotA = Game_GetTableWord178(holder, idx);
    }
    const int32_t b1 = Common_GetIndexedByte2(self, 1u);
    if (b1 < 0)
        return 0u;
    const uint32_t slotB = Game_GetTableWord178(gptr<void>(at<uint32_t>(kData_GameHolder_t56)), b1);
    if (slotA == 0u)
        return 0u;
    const gptr<void> a(slotA);
    if (field<int32_t>(a, 0x3BC) == 0)
        return 0u;
    if (field<int32_t>(a, 0x204) <= 0)
        return 0u;
    if (Game_GetEntryWord340(gptr<void>(at<uint32_t>(kData_GameHolder_t56))) == slotA)
        return 0u;
    if (field<uint32_t>(a, 0x340) == slotB)
        return 0u;
    field<uint32_t>(a, 0x378) = 0u;
    Game_SetSelectionLink_C07299(a, 2, static_cast<int64_t>(static_cast<int32_t>(slotB)));
    return 0u;
}
#endif
GA2_END_DISC_NS
