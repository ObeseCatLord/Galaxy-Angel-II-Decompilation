// Game objects that drive an image-manager object (the "Cg" functions of src/common/cgman_obj.cpp): the manager is the
// word at +0x48 of the game object (or +0 of the smaller ones) and the manager's objects are the words at +0x4c .. +0x54
// (+4 of the smaller ones). The functions return nothing the callers use: on some paths the original leaves the result
// of a callee in v0, on others whatever v0 held, so they are declared void.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    gptr<void> word(gptr<void> self, uint32_t off) { return gptr<void>(field<uint32_t>(self, off)); }
}

// orig zettai 0x001e85f0, mugen-1 0x00200cd0, mugen-2 0x001ea098, eigou-1 0x0020b710, eigou-2 0x002018d0; cluster 3745
// Hides the object at +4 of the manager at +0 (Cg_SetVisible with 0) and clears the word at +0xc. Returns the result of
// Cg_SetVisible, as the original leaves it in v0.
uint32_t Game_HideCgAndClearMode(gptr<void> self)
{
    const uint32_t r = Cg_SetVisible(word(self, 0), word(self, 4), 0);
    field<uint32_t>(self, 0xc) = 0;
    return r;
}

// orig zettai 0x001e79a0, mugen-1 0x00200080, mugen-2 0x001e9448, eigou-1 0x0020aa28, eigou-2 0x00200c80; cluster 3713
// Steps a fade of the object at +4 of the manager at +0 by dt seconds. The mode is the word at +0xc (0: idle), the
// elapsed time is the float at +0x18 and its limit the float at +0x14; the colour word at +8 holds red, green and blue
// in its low three bytes and the full alpha in its top byte. The time is clamped to the limit; in mode 1, when it has
// reached the limit exactly, the object is hidden (Game_HideCgAndClearMode). Otherwise the alpha is scaled by the
// remaining fraction (mode 1) or the elapsed fraction (other modes) and Cg_SetColor is called with the three colour bytes
// and the new alpha.
void Game_StepCgFade(gptr<void> self, float dt)
{
    const uint32_t mode = field<uint32_t>(self, 0xc);
    if (mode == 0)
        return;
    float cur = field<float>(self, 0x18);
    const float limit = field<float>(self, 0x14);
    if (cur < limit)
    {
        cur = cur + dt;
        field<float>(self, 0x18) = cur;
        if (limit < cur)
        {
            field<float>(self, 0x18) = limit;
            cur = limit;
        }
    }
    if (mode == 1 && cur == limit)
    {
        Game_HideCgAndClearMode(self);
        return;
    }
    const uint32_t colour = field<uint32_t>(self, 8);
    const uint32_t alphaByte = (colour >> 24) & 0xffu;
    const float alpha = static_cast<float>(static_cast<int32_t>(alphaByte));
    float scaled;
    if (mode == 1)
        scaled = alpha * ((limit - cur) / limit);
    else
        scaled = alpha * (cur / limit);
    // float to unsigned: values from 2^31 up go through a subtraction (the original's conversion sequence)
    uint32_t v;
    if (2147483648.0f <= scaled)
        v = static_cast<uint32_t>(::ga2::cvtWS(scaled - 2147483648.0f)) | 0x80000000u;
    else
        v = static_cast<uint32_t>(::ga2::cvtWS(scaled));
    const uint32_t b0 = field<uint8_t>(self, 8);
    const uint32_t b1 = (colour >> 8) & 0xffu;
    const uint32_t b2 = (colour >> 16) & 0xffu;
    Cg_SetColor(word(self, 0), word(self, 4), b0, b1, b2, v & 0xffu);
}

// orig zettai 0x001e8280, mugen-1 0x00200960, mugen-2 0x001e9d28, eigou-1 0x0020b350, eigou-2 0x00201560; cluster 3737
// While the counter at +8 is positive and neither flag of the object at +4 of the manager at +0 (selectors 1 and 2) is
// set: starts the timed change (duration: float at +0xc) with mode 2 when bit 0 of the counter is set, else mode 1, and
// decrements the counter.
void Game_StepCgToggle(gptr<void> self)
{
    if (field<int32_t>(self, 8) <= 0)
        return;
    if (Cg_TestFlagBySelector(word(self, 0), word(self, 4), 1) != 0u)
        return;
    if (Cg_TestFlagBySelector(word(self, 0), word(self, 4), 2) != 0u)
        return;
    const int32_t mode = (field<uint32_t>(self, 8) & 1u) != 0u ? 2 : 1;
    Cg_Start(field<float>(self, 0xc), word(self, 0), word(self, 4), mode);
    field<int32_t>(self, 8) = field<int32_t>(self, 8) - 1;
}

// orig zettai 0x001d2d08, mugen-1 0x001eaf38, mugen-2 0x001d47a8, eigou-1 0x001f4f28, eigou-2 0x001ebb18; cluster 3343
// AdvMode::CPlaceBoard vtable slot 2. Does nothing while the word at +0x70 is set or the object at +0x50 is not visible.
// When the time of the object at +0x50 has reached the value Cg_GetEndTime reports for it, shows the object at +0x50 and the
// one at +0x4c (manager at +0x48) and sets the time of the object at +0x4c to its duration.
void AdvMode_CPlaceBoard_vfn_2(gptr<void> self)
{
    if (field<uint32_t>(self, 0x70) != 0)
        return;
    if (Cg_TestVisible(word(self, 0x48), word(self, 0x50)) == 0u)
        return;
    const float f20 = Cg_GetEndTime(word(self, 0x48), word(self, 0x50));
    if (f20 != Cg_GetTime(word(self, 0x48), word(self, 0x50)))
        return;
    Cg_SetVisible(word(self, 0x48), word(self, 0x50), 1);
    Cg_SetVisible(word(self, 0x48), word(self, 0x4c), 1);
    const float d = Cg_GetDuration(word(self, 0x48), word(self, 0x4c));
    Cg_SetTime(d, word(self, 0x48), word(self, 0x4c));
}

// orig zettai 0x001d20f8, mugen-1 0x001ea328, mugen-2 0x001d3b98, eigou-1 0x001f4318, eigou-2 0x001eaf08; cluster 3327
// AdvMode::CGuideWin vtable slot 2. Nothing unless the word at +0x58 is set. With the word at +0x5c set: when the object
// at +0x4c is visible and its time equals its duration, hides it and restarts the objects at +0x50 and +0x54 (time 0.0,
// mode 1). With it clear: when the object at +0x50 is visible, hides the one at +0x54 if it is visible, then acts on the
// object at +0x50 by comparing its time with its duration (equal: Cg_SetBits with 0) and with the Cg_GetEndTime value (equal:
// hides it, shows the one at +0x4c and sets that one's time to its duration). Manager at +0x48.
void AdvMode_CGuideWin_vfn_2(gptr<void> self)
{
    if (field<uint32_t>(self, 0x58) == 0)
        return;
    if (field<uint32_t>(self, 0x5c) != 0)
    {
        if (Cg_TestVisible(word(self, 0x48), word(self, 0x4c)) == 0u)
            return;
        float f20 = Cg_GetDuration(word(self, 0x48), word(self, 0x4c));
        if (!(f20 == Cg_GetTime(word(self, 0x48), word(self, 0x4c))))
            return;
        Cg_SetVisible(word(self, 0x48), word(self, 0x4c), 0);
        f20 = 0.0f;
        Cg_Start(f20, word(self, 0x48), word(self, 0x50), 1);
        Cg_Start(f20, word(self, 0x48), word(self, 0x54), 1);
        return;
    }
    if (Cg_TestVisible(word(self, 0x48), word(self, 0x50)) == 0u)
        return;
    if (Cg_TestVisible(word(self, 0x48), word(self, 0x54)) != 0u)
        Cg_SetVisible(word(self, 0x48), word(self, 0x54), 0);
    const float f21 = Cg_GetTime(word(self, 0x48), word(self, 0x50));
    const float f20 = Cg_GetDuration(word(self, 0x48), word(self, 0x50));
    const float f0 = Cg_GetEndTime(word(self, 0x48), word(self, 0x50));
    if (f21 == f20)
    {
        Cg_SetBits(word(self, 0x48), word(self, 0x50), 0);
        return;
    }
    if (!(f21 == f0))
        return;
    Cg_SetVisible(word(self, 0x48), word(self, 0x50), 0);
    Cg_SetVisible(word(self, 0x48), word(self, 0x4c), 1);
    const float d = Cg_GetDuration(word(self, 0x48), word(self, 0x4c));
    Cg_SetTime(d, word(self, 0x48), word(self, 0x4c));
}
GA2_END_DISC_NS
