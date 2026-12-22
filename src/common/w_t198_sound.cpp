// t198: two sound commands of the EE side: the group master volume (name from its diagnostics) and command 0x49. See
// w_t194_sound_cmd.cpp.
#include "ga2gen.h"

#include "common/w_t194_sound.h"
#include "ga2/data_addr_wave_t198.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using namespace w194snd;

// orig zettai 0x00214880, mugen-1 0x0022e0b0, mugen-2 0x00216330, eigou-1 0x0023adb0, eigou-2 0x0022f120; cluster C04347
// SOUND_SetGroupMasterVolume: the group is the high half of the owner word (below 5, the whole register not 0: else -1),
// the two volumes at most 0x1000 (whole registers: -2, -3). Stores the two halfwords of group - 1 and updates the voices
// the owner has (C04269). Returns 0. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundSetGroupMasterVolume_C04347(uint64_t owner, uint64_t left, uint64_t right)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t group = static_cast<uint32_t>(owner) >> 16u;
    if (!(group < 5u) || owner == 0u)
    {
        (void)print(kData_Str_GroupVolumeError_t198);
        (void)print(kData_Str_GroupVolumeGroup_t198, group);
        return -1;
    }
    if (!(left < 0x1001u))
    {
        (void)print(kData_Str_GroupVolumeError_t198);
        (void)print(kData_Str_GroupVolumeLeft_t198, left);
        return -2;
    }
    if (!(right < 0x1001u))
    {
        (void)print(kData_Str_GroupVolumeError_t198);
        (void)print(kData_Str_GroupVolumeRight_t198, right);
        return -3;
    }
    const uint32_t offset = (group - 1u) << 1u;
    ::ga2::store<uint16_t>(kData_Tab_GroupVolumeRight_t198 + offset, static_cast<uint16_t>(right));
    ::ga2::store<uint16_t>(kData_Tab_GroupVolumeLeft_t198 + offset, static_cast<uint16_t>(left));
    (void)Game_SoundCommandOwnedVoices_C04269(owner);
    return 0;
}

// orig zettai 0x002151f0, mugen-1 0x0022ea20, mugen-2 0x00216ca0, eigou-1 0x0023b720, eigou-2 0x0022fa90; cluster C04359
// Command 0x49 with one word, the address of a buffer of the program. Returns C04409's result. Frame 0x10: s0 +0, ra +8.
int32_t Game_SoundCommand49_C04359()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kRa);
        (void)C04410();
        start(0x49u);
        add32(kData_Buf_SndCmd49Arg_t198);
        (void)Game_SoundEndCommand_C04224();
    }
    return release();
}
GA2_END_DISC_NS
