// Wave t105, game: four routines that reach the lazily created handle table object (0x144C bytes, Common_InitRaHandleTables_C00077,
// pointer variable kData_Ptr_HandleTables_t105): the AngelSelect scene slot C01307, the link walker C02875, the interface name
// length C03988 and the RmbInfoWin slot C03665. Names are descriptive (no symbols) except where a Ghidra vtable hint gives one (cited
// in the comments); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint32_t word(uint32_t base, uint32_t offset) { return at<uint32_t>(base + offset); }

    // The shared prologue: the table object of the pointer variable, created first when the variable is zero.
    uint32_t handleTables()
    {
        uint32_t tables = at<uint32_t>(kData_Ptr_HandleTables_t105);
        if (tables == 0u)
        {
            tables = C00059(0x144Cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            at<uint32_t>(kData_Ptr_HandleTables_t105) = tables;
        }
        return tables;
    }
}

// orig zettai 0x0014da18, mugen-1 0x00150f40, mugen-2 0x0014e280, eigou-1 0x00152858, eigou-2 0x00151b58; cluster C01307
// CScene_AngelSelect::vfn_4 (vtable hint of the Ghidra database): the object the handle word +0xC of self resolves to (the slot
// content, HandleTable_GetValue) gets its state word set to 5 (7 on eigou-1) at +0x178 (+0x1A0 mugen-1 / eigou-2, +0x1B0 eigou-1). The
// store is unconditional: an unresolved handle writes at 0 + the offset. The listing leaves the callee's v0 untouched (a leftover, not
// returned).
void Game_AngelSelectVfn4_C01307(gptr<void> self)
{
    const uint32_t tables = handleTables();
    const uint32_t object = HandleTable_GetValue(gptr<void>(tables), word(self.addr, 0xC));
#if GA2_DISC_IS(EIGOU_1)
    at<uint32_t>(object + 0x1B0u) = 7u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    at<uint32_t>(object + 0x1A0u) = 5u;
#else
    at<uint32_t>(object + 0x178u) = 5u;
#endif
}

// orig zettai 0x001bdb70, mugen-1 0x001c0d38, mugen-2 0x001bf610, eigou-1 0x001c7fb0, eigou-2 0x001c18d0; cluster C02875
// descriptive name: walks the objects of link number 0x8A of the handle table object (Common_ObjectOfLink, then the chain through the
// link word +0x1C: the next object is that word - 0x1C, the end a zero word) and sets the word of each whose Game_GetWord equals
// byte 0 of self (Common_GetIndexedByte2; Common_GetIndexedByte2B on eigou-1) to 1 (Game_SetWord). Returns 64 bit zero.
uint64_t Game_MarkLinkObjectsByByte_C02875(gptr<void> self)
{
    const uint32_t tables = handleTables();
    uint32_t object = Common_ObjectOfLink(gptr<void>(tables), 0x8A).addr;
    while (object != 0u)
    {
        const int32_t wordValue = Game_GetWord_C02271(gptr<void>(object));
#if GA2_DISC_IS(EIGOU_1)
        const int32_t byteValue = Common_GetIndexedByte2B(self, 0u);
#else
        const int32_t byteValue = Common_GetIndexedByte2(self, 0u);
#endif
        if (wordValue == byteValue)
            Game_SetWord_C02267(gptr<void>(object), 1u);
        const uint32_t link = word(object, 0x1C);
        object = link != 0u ? link - 0x1Cu : 0u;
    }
    return 0u;
}

// orig zettai 0x001fa900, mugen-1 0x00213eb0, mugen-2 0x001fc3a8, eigou-1 0x00220828, eigou-2 0x00214c10; cluster C03988
// descriptive name: the handle table object (kept) and the interface manager object (kData_Ptr_InterfaceMgr_t105; created when the
// variable is zero: C00059(0x48), the AdvMode::CIntefaceMgr constructor, store; 0x4C bytes on eigou-1) are fetched, the name object is
// HandleTable_GetValue(tables, Game_GetTableWord4OrDefault(manager, 0)) and the result is Game_StrlenAtD3 of it plus 0x41 (0x4D
// mugen-1 / eigou-2, 0x81 eigou-1). The listing's two trailing words (jr ra, addiu v0, 0x450) after the epilogue are not reachable
// from the entry and not part of this function's behaviour.
int32_t Game_InterfaceNameLengthPlusBias_C03988()
{
    const uint32_t tables = handleTables();
    uint32_t manager = at<uint32_t>(kData_Ptr_InterfaceMgr_t105);
    if (manager == 0u)
    {
#if GA2_DISC_IS(EIGOU_1)
        manager = C00059(0x4Cu).addr;
#else
        manager = C00059(0x48u).addr;
#endif
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        at<uint32_t>(kData_Ptr_InterfaceMgr_t105) = manager;
    }
    const uint32_t handle = Game_GetTableWord4OrDefault(gptr<void>(manager), 0u);
    const uint32_t object = HandleTable_GetValue(gptr<void>(tables), handle);
    const uint32_t length = Game_StrlenAtD3(gptr<void>(object));
#if GA2_DISC_IS(EIGOU_1)
    return static_cast<int32_t>(length + 0x81u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    return static_cast<int32_t>(length + 0x4Du);
#else
    return static_cast<int32_t>(length + 0x41u);
#endif
}

// orig zettai 0x001e4420, mugen-1 0x001fca40, mugen-2 0x001e5ec8, eigou-1 0x00207278, eigou-2 0x001fd620; cluster C03665
// AdvMode::CRmbInfoWin::vfn_2 (vtable hint of the Ghidra database). The object singleton (kData_Ptr_RmbInfoWinMgr_t105, 0x84 bytes,
// 0x88 on mugen-1 / eigou; Game_InitObject2D6308 when the variable is zero) gives the handle word +0x24, the handle table object is
// fetched, and the record the handle resolves to (HandleTable_GetValue) holds the selector word +0x60. The four child objects
// self[0x50 + 4 * index] (the indices are the four words of the table kData_Words_RmbInfoWinOrder_t105) are flagged through
// Cg_SetBit30(self[0x48], object, selector == position); then the objects +0x64 (flag: selector != 0 and bit selector - 1 of the
// word +0x74) and +0x60 (flag: selector != 3 and bit selector + 1 of the word +0x74) follow (the bit number is the low five bits,
// sllv). The listing leaves the last callee's v0 untouched (not returned, as the other leftover-v0 natives).
void Game_RmbInfoWinVfn2_C03665(gptr<void> self)
{
    uint32_t manager = at<uint32_t>(kData_Ptr_RmbInfoWinMgr_t105);
    if (manager == 0u)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        manager = C00059(0x84u).addr;
#else
        manager = C00059(0x88u).addr;
#endif
        Game_InitObject2D6308(gptr<void>(manager));
        at<uint32_t>(kData_Ptr_RmbInfoWinMgr_t105) = manager;
    }
    const uint32_t handle = word(manager, 0x24);
    const uint32_t tables = handleTables();
    const uint32_t record = HandleTable_GetValue(gptr<void>(tables), handle);
    const uint32_t selectorAddr = record + 0x60u; // s3 + 0x10
    uint32_t order[4];
    for (uint32_t i = 0; i < 4; ++i)
        order[i] = at<uint32_t>(kData_Words_RmbInfoWinOrder_t105 + 4u * i);
    for (int32_t i = 0; i < 4; ++i)
    {
        const uint32_t child = word(self.addr + (order[i] << 2), 0x50);
        const int32_t selector = static_cast<int32_t>(at<uint32_t>(selectorAddr));
        (void)Cg_SetBit30(gptr<void>(word(self.addr, 0x48)), gptr<void>(child), selector == i ? 1 : 0);
    }
    uint32_t selector = at<uint32_t>(selectorAddr);
    int32_t flag = 0;
    if (selector != 0u && (word(self.addr, 0x74) & (1u << ((selector - 1u) & 31u))) != 0u)
        flag = 1;
    (void)Cg_SetBit30(gptr<void>(word(self.addr, 0x48)), gptr<void>(word(self.addr, 0x64)), flag);
    selector = at<uint32_t>(selectorAddr);
    flag = 0;
    if (selector != 3u && (word(self.addr, 0x74) & (1u << ((selector + 1u) & 31u))) != 0u)
        flag = 1;
    (void)Cg_SetBit30(gptr<void>(word(self.addr, 0x48)), gptr<void>(word(self.addr, 0x60)), flag);
}
GA2_END_DISC_NS
