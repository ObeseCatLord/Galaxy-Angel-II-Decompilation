// t102, game: thin wrappers that forward their object (or a word of it) to an already native callee, the two clusters that
// release the range object at +0x60, and the leaf that clears a word of the global object. Names of vtable slots come from the
// RTTI class names (db/vtables.tsv); the others are descriptive. Every per-disc address is the callee's or the global's.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t99.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // addiu a0, a0, 0x60 in the delay slot of the jal: the range object the owner holds at +0x60 (a 32-bit add).
    uint32_t releaseRangeAt60(gptr<void> self)
    {
        return Game_ReleaseRangeStorage_C01627(gptr<void>(self.addr + 0x60u));
    }
}

// orig zettai 0x001a3808, mugen-1 0x001b1250, mugen-2 0x001a52a8, eigou-1 0x001b6d18, eigou-2 0x001b1de8; cluster C02599
// Descriptive name: Game_ReleaseRangeStorage_C01627 on the range object at +0x60 of self; returns its result.
uint32_t Game_ReleaseRangeStorageAt60_C02599(gptr<void> self)
{
    return releaseRangeAt60(self);
}

// orig zettai 0x001ac2b8, mugen-1 0x001bb9b0, mugen-2 0x001add58, eigou-1 0x001c1418, eigou-2 0x001bc548; cluster C02742
// The same body as C02599 (another owner class of the same range object), kept as its own function.
uint32_t Game_ReleaseRangeStorageAt60_C02742(gptr<void> self)
{
    return releaseRangeAt60(self);
}

// orig zettai 0x001f0828, mugen-1 0x00209c50, mugen-2 0x001f22e0, eigou-1 0x00216278, eigou-2 0x0020a9b0; cluster C03872
// AdvMode::CRamblingCamera vtable slot 3 (RTTI, db/vtables.tsv): tail-forwards self to CCamera::vfn_3 (a0 is untouched).
void AdvMode_CRamblingCamera_vfn_3(gptr<void> self)
{
    CCamera_vfn_3(self);
}

// orig zettai 0x001fccc8, mugen-1 0x00216278, mugen-2 0x001fe770, eigou-1 0x00222bf0, eigou-2 0x00216fd8; cluster C04039
// Descriptive name: Game_WalkChildListFlagged_C04538 on the node the word at +4 of self holds (lw a0, 4(a0) in the jal delay slot).
void Game_WalkChildListFlaggedOfWord4_C04039(gptr<void> self)
{
    Game_WalkChildListFlagged_C04538(gptr<void>(field<uint32_t>(self, 4u)));
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x00147300, mugen-1 0x0014a138, mugen-2 0x00147ba8, eigou-2 0x0014ad00; cluster C06752
// COmakeBgmPlayer vtable slot 6 (RTTI, db/vtables.tsv): forwards self to Game_ReplaceFourReferences_C06754 and returns its result
// (the listing has no delay slot work, so a0 and v0 pass through unchanged).
uint32_t COmakeBgmPlayer_vfn_6(gptr<void> self)
{
    return Game_ReplaceFourReferences_C06754(self);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001d7f00, mugen-2 0x001d99a8; cluster C07203
// Descriptive name: Game_SetBit0ClearWordA0 on the object the word at +0x10 of self holds (lw a0, 0x10(a0) in the jal delay slot);
// a1 (the whole-register flag) passes through untouched.
void Game_SetBit0ClearWordA0OfWord10_C07203(gptr<void> self, int64_t set)
{
    Game_SetBit0ClearWordA0(gptr<void>(field<uint32_t>(self, 0x10u)), set);
}

// orig zettai 0x001d7f20, mugen-2 0x001d99c8; cluster C07204
// As C07203 for Game_SetBit1OfWord0AndTimer (a1 = on and a2 = fast pass through untouched).
void Game_SetBit1OfWord0AndTimerOfWord10_C07204(gptr<void> self, int64_t on, int64_t fast)
{
    Game_SetBit1OfWord0AndTimer(gptr<void>(field<uint32_t>(self, 0x10u)), on, fast);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c89fc (a nop word, then the body at 0x001c8a00); cluster C02912
// Descriptive name: clears the word +0xb98 of the object the pointer variable at kData_Ptr_2cca6c_t99 holds (the global object of
// C02900, lui 0x2f / lw 0x7070); returns 0 (daddu v0, zero, zero: a whole register).
uint64_t Game_ClearGlobalObjectWordB98_C02912()
{
    const gptr<void> global(at<uint32_t>(kData_Ptr_2cca6c_t99));
    field<uint32_t>(global, 0xB98u) = 0u;
    return 0u;
}
#endif
GA2_END_DISC_NS
