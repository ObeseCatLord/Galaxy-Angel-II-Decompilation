// t148, game: four routines of the "slot named by the script byte" family of the gap file slg_sys_modelcol_to_rescache_17 that start
// something on the slot instead of seeking a stream: C07139 and C07147 (zettai / mugen-2), C02787 and C02801 (mugen-1 / eigou-1 /
// eigou-2). The slot is looked up as in C07142 / C02800 (wave t68): the script byte 0 of self (Common_GetIndexedByte2, its eigou-1 copy
// Common_GetIndexedByte2B there); a negative byte takes the holder word at the index offset instead (zettai / mugen-2: any value;
// the others: only when it is positive). Names are descriptive; every number that differs between the discs is taken from that
// disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t148.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The holder (game) object: the word of the global, read where the listing reads it.
    inline gptr<void> holder()
    {
        return gptr<void>(at<uint32_t>(kData_Holder_t148));
    }

    // Common_GetIndexedByte2 everywhere, its eigou-1 copy Common_GetIndexedByte2B there (C00502 sits at the same address).
    inline int32_t scriptByte(gptr<void> self, uint32_t index)
    {
#if GA2_DISC_IS(EIGOU_1)
        return Common_GetIndexedByte2B(self, index);
#else
        return Common_GetIndexedByte2(self, index);
#endif
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // The slot of the script byte 0; a negative byte takes the holder word +0x544 (no test that it is positive). 0 for none.
    uint32_t slotOfByte0(gptr<void> self)
    {
        const int32_t b = scriptByte(self, 0u);
        if (b >= 0)
            return Game_GetTableWord174(holder(), b);
        const gptr<void> h = holder();
        return Game_GetTableWord174(h, static_cast<int32_t>(field<uint32_t>(h, 0x544)));
    }
    constexpr uint32_t kFlag = 0x364u, kState = 0x514u;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndexWord = 0x5FCu, kFlag = 0x3ECu, kState = 0x5C4u;
    inline uint32_t tableSlot(gptr<void> h, int32_t idx) { return Game_GetTableWord174(h, idx); }
#else // mugen-1, eigou-2
    constexpr uint32_t kIndexWord = 0x554u, kFlag = 0x3BCu, kState = 0x524u;
    inline uint32_t tableSlot(gptr<void> h, int32_t idx) { return Game_GetTableWord178(h, idx); }
#endif
    // The slot of the script byte 0; a negative byte takes the holder word at kIndexWord, and no slot when that is not positive.
    uint32_t slotOfByte0(gptr<void> self)
    {
        const int32_t b = scriptByte(self, 0u);
        if (b >= 0)
            return tableSlot(holder(), b);
        const gptr<void> h = holder();
        const int32_t index = field<int32_t>(h, kIndexWord);
        if (index > 0)
            return tableSlot(h, index);
        return 0u;
    }
#endif

    // The tail of C07139 / C02787: the holder's state record is told the slot (Game_SetStateAndStoreReturn_C02570 passes the slot as
    // its value, a1 being left as the lookup returned it) and the holder's member is set to 3 (the holder is read again).
    void startStateOnSlot(uint32_t slot)
    {
        const gptr<void> record(field<uint32_t>(holder(), kState));
        Game_SetStateAndStoreReturn_C02570(record, slot);
        Game_SetWordMember_C01697(holder(), 3u);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bbf48, mugen-2 0x001bd9e8; cluster C07139
// The slot of the script byte 0 must exist and have a non-zero word +0x364; then the holder's record (word +0x514) is started on it
// (see startStateOnSlot) and the holder member is set to 3. Returns 0.
uint32_t Game_StartStateIfSlotFlagSet_C07139(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot != 0u && field<uint32_t>(gptr<void>(slot), kFlag) != 0u)
        startStateOnSlot(slot);
    return 0u;
}

// orig zettai 0x001bc7e8, mugen-2 0x001be288; cluster C07147
// The slot of the script byte 0 must exist, have a non-zero word +0x364 and a positive word +0x1d0 (signed); then its word +0x1f4 is
// set to 1. Returns 0.
uint32_t Game_MarkSlotIfActive_C07147(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<uint32_t>(s, kFlag) == 0u)
        return 0u;
    if (field<int32_t>(s, 0x1D0) > 0)
        field<uint32_t>(s, 0x1F4) = 1u;
    return 0u;
}
#else
// orig mugen-1 0x001be0b8, eigou-1 0x001c3be0, eigou-2 0x001bec50; cluster C02787
// Mugen-1 family form of C07139: the slot of the script byte 0 must exist and have a non-zero word +0x3bc (+0x3ec on eigou-1); then
// the holder's record (word +0x524, +0x5c4 on eigou-1) is started on it and the holder member is set to 3. Returns 0.
uint32_t Game_StartStateIfSlotFlagSet_C02787(gptr<void> self)
{
    const uint32_t slot = slotOfByte0(self);
    if (slot != 0u && field<uint32_t>(gptr<void>(slot), kFlag) != 0u)
        startStateOnSlot(slot);
    return 0u;
}

// orig mugen-1 0x001beae0, eigou-1 0x001c4608, eigou-2 0x001bf678; cluster C02801
// Mugen-1 family form of C07147: the slot of the script byte 0 must exist, have a non-zero word +0x3bc (+0x3ec) and a positive word
// +0x204 (+0x208); then its word +0x22c (+0x238) is set to 1. Returns 0.
uint32_t Game_MarkSlotIfActive_C02801(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 0x208u, kMark = 0x238u;
#else
    constexpr uint32_t kCount = 0x204u, kMark = 0x22Cu;
#endif
    const uint32_t slot = slotOfByte0(self);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<uint32_t>(s, kFlag) == 0u)
        return 0u;
    if (field<int32_t>(s, kCount) > 0)
        field<uint32_t>(s, kMark) = 1u;
    return 0u;
}
#endif
GA2_END_DISC_NS
