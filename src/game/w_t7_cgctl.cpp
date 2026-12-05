// Game_UpdateCgListByHolderKind (wave t7, cluster C02588): the per-frame update of a widget that follows the holder object's current
// target. The widget keeps a Cg list at +0x60 (its list object), a helper object word at +0x90, the shown target at +0x94 and
// +0x98, an alpha step at +0x9c with the step size at +0xa0, and a visibility word at +0x84. The holder object (the global
// kData_Word_2e8fbc) names the current target through the object at +0x514 (+0x524 on mugen-1 and eigou-2, +0x5c4 on eigou-1)
// whose kind word (+8) selects the branch; the entries' position is at +0x1a0/+0x1a4 (+0x1b0/+0x1b4 on mugen-1, eigou-1 and
// eigou-2). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t7.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig zettai 0x001a3000, mugen-1 0x001b0aa8, mugen-2 0x001a4aa0, eigou-1 0x001b6570, eigou-2 0x001b1640; cluster C02588
// When the holder's hidden word (Game_GetWord448 on zettai and mugen-2; +0x450 on mugen-1 and eigou-2, +0x4f0 on eigou-1) is
// not 0 the list is hidden. Otherwise, by the kind k of the current target object (jump table in the original: 0 and 3..10 form
// one case, 1 and 2 the other, k >= 11 neither):
//  - k = 0, 3..10: the target word at +0x28 of the object is stored at +0x94; the helper object (+0x90) is told to show (1) with
//    the target's position and the value of the table kData_Table_2e3198 indexed by Game_GetWord2F4 of the target, or to hide (0)
//    when there is no target; the list colour is read, its alpha byte set to 0x80 and +0x9c set to -(+0xa0), and written back;
//  - k = 1, 2: the target word at +0x2c is stored at +0x98; the helper shows it (with value 0) when it is not 0 and differs from
//    the shown one at +0x94, else is told to hide; the list colour alpha moves by +0x9c, limited to 0..0xff with the step
//    reversed at the limits, and is written back.
// Then the list is shown with the word +0x84 and the entry 0 is selected.
void Game_UpdateCgListByHolderKind(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOffKindObj = 0x514, kOffX = 0x1A0, kOffY = 0x1A4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffKindObj = 0x5C4, kOffX = 0x1B0, kOffY = 0x1B4;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOffKindObj = 0x524, kOffX = 0x1B0, kOffY = 0x1B4;
#endif
    const gptr<void> list(self.addr + 0x60);
    ::ga2::GuestFrame frame(0x80); // the original's frame size; locals at sp + 0 (case 0), sp + 0x30 (case 1), copies at +0x20, +0x50
    const gptr<void> holder0(at<uint32_t>(kData_Word_2e8fbc));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t hidden = Game_GetWord448(holder0);
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t hidden = field<uint32_t>(holder0, 0x4F0);
#else
    const uint32_t hidden = field<uint32_t>(holder0, 0x450);
#endif
    if (hidden != 0)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_SetCgListVisibleW458(list, 0);
#else
        Game_SetCgListVisible(list, 0);
#endif
        return;
    }
    const uint32_t kind = field<uint32_t>(gptr<void>(field<uint32_t>(holder0, kOffKindObj)), 8);
    uint32_t colorAddr = 0;
    bool caseA = false, caseB = false;
    if (kind < 11u)
    {
        caseB = (kind == 1u || kind == 2u);
        caseA = !caseB;
    }
    if (caseA)
    {
        const gptr<void> holder(at<uint32_t>(kData_Word_2e8fbc));
        const uint32_t target = field<uint32_t>(gptr<void>(field<uint32_t>(holder, kOffKindObj)), 0x28);
        field<uint32_t>(self, 0x94) = target;
        if (target != 0)
        {
            Game_SetWord84(gptr<void>(field<uint32_t>(self, 0x90)), 1u);
            const uint32_t t = field<uint32_t>(self, 0x94);
            const float f13 = field<float>(gptr<void>(t), kOffY);
            Game_SetFloats88And8C(gptr<void>(field<uint32_t>(self, 0x90)), field<float>(gptr<void>(t), kOffX), f13);
            const uint32_t idx = Game_GetWord2F4(gptr<void>(field<uint32_t>(self, 0x94)));
            const uint32_t entry = at<uint32_t>(kData_Table_2e3198 + (idx << 2));
            Game_SetWord94(gptr<void>(field<uint32_t>(self, 0x90)), entry);
        }
        else
        {
            Game_SetWord84(gptr<void>(field<uint32_t>(self, 0x90)), 0u);
        }
        colorAddr = frame.addr();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_GetCgListColorW458(list, gptr<uint8_t>(colorAddr));
#else
        Game_GetCgListColor(list, gptr<uint8_t>(colorAddr));
#endif
        field<uint8_t>(gptr<void>(colorAddr), 3) = 0x80;
        field<int32_t>(self, 0x9C) = -field<int32_t>(self, 0xA0);
        const uint32_t word = field<uint32_t>(gptr<void>(colorAddr), 0);
        field<uint32_t>(gptr<void>(frame.addr() + 0x20), 0) = word;
        const uint32_t rgba = field<uint32_t>(gptr<void>(frame.addr() + 0x20), 0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_SetCgListColorW458(list, rgba);
#else
        Game_SetCgListColor(list, rgba);
#endif
    }
    else if (caseB)
    {
        const gptr<void> holder(at<uint32_t>(kData_Word_2e8fbc));
        const uint32_t target = field<uint32_t>(gptr<void>(field<uint32_t>(holder, kOffKindObj)), 0x2C);
        field<uint32_t>(self, 0x98) = target;
        if (target == 0)
        {
            Game_SetWord84(gptr<void>(field<uint32_t>(self, 0x90)), 0u);
        }
        else if (field<uint32_t>(self, 0x94) == target)
        {
            Game_SetWord84(gptr<void>(field<uint32_t>(self, 0x90)), 0u);
        }
        else
        {
            Game_SetWord84(gptr<void>(field<uint32_t>(self, 0x90)), 1u);
            const uint32_t t = field<uint32_t>(self, 0x98);
            const float f13 = field<float>(gptr<void>(t), kOffY);
            Game_SetFloats88And8C(gptr<void>(field<uint32_t>(self, 0x90)), field<float>(gptr<void>(t), kOffX), f13);
            Game_SetWord94(gptr<void>(field<uint32_t>(self, 0x90)), 0u);
        }
        colorAddr = frame.addr() + 0x30;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_GetCgListColorW458(list, gptr<uint8_t>(colorAddr));
#else
        Game_GetCgListColor(list, gptr<uint8_t>(colorAddr));
#endif
        const int32_t step = field<int32_t>(self, 0x9C);
        int32_t alpha = static_cast<int32_t>(field<uint8_t>(gptr<void>(colorAddr), 3)) + step;
        if (!(alpha < 0xFF))
        {
            alpha = 0xFF;
            field<int32_t>(self, 0x9C) = -field<int32_t>(self, 0xA0);
        }
        if (alpha > 0)
        {
            field<uint8_t>(gptr<void>(colorAddr), 3) = static_cast<uint8_t>(alpha);
        }
        else
        {
            alpha = 0;
            field<int32_t>(self, 0x9C) = field<int32_t>(self, 0xA0);
            field<uint8_t>(gptr<void>(colorAddr), 3) = 0;
        }
        const uint32_t word = field<uint32_t>(gptr<void>(colorAddr), 0);
        field<uint32_t>(gptr<void>(frame.addr() + 0x50), 0) = word;
        const uint32_t rgba = field<uint32_t>(gptr<void>(frame.addr() + 0x50), 0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_SetCgListColorW458(list, rgba);
#else
        Game_SetCgListColor(list, rgba);
#endif
    }
    const uint32_t vis = field<uint32_t>(self, 0x84);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_SetCgListVisibleW458(list, static_cast<int32_t>(vis));
#else
    Game_SetCgListVisible(list, static_cast<int32_t>(vis));
#endif
    Game_SelectCgListEntry(list, 0);
}
GA2_END_DISC_NS
