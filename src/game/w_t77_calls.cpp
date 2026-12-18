// Small routines of the game proper (wave t77, part 2): the advance to the next usable entry of a list (C02092), the construction
// of a model object (mugen-1 and eigou, C02341), the reset of a scene state with a vector (C07300), the axis / angle set-up of a
// large object (mugen-1 and eigou-2, C07295) and a random stream seek (eigou-1, C02930). Names are descriptive (no symbols); every
// number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t68.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0017c218, mugen-1 0x00186f38, mugen-2 0x0017dcb8, eigou-1 0x0018ae60, eigou-2 0x00187a58; cluster C02092
// The list of entry pointers (words from +0x9c8 on zettai and mugen-2; the index word is +0x9dc and the count word +0x9e0 there)
// is walked by its index. With the index below the count (unsigned): the entry at the index counts as usable when it is not null,
// its word +0x364 is not zero and its word +0x1d0 is positive; then the word +0x2fc of self takes that entry and 1 is returned.
// Otherwise the index is stored incremented and the next entry (when the incremented index is not the count) is taken the same
// way into +0x2fc and 1 returned (not tested for usability); at the end of the list the result is 0. An index not below the count
// returns 0 and writes nothing. mugen-1 and eigou-2 use +0xacc / +0xad0 / +0xab0 (+8) / +0x3bc / +0x1d0 / +0x204 / +0x340,
// eigou-1 +0xbcc / +0xbd0 / +0xbb0 / +0x3ec / +0x208 / +0x360 (the listing's lines differ only in these numbers).
uint32_t Game_SelectUsableListEntry_C02092(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kIndex = 0x9DCu, kCount = 0x9E0u, kList = 0x9C0u, kWord364 = 0x364u, kWord1D0 = 0x1D0u, kSelected = 0x2FCu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0xBCCu, kCount = 0xBD0u, kList = 0xBB0u, kWord364 = 0x3ECu, kWord1D0 = 0x208u, kSelected = 0x360u;
#else
    constexpr uint32_t kIndex = 0xACCu, kCount = 0xAD0u, kList = 0xAB0u, kWord364 = 0x3BCu, kWord1D0 = 0x204u, kSelected = 0x340u;
#endif
    const uint32_t index = field<uint32_t>(self, kIndex);
    const uint32_t count = field<uint32_t>(self, kCount);
    const gptr<void> base(self.addr + 8u);
    const uint32_t next = index + 1u;
    if (!(index < count))
        return 0u;
    const uint32_t entry = field<uint32_t>(gptr<void>(index * 4u + base.addr), kList);
    uint32_t chosen = index;
    if (entry == 0u)
    {
        field<uint32_t>(self, kIndex) = next;
    }
    else if (field<uint32_t>(gptr<void>(entry), kWord364) == 0u)
    {
        field<uint32_t>(self, kIndex) = next;
    }
    else if (!(static_cast<int32_t>(field<uint32_t>(gptr<void>(entry), kWord1D0)) > 0))
    {
        field<uint32_t>(self, kIndex) = next;
    }
    else
    {
        field<uint32_t>(self, kSelected) = field<uint32_t>(gptr<void>(chosen * 4u + base.addr), kList);
        return 1u;
    }
    if (count == next)
        return 0u;
    chosen = next;
    field<uint32_t>(self, kSelected) = field<uint32_t>(gptr<void>(chosen * 4u + base.addr), kList);
    return 1u;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0019d810, eigou-1 0x001a2cb0, eigou-2 0x0019e398; cluster C02341
// descriptive name: the mugen-1 / eigou form of Game_ConstructModelObject_C06946: CLODModel::CLODModel at +4,
// Game_ClearWords0And4 at +0xa0 (a1 = 0 is passed on), the words +0x24, +0x28, +0x2c, +0x30, +0x88, +0x90, +0xb0, +0xb4, +0xb8,
// +0xec, +0x114, +0xf0, +0x118 and +0xe8 are cleared, +0x84 is -1, then a tail call of Game_ResetLodModelElement_C02343(self).
void Game_ConstructLodModelObject_C02341(gptr<void> self)
{
    CLODModel_CLODModel(gptr<void>(self.addr + 4u));
    Game_ClearWords0And4(gptr<void>(self.addr + 0xA0u));
    field<uint32_t>(self, 0x24) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    field<uint32_t>(self, 0x84) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x2C) = 0u;
    field<uint32_t>(self, 0x30) = 0u;
    field<uint32_t>(self, 0x88) = 0u;
    field<uint32_t>(self, 0x90) = 0u;
    field<uint32_t>(self, 0xB0) = 0u;
    field<uint32_t>(self, 0xB4) = 0u;
    field<uint32_t>(self, 0xB8) = 0u;
    field<uint32_t>(self, 0xEC) = 0u;
    field<uint32_t>(self, 0x114) = 0u;
    field<uint32_t>(self, 0xF0) = 0u;
    field<uint32_t>(self, 0x118) = 0u;
    field<uint32_t>(self, 0xE8) = 0u;
    Game_ResetLodModelElement_C02343(self);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0018cc48, eigou-2 0x0018d768; cluster C07300
// descriptive name: stores the phase a1 at +0x33c and the three floats x, y, z (f12 .. f14) at +0x350 .. +0x358, clears the words
// +0x648, +0x234, +0x348 and +0x340; when the word +0x170 is 3 the game holder object (kData_Holder_t68) is taken, and when its
// word +0x554 is positive its Game_GetTableWord178 entry of that index, if not null, gets its word +0xaa4 cleared. Then
// Game_StepSceneState_C07298(self) (a tail-style call; v0 is not meaningful).
void Game_ResetSceneStateWithVector_C07300(gptr<void> self, uint32_t phase, float x, float y, float z)
{
    field<uint32_t>(self, 0x33C) = phase;
    const int32_t mode = field<int32_t>(self, 0x170);
    field<float>(self, 0x350) = x;
    field<float>(self, 0x354) = y;
    field<float>(self, 0x358) = z;
    field<uint32_t>(self, 0x648) = 0u;
    field<uint32_t>(self, 0x234) = 0u;
    field<uint32_t>(self, 0x348) = 0u;
    field<uint32_t>(self, 0x340) = 0u;
    if (mode == 3)
    {
        const gptr<void> holder(at<uint32_t>(kData_Holder_t68));
        uint32_t slot = 0u;
        const int32_t index = field<int32_t>(holder, 0x554);
        if (index > 0)
            slot = Game_GetTableWord178(holder, index);
        if (slot != 0u)
            field<uint32_t>(gptr<void>(slot), 0xAA4) = 0u;
    }
    Game_StepSceneState_C07298(self);
}

// orig mugen-1 0x0017bb40, eigou-2 0x0017c660; cluster C07295
// descriptive name: the mugen-1 / eigou-2 form of Game_InitLargeObjectAxisAngle_C01928 without the random angle: the 16 bytes of
// axis are copied to +0x190 (lq / sq), Game_ResetLargeObject_C01917(self), +0x1a0 = sin(angle), +0x1a4 = 0, +0x1a8 = cos(angle),
// the matrix at +0x780 is rotated about Y by the angle (sceVu0RotMatrixY, in place) and the words +0x3bc and +0x330 are set to 1.
// Returns 1 (the value the listing leaves in v0).
uint32_t Game_InitLargeObjectAxis_C07295(gptr<void> self, gptr<void> axis, float angle)
{
    ::ga2::store128(self.addr + 0x190u, ::ga2::load128(axis.addr));
    Game_ResetLargeObject_C01917(self);
    const float sine = Libc_sinf(angle);
    field<uint32_t>(self, 0x1A4) = 0u;
    field<float>(self, 0x1A0) = sine;
    const float cosine = Libc_cosf(angle);
    field<float>(self, 0x1A8) = cosine;
    const gptr<float> matrix(self.addr + 0x780u);
    sceVu0RotMatrixY(matrix, matrix, angle);
    field<uint32_t>(self, 0x3BC) = 1u;
    field<uint32_t>(self, 0x330) = 1u;
    return 1u;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c8fe0; cluster C02930
// descriptive name: a random chance: when Axl_NextRandomFromGlobalState() as a signed 32 bit value modulo 100 (remainder of the
// signed division) is below the signed percentage Common_GetIndexedByte2B(self, 0), the stream self is moved to its first table word
// (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamByRandomPercent_C02930(gptr<void> self)
{
    const int32_t random = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
    const int32_t percent = Common_GetIndexedByte2B(self, 0u);
    const int32_t remainder = random % 100;
    if (remainder < percent)
    {
        const uint32_t word = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
        Common_SeekStream(gptr<uint32_t>(self.addr), static_cast<int32_t>(word));
    }
    return 0u;
}
#endif

GA2_END_DISC_NS
