// t99, game: three small wrappers (C01170 and C02881 exist on mugen-1, eigou-1 and eigou-2 only), the text entry reset of the child
// a global object holds (C02900) and the SOUND_DTS_Thread error stub that continues into the DTS banner (C04390). Names are
// descriptive (no symbols); every per-disc number comes from the disc's listing.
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
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001496a8, eigou-1 0x0014a7a0, eigou-2 0x0014a270; cluster C01170
// descriptive name: Game_SetWordByMode_C01171 with the arguments rotated: a2 becomes self, a0 other and a1 the mode (a whole
// register). The listing leaves the callee's v0 untouched after the call (Ghidra's void is wrong), so its result is returned.
uint32_t Game_SetWordByModeSwapped_C01170(gptr<void> other, int64_t mode, gptr<void> self)
{
    return Game_SetWordByMode_C01171(self, other, mode);
}

// orig mugen-1 0x001c0fc0, eigou-1 0x001c8238, eigou-2 0x001c1b58; cluster C02881
// descriptive name: Common_SetDeviceFlagWord(0, 1) (the word of index 0 of the controller flag words becomes 1); returns 0.
int64_t Game_SetDeviceFlagWord0To1_C02881()
{
    Common_SetDeviceFlagWord(0, 1u);
    return 0;
}
#endif

// orig zettai 0x001be3a0, mugen-1 0x001c1570, mugen-2 0x001bfe40, eigou-1 0x001c87e8, eigou-2 0x001c2108; cluster C02900
// descriptive name: Game_ResetTextEntriesOfChild_C01896 on the child word of the object the pointer variable kData_Ptr_2cca6c_t99
// holds (+0x828 on zettai and mugen-2, +0xce0 on mugen-1 and eigou-2, +0xecc on eigou-1); returns 0.
int64_t Game_ResetTextEntriesOfGlobalChild_C02900()
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kChild = 0xECCu;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kChild = 0xCE0u;
#else
    constexpr uint32_t kChild = 0x828u;
#endif
    const gptr<void> global(at<uint32_t>(kData_Ptr_2cca6c_t99));
    Game_ResetTextEntriesOfChild_C01896(gptr<void>(field<uint32_t>(global, kChild)));
    return 0;
}

// orig zettai 0x002168c0, mugen-1 0x002300f0, mugen-2 0x00218370, eigou-1 0x0023cdf0, eigou-2 0x00231160; cluster C04390
// The program's string "ERROR: SOUND_DTS_Thread" (kData_Str_2e7ae0_t99, no conversions, so the registers the original leaves in
// a1..t3 are never read; the arguments are zero here) is printed through Libc_PrintBufferedDiagnostic_C05848, then the listing
// jumps (j) to Game_SoundInitEeDts_C04365, whose result is returned. Descriptive name from the string.
int64_t Game_SoundDtsThreadError_C04390()
{
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7ae0_t99), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    return Game_SoundInitEeDts_C04365();
}
GA2_END_DISC_NS
