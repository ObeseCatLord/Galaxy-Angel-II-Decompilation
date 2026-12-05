// Small leaf functions of the game proper (wave t4): word and bit accessors, field addresses, an indexed word, selector
// tables, a table search and an empty function. Names are descriptive (no symbols); offsets that differ between the discs
// are taken from the instruction listing of each disc.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00149558, mugen-1 0x0014c7c0, mugen-2 0x00149dc0, eigou-1 0x0014dc60, eigou-2 0x0014d3d8; cluster C01263
// The word at +8.
uint32_t Game_GetWord8(gptr<void> self)
{
    return field<uint32_t>(self, 8);
}

// orig zettai 0x00157de0, mugen-1 0x0015e1a0, mugen-2 0x00159878, eigou-1 0x00160200, eigou-2 0x0015ebd0; cluster C01499
// Bit 1 of the word at +0xa8 (+0x198 on mugen-1, eigou-1 and eigou-2).
uint32_t Game_GetBit1OfWordA8(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0xA8;
#else
    constexpr uint32_t kOff = 0x198;
#endif
    return static_cast<uint32_t>(field<int32_t>(self, kOff) >> 1) & 1u;
}

// orig zettai 0x00159428, mugen-1 0x0015f878, mugen-2 0x0015aec8, eigou-1 0x001618f8, eigou-2 0x001602b0; cluster C01546
// The address obj + 0x5c54 (zettai; the offset differs per disc: mugen-1 0x7324, mugen-2 0x5c5c, eigou-1 0x769c,
// eigou-2 0x7328 - found by the L1 gate).
gptr<void> Game_AddressOf5C54(gptr<void> obj)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kOff = 0x5C54u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kOff = 0x7324u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0x5C5Cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x769Cu;
#else
    constexpr uint32_t kOff = 0x7328u;
#endif
    return gptr<void>(obj.addr + kOff);
}

// orig zettai 0x0015a6b8, mugen-1 0x00161070, mugen-2 0x0015c158, eigou-1 0x001630b8, eigou-2 0x00161ae8; cluster C01606
// The word idx of the table at +0 (the index is scaled by 4 in 32 bits).
uint32_t Game_GetIndexedWord(gptr<void> self, int32_t idx)
{
    return field<uint32_t>(self, static_cast<uint32_t>(idx) << 2);
}

// orig zettai 0x00165758, mugen-1 0x0016fa20, mugen-2 0x001671f8, eigou-1 0x001736f0, eigou-2 0x00170540; cluster C01716
// 1 when the word at +0x700 (+0xba4 on mugen-1 and eigou-2, +0xd90 on eigou-1) has any bit of mask set, else 0.
uint32_t Game_TestWord700Mask(gptr<void> self, uint32_t mask)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0x700;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xD90;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOff = 0xBA4;
#endif
    return (field<uint32_t>(self, kOff) & mask) != 0u ? 1u : 0u;
}

// orig zettai 0x00165d30, mugen-1 0x00170330, mugen-2 0x001677d0, eigou-1 0x00174000, eigou-2 0x00170e50; cluster C01746
// Selector 4 -> the word at +0x7ac, 5 -> +0x7b0, 6 -> +0x7a4, 7 -> +0x7a8; any other selector -> 0.
uint32_t Game_GetWord7A4ByIndex4To7(gptr<void> self, int32_t sel)
{
    // the word of selector 6; selector 7, 4 and 5 follow at +4, +8 and +0xc
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBase = 0x7A4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBase = 0xE48;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kBase = 0xC5C;
#endif
    if (sel == 5)
        return field<uint32_t>(self, kBase + 0xC);
    if (sel < 6)
    {
        if (sel == 4)
            return field<uint32_t>(self, kBase + 8);
        return 0u;
    }
    if (sel == 6)
        return field<uint32_t>(self, kBase);
    if (sel == 7)
        return field<uint32_t>(self, kBase + 4);
    return 0u;
}

// orig zettai 0x00165e70, mugen-1 0x00170470, mugen-2 0x00167910, eigou-1 0x00174140, eigou-2 0x00170f90; cluster C01750
// Selector 0x10 -> the word at +0x7b4, 0x11 -> +0x7bc, 0x12 -> +0x7b8, 0x13 -> +0x7c0; any other selector -> 0.
uint32_t Game_GetWord7B4ByIndex10To13(gptr<void> self, int32_t sel)
{
    // the word of selector 0x10; selector 0x12, 0x11 and 0x13 follow at +4, +8 and +0xc
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBase = 0x7B4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBase = 0xE58;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kBase = 0xC6C;
#endif
    if (sel == 0x11)
        return field<uint32_t>(self, kBase + 8);
    if (sel < 0x12)
    {
        if (sel == 0x10)
            return field<uint32_t>(self, kBase);
        return 0u;
    }
    if (sel == 0x12)
        return field<uint32_t>(self, kBase + 4);
    if (sel == 0x13)
        return field<uint32_t>(self, kBase + 0xC);
    return 0u;
}

// orig zettai 0x001d0dc0, mugen-1 0x001e88d0, mugen-2 0x001d2860, eigou-1 0x001f2888, eigou-2 0x001e94b0; cluster C03295
// 1 when the word at +0x1a8 (+0x1c0 on eigou-1) is not 0 and the float at +0x1a4 (+0x1bc) is below 0.0, else 0.
uint32_t Game_IsWord1A8SetAndFloat1A4Negative(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWord = 0x1C0, kFloat = 0x1BC;
#else
    constexpr uint32_t kWord = 0x1A8, kFloat = 0x1A4;
#endif
    if (field<uint32_t>(self, kWord) == 0u)
        return 0u;
    return (field<float>(self, kFloat) < 0.0f) ? 1u : 0u;
}

// orig zettai 0x001d0e20, mugen-1 0x001e8930, mugen-2 0x001d28c0, eigou-1 0x001f28e8, eigou-2 0x001e9510; cluster C03297
// The word at +0x1ac (+0x1c4 on eigou-1).
uint32_t Game_GetWord1AC(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    return field<uint32_t>(self, 0x1C4);
#else
    return field<uint32_t>(self, 0x1AC);
#endif
}

// orig zettai 0x001d0e28, mugen-1 0x001e8938, mugen-2 0x001d28c8, eigou-1 0x001f28f0, eigou-2 0x001e9518; cluster C03298
// The word at +0x1b0 (+0x1c8 on eigou-1).
uint32_t Game_GetWord1B0(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    return field<uint32_t>(self, 0x1C8);
#else
    return field<uint32_t>(self, 0x1B0);
#endif
}

// orig zettai 0x001d1eb0, mugen-1 0x001e9f70, mugen-2 0x001d3950, eigou-1 0x001f3f28, eigou-2 0x001eab50; cluster C03314
// Bit 0 of the word at +0.
uint32_t Game_GetBit0OfWord0(gptr<void> self)
{
    return field<uint32_t>(self, 0) & 1u;
}

// orig zettai 0x001d4058, mugen-1 0x001ec288, mugen-2 0x001d5af8, eigou-1 0x001f6278, eigou-2 0x001ece68; cluster C03361
// 1 when the word at +0x5c is not 0, else 0.
uint32_t Game_IsWord5CNonZero(gptr<void> self)
{
    return field<uint32_t>(self, 0x5C) != 0u ? 1u : 0u;
}

// orig zettai 0x001ddce0, mugen-1 0x001f61b8, mugen-2 0x001df788, eigou-1 0x00200608, eigou-2 0x001f6d98; cluster C03577
// Returns at once.
void Game_EmptyFn3577() {}

// orig zettai 0x001fee50, mugen-1 0x002184f0, mugen-2 0x002008f8, eigou-1 0x002250f0, eigou-2 0x00219560; cluster C04064
// The word at +0x50.
uint32_t Game_GetWord50(gptr<void> self)
{
    return field<uint32_t>(self, 0x50);
}

// orig zettai 0x001651d8, mugen-2 0x00166c78; cluster C06817
// Searches the 0x50 words from +0x174 (skipping zero words) for an object whose word at +0x16c equals key; returns that
// object (the word), or 0. Only zettai and mugen-2 have it.
uint32_t Game_FindObjectByWord16C(gptr<void> self, uint32_t key)
{
    uint32_t p = self.addr + 0x174u;
    int32_t i = 0;
    do
    {
        const uint32_t obj = field<uint32_t>(gptr<void>(p), 0);
        p += 4u;
        if (obj != 0u)
        {
            if (field<uint32_t>(gptr<void>(obj), 0x16C) == key)
                return obj;
        }
        ++i;
    } while (i < 0x50);
    return 0u;
}

// orig zettai 0x00165228, mugen-2 0x00166cc8; cluster C06819
// The object whose word sits at +0x174 + 4 * (word at +0x544): when it exists, its word at +0x364 is not 0 and its word at
// +0xaac is not 0, its word at +0x2fc; otherwise 0. Only zettai and mugen-2 have it.
uint32_t Game_GetWord2FCOfCurrentObject(gptr<void> self)
{
    const uint32_t idx = field<uint32_t>(self, 0x544);
    const uint32_t obj = field<uint32_t>(gptr<void>(self.addr + (idx << 2)), 0x174);
    uint32_t r = 0u;
    if (obj != 0u)
    {
        if (field<uint32_t>(gptr<void>(obj), 0x364) != 0u)
        {
            if (field<uint32_t>(gptr<void>(obj), 0xAAC) != 0u)
                r = field<uint32_t>(gptr<void>(obj), 0x2FC);
        }
    }
    return r;
}
GA2_END_DISC_NS
