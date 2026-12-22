// t190: callers of the sound command buffer (commands 2, 5, 0x2e and the reset with 0x37 and 0x35). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxSound190(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint64_t sx16Sound190(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(value))); }

    void printSound190(uint32_t format, uint64_t a1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // The inlined SOUND_StartCommand: complains when a command is still pending, else starts `command` with no data.
    void startCommand190(uint32_t command)
    {
        const uint32_t pending = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
        if (pending != 0xffffffffu)
        {
            printSound190(kData_Str_SndStartError_t185, 0u);
            printSound190(kData_Str_SndStartPrevious_t185, sxSound190(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            printSound190(kData_Str_SndStartMustEnd_t185, 0u);
            return;
        }
        ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, command);
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
    }

    // The inlined SOUND_AddData.
    void addData190(uint64_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            printSound190(kData_Str_SndAddError_t185, value);
            printSound190(kData_Str_SndAddFull_t185, value);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // C04409 stores its return address in the context's pc: put the caller's back.
    void unlock190()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }
}

// orig zettai 0x00208e18, mugen-1 0x00222648, mugen-2 0x0020a8c8, eigou-1 0x0022f348, eigou-2 0x002236b8; cluster C04228
// For voice id (low 16 bits, below 0x30): stores the pair (C04350) and queues command 2 with id and the two published
// values. -1 for another id.
int32_t Game_SoundSetVoicePair_C04228(uint32_t id, int16_t first, int16_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t voice = id & 0xffffu;
    if (voice >= 0x30u)
        return -1;
    (void)C04410();
    Common_StorePairScaled(static_cast<int32_t>(voice), first, second);
    startCommand190(2u);
    addData190(sx16Sound190(voice));
    addData190(sx16Sound190(::ga2::load<uint16_t>(kData_Word_SndPairOutA_t190)));
    addData190(sx16Sound190(::ga2::load<uint16_t>(kData_Word_SndPairOutB_t190)));
    (void)Game_SoundEndCommand_C04224();
    unlock190();
    return 0;
}

// orig zettai 0x00209158, mugen-1 0x00222988, mugen-2 0x0020ac08, eigou-1 0x0022f688, eigou-2 0x002239f8; cluster C04230
// Queues command 5 for a voice: ids below 0x40 are the voice itself; 0x40 + k is the voice C04318 gives for k, whose
// table entry is then cleared. The voice's state byte becomes 3. -1 for a negative id or an unused entry.
int32_t Game_SoundStopVoice_C04230(int64_t id)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (id < 0)
        return -1;
    (void)C04410();
    uint32_t voice = static_cast<uint32_t>(id);
    if (id < 0x40)
        ::ga2::store<uint8_t>(kData_Buf_SndVoiceState_t190 + voice, 3u);
    else
    {
        const uint32_t key = voice - 0x40u;
        const int64_t found = Common_C04318(sxSound190(key));
        if (found < 0)
        {
            unlock190();
            return -1;
        }
        voice = static_cast<uint32_t>(found);
        ::ga2::store<uint8_t>(kData_Buf_SndVoiceMap_t190 + key, 0xffu);
        ::ga2::store<uint8_t>(kData_Buf_SndVoiceState_t190 + voice, 3u);
    }
    startCommand190(5u);
    addData190(sx16Sound190(voice));
    (void)Game_SoundEndCommand_C04224();
    unlock190();
    return 0;
}

// orig zettai 0x00213a08, mugen-1 0x0022d238, mugen-2 0x002154b8, eigou-1 0x00239f38, eigou-2 0x0022e2a8; cluster C04325
// Queues command 0x2e with value when value (whole register) is below the limit word; else -1.
int32_t Game_SoundCommand2E_C04325(int64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const int32_t limit = static_cast<int32_t>(::ga2::load<uint32_t>(kData_Word_SndValueLimit_t190));
    if (!(value < static_cast<int64_t>(limit)))
        return -1;
    (void)C04410();
    startCommand190(0x2eu);
    addData190(sx16Sound190(static_cast<uint32_t>(value)));
    (void)Game_SoundEndCommand_C04224();
    unlock190();
    return 0;
}

// orig zettai 0x0020db00, mugen-1 0x00227330, mugen-2 0x0020f5b0, eigou-1 0x00234030, eigou-2 0x002283a0; cluster C04262
// Frame step of the sound reset. While the mode byte is 1: remembers it, sends command 0x37, flushes until the flush
// succeeds and, unless the skip byte is set, sends command 0x35 and flushes once. Otherwise forgets the mode. Returns -1
// while the mode byte is 1, -2 while the argument byte is 1, else the value word.
int32_t Game_SoundResetStep_C04262()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kRa);
    if (::ga2::load<uint8_t>(kData_Byte_SndResetMode_t190) == 1u)
    {
        (void)C04410();
        if (::ga2::load<uint32_t>(kData_Word_SndResetSaved_t190) == 0u)
            printSound190(kData_Str_SndResetStart_t190, 0u);
        ::ga2::store<uint32_t>(kData_Word_SndResetSaved_t190, ::ga2::load<uint8_t>(kData_Byte_SndResetMode_t190));
        (void)C04410();
        startCommand190(0x37u);
        (void)Game_SoundEndCommand_C04224();
        unlock190();
        while (Game_SoundFlushIOPCommand_C04241(0u) < 0)
            ::ga2::abi::spin();
        if (::ga2::load<uint8_t>(kData_Byte_SndResetSkip_t190) == 0u)
        {
            printSound190(kData_Str_SndResetAgain_t190, 0u);
            (void)C04410();
            startCommand190(0x35u);
            (void)Game_SoundEndCommand_C04224();
            unlock190();
            (void)Game_SoundFlushIOPCommand_C04241(0u);
        }
        unlock190();
    }
    else
        ::ga2::store<uint32_t>(kData_Word_SndResetSaved_t190, 0u);

    if (::ga2::load<uint32_t>(kData_Word_SndResetResult_t190) == 1u &&
        ::ga2::load<uint8_t>(kData_Byte_SndResetArg_t190) == 0u)
    {
        printSound190(kData_Str_SndResetWarnA_t190, 0u);
        printSound190(kData_Str_SndResetWarnB_t190, 0u);
    }
    const uint32_t argument = ::ga2::load<uint8_t>(kData_Byte_SndResetArg_t190);
    const uint32_t mode = ::ga2::load<uint8_t>(kData_Byte_SndResetMode_t190);
    ::ga2::store<uint32_t>(kData_Word_SndResetResult_t190, argument);
    if (mode == 1u)
        return -1;
    if (argument == 1u)
        return -2;
    return static_cast<int32_t>(::ga2::load<uint32_t>(kData_Word_SndResetValue_t190));
}
GA2_END_DISC_NS
