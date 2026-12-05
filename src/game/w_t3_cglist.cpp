// Cg list functions of the game proper (wave t3), the companions of the wave t1 ones (w_t1_cglist.cpp): the object keeps the
// list's begin and end pointers at +4 and +8 (one word per Cg object pointer), a selected index at +0x10 and a flag word at
// +0x1c. The Cg manager is reached through the global game pointer kData_GamePtr_2cca6c: on zettai and mugen-2 by the
// accessor Game_GetWord458 (the word at +0x458), on the other discs as the word at +0x460 (+0x500 on eigou-1) of the game
// object. Each pass re-reads the list end and the global pointer the way the original does, because the setter is a call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // The Cg manager the original loads before every setter call.
    inline gptr<void> cgManager()
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_FAMILY_IS(A)
        return gptr<void>(Game_GetWord458(game));
#elif GA2_FAMILY_IS(C)
        return gptr<void>(field<uint32_t>(game, 0x500));
#else
        return gptr<void>(field<uint32_t>(game, 0x460));
#endif
    }
}

// orig zettai 0x001ca2d8, mugen-1 0x00163210, mugen-2 0x001cbd78, eigou-1 0x00165258, eigou-2 0x00163c88; cluster 1628
// Selects entry idx of the list: nothing when idx is already the selected index (+0x10) or is beyond the last entry
// (unsigned compare of count - 1 against idx, so an empty list does not stop it). Otherwise every entry is hidden
// (Cg_SetVisible flag 0), the entry idx is set to the visibility bit 0 of the word at +0x1c, and +0x10 = idx.
void Game_SelectCgListEntry(gptr<void> self, int32_t idx)
{
    if (field<int32_t>(self, 0x10) == idx)
        return;
    const uint32_t end = field<uint32_t>(self, 8);
    const uint32_t begin = field<uint32_t>(self, 4);
    const int32_t last = (static_cast<int32_t>(end - begin) >> 2) - 1;
    if (static_cast<uint64_t>(static_cast<int64_t>(last)) < static_cast<uint64_t>(static_cast<int64_t>(idx)))
        return;
    uint32_t cur = begin;
    if (cur != end)
    {
        for (;;)
        {
            const gptr<void> mgr = cgManager();
            const gptr<void> obj(field<uint32_t>(gptr<void>(cur), 0));
            cur += 4u;
            Cg_SetVisible(mgr, obj, 0);
            if (cur == field<uint32_t>(self, 8))
                break;
        }
    }
    const gptr<void> mgr = cgManager();
    const uint32_t flag = field<uint32_t>(self, 0x1C);
    const gptr<void> obj(field<uint32_t>(gptr<void>(field<uint32_t>(self, 4) + static_cast<uint32_t>(idx) * 4u), 0));
    Cg_SetVisible(mgr, obj, static_cast<int32_t>(flag & 1u));
    field<int32_t>(self, 0x10) = idx;
}

// orig zettai 0x001ca470, mugen-2 0x001cbf10; cluster 7183
// Game_SetCgListVisible of wave t1 for zettai and mugen-2 (manager from Game_GetWord458): sets (flag != 0) or clears bit 0 of
// the word at +0x1c, then calls Cg_SetVisible once per list entry with that bit as the flag; the object is always the one the
// index word at +0x10 selects from the current list begin (every pass).
void Game_SetCgListVisibleW458(gptr<void> self, int32_t flag)
{
    if (flag != 0)
        field<uint32_t>(self, 0x1C) = field<uint32_t>(self, 0x1C) | 1u;
    else
        field<uint32_t>(self, 0x1C) = field<uint32_t>(self, 0x1C) & 0xfffffffeu;
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    for (;;)
    {
        const gptr<void> mgr = cgManager();
        cur += 4u;
        const uint32_t idx = field<uint32_t>(self, 0x10);
        const uint32_t base = field<uint32_t>(self, 4);
        const uint32_t bit = field<uint32_t>(self, 0x1C) & 1u;
        const gptr<void> obj(field<uint32_t>(gptr<void>(base + idx * 4u), 0));
        Cg_SetVisible(mgr, obj, static_cast<int32_t>(bit));
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}

// orig zettai 0x001ca510, mugen-2 0x001cbfb0; cluster 7184
// For every list entry: Cg_SetPosition(x - float at +0x14, y - float at +0x18, manager, entry) (manager from Game_GetWord458).
void Game_SetCgListPositionsW458(gptr<void> self, float x, float y)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    for (;;)
    {
        const gptr<void> mgr = cgManager();
        const float f12 = x - field<float>(self, 0x14);
        const float f13 = y - field<float>(self, 0x18);
        const gptr<void> obj(field<uint32_t>(gptr<void>(cur), 0));
        cur += 4u;
        Cg_SetPosition(f12, f13, mgr, obj);
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}

// orig zettai 0x001ca5a0, mugen-2 0x001cc040; cluster 7185
// For every list entry: Cg_SetFloats54(0.0, 0.0, value, manager, entry) (manager from Game_GetWord458).
void Game_SetCgListFloats54W458(gptr<void> self, float value)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    const float zero = 0.0f; // mtc1 $zero
    for (;;)
    {
        const gptr<void> mgr = cgManager();
        const gptr<void> obj(field<uint32_t>(gptr<void>(cur), 0));
        Cg_SetFloats54(zero, zero, value, mgr, obj);
        cur += 4u;
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}

// orig zettai 0x001ca6c8, mugen-2 0x001cc168; cluster 7187
// Cg_GetColor(manager, the entry the index word at +0x10 selects from the list begin at +4, out); returns its result
// (manager from Game_GetWord458).
uint32_t Game_GetCgListColorW458(gptr<void> self, gptr<uint8_t> out)
{
    const gptr<void> mgr = cgManager();
    const uint32_t idx = field<uint32_t>(self, 0x10);
    const uint32_t begin = field<uint32_t>(self, 4);
    const gptr<void> obj(field<uint32_t>(gptr<void>(begin + idx * 4u), 0));
    return Cg_GetColor(mgr, obj, out);
}

// orig zettai 0x001ca720, mugen-2 0x001cc1c0; cluster 7188
// For every list entry: Cg_SetColorBytes(manager, entry, rgba) (manager from Game_GetWord458). (The original spills rgba
// through an unaligned stack copy and masks it to 32 bits.)
void Game_SetCgListColorW458(gptr<void> self, uint32_t rgba)
{
    uint32_t cur = field<uint32_t>(self, 4);
    if (cur == field<uint32_t>(self, 8))
        return;
    for (;;)
    {
        const gptr<void> mgr = cgManager();
        const gptr<void> obj(field<uint32_t>(gptr<void>(cur), 0));
        cur += 4u;
        Cg_SetColorBytes(mgr, obj, rgba);
        if (cur == field<uint32_t>(self, 8))
            break;
    }
}
GA2_END_DISC_NS
