// Small functions of the game proper (wave t72): the entry flag queries of C04146, the key search C07207, the list walk with the
// -1.0 default of C01636, the cg list reset C06910, the stream seeks C07143 / C02793 (copies of the wave t68 seeks), the reference
// replacements C01167, the pool node release with delete C01188, the entry record builder C03403, the name copy with commit C01190
// and the counter-guarded store pair C01668. Names are descriptive (no symbols); every number that differs between the discs is taken
// from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t72.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register; the callees below take the whole register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // The holder (game) object: the word of the global, read where the listing reads it (same global as wave t68, kData_Holder_t68).
    inline gptr<void> holder()
    {
        return gptr<void>(at<uint32_t>(kData_Holder_t72));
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
}

// orig zettai 0x00202fe8, mugen-1 0x0021c6d8, mugen-2 0x00204a90, eigou-1 0x00229390, eigou-2 0x0021d748; cluster C04146
// The eight 0x10 byte entries at self + 0x40 (a word at +0x50, flags at +0x4c; the layout of C04130). The listing differs by disc.
// Zettai and mugen-2 (the index is not read): 1 when some entry has a non-negative word, flag bit 2 clear and flag bits 0 and 1
// both set, else 0. The other discs: the word +0x58 + 0x10 index of the entry the index (a whole register, unsigned below 8) names
// when its word +0x50 + 0x10 index is not negative, else 0.
uint32_t Game_QueryEntry_C04146(gptr<void> self, uint64_t index)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)index;
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint32_t offset = 0x40u + 0x10u * i;
        if (field<int32_t>(self, 0x10u + offset) < 0)
            continue;
        const uint32_t flags = field<uint32_t>(self, 0xCu + offset);
        if ((flags & 4u) != 0u)
            continue;
        if ((flags & 1u) == 0u)
            continue;
        if ((flags & 2u) != 0u)
            return 1u;
    }
    return 0u;
#else
    if (!(index < 8u))
        return 0u;
    const uint32_t offset = 0x40u + (static_cast<uint32_t>(index) << 4);
    if (field<int32_t>(self, 0x10u + offset) < 0)
        return 0u;
    return field<uint32_t>(self, 0x18u + offset);
#endif
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x001d8ad0, mugen-1 0x001f1170, mugen-2 0x001da578, eigou-2 0x001f1d50; cluster C07207
// The words +0x50 + 8 i of self (i below 3 on zettai and mugen-2, below 4 on mugen-1 and eigou-2) point at objects; the first
// non-zero one whose word +8 equals key (a whole 64-bit register; the word is read sign-extended) is the match: the floats at
// +0x1c and +0x20 of the object are copied (as words) to outA and outB and 1 is returned; else 0.
uint32_t Game_FindSlotFloatPair_C07207(gptr<void> self, uint64_t key, gptr<void> outA, gptr<void> outB)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSlots = 3u;
#else // mugen-1, eigou-2
    constexpr uint32_t kSlots = 4u;
#endif
    for (uint32_t i = 0; i < kSlots; ++i)
    {
        const uint32_t object = field<uint32_t>(self, 0x50u + 8u * i);
        if (object == 0u)
            continue;
        if (widen(field<uint32_t>(gptr<void>(object), 8)) != key)
            continue;
        const gptr<void> found(field<uint32_t>(self, 0x50u + 8u * i));
        field<uint32_t>(outA, 0) = field<uint32_t>(found, 0x1C);
        field<uint32_t>(outB, 0) = field<uint32_t>(found, 0x20);
        return 1u;
    }
    return 0u;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x00163570, eigou-1 0x001655b8, eigou-2 0x00163fe8; cluster C01636
// list holds the begin / end pointers of a vector of object pointers at +4 / +8. Every element is passed to Cg_SetFloats60 with
// the Cg manager (the holder word +0x460, +0x500 on eigou-1, read again before every call) and the floats (a, b), where b is
// replaced by a when it is exactly -1.0 (c.eq.s against 0xbf800000). The end is read again after every call. Returns nothing.
void Game_SetFloats60OfList_C01636(float a, float b, gptr<void> list)
{
    float second = b;
    if (::ga2::bitsOfFloat(b) == 0xBF800000u)
        second = a;
    uint32_t cursor = field<uint32_t>(list, 4);
    if (cursor == field<uint32_t>(list, 8))
        return;
    for (;;)
    {
#if GA2_DISC_IS(EIGOU_1)
        const gptr<void> manager(field<uint32_t>(holder(), 0x500));
#else // mugen-1, eigou-2
        const gptr<void> manager(field<uint32_t>(holder(), 0x460));
#endif
        const gptr<void> element(field<uint32_t>(gptr<void>(cursor), 0));
        cursor += 4u;
        (void)Cg_SetFloats60(a, second, manager, element);
        if (cursor == field<uint32_t>(list, 8))
            break;
    }
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00182ff8, mugen-2 0x00184a98; cluster C06910
// Game_SetCgListVisibleW458(self + offset, 0) for the offsets 0x7f4, 0x818, 0x83c, 0x860, 0x884, 0x8f0, 0x914, 0x8cc, 0x8a8, 0x940
// in this order. v0 is whatever the last call leaves: void.
void Game_HideTenCgLists_C06910(gptr<void> self)
{
    static constexpr uint32_t offsets[10] = {0x7F4u, 0x818u, 0x83Cu, 0x860u, 0x884u, 0x8F0u, 0x914u, 0x8CCu, 0x8A8u, 0x940u};
    for (const uint32_t offset : offsets)
        Game_SetCgListVisibleW458(gptr<void>(self.addr + offset), 0);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bc1d0, mugen-2 0x001bdc70; cluster C07143
// The slot of the script byte 0 (Common_GetIndexedByte2(self, 0); a negative byte takes the holder word +0x544 instead, without
// a test that it is positive) in the holder's table (Game_GetTableWord174) must exist and its word +0x168 must equal the holder
// word +0x544 (read again); then self is sought to its first table word. Returns 0.
uint32_t Game_SeekStreamIfSlotMatchesHolderWord544_C07143(gptr<void> self)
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
        slot = Game_GetTableWord174(h, static_cast<int32_t>(field<uint32_t>(h, 0x544)));
    }
    if (slot == 0u)
        return 0u;
    const uint32_t word = field<uint32_t>(gptr<void>(slot), 0x168);
    if (word != field<uint32_t>(holder(), 0x544))
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}
#else
// orig mugen-1 0x001be480, eigou-1 0x001c3fa8, eigou-2 0x001bf018; cluster C02793
// The mugen-1 family form of C07143: a negative script byte takes the holder word +0x554 (+0x5fc on eigou-1) and gives no slot
// when that is not positive; the slot (holder table word Game_GetTableWord178, Game_GetTableWord174 on eigou-1) must exist and
// its word +0x168 must equal that holder word (read again); then self is sought to its first table word. Returns 0.
uint32_t Game_SeekStreamIfSlotMatchesHolderIndex_C02793(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHolderIndex = 0x5FCu;
#else // mugen-1, eigou-2
    constexpr uint32_t kHolderIndex = 0x554u;
#endif
    const auto tableSlot = [](gptr<void> h, int32_t idx) {
#if GA2_DISC_IS(EIGOU_1)
        return Game_GetTableWord174(h, idx);
#else
        return Game_GetTableWord178(h, idx);
#endif
    };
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
    const uint32_t word = field<uint32_t>(gptr<void>(slot), 0x168);
    if (word != field<uint32_t>(holder(), kHolderIndex))
        return 0u;
    seekToFirstTableWord(self);
    return 0u;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_1)
// orig mugen-2 0x001470f8, eigou-1 0x0014a670, eigou-2 0x0014a1b0; cluster C01167
// One pass per entry i (2 on mugen-2, 5 on eigou-1, 3 on eigou-2): Common_ReplaceReference_C00617(word +4 of self, the reference
// word of entry i, value), with the value the second word of the entry's pair (the pair at +0x20 + 8 i, word +4; +0x24 + 8 i on
// eigou-2) when the word +8 of self is not zero and the selector word (+0x30; +0x3c on eigou-2) equals i, else the first word of
// the pair (mugen-2, eigou-2). Eigou-1 keeps the references at +0x1c + 4 i, the single words +0x34 + 4 i as the other value and
// the word +0x70 as the selected one (selector +0x74). Returns what the original leaves in v0: 0 (the last slti).
uint32_t Game_ReplaceReferencesBySelector_C01167(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCount = 2u, kSelector = 0x30u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 5u, kSelector = 0x74u;
#else // eigou-2
    constexpr uint32_t kCount = 3u, kSelector = 0x3Cu;
#endif
    for (uint32_t i = 0; i < kCount; ++i)
    {
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t reference = field<uint32_t>(self, 0x1Cu + 4u * i);
        const bool selected = field<uint32_t>(self, 8) != 0u && field<int32_t>(self, kSelector) == static_cast<int32_t>(i);
        const uint32_t value = selected ? field<uint32_t>(self, 0x70) : field<uint32_t>(self, 0x34u + 4u * i);
#else
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPair = 0x20u;
#else
        constexpr uint32_t kPair = 0x24u;
#endif
        const uint32_t reference = field<uint32_t>(self, 0x18u + 4u * i);
        const bool selected = field<uint32_t>(self, 8) != 0u && field<int32_t>(self, kSelector) == static_cast<int32_t>(i);
        const uint32_t value = selected ? field<uint32_t>(self, kPair + 8u * i + 4u) : field<uint32_t>(self, kPair + 8u * i);
#endif
        const uint64_t a0 = widen(field<uint32_t>(self, 4));
        Common_ReplaceReference_C00617(a0, widen(reference), widen(value));
    }
    return 0u;
}
#endif

// orig zettai 0x00146970, mugen-1 0x001497a8, mugen-2 0x00147238, eigou-1 0x0014ad20, eigou-2 0x0014a370; cluster C01188
// Releases the pool nodes held by the words +0x44 and +0x48 of self (Common_ReleasePoolNode_C00195, the second word read after
// the first release; a zero word is skipped); with bit 0 of flags self is then deleted through C00060 (tail jump, its result
// returned), else 0 (the andi result).
uint64_t Game_ReleaseTwoPoolNodesAndDelete_C01188(gptr<void> self, uint32_t flags)
{
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t node = field<uint32_t>(self, 0x44u + 4u * i);
        if (node != 0u)
            Common_ReleasePoolNode_C00195(widen(node));
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001d5f38, mugen-1 0x001ee178, mugen-2 0x001d79e0, eigou-1 0x001f8228, eigou-2 0x001eed58; cluster C03403
// The words +0x94 and +0x98 of self point at objects. Each non-zero one appends an 8 byte record at out + 4: the halfword index
// (0 or 1), the low half of the object's word +0x54 and the word Game_GetCgWord0COfMembers64And68(object); the count of records
// is stored at out. Returns what the original leaves in v0: 0 (the last sltiu).
uint32_t Game_BuildTwoEntryRecords_C03403(gptr<void> self, gptr<void> out)
{
    uint32_t record = out.addr + 4u;
    uint32_t count = 0u;
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t object = field<uint32_t>(self, 0x94u + 4u * i);
        if (object == 0u)
            continue;
        const uint32_t word = field<uint32_t>(gptr<void>(object), 0x54);
        ++count;
        field<uint16_t>(gptr<void>(record), 0) = static_cast<uint16_t>(i);
        field<uint16_t>(gptr<void>(record), 2) = static_cast<uint16_t>(word);
        const uint32_t result = Game_GetCgWord0COfMembers64And68(gptr<void>(object));
        field<uint32_t>(gptr<void>(record), 4) = result;
        record += 8u;
    }
    field<uint32_t>(out, 0) = count;
    return 0u;
}

// orig zettai 0x00146b70, mugen-1 0x001499a8, mugen-2 0x00147438, eigou-1 0x0014af20, eigou-2 0x0014a570; cluster C01190
// Libc_strcpy(self + 0x24, first) and Libc_strcpy(self + 4, second). With the state word +0 equal to 2 and a non-zero word +0x44
// the pending node is committed: the node +0x48 is released (Common_ReleasePoolNode_C00195) when it is not zero, +0x48 takes the
// word +0x44 (read again after the release), +0x44 is cleared and the words +0x54 / +0x58 are copied to +0x5c / +0x60. The state
// word is set to 1 in every case and 1 is returned.
uint32_t Game_SetNamesAndCommitPending_C01190(gptr<void> self, gptr<const char> first, gptr<const char> second)
{
    (void)Libc_strcpy(gptr<char>(self.addr + 0x24u), first);
    (void)Libc_strcpy(gptr<char>(self.addr + 4u), second);
    if (field<uint32_t>(self, 0) == 2u && field<uint32_t>(self, 0x44) != 0u)
    {
        const uint32_t old = field<uint32_t>(self, 0x48);
        if (old != 0u)
            Common_ReleasePoolNode_C00195(widen(old));
        const uint32_t pending = field<uint32_t>(self, 0x44);
        const uint32_t f0 = field<uint32_t>(self, 0x54);
        const uint32_t f1 = field<uint32_t>(self, 0x58);
        field<uint32_t>(self, 0x48) = pending;
        field<uint32_t>(self, 0x44) = 0u;
        field<uint32_t>(self, 0x5C) = f0;
        field<uint32_t>(self, 0x60) = f1;
    }
    field<uint32_t>(self, 0) = 1u;
    return 1u;
}

// orig zettai 0x00163f30, mugen-1 0x0016e370, mugen-2 0x001659d0, eigou-1 0x00171190, eigou-2 0x0016ee90; cluster C01668
// The counter word +0x714 of self (+0xbb8 on mugen-1 and eigou-2, +0xda4 on eigou-1) is decremented when flag (a whole register)
// is zero; when the counter is then zero the holder word +0x828 (+0xce0, +0xecc) and the word +0x660 of self (+0xb00, +0xc6c) are
// passed on: Game_StoreReturnValue_C01897 and Game_C02540 for a non-zero flag, Game_ClearWord_C01898 and Game_C02541 for zero. A
// non-zero flag then increments the counter. v0 is what the last call leaves: void.
void Game_AdjustCounterAndStoreFlags_C01668(gptr<void> self, uint64_t flag)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCounter = 0xDA4u, kHolderWord = 0xECCu, kObjectWord = 0xC6Cu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCounter = 0xBB8u, kHolderWord = 0xCE0u, kObjectWord = 0xB00u;
#else // zettai, mugen-2
    constexpr uint32_t kCounter = 0x714u, kHolderWord = 0x828u, kObjectWord = 0x660u;
#endif
    if (flag == 0u)
        field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) - 1;
    if (field<int32_t>(self, kCounter) == 0)
    {
        if (flag != 0u)
        {
            const gptr<void> h = holder();
            (void)Game_StoreReturnValue_C01897(gptr<void>(field<uint32_t>(h, kHolderWord)));
            Game_C02540(gptr<void>(field<uint32_t>(self, kObjectWord)));
        }
        else
        {
            const gptr<void> h = holder();
            Game_ClearWord_C01898(gptr<void>(field<uint32_t>(h, kHolderWord)));
            Game_C02541(gptr<void>(field<uint32_t>(self, kObjectWord)));
        }
    }
    if (flag != 0u)
        field<int32_t>(self, kCounter) = field<int32_t>(self, kCounter) + 1;
}
GA2_END_DISC_NS
