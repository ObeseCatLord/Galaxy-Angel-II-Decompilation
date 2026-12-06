// Cg object controls and per-frame steps of the game proper (wave t15): the show / start and hide / start-backward pairs of the
// Cg object named by the words +0x48 (manager) and +0x4c (object), the start on a mode change, and two per-frame steps of a
// Cg list at self + 0x60 driven by the game object (kData_GamePtr_2cca6c). Names are descriptive (no symbols). Every number
// that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t15.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
    using ::ga2::floatFromBits;

    // the word whose bit 0 Game_GetBit0OfWord60 reads (+0x60 on zettai and mugen-2, +0x5c on the others)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStateWord = 0x60;
#else
    constexpr uint32_t kStateWord = 0x5C;
#endif
}

// orig zettai 0x001dddd8, mugen-1 0x001f62a8, mugen-2 0x001df880, eigou-1 0x002006f8, eigou-2 0x001f6e88; cluster C03579
// flag != 0 (all 64 bits): Cg_SetVisible(mgr +0x48, obj +0x4c, 1), then Cg_SetTime of the object with its Cg_GetDuration.
// flag == 0: unless Game_GetBit0OfWord60 is set, Cg_Start(0.0, mgr, obj, 1) and bit 0 of the state word is set.
void Game_ShowCgOrStartForward(gptr<void> self, int64_t flag)
{
    if (flag != 0)
    {
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 1);
        const float duration = Cg_GetDuration(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)));
        Cg_SetTime(duration, gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)));
        return;
    }
    if (Game_GetBit0OfWord60(self) != 0u)
        return;
    Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 1);
    field<uint32_t>(self, kStateWord) = field<uint32_t>(self, kStateWord) | 1u;
}

// orig zettai 0x001dde68, mugen-1 0x001f6338, mugen-2 0x001df910, eigou-1 0x00200788, eigou-2 0x001f6f18; cluster C03580
// flag != 0 (all 64 bits): Cg_SetVisible(mgr +0x48, obj +0x4c, 0). flag == 0: when Game_GetBit0OfWord60 is set,
// Cg_Start(0.0, mgr, obj, 2) and bit 0 of the state word is cleared.
void Game_HideCgOrStartBackward(gptr<void> self, int64_t flag)
{
    if (flag != 0)
    {
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 0);
        return;
    }
    if (Game_GetBit0OfWord60(self) == 0u)
        return;
    Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 2);
    field<uint32_t>(self, kStateWord) = field<uint32_t>(self, kStateWord) & 0xFFFFFFFEu;
}

// orig mugen-1 0x001bd6d8, eigou-1 0x001c3200, eigou-2 0x001be270; cluster C02774
// Mode of the game object (Game_TestWord700Bit2 of kData_GamePtr_2cca6c): when it differs from the word +0x84 (list at
// self + 0x60: words +4 = table, +0x10 = index, +0x24 = last mode) the object table[index] is started with Cg_Start(0.0,
// manager of the game object (+0x460, +0x500 on eigou-1), object, 1 when the mode is 1 and 2 otherwise); the mode is stored.
void Game_StartCgOnModeChange(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMgrOff = 0x500;
#else
    constexpr uint32_t kMgrOff = 0x460;
#endif
    const gptr<void> list(self.addr + 0x60u);
    const uint32_t mode = Game_TestWord700Bit2(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)));
    const uint32_t table = field<uint32_t>(list, 4);
    const uint32_t index = field<uint32_t>(list, 0x10);
    const uint32_t last = field<uint32_t>(list, 0x24);
    const uint32_t obj = field<uint32_t>(gptr<void>(table + index * 4u), 0);
    if (mode != last)
    {
        const uint32_t game = at<uint32_t>(kData_GamePtr_2cca6c);
        if (mode == 1u)
            Cg_Start(0.0f, gptr<void>(field<uint32_t>(gptr<void>(game), kMgrOff)), gptr<void>(obj), 1);
        else
            Cg_Start(0.0f, gptr<void>(field<uint32_t>(gptr<void>(game), kMgrOff)), gptr<void>(obj), 2);
    }
    field<uint32_t>(list, 0x24) = mode;
}

// orig mugen-1 0x001bced8, eigou-1 0x001c2a00, eigou-2 0x001bda70; cluster C02765
// While Game_TestWord700Bit2 of the game object is set the global float kData_Float_2e9af0 advances by dt + dt (stored), is
// wrapped into (-pi, pi] by a fractional part of angle / 2pi (Libc_modff, integral part at sp + 0 of the 0x40 byte frame) and is
// stored again. Then by the word +0x450 (+0x4f0 on eigou-1) of the game object (re-read): 0..3 show (Game_SetCgListVisible
// with 1), 4 hide (0) the list at self + 0x60, 5 and above nothing.
void Game_StepGlobalAngleAndCgList(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModeOff = 0x4F0;
#else
    constexpr uint32_t kModeOff = 0x450;
#endif
    if (Game_TestWord700Bit2(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c))) != 0u)
    {
        const float twoPi = floatFromBits(0x40C90FDAu);
        const float sum = at<float>(kData_Float_2e9af0) + (dt + dt);
        at<float>(kData_Float_2e9af0) = sum;
        ::ga2::GuestFrame frame(0x40);
        float f2 = Libc_modff(::ga2::fdivS(sum, twoPi), frame.ptr<float>(0)) * twoPi;
        if (floatFromBits(0x40490FDAu) < f2)
        {
            f2 = f2 - twoPi;
        }
        else if (f2 <= floatFromBits(0xC0490FDAu))
        {
            f2 = f2 + twoPi;
        }
        at<float>(kData_Float_2e9af0) = f2;
    }
    const uint32_t mode = field<uint32_t>(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), kModeOff);
    if (mode < 5u)
        Game_SetCgListVisible(gptr<void>(self.addr + 0x60u), mode == 4u ? 0 : 1);
}

// orig zettai 0x001bb390, mugen-2 0x001bce30; cluster C07135
// While Game_TestWord700Bit2 of the game object is set the global float kData_Float_2cd5f8 moves by dt * 300.0 (up when the
// direction word kData_Word_2cd5fc is not 0, else down), is clamped to 255.0 (direction word 0) and to 0.0 (direction word 1).
// Then by Game_GetWord448 of the game object: 0..3 show (Game_SetCgListVisibleW458 with 1), 4 hide (0) the list at self + 0x60,
// 5 and above nothing. (The original ends 0..3 and 4 as tail calls; the callee returns nothing.)
void Game_StepFadeFloatAndCgList(gptr<void> self, float dt)
{
    if (Game_TestWord700Bit2(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c))) != 0u)
    {
        const float step = dt * floatFromBits(0x43960000u); // 300.0
        if (at<uint32_t>(kData_Word_2cd5fc) == 0u)
            at<float>(kData_Float_2cd5f8) = at<float>(kData_Float_2cd5f8) - step;
        else
            at<float>(kData_Float_2cd5f8) = at<float>(kData_Float_2cd5f8) + step;
        if (floatFromBits(0x437F0000u) < at<float>(kData_Float_2cd5f8)) // 255.0
        {
            at<float>(kData_Float_2cd5f8) = floatFromBits(0x437F0000u);
            at<uint32_t>(kData_Word_2cd5fc) = 0u;
        }
        if (at<float>(kData_Float_2cd5f8) < 0.0f)
        {
            at<float>(kData_Float_2cd5f8) = 0.0f;
            at<uint32_t>(kData_Word_2cd5fc) = 1u;
        }
    }
    const uint32_t mode = Game_GetWord448(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)));
    if (mode < 5u)
        Game_SetCgListVisibleW458(gptr<void>(self.addr + 0x60u), mode == 4u ? 0 : 1);
}

// orig zettai 0x001bd5b8, mugen-1 0x001c08d8, mugen-2 0x001bf058, eigou-1 0x001c7b30, eigou-2 0x001c1470; cluster C02861
// With n = the entry count of the game object (Game_CountEntriesOfRange on zettai and mugen-2, Game_CountActiveSlots on the
// others): unless the indexed byte 0 of self (Common_GetIndexedByte2, the B form on eigou-1) is below n, the stream self is
// sought to its table word 0. Returns 0.
int32_t Game_SeekStreamUnlessByteBelowCount(gptr<void> self)
{
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const int32_t count = Game_CountEntriesOfRange(game);
#else
    const int32_t count = Game_CountActiveSlots(game);
#endif
#if GA2_DISC_IS(EIGOU_1)
    const int32_t byte0 = Common_GetIndexedByte2B(self, 0u);
#else
    const int32_t byte0 = Common_GetIndexedByte2(self, 0u);
#endif
    if (!(byte0 < count))
    {
        const uint32_t word = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
        Common_SeekStream(gptr<uint32_t>(self.addr), static_cast<int32_t>(word));
    }
    return 0;
}
GA2_END_DISC_NS
