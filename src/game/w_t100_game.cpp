// Wave t100, game: seven small routines. Two vtable slots of the omake pages (C01164, C01173), the static initialiser stub
// C01253 (priority 0xffff), the slot header reset C01620, the seeker C02888 gated by a global pointer variable and the DTS stub
// C04339 that prints its error banner. Names are descriptive (no symbols) except where a Ghidra vtable hint or a program string
// gives one (cited in the comments); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t100.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014a8c0; cluster C01173
// COmakeChapterSelectPage::vfn_6 (vtable hint of the Ghidra database): Game_UpdateReferencesAndColors_C01109(self), a0 untouched.
void Game_OmakeChapterSelectPageVfn6_C01173(gptr<void> self)
{
    Game_UpdateReferencesAndColors_C01109(self);
}
#endif

// orig zettai 0x001467c0, mugen-1 0x00149578, mugen-2 0x00147008, eigou-1 0x0014a5f8, eigou-2 0x0014a0c0; cluster C01164
// COmakeTopPage::vfn_6 (vtable hint of the Ghidra database): runs the refresh of the page's references on self (a0 untouched):
// Game_RefreshObjectReferences_C01113 on zettai and mugen-1, Game_ReplaceReferencesBySelector_C01167 on the other discs. The
// listing leaves the callee's v0 untouched after the call (Ghidra's void is wrong), so its result is returned.
uint32_t Game_OmakeTopPageVfn6_C01164(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
    return Game_RefreshObjectReferences_C01113(self);
#else
    return Game_ReplaceReferencesBySelector_C01167(self);
#endif
}

// orig zettai 0x00148ac0, mugen-1 0x0014b958, mugen-2 0x00149328, eigou-1 0x0014cca0, eigou-2 0x0014c4e0; cluster C01253
// descriptive name: Game_StaticInitAndDestroy_C01239(0, 0xffff), the destruction counterpart of Game_StaticInitPriorityFFFF_C01252
// (initialize 0, priority 0xffff as ori of the delay slot).
void Game_StaticDestroyPriorityFFFF_C01253()
{
    Game_StaticInitAndDestroy_C01239(0, 0xFFFF);
}

// orig zettai 0x0015c058, mugen-1 0x00162a10, mugen-2 0x0015daf8, eigou-1 0x00164a58, eigou-2 0x00163488; cluster C01620
// descriptive name: Axl_SetSlotHeader(0, 0) (both words at the head of the Axl slot table are cleared).
void Game_ClearAxlSlotHeader_C01620()
{
    Axl_SetSlotHeader(0u, 0u);
}

// orig zettai 0x001be0d8, mugen-1 0x001c1288, mugen-2 0x001bfb78, eigou-1 0x001c8500, eigou-2 0x001c1e20; cluster C02888
// descriptive name: when Common_HasWord4 of the object the pointer variable kData_Ptr_2b68f4_t100 holds (a sign extended lw) is not
// zero, self is sought to its first table word (Common_SeekStream(self, Common_GetTableWord(self, 0)), as C02838). Returns 0 (the
// listing's branch lands after the daddu v0, but v0 is then the zero the callee returned).
int64_t Game_SeekStreamIfGlobalHasWord4_C02888(gptr<void> self)
{
    const gptr<void> object(at<uint32_t>(kData_Ptr_2b68f4_t100));
    if (Common_HasWord4(object) != 0u)
    {
        const gptr<uint32_t> stream(self.addr);
        Common_SeekStream(stream, static_cast<int32_t>(Common_GetTableWord(stream, 0)));
    }
    return 0;
}

// orig zettai 0x00214258, mugen-1 0x0022da88, mugen-2 0x00215d08, eigou-1 0x0023a788, eigou-2 0x0022eaf8; cluster C04339
// The program's string "ERROR: SOUND_SetDTSMode\n" (kData_Str_2e7aa0_t100, no conversions, so the registers the original leaves in
// a1..t3 are never read; the arguments are zero here) is printed through Libc_PrintBufferedDiagnostic_C05848, then the listing jumps
// (j) to Game_SoundInitEeDts_C04365, whose result is returned (as C04343 / C04358 / C04390). Descriptive name from the string.
int64_t Game_SoundSetDTSMode_C04339()
{
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7aa0_t100), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    return Game_SoundInitEeDts_C04365();
}
GA2_END_DISC_NS
