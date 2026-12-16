// Wave t34: the per-frame state selectors of the scene object (the word at +0x334 / +0x354 / +0x2F4 depending on the disc
// family). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/data_addr_wave_t30.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x189ba0, eigou-2 0x18a6c0; cluster C07298
// Selects the state word +0x334 from the phase word +0x33C and updates it:
//   phase 2: with self +0x168 equal to game +0x554 the game's mode word +0x450 decides (0 or 3: the compare below unless
//     self +0x170 == 3 and C01970 is 0, then 2; 1: 3 when +0x378 is set, else 2; others 2); otherwise (self +0x170 being 3 or 0xE needs
//     +0x170 == 3 and a non-zero C01970, else 2) the compare below: 2 when +0x21C < +0x218, else 3 when +0x220 is set, else 2.
//   phase 3: copies +0x340 to +0x344; with +0x170 equal to 3 or 0xE: 6 when Game_IsWord16CZeroOrLimit(+0x340) and +0x210 != +0x20C,
//     else 4, or 7 when the object +0x340 has +0x204 != +0x200 and Game_IsWord16COneOrConst(+0x340); otherwise 4 when
//     Game_IsWord16CZeroOrLimit(self) is set, or when it is not 1 for +0x340, or +0x210 == +0x20C; else 6.
//   phase 1: state 1. Then, with the game's +0x554 positive, Game_GetTableWord178 (game, +0x554) gives a record whose word +0xAA4 is
//   cleared when non-zero and self +0x170 == 3.
void Game_StepSceneState_C07298(gptr<void> self)
{
    const int32_t phase = field<int32_t>(self, 0x33C);
    const gptr<void> game0(::ga2::at<uint32_t>(kData_GameObjPtr_2cca6c_t30));
    auto setState = [&](uint32_t value) { field<uint32_t>(self, 0x334) = value; };
    // 189c80: 2 when +0x21C < +0x218, else 3 when +0x220 is non-zero, else 2
    auto compare = [&]() {
        if (field<int32_t>(self, 0x21C) < field<int32_t>(self, 0x218))
            setState(2u);
        else
            setState(field<uint32_t>(self, 0x220) != 0u ? 3u : 2u);
    };
    if (phase == 2)
    {
        if (field<int32_t>(self, 0x168) != field<int32_t>(game0, 0x554))
        {
            const int32_t kind = field<int32_t>(self, 0x170);
            const bool special = kind == 3 || kind == 0xE;
            if (special)
            {
                if (field<int32_t>(self, 0x170) != 3)
                    setState(2u);
                else if (Game_GetSceneSaveLoadGlobalWord() == 0u)
                    setState(2u);
                else
                    compare();
            }
            else
            {
                compare();
            }
        }
        else
        {
            const int32_t mode = field<int32_t>(game0, 0x450);
            if (mode == 0 || mode == 3)
            {
                if (field<int32_t>(self, 0x170) != 3)
                    compare();
                else if (Game_GetSceneSaveLoadGlobalWord() != 0u)
                    compare();
                else
                    setState(static_cast<uint32_t>(phase));
            }
            else if (mode == 1)
            {
                setState(field<uint32_t>(self, 0x378) != 0u ? 3u : 2u);
            }
            else
            {
                setState(2u);
            }
        }
    }
    else if (phase == 3)
    {
        const uint32_t object = field<uint32_t>(self, 0x340);
        const int32_t kind = field<int32_t>(self, 0x170);
        field<uint32_t>(self, 0x344) = object;
        if (kind == 3 || kind == 0xE)
        {
            if (Game_IsWord16CZeroOrLimit(gptr<void>(object)) != 0u && field<uint32_t>(self, 0x210) != field<uint32_t>(self, 0x20C))
            {
                setState(6u);
            }
            else if (Game_IsWord16COneOrConst(gptr<void>(field<uint32_t>(self, 0x340))) == 0u)
            {
                setState(4u);
            }
            else
            {
                const gptr<void> current(field<uint32_t>(self, 0x340));
                setState(field<uint32_t>(current, 0x204) != field<uint32_t>(current, 0x200) ? 7u : 4u);
            }
        }
        else if (Game_IsWord16CZeroOrLimit(self) != 0u)
        {
            setState(4u);
        }
        else if (Game_IsWord16CZeroOrLimit(gptr<void>(field<uint32_t>(self, 0x340))) != 1u)
        {
            setState(4u);
        }
        else
        {
            setState(field<uint32_t>(self, 0x210) == field<uint32_t>(self, 0x20C) ? 4u : 6u);
        }
    }
    else if (phase == 1)
    {
        setState(static_cast<uint32_t>(phase));
    }
    const gptr<void> game(::ga2::at<uint32_t>(kData_GameObjPtr_2cca6c_t30));
    const int32_t index = field<int32_t>(game, 0x554);
    uint64_t record = 0u;
    if (index > 0)
        record = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(Game_GetTableWord178(game, index))));
    if (record != 0u && field<int32_t>(self, 0x170) == 3)
    {
        const gptr<void> slot(static_cast<uint32_t>(record) + 0xAA4u);
        if (field<uint32_t>(slot, 0) != 0u)
            field<uint32_t>(slot, 0) = 0u;
    }
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x17ed90, mugen-2 0x180830; cluster C06889
// Selects the state word +0x2F4 from the phase word +0x2F8 (zettai / mugen-2 layout of the scene object) and updates it.
//   phase 2: the word +0x168 against the game object's +0x544: when it differs, 3 or 0x37 need +0x168 == 3 and a non-zero
//     C01970, otherwise 2; every other value (and the cases the first test passes) take the compare below: 2 when +0x1E8 != +0x1E4,
//     else 3 when +0x1EC is set, else 2. When it is equal Game_GetWord448(game) (called up to three times) selects: 0 or 3 -> the
//     +0x168 test above (+0x168 != 3 -> compare; +0x168 == 3 -> compare when C01970 is non-zero, else 2); 1 -> 3 when +0x338 is set,
//     else 2; others 2.
//   phase 3: copies +0x2FC to +0x300; for +0x168 not 3 or 0x37: Game_RangeBaseOfWord168 of the object and of +0x2FC give 6 or 4
//     (4 when the range base of self is 0 or 0x32 or those of +0x2FC are neither 0 nor 0x32, otherwise 6 when +0x1DC != +0x1D8);
//     for 3 / 0x37: 6 when the range base of +0x2FC is 0 or 0x32 and +0x1DC != +0x1D8, else 7 when its range base is 1 or 0x33 and
//     +0x1D0 != +0x1CC of that object, else 4.
//   phase 1: state 1. Finally, with +0x168 == 3, the table word of the game object (Game_GetTableWord174, index game +0x544) has its
//   word +0x9B4 cleared when non-zero.
void Game_StepSceneState_C06889(gptr<void> self)
{
    const int32_t phase = field<int32_t>(self, 0x2F8);
    const uint32_t gamePointer = kData_GameObjPtr_2cca6c_t30;
    auto game = [&]() { return gptr<void>(::ga2::at<uint32_t>(gamePointer)); };
    auto setState = [&](uint32_t value) { field<uint32_t>(self, 0x2F4) = value; };
    auto compare = [&]() {
        if (field<uint32_t>(self, 0x1E8) != field<uint32_t>(self, 0x1E4))
            setState(2u);
        else
            setState(field<uint32_t>(self, 0x1EC) != 0u ? 3u : 2u);
    };
    if (phase == 2)
    {
        const int32_t word168 = field<int32_t>(self, 0x168);
        if (word168 != field<int32_t>(game(), 0x544))
        {
            if (word168 == 3 || word168 == 0x37)
            {
                if (word168 != 3)
                    setState(2u);
                else if (Game_GetSceneSaveLoadGlobalWord() == 0u)
                    setState(2u);
                else
                    compare();
            }
            else
            {
                compare();
            }
        }
        else
        {
            bool handle = false;
            if (Game_GetWord448(game()) == 0u)
                handle = true;
            else if (Game_GetWord448(game()) == 3u)
                handle = true;
            if (handle)
            {
                if (field<int32_t>(self, 0x168) != 3)
                    compare();
                else if (Game_GetSceneSaveLoadGlobalWord() == 0u)
                    setState(static_cast<uint32_t>(phase));
                else
                    compare();
            }
            else if (Game_GetWord448(game()) == 1u)
            {
                setState(field<uint32_t>(self, 0x338) != 0u ? 3u : 2u);
            }
            else
            {
                setState(2u);
            }
        }
    }
    else if (phase == 3)
    {
        const uint32_t other = field<uint32_t>(self, 0x2FC);
        const int32_t word168 = field<int32_t>(self, 0x168);
        field<uint32_t>(self, 0x300) = other;
        if (!(word168 == 3 || word168 == 0x37))
        {
            bool differs = false;
            const int32_t first = Game_RangeBaseOfWord168(self);
            if (first != 0 && Game_RangeBaseOfWord168(self) != 0x32)
            {
                if (Game_RangeBaseOfWord168(gptr<void>(field<uint32_t>(self, 0x2FC))) == 0)
                {
                    differs = field<uint32_t>(self, 0x1DC) != field<uint32_t>(self, 0x1D8);
                }
                else if (Game_RangeBaseOfWord168(gptr<void>(field<uint32_t>(self, 0x2FC))) == 0x32)
                {
                    differs = field<uint32_t>(self, 0x1DC) != field<uint32_t>(self, 0x1D8);
                }
            }
            setState(differs ? 6u : 4u);
        }
        else
        {
            const gptr<void> object(other);
            bool six = false;
            if (Game_RangeBaseOfWord168(object) == 0)
            {
                six = field<uint32_t>(self, 0x1DC) != field<uint32_t>(self, 0x1D8);
            }
            else if (Game_RangeBaseOfWord168(gptr<void>(field<uint32_t>(self, 0x2FC))) == 0x32)
            {
                six = field<uint32_t>(self, 0x1DC) != field<uint32_t>(self, 0x1D8);
            }
            if (six)
            {
                setState(6u);
            }
            else
            {
                bool seven = false;
                if (Game_RangeBaseOfWord168(gptr<void>(field<uint32_t>(self, 0x2FC))) == 1)
                    seven = true;
                else if (Game_RangeBaseOfWord168(gptr<void>(field<uint32_t>(self, 0x2FC))) == 0x33)
                    seven = true;
                if (seven)
                {
                    const gptr<void> current(field<uint32_t>(self, 0x2FC));
                    setState(field<uint32_t>(current, 0x1D0) != field<uint32_t>(current, 0x1CC) ? 7u : 4u);
                }
                else
                {
                    setState(4u);
                }
            }
        }
    }
    else if (phase == 1)
    {
        setState(static_cast<uint32_t>(phase));
    }
    if (field<int32_t>(self, 0x168) == 3)
    {
        gptr<void> g = game();
        const gptr<void> record(Game_GetTableWord174(g, field<int32_t>(g, 0x544)));
        if (field<uint32_t>(record, 0x9B4) != 0u)
        {
            g = game();
            const gptr<void> again(Game_GetTableWord174(g, field<int32_t>(g, 0x544)));
            field<uint32_t>(again, 0x9B4) = 0u;
        }
    }
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x18eec8; cluster C02146
// Selects the state word +0x354 from the phase word +0x35C (Eigou-1 layout of the scene object) and updates it, as C07298 does for
// the other discs: phase 2 compares +0x168 with the game object's +0x5FC (mode word +0x4F0: 0 or 3 look at the object +0x360, which
// stops the update with state 2 when its word +0x170 is 0x3D and the game byte +0xB85 is 4, then at +0x170 == 3 with C01970, then
// the compare 2 / 3 from +0x224, +0x228, +0x22C; 1: 3 when +0x398 is set; others 2), phase 3 copies +0x360 to +0x364 and chooses 4, 6 or 7
// from Game_IsWord16CZeroOrLimit / Game_IsWord16COneOrConst, phase 1 gives 1; finally the table record of the game object
// (Game_GetTableWord174, index +0x5FC) has its word +0xBA4 cleared when non-zero and +0x170 == 3.
void Game_StepSceneState_C02146(gptr<void> self)
{
    const int32_t phase = field<int32_t>(self, 0x35C);
    const uint32_t gamePointer = kData_GameObjPtr_2cca6c_t30;
    auto game = [&]() { return gptr<void>(::ga2::at<uint32_t>(gamePointer)); };
    auto setState = [&](uint32_t value) { field<uint32_t>(self, 0x354) = value; };
    // 2 when +0x228 < +0x224, else 3 when +0x22C is set, else 2
    auto compare = [&]() {
        if (field<int32_t>(self, 0x224) <= field<int32_t>(self, 0x228))
            setState(field<uint32_t>(self, 0x22C) != 0u ? 3u : 2u);
        else
            setState(2u);
    };
    if (phase == 2)
    {
        if (field<int32_t>(self, 0x168) != field<int32_t>(game(), 0x5FC))
        {
            const int32_t kind = field<int32_t>(self, 0x170);
            if (kind == 3 || kind == 0xE)
            {
                const int32_t current = field<int32_t>(self, 0x170);
                if (current != 3)
                {
                    if (current == 0xE && field<int32_t>(self, 0x16C) != 0x3D)
                        compare();
                    else
                        setState(2u);
                }
                else if (Game_GetSceneSaveLoadGlobalWord() == 0u)
                {
                    const int32_t again = field<int32_t>(self, 0x170);
                    if (again == 0xE && field<int32_t>(self, 0x16C) != 0x3D)
                        compare();
                    else
                        setState(2u);
                }
                else
                {
                    compare();
                }
            }
            else
            {
                compare();
            }
        }
        else
        {
            const int32_t mode = field<int32_t>(game(), 0x4F0);
            if (mode == 0 || mode == 3)
            {
                const uint32_t other = field<uint32_t>(self, 0x360);
                bool stop = false;
                if (other != 0u && field<int32_t>(gptr<void>(other), 0x170) == 0x3D && field<uint8_t>(game(), 0xB85) == 4u)
                    stop = true;
                if (stop)
                {
                    setState(static_cast<uint32_t>(phase));
                }
                else if (field<int32_t>(self, 0x170) == 3 && Game_GetSceneSaveLoadGlobalWord() == 0u)
                {
                    setState(static_cast<uint32_t>(phase));
                }
                else
                {
                    compare();
                }
            }
            else if (mode == 1)
            {
                setState(field<uint32_t>(self, 0x398) != 0u ? 3u : 2u);
            }
            else
            {
                setState(2u);
            }
        }
    }
    else if (phase == 3)
    {
        const uint32_t object = field<uint32_t>(self, 0x360);
        field<uint32_t>(self, 0x364) = object;
        const int32_t kind = field<int32_t>(self, 0x170);
        bool special = kind == 3 || kind == 0xE;
        if (special)
            special = field<int32_t>(self, 0x170) != 0xE || field<int32_t>(self, 0x16C) == 0x3D;
        if (special)
        {
            if (Game_IsWord16CZeroOrLimit(gptr<void>(object)) != 0u && field<uint32_t>(self, 0x21C) != field<uint32_t>(self, 0x218))
            {
                setState(6u);
            }
            else if (Game_IsWord16COneOrConst(gptr<void>(field<uint32_t>(self, 0x360))) == 0u)
            {
                setState(4u);
            }
            else
            {
                const gptr<void> current(field<uint32_t>(self, 0x360));
                setState(field<uint32_t>(current, 0x208) != field<uint32_t>(current, 0x200) ? 7u : 4u);
            }
        }
        else if (Game_IsWord16CZeroOrLimit(self) != 0u)
        {
            setState(4u);
        }
        else if (Game_IsWord16CZeroOrLimit(gptr<void>(field<uint32_t>(self, 0x360))) != 1u)
        {
            setState(4u);
        }
        else
        {
            setState(field<uint32_t>(self, 0x21C) == field<uint32_t>(self, 0x218) ? 4u : 6u);
        }
    }
    else if (phase == 1)
    {
        setState(static_cast<uint32_t>(phase));
    }
    const gptr<void> endGame = game();
    const int32_t index = field<int32_t>(endGame, 0x5FC);
    uint64_t record = 0u;
    if (index > 0)
        record = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(Game_GetTableWord174(endGame, index))));
    if (record != 0u && field<int32_t>(self, 0x170) == 3)
    {
        const gptr<void> slot(static_cast<uint32_t>(record) + 0xBA4u);
        if (field<uint32_t>(slot, 0) != 0u)
            field<uint32_t>(slot, 0) = 0u;
    }
}
#endif

GA2_END_DISC_NS
