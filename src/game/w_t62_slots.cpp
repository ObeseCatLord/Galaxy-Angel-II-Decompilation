// Slot routines of the game proper (wave t62) that work on the table slot named by the signed bytes of the script stream
// (Common_GetIndexedByte2B on eigou-1, Common_GetIndexedByte2 elsewhere; a negative byte takes the holder word of
// kData_Holder_t62 instead, no slot when that is not positive): the stream seeks that compare a word with a script byte
// (C02897, C02822 on eigou-1, C07164 on zettai and mugen-2), the Cg start of a table entry (C07141, zettai and mugen-2), the
// percentage reducers of the mugen-1 / eigou-2 slot words (C07304, C07305) and the link of every other slot to the slot of
// byte 0 (C07310, mugen-1 and eigou-2). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t62.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // lw into a 64-bit register: the sign-extended word (the register argument the selection link tests as 64 bits)
    [[maybe_unused]] inline int64_t sext(uint32_t w) { return static_cast<int64_t>(static_cast<int32_t>(w)); }

#if GA2_DISC_IS(EIGOU_1)
    [[maybe_unused]] constexpr uint32_t kHolderIdx = 0x5FC, kAlive = 0x3EC, kCapWord = 0x208;
    inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2B(self, index); }
    [[maybe_unused]] inline uint32_t tableSlot(gptr<void> holder, int32_t idx) { return Game_GetTableWord174(holder, idx); }
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    [[maybe_unused]] constexpr uint32_t kHolderIdx = 0x554, kAlive = 0x3BC, kCapWord = 0x204;
    inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2(self, index); }
    [[maybe_unused]] inline uint32_t tableSlot(gptr<void> holder, int32_t idx) { return Game_GetTableWord178(holder, idx); }
#else // zettai, mugen-2: no slot table here
    inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2(self, index); }
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // The slot of the script byte b0: the table word b0 of the holder when b0 >= 0, else of the holder word at kHolderIdx when
    // that is positive, else none (0). The holder pointer is read once, after the byte.
    [[maybe_unused]] uint32_t slotOfByte0(gptr<void> self)
    {
        const int32_t b0 = scriptByte(self, 0u);
        const gptr<void> holder(at<uint32_t>(kData_Holder_t62));
        if (b0 >= 0)
            return tableSlot(holder, b0);
        uint32_t slot = 0u;
        const int32_t idx = field<int32_t>(holder, kHolderIdx);
        if (idx > 0)
            slot = tableSlot(holder, idx);
        return slot;
    }
#endif

    // The seek of the stream to its first table word (Common_SeekStream(self, Common_GetTableWord(self, 0))).
    [[maybe_unused]] void seekToFirstTableWord(gptr<void> self)
    {
        const gptr<uint32_t> s(self.addr);
        const uint32_t word = Common_GetTableWord(s, 0);
        Common_SeekStream(s, static_cast<int32_t>(word));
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

// orig zettai 0x001be2e0, mugen-1 0x001c1490, mugen-2 0x001bfd80, eigou-1 0x001c8708, eigou-2 0x001c2028; cluster C02897
// The word +0x17c of the object the holder word +0x828 (+0xce0 on mugen-1 and eigou-2, +0xecc on eigou-1) points at is read
// first, then the script byte 0. When they are equal the stream self seeks to its first table word. Returns 0.
uint32_t Game_SeekStreamIfHolderWord17CIsByte0_C02897(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kObject = 0x828;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kObject = 0xECC;
#else
    constexpr uint32_t kObject = 0xCE0;
#endif
    const gptr<void> holder(at<uint32_t>(kData_Holder_t62));
    const gptr<void> object(field<uint32_t>(holder, kObject));
    const int32_t word = field<int32_t>(object, 0x17C);
    const int32_t b0 = scriptByte(self, 0u);
    if (word != b0)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c6ce8; cluster C02822
// The slot of byte 0 (see slotOfByte0). With its word +0x3ec non-zero and +0x208 positive, the slot word that
// Game_GetWord2F4 reads (+0x354 on eigou-1) is compared with the script byte 1 (read afterwards) and the stream self seeks to its
// first table word when they are equal. Returns 0.
uint32_t Game_SeekStreamIfSlotWord354IsByte1_C02822(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kAlive) == 0)
        return 0u;
    if (field<int32_t>(s, kCapWord) <= 0)
        return 0u;
    const int32_t word = static_cast<int32_t>(Game_GetWord2F4(s));
    const int32_t b1 = scriptByte(self, 1u);
    if (word != b1)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bda98, mugen-2 0x001bf538; cluster C07164
// other is a table of words at +0x10, indexed by the script byte 0 (read as the 32-bit scaled index of the listing). With a
// non-zero entry the Cg manager Game_GetWord458(holder) is fetched, the byte read again and the entry of it tested with
// Cg_TestFlagBySelector(mgr, entry, 2); a non-zero result seeks the stream self to its first table word. Returns 0.
uint32_t Game_SeekStreamIfCgFlag2OfTableEntry_C07164(gptr<void> self, gptr<void> other)
{
    const int32_t i0 = scriptByte(self, 0u);
    const uint32_t entry0 = field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i0) << 2)), 0x10);
    if (entry0 == 0u)
        return 0u;
    const uint32_t mgr = Game_GetWord458(gptr<void>(at<uint32_t>(kData_Holder_t62)));
    const int32_t i1 = scriptByte(self, 0u);
    const uint32_t entry1 = field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i1) << 2)), 0x10);
    if (Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(entry1), 2) == 0u)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}

// orig zettai 0x001bc068, mugen-2 0x001bdb08; cluster C07141
// Sets the sixteen words other + 0x70 .. other + 0xac to 1 (from +0xac down), then, with a non-zero entry other[0x10 + 4 * byte 0]
// (read as the 32-bit scaled index of the listing), starts it: Cg_Start(0.0f, Game_GetWord458(holder), entry, 1) with the byte
// and the entry read again after the manager. Returns 0.
uint32_t Game_FillOnesAndStartCgOfTableEntry_C07141(gptr<void> self, gptr<void> other)
{
    for (uint32_t offset = 0xACu; offset >= 0x70u; offset -= 4u)
        field<uint32_t>(other, offset) = 1u;
    const int32_t i0 = scriptByte(self, 0u);
    const uint32_t entry0 = field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i0) << 2)), 0x10);
    if (entry0 == 0u)
        return 0u;
    const uint32_t mgr = Game_GetWord458(gptr<void>(at<uint32_t>(kData_Holder_t62)));
    const int32_t i1 = scriptByte(self, 0u);
    const uint32_t entry1 = field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i1) << 2)), 0x10);
    (void)Cg_Start(0.0f, gptr<void>(mgr), gptr<void>(entry1), 1);
    return 0u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bf8a0, eigou-2 0x001c0438; cluster C07304
// Same slot and guards as Game_ReduceSlotCapByPercentOfWord200_C07303 (word +0x3bc set, +0x204 positive), but the percentage
// (byte 1) of the word +0x20c reduces the word +0x210 (not below 0). Returns 0.
uint32_t Game_ReduceSlotWord210ByPercentOfWord20C_C07304(gptr<void> self)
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
    reduceByPercentOf(s, 0x20Cu, 0x210u, percent);
    return 0u;
}

// orig mugen-1 0x001bf968, eigou-2 0x001c0500; cluster C07305
// As C07304 for the words +0x218 (percentage base) and +0x21c (reduced). Returns 0.
uint32_t Game_ReduceSlotWord21CByPercentOfWord218_C07305(gptr<void> self)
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

// orig mugen-1 0x001bfdb8, eigou-2 0x001c0950; cluster C07310
// The mugen-1 / eigou-2 form of Game_LinkOtherSlotsToSlot_C02818. With a non-negative byte 0, slot A = table word byte 0 of the
// holder (a negative byte does nothing); then for the table words 0..0x4e (the holder read afresh for each) every existing slot B
// != A with the word +0x3bc set and Game_IsWord16COneOrConst equal to 1 gets its word +0x378 cleared and
// Game_SetSelectionLink_C07299(B, 3, A) called. Returns 0.
uint32_t Game_LinkOtherSlotsToSlot_C07310(gptr<void> self)
{
    const int32_t b0 = scriptByte(self, 0u);
    if (b0 < 0)
        return 0u;
    const uint32_t slotA = tableSlot(gptr<void>(at<uint32_t>(kData_Holder_t62)), b0);
    int32_t i = 0;
    do
    {
        const uint32_t slotB = tableSlot(gptr<void>(at<uint32_t>(kData_Holder_t62)), i);
        i = i + 1;
        if (slotB != 0u && field<int32_t>(gptr<void>(slotB), kAlive) != 0 && slotA != slotB)
        {
            if (Game_IsWord16COneOrConst(gptr<void>(slotB)) == 1u)
            {
                field<uint32_t>(gptr<void>(slotB), 0x378) = 0u;
                Game_SetSelectionLink_C07299(gptr<void>(slotB), 3, sext(slotA));
            }
        }
    } while (i < 0x4F);
    return 0u;
}
#endif
GA2_END_DISC_NS
