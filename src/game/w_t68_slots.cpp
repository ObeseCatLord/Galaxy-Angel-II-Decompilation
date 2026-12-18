// Slot routines of the game proper (wave t68): the stream seeks of the "slot named by the script byte" family that are copies of
// already native routines with other offsets or another manager (C07142 and C07145 on zettai / mugen-2, C07163 on zettai /
// mugen-2, C02790 and C02800 on mugen-1 / eigou-1 / eigou-2) and the five-entry dispatcher of C02623. Names are descriptive (no
// symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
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

    // Common_GetIndexedByte2 everywhere, its eigou-1 copy Common_GetIndexedByte2B there (C00502 sits at the same address).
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

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    // The first lines of C07142 / C07145: the slot named by the signed byte Common_GetIndexedByte2(self, 0); a negative byte takes
    // the word +0x544 of the holder instead (no test that it is positive, unlike the mugen-1 family), then
    // Game_GetTableWord174(holder, index). Returns the slot (0 for none).
    uint32_t slotOfByte0(gptr<void> self)
    {
        const int32_t b = scriptByte(self, 0u);
        if (b >= 0)
            return Game_GetTableWord174(holder(), b);
        const gptr<void> h = holder();
        return Game_GetTableWord174(h, static_cast<int32_t>(field<uint32_t>(h, 0x544)));
    }
}

// orig zettai 0x001bc128, mugen-2 0x001bdbc8; cluster C07142
// The slot of the script byte 0 (see slotOfByte0) must exist, have a non-zero word +0x364 and a positive word +0x1d0, and be the
// slot the word +0x28 of the record the holder word +0x514 names (the holder is read again); then self is sought to its first
// table word (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamIfSlotIsCurrent_C07142(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<uint32_t>(s, 0x364) == 0u)
        return 0u;
    if (field<int32_t>(s, 0x1D0) <= 0)
        return 0u;
    const gptr<void> record(field<uint32_t>(holder(), 0x514));
    if (slot != field<uint32_t>(record, 0x28))
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}

// orig zettai 0x001bc6a0, mugen-2 0x001be140; cluster C07145
// Same lookup as C07142; the slot needs a non-zero word +0x364, a positive word +0x1d0 and the word +0x1e8 not below the word
// +0x1e4; then self is sought to its first table word (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamIfSlotProgressReached_C07145(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<uint32_t>(s, 0x364) == 0u)
        return 0u;
    if (field<int32_t>(s, 0x1D0) <= 0)
        return 0u;
    const int32_t low = field<int32_t>(s, 0x1E4);
    const int32_t high = field<int32_t>(s, 0x1E8);
    if (high < low) // slt v0, high, low
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}

// orig zettai 0x001bd9f0, mugen-2 0x001bf490; cluster C07163
// other is a table of words at +0x10, indexed by the script byte 0 (read as the 32-bit scaled index of the listing). With a
// non-zero entry the Cg manager Game_GetWord458(holder) is fetched, the byte read again and the entry of it tested with
// Cg_TestFlagBySelector(mgr, entry, 1); a non-zero result seeks the stream self to its first table word. Returns 0.
// (C07164, the selector 2 form of the same routine, is in w_t62_slots.cpp.)
uint32_t Game_SeekStreamIfCgFlag1OfTableEntry_C07163(gptr<void> self, gptr<void> other)
{
    const int32_t i0 = scriptByte(self, 0u);
    if (entryOfByte(other, i0) == 0u)
        return 0u;
    const uint32_t mgr = Game_GetWord458(holder());
    const int32_t i1 = scriptByte(self, 0u);
    if (Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(entryOfByte(other, i1)), 1) == 0u)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHolderIndex = 0x5FCu, kFlag = 0x3ECu, kCount = 0x208u, kLastWord = 0x21Cu, kCgManager = 0x500u;
    inline uint32_t tableSlot(gptr<void> h, int32_t idx) { return Game_GetTableWord174(h, idx); }
#else // mugen-1, eigou-2
    constexpr uint32_t kHolderIndex = 0x554u, kFlag = 0x3BCu, kCount = 0x204u, kLastWord = 0x210u, kCgManager = 0x460u;
    inline uint32_t tableSlot(gptr<void> h, int32_t idx) { return Game_GetTableWord178(h, idx); }
#endif
}

// orig mugen-1 0x001be290, eigou-1 0x001c3db8, eigou-2 0x001bee28; cluster C02790
// Like C07163 (selector 1 test of the entry of the script byte 0 of the table other + 0x10; the byte is read twice) but the Cg
// manager is the holder word +0x460 (+0x500 on eigou-1), read after the first entry test; a non-zero result seeks self to its
// first table word. Returns 0.
uint32_t Game_SeekStreamIfCgFlag1OfTableEntryMgr_C02790(gptr<void> self, gptr<void> other)
{
    const int32_t i0 = scriptByte(self, 0u);
    if (entryOfByte(other, i0) == 0u)
        return 0u;
    const uint32_t mgr = field<uint32_t>(holder(), kCgManager);
    const int32_t i1 = scriptByte(self, 0u);
    if (Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(entryOfByte(other, i1)), 1) == 0u)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}

// orig mugen-1 0x001bea38, eigou-1 0x001c4560, eigou-2 0x001bf5d0; cluster C02800
// The slot of the script byte 0 (the holder's table word of it; a negative byte takes the holder word +0x554, +0x5fc on eigou-1,
// and no slot when that is not positive) must exist, have a non-zero word +0x3bc (+0x3ec), a positive word +0x204 (+0x208) and a
// word +0x210 (+0x21c) that is not positive; then self is sought to its first table word. Returns 0.
uint32_t Game_SeekStreamIfSlotWordNotPositive_C02800(gptr<void> self)
{
    const int32_t b = scriptByte(self, 0u);
    uint32_t slot = 0u;
    if (b >= 0)
    {
        slot = tableSlot(holder(), b);
    }
    else
    {
        const gptr<void> h = holder();
        const int32_t idx = field<int32_t>(h, kHolderIndex);
        if (idx > 0)
            slot = tableSlot(h, idx);
    }
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kFlag) == 0)
        return 0u;
    if (field<int32_t>(s, kCount) <= 0)
        return 0u;
    if (field<int32_t>(s, kLastWord) > 0)
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}
#endif

// orig zettai 0x001a4a28, mugen-1 0x001b2400, mugen-2 0x001a64c8, eigou-1 0x001b7eb8, eigou-2 0x001b2f98; cluster C02623
// Dispatch on the selector (a whole 64-bit register, compared unsigned below 7) through the table of seven words at 0x2e3290
// (zettai; 0x300820 mugen-1, 0x2e4f30 mugen-2, 0x30edc0 eigou-1, 0x301c50 eigou-2) that holds the same body address in the slots 0 and
// 3 and the epilogue in the slots 1, 2, 4, 5 and 6 on every disc: only the selectors 0 and 3 do anything. The body takes the
// object Game_GetSelectedWord54_C01497(obj), looks it up in the holder (Game_FindObjectByWord16C on zettai / mugen-2, the table word
// Game_GetTableWord178 on mugen-1 / eigou-2, Game_GetTableWord174 on eigou-1) and, when found, calls
// Game_SetWordMember_C01697(holder, 0) and Game_BeginObjState24 on the holder word +0x514 (+0x524 mugen-1 /
// eigou-2, +0x5c4 eigou-1) with (found, 0, 0, the float bits 0x3e4ccccc). Returns what the original leaves in v0: 0 for a selector of
// 7 or more (sltiu) or for no object, selector * 4 for the unused selectors 1, 2, 4, 5, 6 (the table index left in v0), else the
// result of Game_BeginObjState24.
uint32_t Game_StartSelectedObjectState_C02623(gptr<void> unk_a0, gptr<void> obj, uint64_t selector)
{
    (void)unk_a0;
    if (!(selector < 7u))
        return 0u;
    if (selector != 0u && selector != 3u)
        return static_cast<uint32_t>(selector) << 2;
    const gptr<void> h = holder();
    const int32_t key = Game_GetSelectedWord54_C01497(obj);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t found = Game_FindObjectByWord16C(h, static_cast<uint32_t>(key));
    constexpr uint32_t kState = 0x514u;
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t found = Game_GetTableWord174(h, key);
    constexpr uint32_t kState = 0x5C4u;
#else // mugen-1, eigou-2
    const uint32_t found = Game_GetTableWord178(h, key);
    constexpr uint32_t kState = 0x524u;
#endif
    if (found == 0u)
        return 0u;
    Game_SetWordMember_C01697(gptr<void>(at<uint32_t>(kData_Holder_t68)), 0u);
    const gptr<void> state(field<uint32_t>(holder(), kState));
    return Game_BeginObjState24(state, found, 0u, 0u, ::ga2::floatFromBits(0x3E4CCCCCu));
}
GA2_END_DISC_NS
