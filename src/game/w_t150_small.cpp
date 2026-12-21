// Wave t150, game: C07190 (a hexadecimal digit parser) and the two entry resets C07148 / C02802 (look an entry up by the byte at
// +2 of a script word, else by a default index of the global table object, and clear one word of it when two guard words say so).
// Every number that differs between the discs is a data address or taken from the disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t150.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x1ce580, mugen-1 0x1e6088, mugen-2 0x1d0020, eigou-2 0x1e6c68; cluster C07190
// descriptive name: converts one ASCII hexadecimal digit ('0'-'9', 'a'-'f', 'A'-'F') into its value, stores it at *out (a word) and
// returns 1; any other character returns 0 and stores nothing. ch is narrowed by the original's addiu (32 bit arithmetic).
int32_t Game_ParseHexDigit_C07190(int32_t ch, gptr<uint32_t> out)
{
    const uint32_t digit = static_cast<uint32_t>(ch) - 0x30u;
    if (digit < 10u)
    {
        *out = digit;
        return 1;
    }
    if (static_cast<uint32_t>(ch) - 0x61u < 6u)
    {
        *out = static_cast<uint32_t>(ch) - 0x57u;
        return 1;
    }
    if (static_cast<uint32_t>(ch) - 0x41u < 6u)
    {
        *out = static_cast<uint32_t>(ch) - 0x37u;
        return 1;
    }
    return 0;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1bc870, mugen-2 0x1be310; cluster C07148
// descriptive name: the entry index is the byte Common_GetIndexedByte2(self, 0); a negative one is replaced by the word +0x544 of
// the global table object kData_Ptr_C07148_Table_t150; the entry is Game_GetTableWord174(object, index). When it is non-null, its
// word +0x364 is non-zero and the signed word +0x1d0 is positive, the word +0x1f4 is cleared. Returns 0.
uint64_t Game_ClearWord1F4OfLookedUpEntry_C07148(gptr<void> self)
{
    const int32_t index = Common_GetIndexedByte2(self, 0u);
    uint32_t entry;
    if (index < 0)
    {
        const gptr<void> object(at<uint32_t>(kData_Ptr_C07148_Table_t150));
        const int32_t fallback = field<int32_t>(object, 0x544u);
        entry = Game_GetTableWord174(object, fallback);
    }
    else
    {
        const gptr<void> object(at<uint32_t>(kData_Ptr_C07148_Table_t150));
        entry = Game_GetTableWord174(object, index);
    }
    if (entry != 0u)
    {
        const gptr<void> found(entry);
        if (field<int32_t>(found, 0x364u) != 0 && field<int32_t>(found, 0x1D0u) > 0)
            field<uint32_t>(found, 0x1F4u) = 0u;
    }
    return 0u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1beb68, eigou-1 0x1c4690, eigou-2 0x1bf700; cluster C02802
// descriptive name: as C07148 with the table lookup Game_GetTableWord178 (C07294; Game_GetTableWord174 = C01689 on eigou-1 and its
// byte accessor Common_GetIndexedByte2B = C00502). The index is the script byte when it is not negative; else it is the signed word at
// kCount of the global object kData_Ptr_C02802_Table_t150 and the lookup is skipped (result 0) unless that count is positive. The
// guarded entry words are kGuardA (non-zero), kGuardB (positive) and the cleared kClear. Returns 0.
uint64_t Game_ClearWordOfLookedUpEntry_C02802(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 0x5FCu, kGuardA = 0x3ECu, kGuardB = 0x208u, kClear = 0x238u;
    const int32_t index = Common_GetIndexedByte2B(self, 0u);
#else
    constexpr uint32_t kCount = 0x554u, kGuardA = 0x3BCu, kGuardB = 0x204u, kClear = 0x22Cu;
    const int32_t index = Common_GetIndexedByte2(self, 0u);
#endif
    const gptr<void> object(at<uint32_t>(kData_Ptr_C02802_Table_t150));
    int32_t slot = index;
    if (index < 0)
    {
        slot = field<int32_t>(object, kCount);
        if (slot <= 0)
            return 0u;
    }
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t entry = Game_GetTableWord174(object, slot);
#else
    const uint32_t entry = Game_GetTableWord178(object, slot);
#endif
    if (entry != 0u)
    {
        const gptr<void> found(entry);
        if (field<int32_t>(found, kGuardA) != 0 && field<int32_t>(found, kGuardB) > 0)
            field<uint32_t>(found, kClear) = 0u;
    }
    return 0u;
}
#endif
GA2_END_DISC_NS
