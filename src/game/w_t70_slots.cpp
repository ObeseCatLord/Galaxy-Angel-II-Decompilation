// Slot routines of the game proper (wave t70): per-disc copies of already native stream seeks and slot helpers with other
// offsets (C02798, C02791, C02873, C02924, C02827 on mugen-1 / eigou-1 / eigou-2, C07146 on zettai / mugen-2). Names are
// descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t68.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The holder (game) object: the word of the global, read where the listing reads it.
    inline gptr<void> holder()
    {
        return gptr<void>(at<uint32_t>(kData_Holder_t68));
    }

    // Common_GetIndexedByte2 everywhere, its eigou-1 copy Common_GetIndexedByte2B there (the listings call the same address).
    [[maybe_unused]] inline int32_t scriptByte(gptr<void> self, uint32_t index)
    {
#if GA2_DISC_IS(EIGOU_1)
        return Common_GetIndexedByte2B(self, index);
#else
        return Common_GetIndexedByte2(self, index);
#endif
    }

    // Common_SeekStream(self, Common_GetTableWord(self, 0)), the tail every seek of this file shares.
    [[maybe_unused]] inline void seekToFirstTableWord(gptr<void> self)
    {
        const gptr<uint32_t> s(self.addr);
        const uint32_t word = Common_GetTableWord(s, 0);
        Common_SeekStream(s, static_cast<int32_t>(word));
    }

    // The word at base + (index << 2) + 0x10 (the index is the 32-bit scaled sum of the listing, so a negative byte reaches below).
    [[maybe_unused]] inline uint32_t entryOfByte(gptr<void> other, int32_t index)
    {
        return field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(index) << 2)), 0x10);
    }
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHolderIndex = 0x5FCu, kCgManager = 0x500u;
    inline uint32_t tableSlot(gptr<void> h, int32_t idx) { return Game_GetTableWord174(h, idx); }
#else // mugen-1, eigou-2
    constexpr uint32_t kHolderIndex = 0x554u, kCgManager = 0x460u;
    inline uint32_t tableSlot(gptr<void> h, int32_t idx) { return Game_GetTableWord178(h, idx); }
#endif

    // The slot of a script byte: its table word when the byte is not negative, else the table word the holder word
    // kHolderIndex names when that is positive (no slot when not). The holder is read again for a negative byte.
    uint32_t slotOfByteOrHolderIndex(int32_t b)
    {
        if (b >= 0)
            return tableSlot(holder(), b);
        const gptr<void> h = holder();
        const int32_t idx = field<int32_t>(h, kHolderIndex);
        return idx > 0 ? tableSlot(h, idx) : 0u;
    }
}

// orig mugen-1 0x001be8e8, eigou-1 0x001c4410, eigou-2 0x001bf480; cluster C02798
// descriptive name: only while the holder word +0x450 (+0x4f0 on eigou-1) is 2: the slot the holder word +0x554 (+0x5fc) names
// (none when that is not positive; Game_GetTableWord178, 174 on eigou-1) with a non-zero word +0x3bc (+0x3ec) and a word +0x648
// (+0x720) equal to the script byte 0 makes self seek to its first table word. Returns 0.
uint32_t Game_SeekStreamIfSlotWordMatchesByte_C02798(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMode = 0x4F0u, kFlag = 0x3ECu, kMatch = 0x720u;
#else
    constexpr uint32_t kMode = 0x450u, kFlag = 0x3BCu, kMatch = 0x648u;
#endif
    const gptr<void> h = holder();
    if (field<int32_t>(h, kMode) != 2)
        return 0u;
    const int32_t idx = field<int32_t>(h, kHolderIndex);
    const uint32_t slot = idx > 0 ? tableSlot(h, idx) : 0u;
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<uint32_t>(s, kFlag) == 0u)
        return 0u;
    const int32_t word = field<int32_t>(s, kMatch);
    if (word != scriptByte(self, 0u))
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}

// orig mugen-1 0x001be330, eigou-1 0x001c3e58, eigou-2 0x001beec8; cluster C02791
// descriptive name: the selector 2 form of C02790. other + 0x10 + 4 * script byte 0 (the 32-bit scaled index of the listing) must be
// non-zero; the Cg manager is the holder word +0x460 (+0x500 on eigou-1), read after that test, and the byte is read again:
// Cg_TestFlagBySelector(manager, entry, 2) non-zero seeks self to its first table word. Returns 0.
uint32_t Game_SeekStreamIfCgFlag2OfTableEntryMgr_C02791(gptr<void> self, gptr<void> other)
{
    const int32_t i0 = scriptByte(self, 0u);
    if (entryOfByte(other, i0) == 0u)
        return 0u;
    const uint32_t mgr = field<uint32_t>(holder(), kCgManager);
    const int32_t i1 = scriptByte(self, 0u);
    if (Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(entryOfByte(other, i1)), 2) == 0u)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}

// orig mugen-1 0x001c0c80, eigou-1 0x001c7ef8, eigou-2 0x001c1818; cluster C02873
// descriptive name: like C02789 without the fill: with a non-zero entry other[0x10 + 4 * script byte 0] the holder word +0x460
// (+0x500 on eigou-1), read before the byte, is the Cg manager and Cg_Start(0.0f, manager, entry read again, 2) runs. Returns 0.
uint32_t Game_StartCgMode2OfTableEntry_C02873(gptr<void> self, gptr<void> other)
{
    const int32_t i0 = scriptByte(self, 0u);
    if (entryOfByte(other, i0) == 0u)
        return 0u;
    const uint32_t mgr = field<uint32_t>(holder(), kCgManager);
    const int32_t i1 = scriptByte(self, 0u);
    (void)Cg_Start(0.0f, gptr<void>(mgr), gptr<void>(entryOfByte(other, i1)), 2);
    return 0u;
}

// orig mugen-1 0x001c1ad0, eigou-1 0x001c8d48, eigou-2 0x001c2668; cluster C02924
// descriptive name: the slot of the script byte 0 (the holder's table word of it; a negative byte takes the holder word +0x554,
// +0x5fc on eigou-1, and no slot when that is not positive) gets its word +0x21c (+0x228) set to its word +0x218 (+0x224). Returns 0.
uint32_t Game_CopySlotWord218To21C_C02924(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrom = 0x224u, kTo = 0x228u;
#else
    constexpr uint32_t kFrom = 0x218u, kTo = 0x21Cu;
#endif
    const uint32_t slot = slotOfByteOrHolderIndex(scriptByte(self, 0u));
    if (slot != 0u)
        field<uint32_t>(gptr<void>(slot), kTo) = field<uint32_t>(gptr<void>(slot), kFrom);
    return 0u;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c70e8; cluster C02827
// descriptive name: the slot of the script byte 0 (see C02924; holder word +0x5fc, Game_GetTableWord174) with non-zero word +0x3ec
// and positive word +0x208 gets its word +0x230 cleared; when Game_IsWord16COneOrConst(slot) holds and its word +0x170 is 3,
// Game_StoreGlobalWord_C01969(1, .) runs (this disc stores a0; a1 is not read). Returns 0.
uint32_t Game_ClearSlotWord230_C02827(gptr<void> self)
{
    const int32_t b = Common_GetIndexedByte2B(self, 0u);
    uint32_t slot;
    if (b >= 0)
    {
        slot = Game_GetTableWord174(holder(), b);
    }
    else
    {
        const gptr<void> h = holder();
        const int32_t idx = field<int32_t>(h, 0x5FC);
        slot = idx > 0 ? Game_GetTableWord174(h, idx) : 0u;
    }
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<uint32_t>(s, 0x3EC) == 0u)
        return 0u;
    if (field<int32_t>(s, 0x208) <= 0)
        return 0u;
    field<uint32_t>(s, 0x230) = 0u;
    if (Game_IsWord16COneOrConst(s) == 0u)
        return 0u;
    if (field<int32_t>(s, 0x170) != 3)
        return 0u;
    Game_StoreGlobalWord_C01969(1u, 0u);
    return 0u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bc748, mugen-2 0x001be1e8; cluster C07146
// descriptive name: the slot of the script byte 0 (Game_GetTableWord174; a negative byte takes the holder word +0x544 as the index,
// no test that it is positive) must exist, have a non-zero word +0x364, a positive word +0x1d0 and a word +0x1dc that is not
// positive; then self is sought to its first table word. Returns 0.
uint32_t Game_SeekStreamIfSlotWord1DCNotPositive_C07146(gptr<void> self)
{
    const int32_t b = scriptByte(self, 0u);
    uint32_t slot;
    if (b >= 0)
    {
        slot = Game_GetTableWord174(holder(), b);
    }
    else
    {
        const gptr<void> h = holder();
        slot = Game_GetTableWord174(h, field<int32_t>(h, 0x544));
    }
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<uint32_t>(s, 0x364) == 0u)
        return 0u;
    if (field<int32_t>(s, 0x1D0) <= 0)
        return 0u;
    if (field<int32_t>(s, 0x1DC) > 0)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}
#endif
GA2_END_DISC_NS
