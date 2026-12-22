// Two sound commands of the EE side (t208), of the shape of the t194 ones: take the sound lock (C04410), inline
// SOUND_StartCommand and SOUND_AddData, end the command (C04224) and release the lock (C04409).
#include "ga2gen.h"

#include "common/w_t194_sound.h"
#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using namespace w194snd;

// orig zettai 0x212cc8, mugen-1 0x22c4f8, mugen-2 0x214778, eigou-1 0x2391f8, eigou-2 0x22d568; cluster C04306
// Command 0x18 with one halfword. Returns C04409's result (tail jump). Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundCommand18_C04306(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w208::saveRegisters(frame, 2u, 0x10u);
        (void)C04410();
        start(0x18u);
        add(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release();
}

// orig zettai 0x212fc0, mugen-1 0x22c7f0, mugen-2 0x214a70, eigou-1 0x2394f0, eigou-2 0x22d860; cluster C04309
// Command 0xe with one word (two halfwords); the word is also kept and a byte flag set whether or not the command starts.
// Returns C04409's result (tail jump). Frame 0x20: s0 +0, s1 +8, ra +0x10. The cluster's size also covers a second body
// behind this one (zettai 0x2130d8) that nothing on any disc calls, jumps to or names.
int32_t Game_SoundCommandE_C04309(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w208::saveRegisters(frame, 2u, 0x10u);
        (void)C04410();
        const int32_t pending = ::ga2::load<int32_t>(kData_Word_SndCmd_t185);
        ::ga2::store<uint8_t>(kData_SndFlagE_t208, 1u);
        ::ga2::store<uint32_t>(kData_SndParamE_t208, value);
        if (pending != -1)
        {
            (void)print(kData_Str_SndStartError_t185);
            (void)print(kData_Str_SndStartPrevious_t185, sx(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            (void)print(kData_Str_SndStartMustEnd_t185);
        }
        else
        {
            ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, 0xeu);
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
        add32(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return release();
}
GA2_END_DISC_NS
