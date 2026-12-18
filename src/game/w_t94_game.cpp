// Wave t94, game routines: the two Cg start wrappers of the omake / save-load pages (C01182, C01196), the bounds checked entry lookup
// C01815, the stream seek C02925 and the reference swap C06782. Names are descriptive (no symbols); the class names in the comments
// come from the Ghidra database. Every number that differs between the discs is taken from that disc's listing.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // A word loaded with LW lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
#endif
} // namespace

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014aae0; cluster C01182
// descriptive name (COmakeGalleryTopPage::vfn_7 in the Ghidra database): starts the Cg object at +0x14 on the manager at +4 (time 0.0)
// with mode 2 when the word +0xc is zero and mode 1 otherwise, then Game_RefreshObjectReferences_C01113(self), whose result is left in
// $v0 and returned.
uint32_t Game_StartCgByFlagAndRefresh_C01182(gptr<void> self)
{
    const int32_t mode = field<int32_t>(self, 0xC) == 0 ? 2 : 1;
    (void)Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 4)), gptr<void>(field<uint32_t>(self, 0x14)), mode);
    return Game_RefreshObjectReferences_C01113(self);
}
#endif

// orig zettai 0x00146f10, mugen-1 0x00149d48, mugen-2 0x001477b8, eigou-1 0x0014b1f0, eigou-2 0x0014a910; cluster C01196
// descriptive name: the same start as C01182 (mode 2 when the word +0xc is zero, else 1) followed by
// Game_UpdateSelectionReferences_C01128(self).
void Game_StartCgByFlagAndUpdateSelection_C01196(gptr<void> self)
{
    const int32_t mode = field<int32_t>(self, 0xC) == 0 ? 2 : 1;
    (void)Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 4)), gptr<void>(field<uint32_t>(self, 0x14)), mode);
    Game_UpdateSelectionReferences_C01128(self);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00177f60; cluster C01815
// descriptive name: the array of 0x18 byte elements between the words +8 and +0xc of self (count = (end - begin) >> 3 times the
// inverse of 3, in 32 bit arithmetic): an index that is negative or not below the count (whole register, signed) gives 0, otherwise
// Game_PickWeightedPostEffectEntry_C01800(element, selection, outWord, ring) is tail called and its result returned.
gptr<void> Game_PickWeightedPostEffectEntryByIndex_C01815(gptr<void> self, int64_t index, uint64_t selection, gptr<uint32_t> outWord,
                                                         uint64_t ring)
{
    const uint32_t begin = field<uint32_t>(self, 8);
    const uint32_t end = field<uint32_t>(self, 0xC);
    const int32_t units = static_cast<int32_t>(end - begin) >> 3;
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(units) * 0xAAAAAAABu);
    if (index < 0 || !(index < static_cast<int64_t>(count)))
        return gptr<void>(0u);
    const uint32_t low = static_cast<uint32_t>(index);
    const uint32_t element = begin + (((low << 1) + low) << 3);
    return Game_PickWeightedPostEffectEntry_C01800(gptr<void>(element), selection, outWord, ring);
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x001c1b70, eigou-1 0x001c8de8, eigou-2 0x001c2708; cluster C02925
// descriptive name: when the signed script byte 0 of self (Common_GetIndexedByte2, the eigou-1 copy C00502 there) is not below
// Game_CountActiveSlots_C01695(), the stream of self is moved to its table word 0 (Common_SeekStream(self, Common_GetTableWord(self, 0))).
// Returns 0. The listing loads a word of the game data into a0 for the count call; the count takes no argument.
uint32_t Game_SeekStreamIfByteNotBelowActiveSlots_C02925(gptr<void> self)
{
    const int32_t active = Game_CountActiveSlots_C01695();
#if GA2_DISC_IS(EIGOU_1)
    const int32_t byte0 = Common_GetIndexedByte2B(self, 0u);
#else
    const int32_t byte0 = Common_GetIndexedByte2(self, 0u);
#endif
    if (!(byte0 < active))
    {
        const gptr<uint32_t> table(self.addr);
        const uint32_t word = Common_GetTableWord(table, 0);
        Common_SeekStream(table, static_cast<int32_t>(word));
    }
    return 0u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00159260, mugen-2 0x0015acf8; cluster C06782
// descriptive name: Common_ReplaceReference_C00617 on the object at +0x48 for the references at +0x50 and +0x54, with the values at +0x60
// and +0x5c when the word +0x1f4 is zero and swapped (+0x5c, then +0x60) otherwise; every argument is a sign extended word and is read
// right before its call. Returns the result of the last call (a tail call when the word is zero).
uint32_t Game_ReplaceReferencePairByWord1F4_C06782(gptr<void> self)
{
    const bool swapped = field<int32_t>(self, 0x1F4) != 0;
    const uint32_t firstOffset = swapped ? 0x5Cu : 0x60u;
    const uint32_t secondOffset = swapped ? 0x60u : 0x5Cu;
    (void)Common_ReplaceReference_C00617(widen(field<uint32_t>(self, 0x48)), widen(field<uint32_t>(self, 0x50)),
                                         widen(field<uint32_t>(self, firstOffset)));
    return Common_ReplaceReference_C00617(widen(field<uint32_t>(self, 0x48)), widen(field<uint32_t>(self, 0x54)),
                                          widen(field<uint32_t>(self, secondOffset)));
}
#endif
GA2_END_DISC_NS
