// t101, game: thin wrappers that forward their object to an already native callee (vtable slot 6 of the omake pages and of the
// OC unit classes, and the two clusters that release the range object at +0x60). Names of the vtable slots come from the RTTI
// class names (db/vtables.tsv); the other two are descriptive. Every per-disc address is the callee's, so none appears here.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;

    // addiu a0, a0, 0x60 in the delay slot of the jal: the range object the owner holds at +0x60 (a 32-bit add).
    uint32_t releaseRangeAt60(gptr<void> self)
    {
        return Game_ReleaseRangeStorage_C01627(gptr<void>(self.addr + 0x60u));
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014aac0; cluster C01181
// COmakeGalleryTopPage vtable slot 6 (RTTI, db/vtables.tsv): tail-forwards self to Game_RefreshObjectReferences_C01113 and
// returns its result (v0 is left as the callee set it).
uint32_t COmakeGalleryTopPage_vfn_6(gptr<void> self)
{
    return Game_RefreshObjectReferences_C01113(self);
}

// orig eigou-1 0x0014b5d8; cluster C01205
// COmakeSoundTest vtable slot 6 (RTTI, db/vtables.tsv): forwards self to Game_UpdateCgFadeState_C01134 and returns its result.
uint32_t COmakeSoundTest_vfn_6(gptr<void> self)
{
    return Game_UpdateCgFadeState_C01134(self);
}
#endif

// orig zettai 0x00146ef0, mugen-1 0x00149d28, mugen-2 0x00147798, eigou-1 0x0014b1d0, eigou-2 0x0014a8f0; cluster C01195
// COmakeGalleryPage vtable slot 6 (RTTI, db/vtables.tsv): forwards self to Game_UpdateSelectionReferences_C01128 (void callee).
void COmakeGalleryPage_vfn_6(gptr<void> self)
{
    Game_UpdateSelectionReferences_C01128(self);
}

// The five OC unit classes: vtable slot 6 takes the reader in a1 (a0 is never read) and copies it into a0 (daddu a0, a1, zero) for
// the loader of the class's parameter section. The callees are void.

// orig zettai 0x00179c38, mugen-1 0x00184930, mugen-2 0x0017b6d8, eigou-1 0x00188850, eigou-2 0x00185450; cluster C02052
// CUnitOCTrick vtable slot 6 (RTTI, db/vtables.tsv): Game_LoadFlyerParams_C02012(reader).
void CUnitOCTrick_vfn_6(uint64_t unk_a0, gptr<CIdxRead> reader)
{
    (void)unk_a0;
    Game_LoadFlyerParams_C02012(reader);
}

// orig zettai 0x00179f30, mugen-1 0x00184c28, mugen-2 0x0017b9d0, eigou-1 0x00188b48, eigou-2 0x00185748; cluster C02063
// CUnitOCKungFu vtable slot 6 (RTTI, db/vtables.tsv): Game_LoadSpecialParams_C03039(reader).
void CUnitOCKungFu_vfn_6(uint64_t unk_a0, gptr<CIdxRead> reader)
{
    (void)unk_a0;
    Game_LoadSpecialParams_C03039(reader);
}

// orig zettai 0x0017b0c0, mugen-1 0x00185dd8, mugen-2 0x0017cb60, eigou-1 0x00189cf8, eigou-2 0x001868f8; cluster C02079
// CUnitOCHappy vtable slot 6 (RTTI, db/vtables.tsv): Game_LoadSpecialParamsB_C02066(reader).
void CUnitOCHappy_vfn_6(uint64_t unk_a0, gptr<CIdxRead> reader)
{
    (void)unk_a0;
    Game_LoadSpecialParamsB_C02066(reader);
}

// orig zettai 0x0017c300, mugen-1 0x00187020, mugen-2 0x0017dda0, eigou-1 0x0018af48, eigou-2 0x00187b40; cluster C02096
// CUnitOCSharp vtable slot 6 (RTTI, db/vtables.tsv): Game_LoadIdxSettingsA_C02081(reader).
void CUnitOCSharp_vfn_6(uint64_t unk_a0, gptr<CIdxRead> reader)
{
    (void)unk_a0;
    Game_LoadIdxSettingsA_C02081(reader);
}

// orig zettai 0x0017ca00, mugen-1 0x00187730, mugen-2 0x0017e4a0, eigou-1 0x0018b678, eigou-2 0x00188250; cluster C02110
// CUnitOCLucky vtable slot 6 (RTTI, db/vtables.tsv): Game_LoadIdxSettingsB_C02098(reader).
void CUnitOCLucky_vfn_6(uint64_t unk_a0, gptr<CIdxRead> reader)
{
    (void)unk_a0;
    Game_LoadIdxSettingsB_C02098(reader);
}

// orig zettai 0x0018bfa0, mugen-1 0x001994f8, mugen-2 0x0018da40, eigou-1 0x0019ec58, eigou-2 0x0019a080; cluster C02322
// Descriptive name: Game_ReleaseRangeStorage_C01627 on the range object at +0x60 of self; returns its result.
uint32_t Game_ReleaseRangeStorageAt60_C02322(gptr<void> self)
{
    return releaseRangeAt60(self);
}

// orig zettai 0x001a3440, mugen-1 0x001b0ec0, mugen-2 0x001a4ee0, eigou-1 0x001b6988, eigou-2 0x001b1a58; cluster C02592
// The same body as C02322 (a second owner class of the same range object), kept as its own function.
uint32_t Game_ReleaseRangeStorageAt60_C02592(gptr<void> self)
{
    return releaseRangeAt60(self);
}
GA2_END_DISC_NS
