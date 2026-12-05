// Small functions of the game proper (wave t7): empty virtual functions, word and bit accessors and a flag setter of the
// scene-like objects whose layout moved between the discs, thin wrappers that fetch a member and call a finished function,
// a table-entry chain test and a swing reset. Names are descriptive (no symbols); every offset that differs between the discs
// is taken from that disc's instruction listing.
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

// orig zettai 0x0014d9f0, mugen-1 0x00150f18, mugen-2 0x0014e258, eigou-1 0x00152830, eigou-2 0x00151b30; cluster C01305
// Vtable slot 2 of CScene_AngelSelect (db/vtables.tsv): returns at once.
void CScene_AngelSelect_vfn_2() {}

// orig zettai 0x0014d9f8, mugen-1 0x00150f20, mugen-2 0x0014e260, eigou-1 0x00152838, eigou-2 0x00151b38; cluster C01306
// Runs Cg_UpdateAll(dt, list) with the list word at +8; dt (f12) passes through unchanged.
void Game_UpdateCgListWord8(gptr<void> self, float dt)
{
    Cg_UpdateAll(dt, gptr<void>(field<uint32_t>(self, 8)));
}

// orig zettai 0x00157760, mugen-1 0x0015d808, mugen-2 0x001591f8, eigou-1 0x0015f868, eigou-2 0x0015e238; cluster C01484
// 1 when the word at +0x48 is not 0, else 0.
uint32_t Game_IsWord48NonZero(gptr<void> self)
{
    return field<uint32_t>(self, 0x48) != 0u ? 1u : 0u;
}

// orig mugen-1 0x001e1ea8, eigou-1 0x001ebde8, eigou-2 0x001e2a88; cluster C03201
// 1 when the word at +0x48 is not 0, else 0 (the same code as Game_IsWord48NonZero, another object).
uint32_t Game_IsWord48NonZeroB(gptr<void> self)
{
    return field<uint32_t>(self, 0x48) != 0u ? 1u : 0u;
}

// orig zettai 0x00157840, mugen-1 0x0015d8e8, mugen-2 0x001592d8, eigou-1 0x0015f948, eigou-2 0x0015e318; cluster C01487
// Bit 0 of the flag word at +0xa8 (+0x198 on mugen-1, eigou-1 and eigou-2).
uint32_t Game_GetFlagBit0(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0xA8;
#else
    constexpr uint32_t kOff = 0x198;
#endif
    return field<uint32_t>(self, kOff) & 1u;
}

// orig zettai 0x00157db8, mugen-1 0x0015e178, mugen-2 0x00159850, eigou-1 0x001601d8, eigou-2 0x0015eba8; cluster C01498
// Sets bit 1 of the flag word at +0xa8 (+0x198 on mugen-1, eigou-1 and eigou-2) when the 64-bit argument is not 0, clears it
// otherwise.
void Game_SetFlagBit1(gptr<void> self, int64_t on)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0xA8;
#else
    constexpr uint32_t kOff = 0x198;
#endif
    if (on != 0)
    {
        field<uint32_t>(self, kOff) = field<uint32_t>(self, kOff) | 2u;
        return;
    }
    field<uint32_t>(self, kOff) = field<uint32_t>(self, kOff) & 0xFFFFFFFDu;
}

// orig zettai 0x00157e18, mugen-1 0x0015e1d8, mugen-2 0x001598b0, eigou-1 0x00160238, eigou-2 0x0015ec08; cluster C01500
// Bit 2 of the flag word at +0xa8 (+0x198 on mugen-1, eigou-1 and eigou-2) (arithmetic shift, then the low bit).
uint32_t Game_GetFlagBit2(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0xA8;
#else
    constexpr uint32_t kOff = 0x198;
#endif
    return static_cast<uint32_t>(field<int32_t>(self, kOff) >> 2) & 1u;
}

// orig mugen-1 0x0016f500, eigou-1 0x001731c8, eigou-2 0x00170020; cluster C01694
// Table entry chain: the entry is the word at +0x178 + 4 * n (n the word at +0x554; +0x5fc on eigou-1), 0 when n <= 0. When the
// entry is not 0 and its words at +0x3bc (+0x3ec on eigou-1) and +0xc74 (+0xd74 on eigou-1) are not 0, the result is its word
// at +0x340 (+0x360 on eigou-1); otherwise 0.
uint32_t Game_GetEntryWord340(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffIndex = 0x5FC, kOffA = 0x3EC, kOffB = 0xD74, kOffResult = 0x360;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOffIndex = 0x554, kOffA = 0x3BC, kOffB = 0xC74, kOffResult = 0x340;
#endif
    const int32_t n = field<int32_t>(self, kOffIndex);
    uint32_t result = 0;
    uint32_t entry = 0;
    if (n > 0)
        entry = field<uint32_t>(self, static_cast<uint32_t>(n) * 4u + 0x178u);
    if (entry != 0)
    {
        const gptr<void> e(entry);
        if (field<uint32_t>(e, kOffA) != 0 && field<uint32_t>(e, kOffB) != 0)
            result = field<uint32_t>(e, kOffResult);
    }
    return result;
}

// orig zettai 0x00165458, mugen-1 0x0016f700, mugen-2 0x00166ef8, eigou-1 0x001733c8, eigou-2 0x00170220; cluster C01701
// Tail call of Game_FindCrossingMapSegment with the object at the word +0x510 (+0x520 on mugen-1 and eigou-2, +0x5c0 on
// eigou-1); the segment (ax, ay)-(bx, by) and out pass through unchanged.
int32_t Game_FindCrossingMapSegmentOfWord510(float ax, float ay, float bx, float by, gptr<void> self, gptr<float> out)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0x520;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x5C0;
#else
    constexpr uint32_t kOff = 0x510;
#endif
    return Game_FindCrossingMapSegment(ax, ay, bx, by, gptr<void>(field<uint32_t>(self, kOff)), out);
}

// orig zettai 0x00165740, mugen-1 0x0016fa08, mugen-2 0x001671e0, eigou-1 0x001736d8, eigou-2 0x00170528; cluster C01715
// Tail call of Game_TestWord700Mask(self, 4).
uint32_t Game_TestWord700Bit2(gptr<void> self)
{
    return Game_TestWord700Mask(self, 4u);
}

// orig zettai 0x00165ac8, mugen-1 0x001700c8, mugen-2 0x00167568, eigou-1 0x00173d98, eigou-2 0x00170be8; cluster C01734
// Clears the word at +0x7e8 and returns the float at +0x7e0 when it is negative, else the float at +0x7e4 (the offsets are
// +0xc98, +0xc9c, +0xca0 on mugen-1 and eigou-2; +0xe84, +0xe88, +0xe8c on eigou-1).
float Game_PickFloatClearWord(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOffA = 0xC98, kOffB = 0xC9C, kOffClear = 0xCA0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffA = 0xE84, kOffB = 0xE88, kOffClear = 0xE8C;
#else
    constexpr uint32_t kOffA = 0x7E0, kOffB = 0x7E4, kOffClear = 0x7E8;
#endif
    const float zero = 0.0f; // mtc1 $zero
    float f0 = field<float>(self, kOffA);
    if (zero <= f0)
        f0 = field<float>(self, kOffB);
    field<uint32_t>(self, kOffClear) = 0;
    return f0;
}

// orig zettai 0x00166280, mugen-1 0x00170b90, mugen-2 0x00167d20, eigou-1 0x00174860, eigou-2 0x001716b0; cluster C01761
// Returns at once.
void Game_EmptyFn1761() {}

// orig zettai 0x001818a0, mugen-1 0x0018ce60, mugen-2 0x00183340, eigou-1 0x00192450, eigou-2 0x0018d980; cluster C02180
// Resets a swing: clears the word at +0x1c0 and the word at +0x21c, sets the float at +0x20c to the negated float at +0x208 (sign
// bit flipped, as NEG.S) and the word at +0x214 to the word at +0x210, then steps it with Game_StepSwingRotation(self, dt)
// (dt = f12 passes through). Offsets differ per disc: mugen-1 and eigou-2 +0x1d0, +0x244, +0x24c, +0x258, +0x250, +0x248;
// eigou-1 +0x1d0, +0x250, +0x258, +0x264, +0x25c, +0x254; zettai and mugen-2 as named here.
void Game_ResetSwingAndStep(gptr<void> self, float dt)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOffZero = 0x1D0, kOffSrcA = 0x244, kOffSrcB = 0x24C, kOffZero2 = 0x258, kOffDstB = 0x250, kOffDstA = 0x248;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffZero = 0x1D0, kOffSrcA = 0x250, kOffSrcB = 0x258, kOffZero2 = 0x264, kOffDstB = 0x25C, kOffDstA = 0x254;
#else
    constexpr uint32_t kOffZero = 0x1C0, kOffSrcA = 0x208, kOffSrcB = 0x210, kOffZero2 = 0x21C, kOffDstB = 0x214, kOffDstA = 0x20C;
#endif
    field<uint32_t>(self, kOffZero) = 0;
    const uint32_t a = field<uint32_t>(self, kOffSrcA);
    const uint32_t b = field<uint32_t>(self, kOffSrcB);
    field<uint32_t>(self, kOffZero2) = 0;
    field<uint32_t>(self, kOffDstB) = b;
    field<uint32_t>(self, kOffDstA) = a ^ 0x80000000u; // neg.s
    Game_StepSwingRotation(self, dt);
}

// orig zettai 0x0019f458, mugen-1 0x001ad1a8, mugen-2 0x001a0ef8, eigou-1 0x001b2c28, eigou-2 0x001add30; cluster C02536
// The word idx of the table at +0x174 (the index is scaled by 4 in 32 bits).
uint32_t Game_GetWord174ByIndex(gptr<void> self, int32_t idx)
{
    return field<uint32_t>(self, static_cast<uint32_t>(idx) * 4u + 0x174u);
}

// orig mugen-1 0x001ae428, eigou-1 0x001b3ea8, eigou-2 0x001aefb0; cluster C02550
// When the word at +0x60 is not 0: Cg_SetVisible(the manager at the word +0x460 (+0x500 on eigou-1) of the object pointed to
// by the global word kData_Word_2e8fbc, that word, flag) and its result; otherwise 0.
uint32_t Game_SetCgVisibleOfWord60(gptr<void> self, int32_t flag)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffMgr = 0x500;
#else
    constexpr uint32_t kOffMgr = 0x460;
#endif
    const uint32_t obj = field<uint32_t>(self, 0x60);
    if (obj == 0)
        return 0;
    const uint32_t holder = at<uint32_t>(kData_Word_2e8fbc);
    return Cg_SetVisible(gptr<void>(field<uint32_t>(gptr<void>(holder), kOffMgr)), gptr<void>(obj), flag);
}
GA2_END_DISC_NS
