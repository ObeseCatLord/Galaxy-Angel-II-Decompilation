// Wave t104, game: seven routines that reach objects through the RA handle table singleton (the table of C00077, strings
// "RA:Handle..."): the two bit 0 list sweeps C01670 / C01671, the interface flag setter C03628, the CG stop / start routine
// C03646, the interface object command C03813, the handle search C03967 and the state code mapper C03985. Names are descriptive
// (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/field.h"
#include "w_t104_singletons.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The loop of C01670 / C01671 for one list of the table: the objects of list `list` are chained by their links at +0x1c
    // (a link points at the +0x1c of the next object); word +0x3c gets bit 0 set (set != 0, the whole register) or cleared.
    void sweepList(gptr<void> table, int32_t list, int64_t set)
    {
        gptr<void> object = Common_ObjectOfLink(table, list);
        while (object.addr != 0u)
        {
            const uint32_t word = field<uint32_t>(object, 0x3C);
            field<uint32_t>(object, 0x3C) = set != 0 ? (word | 1u) : (word & 0xFFFFFFFEu);
            const int32_t link = field<int32_t>(object, 0x1C);
            object = gptr<void>(link == 0 ? 0u : static_cast<uint32_t>(link) - 0x1Cu);
        }
    }
}

// orig zettai 0x00164198, mugen-1 0x0016e5d8, mugen-2 0x00165c38, eigou-1 0x001713f8, eigou-2 0x0016f0f8; cluster C01670
// descriptive name: for the lists 0x8e, 0x90 and 0x8f of the handle table (in that order; the table is created on first use before
// each list) every object has bit 0 of its word +0x3c set (a1 != 0, the whole register) or cleared. a0 is not read. The listing
// leaves v0 = 0 on every path, so the result is the 64-bit zero (as the original's registers show).
uint64_t Game_SetBit0OfWord3CInLists8E908F_C01670(uint64_t unk_a0, int64_t set)
{
    (void)unk_a0;
    sweepList(t104::handleTable(), 0x8E, set);
    sweepList(t104::handleTable(), 0x90, set);
    sweepList(t104::handleTable(), 0x8F, set);
    return 0u;
}

// orig zettai 0x00164328, mugen-1 0x0016e768, mugen-2 0x00165dc8, eigou-1 0x00171588, eigou-2 0x0016f288; cluster C01671
// descriptive name: the sibling of C01670 for the lists 0x91, 0x93 and 0x92 (in that order).
uint64_t Game_SetBit0OfWord3CInLists919392_C01671(uint64_t unk_a0, int64_t set)
{
    (void)unk_a0;
    sweepList(t104::handleTable(), 0x91, set);
    sweepList(t104::handleTable(), 0x93, set);
    sweepList(t104::handleTable(), 0x92, set);
    return 0u;
}

// orig zettai 0x001e1520, mugen-1 0x001f9b00, mugen-2 0x001e2fc8, eigou-1 0x00204290, eigou-2 0x001fa6e0; cluster C03628
// descriptive name: flag != 0 (the whole register) clears the word at +0x678 (+0x67c mugen-1 / eigou-2, +0x6a4 eigou-1) and sets
// bit 8 of the word +0x48, flag == 0 clears bit 8. Then the object of the interface handle table entry 3 (Game_GetTableWord4OrDefault
// of the CIntefaceMgr singleton, resolved through the handle table) gets the flag (low word) stored at +0x5c (C03334).
void Game_SetInterfaceFlag100_C03628(gptr<void> self, int64_t flag)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClearOffset = 0x6A4u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kClearOffset = 0x67Cu;
#else
    constexpr uint32_t kClearOffset = 0x678u;
#endif
    if (flag != 0)
    {
        const uint32_t word = field<uint32_t>(self, 0x48);
        field<uint32_t>(self, kClearOffset) = 0u;
        field<uint32_t>(self, 0x48) = word | 0x100u;
    }
    else
    {
        const uint32_t word = field<uint32_t>(self, 0x48);
        field<uint32_t>(self, 0x48) = word & 0xFFFFFEFFu;
    }
    const gptr<void> table = t104::handleTable();
    const gptr<void> mgr = t104::interfaceMgr();
    const uint32_t handle = Game_GetTableWord4OrDefault(mgr, 3u);
    const uint32_t object = HandleTable_GetValue(table, handle);
    Game_StoreWord5C_C03334(gptr<void>(object), static_cast<uint32_t>(flag));
}

// orig zettai 0x001e2c20, mugen-1 0x001fb1e8, mugen-2 0x001e46c8, eigou-1 0x00205a20, eigou-2 0x001fbdc8; cluster C03646
// descriptive name: when the word +0x4c is 3 .. 6 (unsigned difference below 4) the floats +0xe0 / +0xe4 are set to 0.25 and the Cg
// object +0x5c of the manager +0x50 is hidden (Cg_SetVisible, flag 0). With flag == 0 (the whole register) the state +0x4c becomes 1
// and the Cg object +0x58 is started in mode 2 (Cg_Start, t 0.0); then Game_StepEffectTimer(0.25) runs on the object of the handle
// of interface entry 4. With flag != 0 the state becomes 0 and the Cg object +0x58 is hidden. Last, a non-zero word +0xe8 is given to
// Common_ActivateSlot (with the pointer variable kData_Ptr_ActivateSlotMgr_t104) and cleared. Returns nothing (v0 is scratch).
void Game_StopOrStartInterfaceCg_C03646(gptr<void> self, int64_t flag)
{
    const uint32_t state = field<uint32_t>(self, 0x4C);
    if (!(static_cast<uint32_t>(state - 3u) < 4u))
        return;
    const float quarter = ::ga2::floatFromBits(0x3E800000u);
    field<uint32_t>(self, 0xE4) = 0x3E800000u;
    field<uint32_t>(self, 0xE0) = 0x3E800000u;
    (void)Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x50)), gptr<void>(field<uint32_t>(self, 0x5C)), 0);
    int32_t slotWord;
    if (flag == 0)
    {
        field<uint32_t>(self, 0x4C) = 1u;
        (void)Cg_Start(::ga2::floatFromBits(0u), gptr<void>(field<uint32_t>(self, 0x50)), gptr<void>(field<uint32_t>(self, 0x58)), 2);
        const gptr<void> table = t104::handleTable();
        const gptr<void> mgr = t104::interfaceMgr();
        const uint32_t handle = Game_GetTableWord4OrDefault(mgr, 4u);
        const uint32_t object = HandleTable_GetValue(table, handle);
        Game_StepEffectTimer(gptr<void>(object), quarter);
        slotWord = field<int32_t>(self, 0xE8);
    }
    else
    {
        field<uint32_t>(self, 0x4C) = 0u;
        (void)Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x50)), gptr<void>(field<uint32_t>(self, 0x58)), 0);
        slotWord = field<int32_t>(self, 0xE8);
    }
    if (slotWord != 0)
    {
        Common_ActivateSlot(gptr<void>(at<uint32_t>(kData_Ptr_ActivateSlotMgr_t104)), slotWord);
        field<uint32_t>(self, 0xE8) = 0u;
    }
}

// orig zettai 0x001ee370, mugen-1 0x002073a0, mugen-2 0x001efe28, eigou-1 0x002136c0, eigou-2 0x002080e0; cluster C03813
// descriptive name: the object of the handle of CIntefaceMgr entry 0xc (0xd on eigou-1) is looked up through the handle table.
// a2 == 0 (the whole register): Game_StartCgAt48_C04075 runs on it and 1 is returned; otherwise the result is 1 when
// Game_GetWord_C04076 of it is not zero, else 0. a0 and a1 are not read.
int32_t Game_StartOrQueryInterfaceObject_C03813(uint64_t unk_a0, uint64_t unk_a1, int64_t mode)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEntry = 0xDu;
#else
    constexpr uint32_t kEntry = 0xCu;
#endif
    (void)unk_a0;
    (void)unk_a1;
    if (mode == 0)
    {
        const gptr<void> table = t104::handleTable();
        const gptr<void> mgr = t104::interfaceMgr();
        const uint32_t object = HandleTable_GetValue(table, Game_GetTableWord4OrDefault(mgr, kEntry));
        (void)Game_StartCgAt48_C04075(gptr<void>(object));
        return 1;
    }
    const gptr<void> table = t104::handleTable();
    const gptr<void> mgr = t104::interfaceMgr();
    const uint32_t object = HandleTable_GetValue(table, Game_GetTableWord4OrDefault(mgr, kEntry));
    return Game_GetWord_C04076(gptr<void>(object)) != 0 ? 1 : 0;
}

// orig zettai 0x001f87a8, mugen-1 0x00211d60, mugen-2 0x001fa250, eigou-1 0x0021e3f8, eigou-2 0x00212ac0; cluster C03967
// descriptive name: the handles in the words +0x28 + 4 i (i below the signed count at +0x68, which is read again every turn) are
// resolved through the handle table (created on first use in every turn); the first object whose word +0x74 equals the key (the
// sign extended word against the whole register a1) is returned, else 0. Handles that do not resolve are skipped.
gptr<void> Game_FindHandleObjectByWord74_C03967(gptr<void> self, int64_t key)
{
    int32_t index = 0;
    if (field<int32_t>(self, 0x68) > 0)
    {
        uint32_t cursor = self.addr + 0x28u;
        do
        {
            const gptr<void> table = t104::handleTable();
            const uint32_t handle = at<uint32_t>(cursor);
            cursor += 4u;
            const uint32_t object = HandleTable_GetValue(table, handle);
            if (object != 0u)
            {
                if (static_cast<int64_t>(field<int32_t>(gptr<void>(object), 0x74)) == key)
                    return gptr<void>(object);
            }
            ++index;
        } while (index < field<int32_t>(self, 0x68));
    }
    return gptr<void>(0u);
}

// orig zettai 0x001fa6f0, mugen-1 0x00213ca0, mugen-2 0x001fc198, eigou-1 0x00220618, eigou-2 0x00214a00; cluster C03985
// descriptive name: maps the signed word +0x4c of the object the pointer variable kData_Ptr_StateOwner_t104 holds to a code:
// 2 -> 3, 4 -> 0xd, other values of 3 and above -> 0xe, below 3 (and not 1) -> 0xe. For 1 the object of the handle of CIntefaceMgr
// entry 0 is looked up and Game_GetBit3OfWord48 of it gives 1 when it is 0, else 2.
int32_t Game_MapStateWord4CToCode_C03985()
{
    const int32_t state = field<int32_t>(gptr<void>(at<uint32_t>(kData_Ptr_StateOwner_t104)), 0x4C);
    if (state == 2)
        return 3;
    if (!(state < 3))
        return state == 4 ? 0xD : 0xE;
    if (state != 1)
        return 0xE;
    const gptr<void> table = t104::handleTable();
    const gptr<void> mgr = t104::interfaceMgr();
    const uint32_t object = HandleTable_GetValue(table, Game_GetTableWord4OrDefault(mgr, 0u));
    return Game_GetBit3OfWord48(gptr<void>(object)) == 0u ? 1 : 2;
}
GA2_END_DISC_NS
