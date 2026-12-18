// Wave t64, game: routines that work on the slot of the game holder named by the signed bytes of a script stream (the percentage
// store of eigou-1, C02821), the float set-up of the holder's output record (C02852) and the Cg start of a table entry with its
// sixteen words filled (mugen-1, eigou-1, eigou-2, C02789). Names are descriptive (no symbols). The script byte reader is
// Common_GetIndexedByte2B on eigou-1 and Common_GetIndexedByte2 elsewhere.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t64.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
    inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2B(self, index); }
#else
    [[maybe_unused]] inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2(self, index); }
#endif
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c6c30; cluster C02821
// descriptive name. The slot of byte 0: the table word byte 0 of the holder (Game_GetTableWord174) when the byte is not negative,
// else of the holder word +0x5f4 when that is positive, else none. With a slot whose words +0x3ec is non-zero and +0x208 is
// positive, the word +0x204 becomes (byte 1 * word +0x200) / 100 (low 32 bits of the product, signed division; byte 1 is read after
// the guards). Returns 0.
uint32_t Game_SetSlotWord204FromPercentOfWord200_C02821(gptr<void> self)
{
    const int32_t b0 = scriptByte(self, 0u);
    const gptr<void> holder(at<uint32_t>(kData_Holder_t64));
    uint32_t slot = 0u;
    if (b0 >= 0)
        slot = Game_GetTableWord174(holder, b0);
    else
    {
        const int32_t idx = field<int32_t>(holder, 0x5F4);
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
    const int32_t b1 = scriptByte(self, 1u);
    const int32_t base = field<int32_t>(s, 0x200);
    const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(b1) * static_cast<uint32_t>(base));
    field<int32_t>(s, 0x204) = product / 100; // the zero-divisor break is dead (the divisor is 100)
    return 0u;
}
#endif

// orig zettai 0x001bd2e8, mugen-1 0x001c05b8, mugen-2 0x001bed88, eigou-1 0x001c7810, eigou-2 0x001c1150; cluster C02852
// descriptive name. The signed byte 0 of the stream (the signed byte of the holder at +0x544, +0x554 on mugen-1 / eigou-2, +0x5fc
// on eigou-1, when negative) and the word +0x10 of the record the word +0xc of the output pointer names (read before the floats) go
// to Game_StoreFiveFields_C02944 with the table floats 0, 1 and 2 of the stream read in that order. Returns 0.
uint32_t Game_StoreTableFloatsToOutputRecord_C02852(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kByteOff = 0x5FC;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kByteOff = 0x554;
#else
    constexpr uint32_t kByteOff = 0x544;
#endif
    int32_t byte = scriptByte(self, 0u);
    if (byte < 0)
        byte = field<int8_t>(gptr<void>(at<uint32_t>(kData_Holder_t64)), kByteOff);
    const gptr<void> output(at<uint32_t>(kData_Ptr_Output_t64));
    const gptr<void> block(field<uint32_t>(output, 0xC));
    const uint32_t record = field<uint32_t>(block, 0x10);
    const float t0 = Common_GetTableFloat(gptr<uint32_t>(self.addr), 0);
    const float t1 = Common_GetTableFloat(gptr<uint32_t>(self.addr), 1);
    const float t2 = Common_GetTableFloat(gptr<uint32_t>(self.addr), 2);
    Game_StoreFiveFields_C02944(gptr<void>(record), static_cast<uint32_t>(byte), t0, t1, t2);
    return 0u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001be1d8, eigou-1 0x001c3d00, eigou-2 0x001bed70; cluster C02789
// descriptive name: the mugen-1 / eigou form of Game_FillOnesAndStartCgOfTableEntry_C07141. The sixteen words other + 0x70 ..
// other + 0xac are set to 1 (from +0xac down); with a non-zero entry other[0x10 + 4 * byte 0] (the 32-bit scaled index of the
// listing) the holder word +0x460 (+0x500 on eigou-1), read before the byte, is the Cg manager and Cg_Start(0.0f, manager, entry,
// 1) runs on the entry read again after it. Returns 0.
uint32_t Game_FillOnesAndStartCgOfTableEntry_C02789(gptr<void> self, gptr<void> other)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kManager = 0x500;
#else
    constexpr uint32_t kManager = 0x460;
#endif
    for (uint32_t offset = 0xACu; offset >= 0x70u; offset -= 4u)
        field<uint32_t>(other, offset) = 1u;
    const int32_t i0 = scriptByte(self, 0u);
    const uint32_t entry0 = field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i0) << 2)), 0x10);
    if (entry0 == 0u)
        return 0u;
    const uint32_t manager = field<uint32_t>(gptr<void>(at<uint32_t>(kData_Holder_t64)), kManager);
    const int32_t i1 = scriptByte(self, 0u);
    const uint32_t entry1 = field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i1) << 2)), 0x10);
    (void)Cg_Start(0.0f, gptr<void>(manager), gptr<void>(entry1), 1);
    return 0u;
}
#endif
GA2_END_DISC_NS
