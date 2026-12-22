// Sound commands of the EE side, second part (t194): commands 0x2c, 0x63, 0x67 and 0xc. See w_t194_sound_cmd.cpp.
#include "ga2gen.h"

#include "common/w_t194_sound.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using namespace w194snd;

// orig zettai 0x20c6f8, mugen-1 0x225f28, mugen-2 0x20e1a8, eigou-1 0x232c28, eigou-2 0x226f98; cluster C04252
// Command 0x2c: start a voice. channel is signed below the channel limit, a1 unsigned below 0x30 (whole register), the low
// half of a2 (the sound number) below 0x30; each refusal prints and returns the tail print's result. Marks the channel and
// the number busy, records the number's high half (C04348) and the two halfwords t0, t1 (C04350) for it, then sends
// (channel << 8) | a1, the number, a3, the two halfwords of the pair table and t2 as a word. Returns C04409's result.
// Frame 0x50: s0..s7 +0..+0x38, fp +0x40, ra +0x48.
int64_t Game_SoundCommand2C_C04252(int64_t channel, uint64_t a1, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1,
                                   uint32_t t2)
{
    uint32_t tail = 0u;
    const uint32_t high = a2 & 0xffff0000u;
    const uint32_t number = a2 & 0xffffu;
    {
        ::ga2::GuestFrame frame(0x50u);
        for (unsigned i = 0; i < 8u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x40, 30u);
        w114::save(frame, 0x48, w114::kRa);
        if (!(channel < static_cast<int64_t>(::ga2::load<int32_t>(kData_Word_SndChannelLimit_t194))))
        {
            (void)print(kData_Str_SndSetError_t194);
            (void)print(kData_Str_SndChannelRange_t194, static_cast<uint64_t>(channel),
                        sx(::ga2::load<uint32_t>(kData_Word_SndChannelLimit_t194) - 1u));
            tail = kData_Str_SndRangeExit_t194;
        }
        else if (!(a1 < 0x30u))
        {
            (void)print(kData_Str_SndSetError_t194);
            tail = kData_Str_SndSetBank_t194;
        }
        else if (!(number < 0x30u))
        {
            (void)print(kData_Str_SndSetError_t194);
            tail = kData_Str_SndSetNumber_t194;
        }
        else
        {
            (void)C04410();
            ::ga2::store<uint8_t>(kData_Tab_SndChanState_t194 + static_cast<uint32_t>(channel), 2u);
            ::ga2::store<uint8_t>(kData_Tab_SndBankState_t194 + number, 3u);
            Common_SetPairTab250Word(number, high);
            Common_StorePairScaled(static_cast<int32_t>(number), static_cast<int16_t>(static_cast<uint16_t>(t0)),
                                   static_cast<int16_t>(static_cast<uint16_t>(t1)));
            start(0x2cu);
            add((static_cast<uint32_t>(channel) << 8u) | static_cast<uint32_t>(a1));
            add(number);
            add(a3);
            add(static_cast<uint32_t>(::ga2::load<uint16_t>(kData_Half_SndBankA_t194)));
            add(static_cast<uint32_t>(::ga2::load<uint16_t>(kData_Half_SndBankB_t194)));
            add32(t2);
            (void)Game_SoundEndCommand_C04224();
        }
    }
    if (tail != 0u)
    {
        // the two later refusals pass the bad argument
        const uint64_t bad = tail == kData_Str_SndSetBank_t194 ? a1 : tail == kData_Str_SndSetNumber_t194 ? number : 0u;
        return print(tail, bad);
    }
    return release();
}

// orig zettai 0x20ccd0, mugen-1 0x226500, mugen-2 0x20e780, eigou-1 0x233200, eigou-2 0x227570; cluster C04254
// Command 0x63: channel (signed, below the channel limit) and a non-zero (whole register) value; else prints and -1.
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundCommand63_C04254(int64_t channel, int64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    if (!(channel < static_cast<int64_t>(::ga2::load<int32_t>(kData_Word_SndChannelLimit_t194))))
    {
        (void)print(kData_Str_SndStopError_t194);
        (void)print(kData_Str_SndStopRange_t194, static_cast<uint64_t>(channel),
                    sx(::ga2::load<uint32_t>(kData_Word_SndChannelLimit_t194) - 1u));
        (void)print(kData_Str_SndRangeExit_t194);
        return -1;
    }
    if (value == 0)
    {
        (void)print(kData_Str_SndStopZero1_t194);
        (void)print(kData_Str_SndStopZero2_t194);
        (void)print(kData_Str_SndStopZero3_t194);
        (void)print(kData_Str_SndStopZero4_t194);
        return -1;
    }
    (void)C04410();
    start(0x63u);
    add(static_cast<uint32_t>(channel));
    add32(static_cast<uint32_t>(value));
    (void)Game_SoundEndCommand_C04224();
    (void)release();
    return 0;
}

// orig zettai 0x210810, mugen-1 0x22a040, mugen-2 0x2122c0, eigou-1 0x236d40, eigou-2 0x22b0b0; cluster C04285
// Command 0x67 with an address range. start == 0 (whole register) means 0x1fffff..0x1dffff. Both need their low 17 bits
// set (-1, -2) and must differ (-3). Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundCommand67_C04285(int64_t startAddress, int64_t endAddress)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    int64_t first = startAddress, last = endAddress;
    if (first == 0)
    {
        first = 0x1fffff;
        last = 0x1dffff;
    }
    if ((first & 0x1ffff) != 0x1ffff)
    {
        (void)print(kData_Str_SndAreaError_t194);
        (void)print(kData_Str_SndAreaStart_t194, static_cast<uint64_t>(first));
        (void)print(kData_Str_SndAreaExit_t194);
        return -1;
    }
    if ((last & 0x1ffff) != 0x1ffff)
    {
        (void)print(kData_Str_SndAreaError_t194);
        (void)print(kData_Str_SndAreaEnd_t194, static_cast<uint64_t>(last));
        (void)print(kData_Str_SndAreaExit_t194);
        return -2;
    }
    if (first == last)
    {
        (void)print(kData_Str_SndAreaError_t194);
        (void)print(kData_Str_SndAreaEqual_t194, static_cast<uint64_t>(last));
        (void)print(kData_Str_SndAreaExitEqual_t194);
        return -3;
    }
    (void)C04410();
    const int32_t pending = ::ga2::load<int32_t>(kData_Word_SndCmd_t185);
    ::ga2::store<uint32_t>(kData_Word_SndAreaStart_t194 + 4u, static_cast<uint32_t>(last));
    ::ga2::store<uint32_t>(kData_Word_SndAreaStart_t194, static_cast<uint32_t>(first));
    if (pending != -1)
    {
        (void)print(kData_Str_SndStartError_t185);
        (void)print(kData_Str_SndStartPrevious_t185, sx(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
        (void)print(kData_Str_SndStartMustEnd_t185);
    }
    else
    {
        ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, 0x67u);
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
    }
    add32(static_cast<uint32_t>(first));
    add32(static_cast<uint32_t>(last));
    (void)Game_SoundEndCommand_C04224();
    (void)release();
    return 0;
}

// orig zettai 0x209430, mugen-1 0x222c60, mugen-2 0x20aee0, eigou-1 0x22f960, eigou-2 0x223cd0; cluster C04232
// Command 0xc: three halfwords and the reverb depth word's low half; then the word of the area is set. Returns C04409's
// result. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
int32_t Game_SoundCommandC_C04232(uint32_t first, uint32_t second, uint32_t third)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x20, w114::kRa);
        (void)C04410();
        start(0xcu);
        add(first);
        add(second);
        add(third);
        add(static_cast<uint32_t>(::ga2::load<uint16_t>(kData_Half_SndReverbDepth_t194)));
        (void)Game_SoundEndCommand_C04224();
        ::ga2::store<uint32_t>(kData_Word_SndAreaSet_t194, 1u);
    }
    return release();
}
GA2_END_DISC_NS
