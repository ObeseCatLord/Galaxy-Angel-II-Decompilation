// t225: callers of the sound command buffer (commands 3, 0x30, 0x48, 0x5b and 0x70) and the sound memory allocator's start.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t225.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxSound225(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint64_t sx16Sound225(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(value))); }

    void printSound225(uint32_t format, uint64_t a1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // The inlined SOUND_AddData.
    void addData225(uint64_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            printSound225(kData_Str_SndAddError_t185, value);
            printSound225(kData_Str_SndAddFull_t185, value);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // The inlined SOUND_AddLongData: the high half, then the low one.
    void addLong225(uint32_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            printSound225(kData_Str_SndAddLongError_t225, value);
            printSound225(kData_Str_SndAddFull_t185, value);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value >> 16));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1), static_cast<uint16_t>(value));
    }

    // The inlined SOUND_StartCommand: complains when a command is still pending, else starts `command` with no data.
    void startCommand225(uint32_t command, uint32_t pending)
    {
        if (pending != 0xffffffffu)
        {
            printSound225(kData_Str_SndStartError_t185, 0u);
            printSound225(kData_Str_SndStartPrevious_t185, sxSound225(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            printSound225(kData_Str_SndStartMustEnd_t185, 0u);
            return;
        }
        ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, command);
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
    }

    void startCommand225(uint32_t command) { startCommand225(command, ::ga2::load<uint32_t>(kData_Word_SndCmd_t185)); }

    // C04409 stores its return address in the context's pc: put the caller's back.
    int32_t unlock225()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        const int32_t result = C04409();
        ::ga2::g_env.ctx->pc = pc;
        return result;
    }

    // The shared body after the range test: locks, starts `command`, adds the two halves, ends the command and unlocks.
    void command225(uint32_t command, uint32_t first, uint32_t second)
    {
        (void)C04410();
        startCommand225(command);
        addData225(sx16Sound225(first));
        addData225(sx16Sound225(second));
        (void)Game_SoundEndCommand_C04224();
        (void)unlock225();
    }
}

// orig zettai 0x00208ff0, mugen-1 0x00222820, mugen-2 0x0020aaa0, eigou-1 0x0022f520, eigou-2 0x00223890; cluster C04229
// Queues command 3 with the low 16 bits of the voice and of value for a voice below 0x30 (compared as a whole register,
// unsigned); else -1. Frame 0x20.
int32_t Game_SoundCommand3_C04229(uint64_t voice, uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    if (!(voice < 0x30u))
        return -1;
    command225(3u, static_cast<uint32_t>(voice), value);
    return 0;
}

// orig zettai 0x0020d250, mugen-1 0x00226a80, mugen-2 0x0020ed00, eigou-1 0x00233780, eigou-2 0x00227af0; cluster C04257
// Queues command 0x30 with the low 16 bits of id and value when id (the whole register, signed) is below the limit word;
// else -1. Frame 0x20.
int32_t Game_SoundCommand30_C04257(int64_t id, uint32_t value)
{
    const int32_t limit = static_cast<int32_t>(::ga2::load<uint32_t>(kData_Word_SndValueLimit_t190));
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    if (!(id < static_cast<int64_t>(limit)))
        return -1;
    command225(0x30u, static_cast<uint32_t>(id), value);
    return 0;
}
// orig zettai 0x00214f68, mugen-1 0x0022e798, mugen-2 0x00216a18, eigou-1 0x0023b498, eigou-2 0x0022f808; cluster C04356
// Queues command 0x48 with the low 16 bits of both values; the result is the unlock's. The routine after it in the range
// is not translated. Frame 0x20.
int32_t Game_SoundCommand48_C04356(uint32_t first, uint32_t second)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        (void)C04410();
        startCommand225(0x48u);
        addData225(sx16Sound225(first));
        addData225(sx16Sound225(second));
        (void)Game_SoundEndCommand_C04224();
    }
    // The original leaves its frame and jumps to the unlock.
    return unlock225();
}

// orig zettai 0x00216130, mugen-1 0x0022f960, mugen-2 0x00217be0, eigou-1 0x0023c660, eigou-2 0x002309d0; cluster C04382
// Queues command 0x5b with the low 16 bits of the voice and the whole 32 bit value; the result is the unlock's. Frame
// 0x20.
int32_t Game_SoundCommand5B_C04382(uint32_t voice, uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        (void)C04410();
        startCommand225(0x5bu);
        addData225(sx16Sound225(voice & 0xffffu));
        addLong225(value);
        (void)Game_SoundEndCommand_C04224();
    }
    return unlock225();
}

// orig zettai 0x002175a0, mugen-1 0x00230dd0, mugen-2 0x00219050, eigou-1 0x0023dad0, eigou-2 0x00231e40; cluster C04407
// Adds value to the running sum, sets the RPC state word to 1 and queues command 0x70 with the low 16 bits of value;
// the result is the unlock's. The routines after it in the range are not translated. Frame 0x20.
int32_t Game_SoundCommand70_C04407(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)C04410();
        const uint32_t sum = ::ga2::load<uint32_t>(kData_Word_SndLongTotal_t225) + value;
        const uint32_t pending = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
        ::ga2::store<uint32_t>(kData_Word_SndRpcState_t185, 1u);
        ::ga2::store<uint32_t>(kData_Word_SndLongTotal_t225, sum);
        startCommand225(0x70u, pending);
        addData225(sx16Sound225(value));
        (void)Game_SoundEndCommand_C04224();
    }
    return unlock225();
}

// orig zettai 0x00210c20, mugen-1 0x0022a450, mugen-2 0x002126d0, eigou-1 0x00237150, eigou-2 0x0022b4c0; cluster C04287
// name: the message "SOUND_MemAllocInit". Makes the blocks + 2 records (0x14 bytes each) of the sound memory allocator
// up to ramEnd (compared as a whole register, at most 2 MB): -1 when the records exist already or ramEnd is too large,
// else 0. Frame 0x30.
int32_t SOUND_MemAllocInit(uint32_t blocks, uint64_t ramEnd)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kRa);
    (void)C04410();
    if (::ga2::load<uint32_t>(kData_Ptr_SndBlocks_t225) != 0u)
    {
        printSound225(kData_Str_SndAllocError_t225, 0u);
        printSound225(kData_Str_SndAllocTwice_t225, 0u);
        (void)unlock225();
        return -1;
    }
    if (0x200000u < ramEnd)
    {
        printSound225(kData_Str_SndAllocError_t225, 0u);
        printSound225(kData_Str_SndAllocTooLarge_t225, ramEnd);
        printSound225(kData_Str_SndAllocLargest_t225, 0u);
        (void)unlock225();
        return -1;
    }
    const int32_t count = static_cast<int32_t>(blocks + 2u);
    const uint32_t bytes = static_cast<uint32_t>(count) * 20u + 0x3fu;
    const uint32_t records =
        static_cast<uint32_t>(Common_CountedAllocate_C04405(0x40u, sxSound225(bytes)));
    ::ga2::store<uint32_t>(kData_Ptr_SndBlocks_t225, records);
    uint32_t record = records;
    for (int32_t i = 0; i < count; ++i, record += 0x14u)
    {
        ::ga2::store<uint32_t>(record, 0u);
        ::ga2::store<uint32_t>(record + 4u, 0u);
        ::ga2::store<uint32_t>(record + 0xcu, 0u);
        ::ga2::store<uint8_t>(record + 0x10u, 0u);
        ::ga2::store<uint32_t>(record + 8u, static_cast<uint32_t>(i) + 1u);
    }
    const uint32_t first = ::ga2::load<uint32_t>(kData_Ptr_SndBlocks_t225);
    ::ga2::store<uint32_t>(first + 4u, 0x5010u);
    ::ga2::store<uint32_t>(first + 0x14u + 8u, 1u);
    ::ga2::store<uint32_t>(first + 0x14u, static_cast<uint32_t>(ramEnd));
    ::ga2::store<uint32_t>(kData_Word_SndBlockCount_t225, blocks);
    ::ga2::store<uint32_t>(kData_Word_SndBlockUsed_t225, 2u);
    ::ga2::store<uint16_t>(kData_Half_SndBlockFlag_t225, 0u);
    (void)unlock225();
    return 0;
}
GA2_END_DISC_NS
