// Functions of the game proper (wave t19) that mostly call finished natives: a mode switch, a keyed-text wrapper, a map lookup,
// a text set-up from table words, a rate loop over four objects, a per-slot rate update and the Cg show/hide pairs. Every
// number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig eigou-1 0x00152720; cluster C01302
// mode (whole 64-bit register) 1, or 0 when Game_GetWord1F0(other) is not zero: Cg_SetBit30(+0x48, +0x5c, 1),
// Game_SetupAxisScalesFromTables(self, 0) and the word +0x1b0 = 0. Mode 0 with that word zero: the word +0x1b0 = 2.
// Any other mode does nothing.
void Game_ApplyMode1B0(gptr<void> self, gptr<void> other, int64_t mode)
{
    if (mode != 1)
    {
        if (mode >= 2)
            return;
        if (mode != 0)
            return;
        if (Game_GetWord1F0(other) == 0u)
        {
            field<uint32_t>(self, 0x1B0) = 2u;
            return;
        }
    }
    Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x5C)), 1);
    Game_SetupAxisScalesFromTables(self, 0);
    field<uint32_t>(self, 0x1B0) = 0u;
}

// orig zettai 0x00153ce0, mugen-1 0x00157c60, mugen-2 0x001545d8, eigou-1 0x00159c10, eigou-2 0x00158ad0; cluster C01378
// Game_SetKeyedTextState(self, k1, k2, 1, 2, 1, text).
void Game_SetKeyedTextStateDefault(gptr<void> self, int64_t k1, int64_t k2, gptr<const char> text)
{
    Game_SetKeyedTextState(self, k1, k2, 1u, 2u, 1u, text);
}

// orig zettai 0x001cbff8, mugen-1 0x001e3b00, mugen-2 0x001cda98, eigou-1 0x001eda40, eigou-2 0x001e46e0; cluster C03236
// Looks key up in the int-keyed tree at self + 4 (Game_IntMapFind_C06541); the word at +0x14 of the node found, 0 when
// the key is not in the tree.
uint32_t Game_FindIntMapValue3236(gptr<void> self, int32_t key)
{
    ::ga2::GuestFrame frame(0x50); // the original's frame; the key is at sp + 0 and the result word at sp + 0x10
    const uint32_t tree = self.addr + 4u;
    field<int32_t>(gptr<void>(frame.addr()), 0) = key;
    Game_IntMapFind_C06541(gptr<void>(frame.addr() + 0x10u), gptr<void>(tree), gptr<const int32_t>(frame.addr()));
    const uint32_t endNode = field<uint32_t>(gptr<void>(tree), 4);
    const uint32_t node = field<uint32_t>(gptr<void>(frame.addr()), 0x10);
    if (node == endNode)
        return 0u;
    return field<uint32_t>(gptr<void>(node), 0x14);
}

// orig zettai 0x001be288, mugen-1 0x001c1438, mugen-2 0x001bfd28, eigou-1 0x001c86b0, eigou-2 0x001c1fd0; cluster C02896
// Game_SetupTextEntriesOfWord164(the word of the game object at +0x828 (+0xce0 mugen-1 and eigou-2, +0xecc eigou-1),
// Common_GetWord4OfWord0(self) + Common_GetTableWord(self, 0)); returns 0.
uint32_t Game_SetupTextEntriesFromStreamTable2896(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0xCE0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xECC;
#else
    constexpr uint32_t kOff = 0x828;
#endif
    const uint32_t s1 = Common_GetWord4OfWord0(self);
    const uint32_t v0 = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
    const uint32_t game = at<uint32_t>(kData_GamePtr_2cca6c);
    Game_SetupTextEntriesOfWord164(gptr<void>(field<uint32_t>(gptr<void>(game), kOff)), gptr<const uint8_t>(s1 + v0));
    return 0u;
}

// orig zettai 0x001dd490, mugen-1 0x001f5b18, mugen-2 0x001def38, eigou-1 0x001fff68, eigou-2 0x001f66f8; cluster C03564
// Game_SetRateOrClear1C08(t, obj) for the four objects the words at +0x50, +0xf0, +0x190 and +0x230 name.
void Game_SetRateOrClear1C08OfFour(gptr<void> self, float t)
{
    uint32_t p = self.addr + 0x50u;
    int32_t n = 3;
    for (;;)
    {
        const uint32_t obj = at<uint32_t>(p);
        p += 0xA0u;
        n -= 1;
        Game_SetRateOrClear1C08(t, gptr<void>(obj));
        if (n < 0)
            break;
    }
}

// orig zettai 0x001bcae8, mugen-1 0x001bedc0, mugen-2 0x001be588, eigou-1 0x001c48f8, eigou-2 0x001bf958; cluster C02805
// With f20 = Common_GetTableFloat(self, 0) and f21 = Common_GetTableFloat(self, 1): for every slot index 0 .. 0x4f (0 .. 0x63
// on eigou-1) the object Game_GetTableWord174 (zettai, mugen-2, eigou-1) / Game_GetTableWord178 (mugen-1, eigou-2) returns for
// the game object (kData_GamePtr_2cca6c): when it exists, has its flag word (+0x364) non-zero and its count (+0x1d0) positive:
// with 0 < f21 the pair (+0x1b0, +0x1b4) becomes (old +0x1b0 kept, f20) and the rate +0x1b8 = (f20 - old +0x1b0) / f21,
// else both floats become f20 and the rate 0. Returns 0.
uint32_t Game_UpdateSlotRates2805(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFlagOff = 0x3BC, kCountOff = 0x204, kF = 0x1C0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlagOff = 0x3EC, kCountOff = 0x208, kF = 0x1C0;
#else
    constexpr uint32_t kFlagOff = 0x364, kCountOff = 0x1D0, kF = 0x1B0;
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kSlots = 0x64;
#else
    constexpr int32_t kSlots = 0x50;
#endif
    const float f20 = Common_GetTableFloat(gptr<uint32_t>(self.addr), 0);
    const float f21 = Common_GetTableFloat(gptr<uint32_t>(self.addr), 1);
    const float f22 = 0.0f;
    int32_t s0 = 0;
    for (;;)
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        const int32_t idx = s0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const gptr<void> v1(Game_GetTableWord178(game, idx));
#else
        const gptr<void> v1(Game_GetTableWord174(game, idx));
#endif
        s0 += 1;
        const bool more = s0 < kSlots;
        if (v1.addr != 0u && field<uint32_t>(v1, kFlagOff) != 0u && field<int32_t>(v1, kCountOff) > 0)
        {
            if (f22 < f21)
            {
                const float f0 = field<float>(v1, kF);
                field<float>(v1, kF + 4) = f20;
                field<float>(v1, kF + 8) = ::ga2::fdivS(f20 - f0, f21);
            }
            else
            {
                field<uint32_t>(v1, kF + 8) = 0u;
                field<float>(v1, kF + 4) = f20;
                field<float>(v1, kF) = f20;
            }
        }
        if (!more)
            break;
    }
    return 0u;
}

// orig zettai 0x002032d8, mugen-1 0x0021ca08, mugen-2 0x00204d80, eigou-1 0x002296c0, eigou-2 0x0021da78; cluster C04152
// With the word at +0xc0 non-zero: Cg_SetTime(float +0xc8, +0x48, the object +0x4c + 4 * (word +0xbc)) and then
// Cg_SetVisible of the objects +0x4c and +0x50, visible only for the one the word +0xbc selects. With it zero:
// Cg_SetVisible(0) of both. Returns the last call's result.
uint32_t Game_ShowSelectedCg4152(gptr<void> self)
{
    uint32_t result = 0u;
    if (field<uint32_t>(self, 0xC0) != 0u)
    {
        const uint32_t sel = field<uint32_t>(self, 0xBC);
        Cg_SetTime(field<float>(self, 0xC8), gptr<void>(field<uint32_t>(self, 0x48)),
                   gptr<void>(field<uint32_t>(gptr<void>(self.addr + (sel << 2)), 0x4C)));
        uint32_t s0 = self.addr + 0x4C;
        int32_t s2 = 0;
        do
        {
            const int32_t a2 = static_cast<int32_t>(field<uint32_t>(self, 0xBC));
            const uint32_t a1 = at<uint32_t>(s0);
            s0 += 4;
            const bool on = static_cast<int64_t>(s2) == static_cast<int64_t>(a2);
            s2 += 1;
            result = Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(a1), on ? 1 : 0);
        } while (s2 < 2);
        return result;
    }
    uint32_t s0 = self.addr + 0x4C;
    int32_t s2 = 1;
    do
    {
        const uint32_t a1 = at<uint32_t>(s0);
        s0 += 4;
        s2 -= 1;
        result = Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(a1), 0);
    } while (s2 >= 0);
    return result;
}

// orig zettai 0x001e4750, mugen-1 0x001fcd70, mugen-2 0x001e61f8, eigou-1 0x002075a8, eigou-2 0x001fd950; cluster C03670
// Both arguments are whole registers; m = the word +0x48 and o = the word +0x4c (read when used):
// show != 0 and now != 0: Cg_SetVisible(m, o, 1), then Cg_SetTime(Cg_GetDuration(m, o), m, o);
// show != 0, now == 0: Cg_Start(0.0, m, o, 1); show == 0, now != 0: Cg_SetVisible(m, o, 0); both 0: Cg_Start(0.0, m, o, 2).
// Returns the last call's result.
uint32_t Game_ShowOrHideCg3670(gptr<void> self, int64_t show, int64_t now)
{
    if (show != 0)
    {
        if (now != 0)
        {
            Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 1);
            const uint32_t s0 = field<uint32_t>(self, 0x48);
            const uint32_t s1 = field<uint32_t>(self, 0x4C);
            const float d = Cg_GetDuration(gptr<void>(s0), gptr<void>(s1));
            return Cg_SetTime(d, gptr<void>(s0), gptr<void>(s1));
        }
        return static_cast<uint32_t>(Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 1));
    }
    if (now != 0)
        return Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 0);
    return static_cast<uint32_t>(Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 2));
}
GA2_END_DISC_NS
