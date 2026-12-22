// t197: two sound commands of the EE side: 0x60 (channel volume and pan) and 0x5c (channel value). The command helpers
// are those of w_t194_sound.h.
#include "ga2gen.h"

#include "common/w_t194_sound.h"
#include "ga2/data_addr_wave_t197.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using namespace w194snd;

// orig zettai 0x0020f8e0, mugen-1 0x00229110, mugen-2 0x00211390, eigou-1 0x00235e10, eigou-2 0x0022a180; cluster C04278
// Command 0x60. The three arguments are the low halves, sign-extended. Records the two values per channel; a channel in
// a group (high half of the group word) has them scaled (C04351) by the group's two factors before they are sent as
// (channel, first, second). Returns 0, or -1 (two messages, no lock) for a channel whose low half is 0x30 or more.
// Frame 0x40: s0..s6 +0..+0x30, ra +0x38.
int32_t Common_SoundVolumePanCommand_C04278(int32_t a0, int32_t a1, int32_t a2)
{
    const int32_t channel = static_cast<int16_t>(static_cast<uint16_t>(a0));
    const int32_t volume = static_cast<int16_t>(static_cast<uint16_t>(a1));
    const int32_t pan = static_cast<int16_t>(static_cast<uint16_t>(a2));
    int32_t result = 0;
    {
        ::ga2::GuestFrame frame(0x40u);
        for (unsigned i = 0; i < 7u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x38, w114::kRa);
        if (!((static_cast<uint32_t>(channel) & 0xffffu) < 0x30u))
        {
            (void)print(kData_Str_SndVolRange_t197);
            (void)print(kData_Str_SndVolChannel_t197, sx(static_cast<uint32_t>(channel)));
            return -1;
        }
        (void)C04410();
        const uint32_t half = static_cast<uint32_t>(channel) << 1u;
        const uint32_t panAddress = kData_Arr_SndPan_t197 + half;
        const uint32_t group = ::ga2::load<uint32_t>(kData_Arr_SndGroup_t197 + (static_cast<uint32_t>(channel) << 2u));
        ::ga2::store<uint16_t>(kData_Arr_SndVolume_t197 + half, static_cast<uint16_t>(volume));
        ::ga2::store<uint16_t>(panAddress, static_cast<uint16_t>(pan));
        const uint32_t first = kData_Word_SndScaled_t197;
        const uint32_t second = first + 4u;
        if (group == 0u)
        {
            ::ga2::store<uint32_t>(first, static_cast<uint32_t>(volume));
            ::ga2::store<uint32_t>(second, static_cast<uint32_t>(pan));
        }
        else
        {
            const uint32_t index = static_cast<uint32_t>((static_cast<int32_t>(group) >> 16) - 1) << 1u;
            const int32_t scaledVolume = Common_ScaleMirrored15(
                ::ga2::load<int16_t>(kData_Arr_SndGroupScale_t197 + index), volume);
            ::ga2::store<uint32_t>(first, static_cast<uint32_t>(scaledVolume));
            const int32_t scale = ::ga2::load<int16_t>(kData_Arr_SndGroupScale_t197 + 8u + index);
            const int32_t scaledPan = Common_ScaleMirrored15(scale, ::ga2::load<int16_t>(panAddress));
            ::ga2::store<uint32_t>(second, static_cast<uint32_t>(scaledPan));
        }
        start(0x60u);
        add(static_cast<uint32_t>(channel));
        add(static_cast<uint32_t>(::ga2::load<uint16_t>(first)));
        add(static_cast<uint32_t>(::ga2::load<uint16_t>(second)));
        (void)Game_SoundEndCommand_C04224();
    }
    (void)release();
    return result;
}

// orig zettai 0x00210670, mugen-1 0x00229ea0, mugen-2 0x00212120, eigou-1 0x00236ba0, eigou-2 0x0022af10; cluster C04284
// Command 0x5c: value (below 0x20, else -1) of a channel (below 0x30, else -2), both compared as whole registers. Sends
// (channel / 24) | (channel % 24) << 1 | 0x400 and value | 0x1fc0; returns 0.
// Frame 0x20: s0..s2 +0..+0x10, ra +0x18.
int32_t Common_SoundValueCommand_C04284(uint64_t channel, uint64_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        for (unsigned i = 0; i < 3u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x18, w114::kRa);
        if (!(value < 0x20u))
            return -1;
        if (!(channel < 0x30u))
            return -2;
        const uint32_t number = static_cast<uint32_t>(channel);
        const uint32_t data = (static_cast<uint32_t>(value) | 0x1fc0u) & 0xffffu;
        const uint32_t where = ((number / 24u) | ((number % 24u) << 1u) | 0x400u) & 0xffffu;
        (void)C04410();
        start(0x5cu);
        add(where);
        add(data);
        (void)Game_SoundEndCommand_C04224();
    }
    (void)release();
    return 0;
}
GA2_END_DISC_NS
