// Wave t98, game routines: the pool node release of the word +0xAC (C03529), the selector setters of the omake top pages (C01165,
// C01183), the projected item gate of the state 10 / 0x14 scenes (C02222), the global node vector teardown gate (C01250), the
// controller state reset (C02882) and the two DTS stubs that print their error banner (C04343, C04358). Names are descriptive
// (no symbols) except where the program's strings or the Ghidra vtable hints give them (cited in the comments); every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t98.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64 bit register.
    [[maybe_unused]] uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
} // namespace

// orig zettai 0x001dbd70, mugen-1 0x001f4410, mugen-2 0x001dd818, eigou-1 0x001fe748, eigou-2 0x001f4ff0; cluster C03529
// descriptive name: the pool node held at +0xAC (a sign extended word) goes back to the node pool through
// Common_ReleasePoolNode_C00195 and the word is cleared after the call (the jal's delay slot is empty); a zero word does nothing.
void Game_ReleasePoolNodeAtACAndClear_C03529(gptr<void> self)
{
    const uint32_t node = field<uint32_t>(self, 0xAC);
    if (node == 0u)
        return;
    Common_ReleasePoolNode_C00195(widen(node));
    field<uint32_t>(self, 0xAC) = 0u;
}

// orig zettai 0x00146870, mugen-1 0x00149628, mugen-2 0x001470a0, eigou-1 0x0014a618, eigou-2 0x0014a158; cluster C01165
// COmakeTopPage::vfn_4 (vtable hint of the Ghidra database): `kind` and `value` are whole registers. When kind equals the page's
// kind (5; 4 on eigou-1) and value is not negative (64 bit signed), the low word of value is stored as the selector word of the page
// (+0x8C zettai / mugen-1, +0x30 mugen-2, +0x74 eigou-1, +0x3C eigou-2; the store sits in the jal's delay slot, before the call) and the
// references are refreshed: Game_RefreshObjectReferences_C01113 on zettai / mugen-1, Game_ReplaceReferencesBySelector_C01167 on the
// other discs. Nothing is returned (v0 is the kind constant or the callee's result).
void Game_OmakeTopPageSetSelectorAndRefresh_C01165(gptr<void> self, int64_t kind, int64_t value)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr int64_t kKind = 4;
    constexpr uint32_t kSelector = 0x74;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr int64_t kKind = 5;
    constexpr uint32_t kSelector = 0x30;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr int64_t kKind = 5;
    constexpr uint32_t kSelector = 0x3C;
#else
    constexpr int64_t kKind = 5;
    constexpr uint32_t kSelector = 0x8C;
#endif
    if (kind != kKind)
        return;
    if (value < 0)
        return;
    field<uint32_t>(self, kSelector) = static_cast<uint32_t>(value);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
    (void)Game_RefreshObjectReferences_C01113(self);
#else
    (void)Game_ReplaceReferencesBySelector_C01167(self);
#endif
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014ab58; cluster C01183
// COmakeGalleryTopPage::vfn_4 (vtable hint of the Ghidra database): as C01165 with kind 4, the selector word at +0x9C and
// Game_RefreshObjectReferences_C01113 as the refresh.
void Game_OmakeGalleryTopPageSetSelectorAndRefresh_C01183(gptr<void> self, int64_t kind, int64_t value)
{
    if (kind != 4)
        return;
    if (value < 0)
        return;
    field<uint32_t>(self, 0x9C) = static_cast<uint32_t>(value);
    (void)Game_RefreshObjectReferences_C01113(self);
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x00192948, eigou-1 0x00197fd0, eigou-2 0x001934a8; cluster C02222
// descriptive name: when the word +0x16C of self equals 10 (0x14 on eigou-1) the call is forwarded to
// Game_CollectProjectedItems_C02337 with the scene self + 0x6B0 (+0x790 on eigou-1) and the remaining arguments unchanged
// (result returned); otherwise 0.
int32_t Game_CollectProjectedItemsIfState16C_C02222(float radius, gptr<void> self, gptr<float> screenOut, gptr<float> vectorOut,
                                                  int32_t cap, gptr<float> clip, gptr<float> point)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14, kScene = 0x790;
#else
    constexpr uint32_t kState = 10, kScene = 0x6B0;
#endif
    if (field<uint32_t>(self, 0x16C) != kState)
        return 0;
    return Game_CollectProjectedItems_C02337(radius, gptr<void>(self.addr + kScene), screenOut, vectorOut, cap, clip, point);
}
#endif

// orig zettai 0x00148a50, mugen-1 0x0014b8e8, mugen-2 0x001492b8, eigou-1 0x0014cc30, eigou-2 0x0014c470; cluster C01250
// descriptive name: when Game_IsWord2CCA74SetFlag (the word 8 bytes after the game object pointer) is non-zero the node vector
// object that word names is destroyed with Game_DestroyNodeVectorGlobal_C01681 (the same global). Returns nothing (v0 is the
// last callee's result).
void Game_DestroyNodeVectorGlobalIfSet_C01250()
{
    if (Game_IsWord2CCA74SetFlag() != 0u)
        Game_DestroyNodeVectorGlobal_C01681();
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x001c0fe8, eigou-1 0x001c8260, eigou-2 0x001c1b80; cluster C02882
// descriptive name: Common_SetDeviceFlagWord(0, 0) and Common_ResetControllerSlots_C00629(); returns 0.
int32_t Game_ResetDeviceControllerState_C02882()
{
    Common_SetDeviceFlagWord(0, 0u);
    Common_ResetControllerSlots_C00629();
    return 0;
}
#endif

// orig zettai 0x00214540, mugen-1 0x0022dd70, mugen-2 0x00215ff0, eigou-1 0x0023aa70, eigou-2 0x0022ede0; cluster C04343
// SOUND_GetDTSStatus stub (string kData_Str_2e7ac0_t98 "ERROR: SOUND_GetDTSStatus\n"): prints it through
// Libc_PrintBufferedDiagnostic_C05848 (no conversions, so the registers left in a1..t3 are not observable), then runs the shared
// DTS-unavailable banner Game_SoundInitEeDts_C04365 and returns 0.
int32_t Game_SoundGetDTSStatus_C04343()
{
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7ac0_t98), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Game_SoundInitEeDts_C04365();
    return 0;
}

// orig zettai 0x002151c0, mugen-1 0x0022e9f0, mugen-2 0x00216c70, eigou-1 0x0023b6f0, eigou-2 0x0022fa60; cluster C04358
// SOUND_CreateDTS_RPCThread stub (string kData_Str_2e7b00_t98 "ERROR: SOUND_CreateDTS_RPCThread\n"): as C04343 but returns 1.
int32_t Game_SoundCreateDTSRpcThread_C04358()
{
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7b00_t98), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Game_SoundInitEeDts_C04365();
    return 1;
}
GA2_END_DISC_NS
