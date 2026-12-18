// Slot routines of the game proper (wave t75): per-disc copies of the "slot named by the script byte" family. A script byte 0
// (Common_GetIndexedByte2B on eigou-1, Common_GetIndexedByte2 elsewhere; C00502 and C06694 sit at the same address) names a slot of
// the game object's table (Game_GetTableWord174 / 178); a negative byte takes the game object's index word instead. Names are
// descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t75.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // lw into a 64-bit register: the sign-extended word (the register arguments the selection links test as 64 bits)
    [[maybe_unused]] inline int64_t sext(uint32_t w) { return static_cast<int64_t>(static_cast<int32_t>(w)); }

    [[maybe_unused]] inline gptr<void> holder() { return gptr<void>(at<uint32_t>(kData_GamePtr_t75)); }

#if GA2_DISC_IS(EIGOU_1)
    inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2B(self, index); }
#else
    [[maybe_unused]] inline int32_t scriptByte(gptr<void> self, uint32_t index) { return Common_GetIndexedByte2(self, index); }
#endif

#if GA2_DISC_IS(EIGOU_1)
    // The slot of script byte 0 (holder word at indexOff for a negative byte, no slot when that is not positive).
    uint32_t guardedSlotOfByte0(gptr<void> self, uint32_t indexOff)
    {
        const int32_t b0 = scriptByte(self, 0u);
        const gptr<void> h = holder();
        if (b0 >= 0)
            return Game_GetTableWord174(h, b0);
        const int32_t idx = field<int32_t>(h, indexOff);
        if (idx > 0)
            return Game_GetTableWord174(h, idx);
        return 0u;
    }
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    uint32_t guardedSlotOfByte0(gptr<void> self, uint32_t indexOff)
    {
        const int32_t b0 = scriptByte(self, 0u);
        const gptr<void> h = holder();
        if (b0 >= 0)
            return Game_GetTableWord178(h, b0);
        const int32_t idx = field<int32_t>(h, indexOff);
        if (idx > 0)
            return Game_GetTableWord178(h, idx);
        return 0u;
    }
#endif
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c6e90; cluster C02824
// The slot of script byte 0 (the holder word +0x5f4 for a negative byte, none when that is not positive) with a non-zero word
// +0x3ec and a positive word +0x208 gets the script byte 1 stored in its word +0x760. Returns 0.
uint32_t Game_SetSlotWord760ByByte1_C02824(gptr<void> self)
{
    const uint32_t slot = guardedSlotOfByte0(self, 0x5F4u);
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, 0x3EC) == 0)
        return 0u;
    if (field<int32_t>(s, 0x208) <= 0)
        return 0u;
    field<int32_t>(s, 0x760) = scriptByte(self, 1u);
    return 0u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bed38, eigou-1 0x001c4868, eigou-2 0x001bf8d0; cluster C02804
// The slot of script byte 0 (holder word +0x554, +0x5fc on eigou-1, for a negative byte; none when that is not positive) with a
// non-zero word +0x3bc (+0x3ec) and a positive word +0x204 (+0x208): its word +0x378 (+0x398) is cleared and the selection link
// of the slot is set to itself (Game_SetSelectionLink_C07299(slot, 0, slot); eigou-1: Game_SetSelectionLink_C02147(slot, 0,
// slot, 1, 1)). Returns 0.
uint32_t Game_ResetSlotSelectionLink_C02804(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t slot = guardedSlotOfByte0(self, 0x5FCu);
    constexpr uint32_t kFlag = 0x3ECu, kCount = 0x208u, kClear = 0x398u;
#else
    const uint32_t slot = guardedSlotOfByte0(self, 0x554u);
    constexpr uint32_t kFlag = 0x3BCu, kCount = 0x204u, kClear = 0x378u;
#endif
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, kFlag) == 0)
        return 0u;
    if (field<int32_t>(s, kCount) <= 0)
        return 0u;
    field<uint32_t>(s, kClear) = 0u;
#if GA2_DISC_IS(EIGOU_1)
    Game_SetSelectionLink_C02147(s, 0, sext(slot), 1, 1);
#else
    Game_SetSelectionLink_C07299(s, 0, sext(slot));
#endif
    return 0u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bca60, mugen-2 0x001be500; cluster C07150
// The slot of script byte 0 (Common_GetIndexedByte2; Game_GetTableWord174 of the holder, with the holder word +0x544 as the index
// for a negative byte, no test that it is positive) with a non-zero word +0x364 and a positive word +0x1d0: its word +0x338 is
// cleared and its selection link set to itself (Game_SetSelectionLink_C06890(slot, 0, slot)). Returns 0.
uint32_t Game_ResetSlotSelectionLink_C07150(gptr<void> self)
{
    const int32_t b0 = scriptByte(self, 0u);
    uint32_t slot;
    if (b0 >= 0)
        slot = Game_GetTableWord174(holder(), b0);
    else
    {
        const gptr<void> h = holder();
        slot = Game_GetTableWord174(h, static_cast<int32_t>(field<uint32_t>(h, 0x544)));
    }
    if (slot == 0u)
        return 0u;
    const gptr<void> s(slot);
    if (field<int32_t>(s, 0x364) == 0)
        return 0u;
    if (field<int32_t>(s, 0x1D0) <= 0)
        return 0u;
    field<uint32_t>(s, 0x338) = 0u;
    Game_SetSelectionLink_C06890(s, 0, sext(slot));
    return 0u;
}

// orig zettai 0x001bd960, mugen-2 0x001bf400; cluster C07162
// other is a table of words at +0x10, indexed by the script byte 0 (read as the 32-bit scaled index of the listing). With a
// non-zero entry the Cg manager Game_GetWord458(holder) is fetched, the byte read again and the entry of it started with
// Cg_Start(0.0f, manager, entry, 2) (sibling of C07141, mode 1). Returns 0.
uint32_t Game_StartCgOfTableEntry_C07162(gptr<void> self, gptr<void> other)
{
    const int32_t i0 = scriptByte(self, 0u);
    if (field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i0) << 2)), 0x10) == 0u)
        return 0u;
    const uint32_t mgr = Game_GetWord458(holder());
    const int32_t i1 = scriptByte(self, 0u);
    const uint32_t entry = field<uint32_t>(gptr<void>(other.addr + (static_cast<uint32_t>(i1) << 2)), 0x10);
    (void)Cg_Start(0.0f, gptr<void>(mgr), gptr<void>(entry), 2);
    return 0u;
}
#endif
GA2_END_DISC_NS
