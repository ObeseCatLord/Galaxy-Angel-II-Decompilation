// Slot routines of the game proper (wave t58) that work on the table slot named by the signed bytes of the game holder object
// (kData_GameHolder_t58; a negative byte takes the holder word instead, no slot when that is not positive): the ramp set-up of a
// slot's float words +0x1c0 / +0x1c4 / +0x1c8 (C02809) and the percentage reducers of the slot word pairs +0x218 / +0x21c and
// +0x224 / +0x228 on eigou-1 (C02815, C02816) and +0x20c / +0x210 and +0x218 / +0x21c on mugen-1 / eigou-2 (C07307, C07308); the
// siblings of C02814 / C07306 (w_t56_slots.cpp). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t58.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIdxWord = 0x5FC; // holder word used for a negative byte 0
    constexpr uint32_t kAlive = 0x3EC;   // slot word that must be non-zero
    constexpr uint32_t kHealth = 0x208;  // slot word that must be positive
    inline int32_t slotByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2B(self, index); }
    inline uint32_t tableSlot(gptr<void> holder, int32_t index) { return Game_GetTableWord174(holder, index); }
#else
    constexpr uint32_t kIdxWord = 0x554;
    constexpr uint32_t kAlive = 0x3BC;
    constexpr uint32_t kHealth = 0x204;
    inline int32_t slotByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2(self, index); }
    inline uint32_t tableSlot(gptr<void> holder, int32_t index) { return Game_GetTableWord178(holder, index); }
#endif

    // The slot named by byte 0 of the stream of self (the listings' lookup: the holder's table word of the byte, or of the holder
    // word kIdxWord when the byte is negative and that word is positive, else none).
    uint32_t selectSlot(gptr<void> self)
    {
        const int32_t b0 = slotByte(self, 0u);
        const gptr<void> holder(at<uint32_t>(kData_GameHolder_t58));
        uint32_t slot;
        if (b0 >= 0)
            slot = tableSlot(holder, b0);
        else
        {
            slot = 0u;
            const int32_t idx = field<int32_t>(holder, kIdxWord);
            if (idx > 0)
                slot = tableSlot(holder, idx);
        }
        return slot;
    }

    // The listings' "word - word * percent / 100, at least 0, and the cap word lowered to it" (mult low 32 bits, signed div1 by
    // 100, subu, slti / movn, slt / movz). The divisor 100 is never zero (the break is dead).
    void reduceByPercent(gptr<void> slot, uint32_t wordOff, uint32_t capOff, int32_t percent)
    {
        const int32_t a = field<int32_t>(slot, wordOff);
        const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(percent));
        const int32_t quotient = product / 100;
        int32_t reduced = static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(quotient));
        if (reduced < 0)
            reduced = 0;
        field<int32_t>(slot, wordOff) = reduced;
        const int32_t cap = field<int32_t>(slot, capOff);
        field<int32_t>(slot, capOff) = (cap < reduced) ? cap : reduced;
    }

    // Slot lookup, the two guard words (kAlive non-zero, kHealth positive), the percentage byte 1, then the reduction. Returns 0.
    uint32_t reduceSlotWords(gptr<void> self, uint32_t wordOff, uint32_t capOff)
    {
        const uint32_t slot = selectSlot(self);
        if (slot == 0u)
            return 0u;
        const gptr<void> s(slot);
        if (field<int32_t>(s, kAlive) == 0)
            return 0u;
        if (field<int32_t>(s, kHealth) <= 0)
            return 0u;
        const int32_t percent = slotByte(self, 1u);
        reduceByPercent(s, wordOff, capOff, percent);
        return 0u;
    }
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bf3b0, eigou-1 0x001c4ef0, eigou-2 0x001bff48; cluster C02809
// The slot of byte 0 (see selectSlot) gets a ramp from two table floats (Common_GetTableFloat of self, index 0
// = target, index 1 = duration), when its words kAlive (+0x3bc; +0x3ec on eigou-1) is non-zero and kHealth (+0x204; +0x208) is
// positive: with a positive duration the target goes to the slot float +0x1c4 and (target - float +0x1c0) / duration to +0x1c8;
// otherwise +0x1c8 is cleared and the target goes to +0x1c0 and +0x1c4. Returns 0.
uint32_t Game_StartSlotRamp_C02809(gptr<void> self)
{
    // the listing's order: the byte 0, the two floats, then the table word of the byte (no fallback for a negative byte)
    const int32_t b0 = slotByte(self, 0u);
    const float target = Common_GetTableFloat(gptr<uint32_t>(self.addr), 0);
    const float duration = Common_GetTableFloat(gptr<uint32_t>(self.addr), 1);
    const gptr<void> holder(at<uint32_t>(kData_GameHolder_t58));
    const uint32_t slot = tableSlot(holder, b0);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kAlive) == 0)
        return 0u;
    if (field<int32_t>(s, kHealth) <= 0)
        return 0u;
    if (0.0f < duration)
    {
        const float current = field<float>(s, 0x1C0);
        field<float>(s, 0x1C4) = target;
        field<float>(s, 0x1C8) = ::ga2::fdivS(target - current, duration);
    }
    else
    {
        field<uint32_t>(s, 0x1C8) = 0u;
        field<float>(s, 0x1C0) = target;
        field<float>(s, 0x1C4) = target;
    }
    return 0u;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c66e8; cluster C02815
// The eigou-1 sibling of Game_ReduceSlotWordByPercent_C02814 on the slot words +0x218 (reduced) and +0x21c (capped by it).
// Returns 0.
uint32_t Game_ReduceSlotWordByPercent_C02815(gptr<void> self)
{
    return reduceSlotWords(self, 0x218u, 0x21Cu);
}

// orig eigou-1 0x001c67c0; cluster C02816
// The same on the slot words +0x224 (reduced) and +0x228 (capped by it). Returns 0.
uint32_t Game_ReduceSlotWordByPercent_C02816(gptr<void> self)
{
    return reduceSlotWords(self, 0x224u, 0x228u);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bfb10, eigou-2 0x001c06a8; cluster C07307
// The mugen-1 / eigou-2 sibling of Game_ReduceSlotWordByPercent_C07306 on the slot words +0x20c (reduced) and +0x210 (capped by
// it). Returns 0.
uint32_t Game_ReduceSlotWordByPercent_C07307(gptr<void> self)
{
    return reduceSlotWords(self, 0x20Cu, 0x210u);
}

// orig mugen-1 0x001bfbe8, eigou-2 0x001c0780; cluster C07308
// The same on the slot words +0x218 (reduced) and +0x21c (capped by it). Returns 0.
uint32_t Game_ReduceSlotWordByPercent_C07308(gptr<void> self)
{
    return reduceSlotWords(self, 0x218u, 0x21Cu);
}
#endif
GA2_END_DISC_NS
