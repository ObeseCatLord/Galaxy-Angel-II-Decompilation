// Selection link setters of the game proper (wave t38): the three forms (C06890 on zettai and mugen-2, C07299 on mugen-1 and
// eigou-2, C02147 on eigou-1) of the function that stores a link target and a flag in the selection indicator object and
// updates the entry it points at. Names are descriptive (no symbols); every number that differs between the discs is taken
// from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

#if !GA2_DISC_IS(EIGOU_1)
    // The body shared by C06890 and C07299. self is the selection indicator, flag the word stored at +0x2f8 (+0x33c), target the
    // new link (stored as a word at +0x2fc, +0x340). The target register is compared as 64 bits with the entry word of self,
    // a word loaded sign-extended (the original has no narrowing of the argument).
    void setSelectionLink(gptr<void> self, int32_t flag, int64_t target)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kClearA = 0x1FC, kClearB = 0x304, kFlag = 0x2F8, kSelected = 0x544, kEntry = 0xA9C,
                           kEntryWord = 0x364, kLink = 0x2FC, kBlend = 0x5EC, kPending = 0x9B0, kBlendSource = 0xABC,
                           kShowA = 0xAAC, kShowB = 0xAD0, kClearC = 0x2F4, kRandomize = 0x1F4, kModeTail = 0x168;
#else
        constexpr uint32_t kClearA = 0x234, kClearB = 0x348, kFlag = 0x33C, kSelected = 0x554, kEntry = 0xC4C,
                           kEntryWord = 0x3BC, kLink = 0x340, kBlend = 0x648, kPending = 0xAA0, kBlendSource = 0xC80,
                           kShowA = 0xC74, kShowB = 0xCA0, kClearC = 0x334, kRandomize = 0x22C, kModeTail = 0x170;
#endif
        field<uint32_t>(self, kClearA) = 0u;
        field<uint32_t>(self, kClearB) = 0u;
        field<int32_t>(self, kFlag) = flag;
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        if (field<int32_t>(self, 0x168) != field<int32_t>(game, kSelected))
        {
            field<uint32_t>(self, kLink) = static_cast<uint32_t>(target);
            field<uint32_t>(self, kBlend) = 0u;
        }
        else
        {
            const int64_t entry = field<int32_t>(self, kEntry);
            if (field<int32_t>(self, 0x160) != 0 || entry == 0 ||
                field<int32_t>(gptr<void>(static_cast<uint32_t>(entry)), kEntryWord) == 0)
            {
                field<uint32_t>(self, kLink) = static_cast<uint32_t>(target);
                field<uint32_t>(self, kBlend) = 0u;
                field<uint32_t>(self, kPending) = 0u;
            }
            else if (target != entry)
            {
                field<uint32_t>(self, kBlend) = 0u;
                field<uint32_t>(self, kLink) = static_cast<uint32_t>(target);
                field<uint32_t>(self, kPending) = 1u;
            }
            else
            {
                field<uint32_t>(self, kLink) = static_cast<uint32_t>(entry);
                field<uint32_t>(self, kBlend) = field<uint32_t>(self, kBlendSource);
                field<uint32_t>(self, kPending) = 0u;
                field<uint32_t>(self, kShowA) = 1u;
                field<uint32_t>(self, kShowB) = 1u;
            }
        }
        if (field<int32_t>(self, kFlag) == 0)
        {
            field<uint32_t>(self, kClearC) = 0u;
            if (field<int32_t>(self, kRandomize) != 0)
                Game_RandomizeFloatPair(self);
        }
        if (field<int32_t>(self, kModeTail) == 3)
        {
            const gptr<void> game2(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const gptr<void> table(Game_GetTableWord174(game2, field<int32_t>(game2, kSelected)));
            field<uint32_t>(table, 0x9B4) = 0u;
#else
            const int32_t index = field<int32_t>(game2, kSelected);
            const uint32_t slot = index > 0 ? Game_GetTableWord178(game2, index) : 0u;
            if (slot != 0u)
                field<uint32_t>(gptr<void>(slot), 0xAA4) = 0u;
#endif
        }
    }
#endif
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0017f038, mugen-2 0x00180ad8; cluster C06890
// descriptive name: sets the link target (word +0x2fc) and the flag (+0x2f8) of the selection indicator, see setSelectionLink.
// The target register is compared as 64 bits with the entry word at +0xa9c. Ends with Game_StepSceneState_C06889.
void Game_SetSelectionLink_C06890(gptr<void> self, int32_t flag, int64_t target)
{
    setSelectionLink(self, flag, target);
    Game_StepSceneState_C06889(self);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00189de8, eigou-2 0x0018a908; cluster C07299
// The mugen-1 / eigou-2 form of Game_SetSelectionLink_C06890 (word offsets +0x234 .. +0xca0, table Game_GetTableWord178 with a
// positive index only); ends with Game_StepSceneState_C07298.
void Game_SetSelectionLink_C07299(gptr<void> self, int32_t flag, int64_t target)
{
    setSelectionLink(self, flag, target);
    Game_StepSceneState_C07298(self);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0018f178; cluster C02147
// The eigou-1 form of the selection link setter, recursive over the selection table. As C06890 (offsets +0x240, +0x36c, +0x35c
// flag, +0x360 link, +0x720 blend, +0xba0 pending flag, +0x354 / +0x238 / +0xd4c / +0xd80 / +0xd74 / +0xda0 / +0x3ec) it sets
// the link of self. When propagate (a3, 64 bit) is not 0 it stores the owner word at +0x368 (self or the target by the flag
// and Game_IsWord16CZeroOrLimit of self and of the target) and walks the 100 entries of the table (Game_GetTableWord174): each
// other entry whose words +0x184, +0x3ec and +0x208 are set, whose owner word +0x368 is self, that is not the target and, with
// recursed (t0, 64 bit) 0, whose +0x16c is not 1, whose +0x398 is 0 and +0x354 is not 7, and which matches the flag 2 (+0x21c
// above 0) or 3 (both words 16c of the entry and the target pass and +0x21c differs from +0x218) is set to the same link with
// propagate 0 and recursed 1. Ends like C06890 with the +0xba4 word of the selected table entry cleared and
// Game_StepSceneState_C02146.
void Game_SetSelectionLink_C02147(gptr<void> self, int32_t flag, int64_t target, int64_t propagate, int64_t recursed)
{
    field<uint32_t>(self, 0x240) = 0u;
    field<uint32_t>(self, 0x36C) = 0u;
    field<int32_t>(self, 0x35C) = flag;
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        if (field<int32_t>(self, 0x168) != field<int32_t>(game, 0x5FC))
        {
            field<uint32_t>(self, 0x360) = static_cast<uint32_t>(target);
            field<uint32_t>(self, 0x720) = 0u;
        }
        else
        {
            const int64_t entry = field<int32_t>(self, 0xD4C);
            if (field<int32_t>(self, 0x160) != 0 || entry == 0 ||
                field<int32_t>(gptr<void>(static_cast<uint32_t>(entry)), 0x3EC) == 0)
            {
                field<uint32_t>(self, 0x360) = static_cast<uint32_t>(target);
                field<uint32_t>(self, 0x720) = 0u;
                field<uint32_t>(self, 0xBA0) = 0u;
            }
            else if (target != entry)
            {
                field<uint32_t>(self, 0x720) = 0u;
                field<uint32_t>(self, 0x360) = static_cast<uint32_t>(target);
                field<uint32_t>(self, 0xBA0) = 1u;
            }
            else
            {
                field<uint32_t>(self, 0x360) = static_cast<uint32_t>(entry);
                field<uint32_t>(self, 0x720) = field<uint32_t>(self, 0xD80);
                field<uint32_t>(self, 0xBA0) = 0u;
                field<uint32_t>(self, 0xD74) = 1u;
                field<uint32_t>(self, 0xDA0) = 1u;
            }
        }
    }
    if (field<int32_t>(self, 0x35C) == 0)
    {
        field<uint32_t>(self, 0x354) = 0u;
        if (field<int32_t>(self, 0x238) != 0)
            Game_RandomizeFloatPair(self);
    }
    if (propagate != 0)
    {
        if (field<int32_t>(self, 0x35C) != 3)
            field<uint32_t>(self, 0x368) = self.addr;
        else if (Game_IsWord16CZeroOrLimit(self) != 0u)
            field<uint32_t>(self, 0x368) = static_cast<uint32_t>(target);
        else if (Game_IsWord16CZeroOrLimit(gptr<void>(field<uint32_t>(self, 0x360))) == 0u)
            field<uint32_t>(self, 0x368) = static_cast<uint32_t>(target);
        else if (field<int32_t>(self, 0x21C) != field<int32_t>(self, 0x218))
            field<uint32_t>(self, 0x368) = self.addr;
        else
            field<uint32_t>(self, 0x368) = static_cast<uint32_t>(target);

        for (int32_t i = 0; i < 100; ++i)
        {
            const int64_t other = static_cast<int32_t>(Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), i));
            bool update = false;
            if (field<int32_t>(self, 0x168) != i && other != 0)
            {
                const gptr<void> e(static_cast<uint32_t>(other));
                const bool linked = field<int32_t>(e, 0x184) != 0 && field<int32_t>(e, 0x3EC) != 0 &&
                                    field<int32_t>(e, 0x208) > 0 && field<int32_t>(e, 0x368) != 0 &&
                                    field<int32_t>(e, 0x368) == static_cast<int32_t>(self.addr) && target != other;
                if (linked && (recursed != 0 || field<int32_t>(e, 0x16C) != 1) && field<int32_t>(e, 0x398) == 0 &&
                    field<int32_t>(e, 0x354) != 7)
                {
                    const int32_t mode = field<int32_t>(self, 0x35C);
                    if (mode == 2)
                        update = field<int32_t>(e, 0x21C) > 0;
                    else if (mode == 3)
                        update = Game_IsWord16CZeroOrLimit(e) == 0u &&
                                 Game_IsWord16CZeroOrLimit(gptr<void>(field<uint32_t>(self, 0x360))) != 0u &&
                                 field<int32_t>(e, 0x21C) != field<int32_t>(e, 0x218);
                }
            }
            if (update)
                Game_SetSelectionLink_C02147(gptr<void>(static_cast<uint32_t>(other)), field<int32_t>(self, 0x35C), target, 0, 1);
        }
    }
    if (field<int32_t>(self, 0x170) == 3)
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        const int32_t index = field<int32_t>(game, 0x5FC);
        const uint32_t slot = index > 0 ? Game_GetTableWord174(game, index) : 0u;
        if (slot != 0u)
            field<uint32_t>(gptr<void>(slot), 0xBA4) = 0u;
    }
    Game_StepSceneState_C02146(self);
}
#endif
GA2_END_DISC_NS
