// Wave t149, game: the script string skip (C02857) and the two slot word copies of the game holder's selected slot (C02922, C02923; mugen-1, eigou-1, eigou-2). Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t149.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHolderIdx = 0x5FC; // the holder word used when the script byte is negative
    inline int32_t scriptByte0(gptr<void> self) { return Common_GetIndexedByte2B(self, 0u); }
    inline uint32_t tableSlot(gptr<void> holder, int32_t idx) { return Game_GetTableWord174(holder, idx); }
#else
    constexpr uint32_t kHolderIdx = 0x554;
    inline int32_t scriptByte0(gptr<void> self) { return Common_GetIndexedByte2(self, 0u); }
    inline uint32_t tableSlot(gptr<void> holder, int32_t idx) { return Game_GetTableWord178(holder, idx); }
#endif

    // The slot of script byte 0: the holder's table word of that byte, or of the holder word kHolderIdx when the byte is negative
    // (no slot when that word is not positive).
    uint32_t slotOfByte0(gptr<void> self)
    {
        const int32_t b0 = scriptByte0(self);
        const gptr<void> holder(at<uint32_t>(kData_GameHolder_t149));
        if (b0 >= 0)
            return tableSlot(holder, b0);
        const gptr<void> again(at<uint32_t>(kData_GameHolder_t149));
        const int32_t idx = field<int32_t>(again, kHolderIdx);
        if (idx <= 0)
            return 0u;
        return tableSlot(again, idx);
    }

    // The slot's word `from` is copied to the word `to` when a slot was found.
    void copySlotWord(uint32_t slot, uint32_t from, uint32_t to)
    {
        if (slot == 0u)
            return;
        const gptr<void> s(slot);
        field<uint32_t>(s, to) = field<uint32_t>(s, from);
    }
#endif
}

// orig zettai 0x001bd4e8, mugen-1 0x001c0808, mugen-2 0x001bef88, eigou-1 0x001c7a60, eigou-2 0x001c13a0; cluster C02857
// descriptive name: the script string at Common_GetWord4OfWord0(self) + Common_GetTableWord(self, 0) (32-bit sum) is walked byte by
// byte up to and including its terminating zero (only read; the original keeps the start and the end pointer in its dead frame).
// Returns 0.
uint32_t Game_SkipScriptString_C02857(gptr<void> self)
{
    const uint32_t base = Common_GetWord4OfWord0(self);
    const uint32_t offset = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
    uint32_t p = base + offset;
    int8_t c;
    do
    {
        c = at<int8_t>(p);
        p = p + 1u;
    } while (c != 0);
    return 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001c19d0, eigou-1 0x001c8c48, eigou-2 0x001c2568; cluster C02922
// descriptive name: the slot of script byte 0 (slotOfByte0: Common_GetIndexedByte2 / Game_GetTableWord178 on mugen-1 and eigou-2,
// Common_GetIndexedByte2B / Game_GetTableWord174 on eigou-1; holder word +0x554 / +0x5fc for a negative byte) has its word +0x200
// copied to +0x204 (+0x208 on eigou-1). Returns 0.
uint32_t Game_CopySlotWord200_C02922(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTo = 0x208;
#else
    constexpr uint32_t kTo = 0x204;
#endif
    copySlotWord(slotOfByte0(self), 0x200u, kTo);
    return 0u;
}

// orig mugen-1 0x001c1a50, eigou-1 0x001c8cc8, eigou-2 0x001c25e8; cluster C02923
// descriptive name: as C02922 for the words +0x20c -> +0x210 (+0x218 -> +0x21c on eigou-1).
uint32_t Game_CopySlotWord20C_C02923(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrom = 0x218, kTo = 0x21C;
#else
    constexpr uint32_t kFrom = 0x20C, kTo = 0x210;
#endif
    copySlotWord(slotOfByte0(self), kFrom, kTo);
    return 0u;
}
#endif
GA2_END_DISC_NS
