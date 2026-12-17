// Two eigou-1 functions of the game proper (wave t53) that look at the table slots named by the two signed bytes
// Common_GetIndexedByte2B(self, 0) and (self, 1) of the game holder object (kData_GameHolder_t53, table at +0x178; a negative
// byte takes the word +0x5fc of the holder instead, no slot when that is not positive). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t53.h"
#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The first slot of both listings: the table word of byte b (word +0x5fc of the holder when b is negative; 0 when that is
    // not positive). The holder word is read again for the lookup.
    uint32_t slotOfByte(int32_t b)
    {
        const gptr<void> holder(at<uint32_t>(kData_GameHolder_t53));
        int32_t idx = b;
        if (b < 0)
        {
            idx = field<int32_t>(holder, 0x5FC);
            if (idx <= 0)
                return 0u;
        }
        return Game_GetTableWord174(holder, idx);
    }
}

// orig eigou-1 0x001c6a58; cluster C02819
// The slot A of byte 0 (see the file header) and, for a non-negative byte 1, the slot B of that byte. When A exists with the words
// +0x3ec non-zero and +0x208 positive, is not the entry Game_GetEntryWord340 of the holder gives, and its word +0x360 is not B,
// A's word +0x398 is cleared and Game_SetSelectionLink_C02147(A, 2, B, 1, 1) is called. Returns 0.
uint32_t Game_RelinkSlotToSelected_C02819(gptr<void> self)
{
    const uint32_t slotA = slotOfByte(Common_GetIndexedByte2B(self, 0u));
    const int32_t b1 = Common_GetIndexedByte2B(self, 1u);
    if (b1 < 0)
        return 0u;
    const uint32_t slotB = Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_GameHolder_t53)), b1);
    if (slotA == 0u)
        return 0u;
    const gptr<void> a(slotA);
    if (field<int32_t>(a, 0x3EC) == 0)
        return 0u;
    if (field<int32_t>(a, 0x208) <= 0)
        return 0u;
    if (Game_GetEntryWord340(gptr<void>(at<uint32_t>(kData_GameHolder_t53))) == slotA)
        return 0u;
    if (field<uint32_t>(a, 0x360) == slotB)
        return 0u;
    field<uint32_t>(a, 0x398) = 0u;
    Game_SetSelectionLink_C02147(a, 2, static_cast<int64_t>(static_cast<int32_t>(slotB)), 1, 1);
    return 0u;
}

// orig eigou-1 0x001c6da8; cluster C02823
// The slot A of byte 0; when it exists with the words +0x3ec non-zero and +0x208 positive, the point (0.001 * word +0x190,
// 0.001 * word +0x198; the float 0x3A83126E) is looked up in the holder's grid (Game_HitTestGridCellOfWord510) and, when the
// result is the table word 0 of self (Unknown_C00503(self, 0)), self is seeked to its table word 1. Returns 0.
uint32_t Game_SeekStreamIfPointHitsCell_C02823(gptr<void> self)
{
    const uint32_t slotA = slotOfByte(Common_GetIndexedByte2B(self, 0u));
    if (slotA == 0u)
        return 0u;
    const gptr<void> a(slotA);
    if (field<int32_t>(a, 0x3EC) == 0)
        return 0u;
    if (field<int32_t>(a, 0x208) <= 0)
        return 0u;
    const uint32_t wanted = Unknown_C00503(self, 0);
    const float scale = ::ga2::floatFromBits(0x3A83126Eu);
    const float px = field<float>(a, 0x190) * scale;
    const float py = field<float>(a, 0x198) * scale;
    const uint32_t hit = Game_HitTestGridCellOfWord510(gptr<void>(at<uint32_t>(kData_GameHolder_t53)), px, py);
    if (hit != wanted)
        return 0u;
    const gptr<uint32_t> s(self.addr);
    Common_SeekStream(s, static_cast<int32_t>(Common_GetTableWord(s, 1)));
    return 0u;
}
#endif
GA2_END_DISC_NS
