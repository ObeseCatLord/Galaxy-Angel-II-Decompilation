// Wave t106, game: the list sweep C02538, the object state setter C02570, the CG display update C03936, the flag setter C03941 and the
// keyed entry forwarder C03475. Names are descriptive (no symbols); every number that differs between the discs is taken from that
// disc's instruction listing. The lazily created singletons (RA handle table, CIntefaceMgr) are the t104 helpers: the original repeats
// the same listing sequence inline each time.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/field.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0019f508, mugen-1 0x001ad258, mugen-2 0x001a0fa8, eigou-1 0x001b2cd8, eigou-2 0x001adde0; cluster C02538
// descriptive name: the list whose first node is the word +0x10 of self (the nodes are chained by their word +0) is walked once:
// with the word +0x188 of self equal to 0 every node goes to Game_InitFields6C7C (C02549), otherwise to Game_InitSceneState5 (C02555).
// The next node is read after the call. Returns nothing (v0 is scratch). The words after the jr ra in the listing (lw v0,0x10(a0); jr ra; sltu v0,zero,v0) are not reached by any branch of this function.
void Game_InitListNodesBySelector188_C02538(gptr<void> self)
{
    uint32_t node = field<uint32_t>(self, 0x10);
    if (field<int32_t>(self, 0x188) != 0)
    {
        while (node != 0u)
        {
            Game_InitSceneState5(gptr<void>(node));
            node = field<uint32_t>(gptr<void>(node), 0);
        }
    }
    else
    {
        while (node != 0u)
        {
            Game_InitFields6C7C(gptr<void>(node));
            node = field<uint32_t>(gptr<void>(node), 0);
        }
    }
}

// orig zettai 0x001a21a8, mugen-1 0x001afc30, mugen-2 0x001a3c48, eigou-1 0x001b56f8, eigou-2 0x001b07c8; cluster C02570
// descriptive name: the word a1 (low word; the whole register is passed on as the second argument) is stored to +0x28 of self; then
// Game_SetObjState150 runs on the object **(pointer variable kData_Ptr_2b6640_t106 + 0xC) with (a1, 0, 0, 0.2f = 0x3E4CCCCC); the word is
// stored to +0x20, 1 to +0x24, and Game_StoreReturnValue_C02585 runs on the same object (the pointer variable is read again). The result
// of the last call is left in v0 and not returned.
void Game_SetStateAndStoreReturn_C02570(gptr<void> self, uint32_t value)
{
    const uint32_t manager = at<uint32_t>(kData_Ptr_2b6640_t106);
    field<uint32_t>(self, 0x28) = value;
    const uint32_t slot = field<uint32_t>(gptr<void>(manager), 0xC);
    Game_SetObjState150(gptr<void>(field<uint32_t>(gptr<void>(slot), 0)), value, 0u, 0u, ::ga2::floatFromBits(0x3E4CCCCCu));
    field<uint32_t>(self, 0x20) = value;
    const uint32_t manager2 = at<uint32_t>(kData_Ptr_2b6640_t106);
    field<uint32_t>(self, 0x24) = 1u;
    const uint32_t slot2 = field<uint32_t>(gptr<void>(manager2), 0xC);
    (void)Game_StoreReturnValue_C02585(gptr<void>(field<uint32_t>(gptr<void>(slot2), 0)));
}

// orig zettai 0x001f6948, mugen-1 0x0020fe38, mugen-2 0x001f8400, eigou-1 0x0021c460, eigou-2 0x00210b98; cluster C03936
// descriptive name: shown = 1 when the signed word +0x74 is not negative, bit 0 of the word +4 is clear, Game_GetBit1OfWord4 (C03963) of
// self is 0 and bit 7 of the byte +4 is clear (each test only when the one before passed), else 0. The object of the handle of
// CIntefaceMgr entry 7 (table and manager are created on first use) goes to Game_ShowOrHideCg3670 (self, shown, !shown). Then the object
// of entry 8 goes to Game_SetCgDisplayEnabled_C04162 with 1 when shown and neither the word +0x1C nor the word +0x20 of the object at
// word +0x7C (+0x80 on mugen-1, eigou-1 and eigou-2; the words +0x20 and +0x24 there) is non-zero, else 0 (also 0 when not shown).
// Last the object Game_GetRaHandleValue_C03966 gives for self goes to Game_SetCgVisibleAndResetTime_C03864 with shown. The result of that
// last call is left in v0 and not returned.
void Game_UpdateCgDisplayFromFlags_C03936(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kRefOffset = 0x80u, kWordA = 0x20u, kWordB = 0x24u;
#else
    constexpr uint32_t kRefOffset = 0x7Cu, kWordA = 0x1Cu, kWordB = 0x20u;
#endif
    int64_t shown = 0;
    if (field<int32_t>(self, 0x74) >= 0 && (field<uint32_t>(self, 4) & 1u) == 0u && Game_GetBit1OfWord4(self) == 0u)
        shown = (field<uint8_t>(self, 4) >> 7) == 0u ? 1 : 0;
    {
        const gptr<void> table = t104::handleTable();
        const gptr<void> mgr = t104::interfaceMgr();
        const uint32_t handle = Game_GetTableWord4OrDefault(mgr, 7u);
        const uint32_t object = HandleTable_GetValue(table, handle);
        (void)Game_ShowOrHideCg3670(gptr<void>(object), shown, shown == 0 ? 1 : 0);
    }
    const gptr<void> table = t104::handleTable();
    const gptr<void> mgr = t104::interfaceMgr();
    const uint32_t handle = Game_GetTableWord4OrDefault(mgr, 8u);
    const uint32_t object = HandleTable_GetValue(table, handle);
    int64_t request = 0;
    if (shown != 0)
    {
        const gptr<void> ref(field<uint32_t>(self, kRefOffset));
        if (field<int32_t>(ref, kWordA) == 0 && field<int32_t>(ref, kWordB) == 0)
            request = 1;
    }
    (void)Game_SetCgDisplayEnabled_C04162(gptr<void>(object), request);
    (void)Game_SetCgVisibleAndResetTime_C03864(gptr<void>(Game_GetRaHandleValue_C03966(self)), shown);
}

// orig zettai 0x001f78c0, mugen-1 0x00210e60, mugen-2 0x001f9368, eigou-1 0x0021d4f8, eigou-2 0x00211bc0; cluster C03941
// descriptive name: flag = 0 when the word +4 of self has any of the bits 0xBA set, else 1. The object Game_GetRaHandleValue_C03966 gives
// for self gets the flag in Game_StoreWord78_C03860; then the object of the handle of CIntefaceMgr entry 6 (table and manager are
// created on first use) gets it in Game_SetFlagBit1 (a tail jump, so nothing is returned; v0 is scratch). The listing has the two
// variants of the sequence once each (a1 = 0 and a1 = 1), they differ in nothing else.
void Game_SetRaNodeAndInterfaceFlags_C03941(gptr<void> self)
{
    const uint32_t flag = (field<uint32_t>(self, 4) & 0xBAu) != 0u ? 0u : 1u;
    Game_StoreWord78_C03860(gptr<void>(Game_GetRaHandleValue_C03966(self)), flag);
    const gptr<void> table = t104::handleTable();
    const gptr<void> mgr = t104::interfaceMgr();
    const uint32_t handle = Game_GetTableWord4OrDefault(mgr, 6u);
    const uint32_t object = HandleTable_GetValue(table, handle);
    Game_SetFlagBit1(gptr<void>(object), static_cast<int64_t>(flag));
}

// orig zettai 0x001d89e0, mugen-1 0x001f1008, mugen-2 0x001da488, eigou-1 0x001fb340, eigou-2 0x001f1be8; cluster C03475
// descriptive name: the entries of the table at +0x50 of self (pairs of words, 8 bytes each: 3 entries on zettai and mugen-2, 4 on
// mugen-1 and eigou-2, 6 on eigou-1) are searched in order; empty entries (word 0) are skipped and the first entry whose word +8 (sign
// extended) equals the whole register key is used: Game_SetBit1OfWord0AndTimer runs on its word +0x10 with (on, fast). On mugen-1,
// eigou-1 and eigou-2 a zero word +0x10 skips the call. Nothing is returned (v0 is scratch).
void Game_ForwardBit1ToEntryByKey_C03475(gptr<void> self, int64_t key, int64_t on, int64_t fast)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 6u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCount = 4u;
#else
    constexpr uint32_t kCount = 3u;
#endif
    uint32_t slot = self.addr + 0x50u;
    for (uint32_t index = 0; index < kCount; ++index, slot += 8u)
    {
        const uint32_t entry = at<uint32_t>(slot);
        if (entry == 0u)
            continue;
        if (static_cast<int64_t>(field<int32_t>(gptr<void>(entry), 8)) != key)
            continue;
        const uint32_t child = field<uint32_t>(gptr<void>(entry), 0x10);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        if (child == 0u)
            return;
#endif
        Game_SetBit1OfWord0AndTimer(gptr<void>(child), on, fast);
        return;
    }
}
GA2_END_DISC_NS
