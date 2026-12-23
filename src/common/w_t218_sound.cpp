// t218: sound command senders (SOUND_SetStreamBuffer, SOUND_ChainStreams, SOUND_WaitforFileToLoad and the reset and
// value commands). Names come from the diagnostics the functions print; the rest are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t218.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    constexpr unsigned kS6_218 = 22u, kS7_218 = 23u, kFp_218 = 30u;

    uint64_t sx218(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint64_t sx16_218(uint64_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(static_cast<uint16_t>(value))));
    }

    void print218(uint32_t format, uint64_t a1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // The inlined SOUND_StartCommand: complains when a command is still pending, else starts `command` with no data.
    void startCommand218(uint32_t command)
    {
        if (::ga2::load<uint32_t>(kData_Word_SndCmd_t185) != 0xffffffffu)
        {
            print218(kData_Str_SndStartError_t185, 0u);
            print218(kData_Str_SndStartPrevious_t185, sx218(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            print218(kData_Str_SndStartMustEnd_t185, 0u);
            return;
        }
        ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, command);
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
    }

    // The inlined SOUND_AddData: one halfword.
    void addData218(uint64_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            print218(kData_Str_SndAddError_t185, value);
            print218(kData_Str_SndAddFull_t185, value);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // The inlined SOUND_AddLongData: a word as two halfwords, high half first.
    void addLong218(uint32_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            print218(kData_Str_SndAddLongError_t218, 0u);
            print218(kData_Str_SndAddFull_t185, 0u);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value >> 16));
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1), static_cast<uint16_t>(value));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
    }

    // C04409 stores its return address in the context's pc: put the caller's back.
    void unlock218()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }

    void endCommand218()
    {
        (void)Game_SoundEndCommand_C04224();
        unlock218();
    }
}

// orig zettai 0x00216290, mugen-1 0x0022fac0, mugen-2 0x00217d40, eigou-1 0x0023c7c0, eigou-2 0x00230b30; cluster C04383
// Queues sound command 0x5c with the low halves of both arguments. Ends with a jump to C04409 and returns its -1.
int32_t Game_SoundCommand5C_C04383(uint32_t first, uint32_t second)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        (void)C04410();
        startCommand218(0x5cu);
        addData218(sx16_218(first));
        addData218(sx16_218(second));
        (void)Game_SoundEndCommand_C04224();
    }
    return C04409();
}

// orig zettai 0x002098e8, mugen-1 0x00223118, mugen-2 0x0020b398, eigou-1 0x0022fe18, eigou-2 0x00224188; cluster C04235
// SOUND_SetStreamBuffer: records the buffer of stream `stream` (below 0x30) and queues command 0x73 with the stream and
// four words. `loop` is kept in the stream's flag byte when it is 1, and is then sent as 0. -1 for a stream too high.
int32_t Game_SoundSetStreamBuffer_C04235(int64_t stream, uint32_t start, uint32_t size, uint64_t loop, uint32_t extra)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    if (!(stream < 0x30))
    {
        print218(kData_Str_SndSetBufferError_t218, 0u);
        print218(kData_Str_SndStreamRange_t218, static_cast<uint64_t>(stream));
        print218(kData_Str_SndStreamLimits_t218, 0u);
        return -1;
    }
    (void)C04410();
    const uint32_t index = static_cast<uint32_t>(stream);
    ::ga2::store<uint32_t>(kData_Buf_SndStreamExtra_t218 + (index << 2), extra);
    ::ga2::store<uint32_t>(kData_Buf_SndStreamSizeA_t218 + (index << 2), size);
    ::ga2::store<uint32_t>(kData_Buf_SndStreamSizeB_t218 + (index << 2), size);
    if (loop == 1u)
    {
        ::ga2::store<uint8_t>(kData_Buf_SndStreamLoop_t218 + index, 1u);
        loop = 0u;
    }
    else
        ::ga2::store<uint8_t>(kData_Buf_SndStreamLoop_t218 + index, 0u);
    startCommand218(0x73u);
    addData218(sx16_218(static_cast<uint64_t>(stream)));
    addLong218(start);
    addLong218(size);
    addLong218(static_cast<uint32_t>(loop));
    addLong218(extra);
    endCommand218();
    return 0;
}

// orig zettai 0x0020b600, mugen-1 0x00224e30, mugen-2 0x0020d0b0, eigou-1 0x00231b30, eigou-2 0x00225ea0; cluster C04244
// SOUND_ChainStreams: queues command 0x1b with the stream channel, the count (1..8) and `count` triples of words from
// `values` (+0, +8, +4 in that order). -1 for a channel not below the limit, -2 for a count out of range.
int32_t Game_SoundChainStreams_C04244(int64_t channel, int64_t count, gptr<const uint32_t> values)
{
    const int32_t limit = ::ga2::load<int32_t>(kData_Word_SndValueLimit_t190);
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, kS6_218);
    w114::save(frame, 0x38u, kS7_218);
    w114::save(frame, 0x40u, w114::kRa);
    if (!(channel < static_cast<int64_t>(limit)))
    {
        print218(kData_Str_SndChainError_t218, 0u);
        print218(kData_Str_SndChannelRange_t218, static_cast<uint64_t>(channel));
        print218(kData_Str_SndStreamMore_t218, 0u);
        return -1;
    }
    // addiu s3,-1 then an unsigned compare: only the low word counts here.
    if (!(static_cast<uint32_t>(static_cast<uint64_t>(count)) - 1u < 8u))
    {
        print218(kData_Str_SndChainError_t218, 0u);
        print218(kData_Str_SndCountRange_t218, static_cast<uint64_t>(count));
        print218(kData_Str_SndCountLimits_t218, 0u);
        return -2;
    }
    (void)C04410();
    startCommand218(0x1bu);
    addData218(sx16_218(static_cast<uint64_t>(channel)));
    addData218(sx16_218(static_cast<uint64_t>(count)));
    // blez tests the whole register; the decrements that follow are 32-bit.
    if (count > 0)
    {
        uint32_t address = values.addr;
        int32_t left = static_cast<int32_t>(count);
        do
        {
            addLong218(::ga2::load<uint32_t>(address));
            addLong218(::ga2::load<uint32_t>(address + 8u));
            addLong218(::ga2::load<uint32_t>(address + 4u));
            address += 0xcu;
            --left;
        } while (left != 0);
    }
    endCommand218();
    return 0;
}

// orig zettai 0x002119d0, mugen-1 0x0022b200, mugen-2 0x00213480, eigou-1 0x00237f00, eigou-2 0x0022c270; cluster C04294
// Queues command 0x6d with a channel (below 8), a parameter number and its value, after checking the value's range for
// that parameter. Parameter 2 replaces the channel by a global word. -1 value out of range, -2 unknown parameter,
// -3 channel too high.
int32_t Game_SoundCommand6D_C04294(int64_t channel, int64_t parameter, uint64_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    if (!(channel < 8))
        return -3;
    uint64_t first = static_cast<uint64_t>(channel);
    int32_t accepted = 1;
    if (parameter == 0)
        accepted = value < 0x201u;
    else if (parameter == 1 || parameter == 4)
        accepted = value < 0x101u;
    else if (parameter == 2)
        first = sx218(::ga2::load<uint32_t>(kData_Word_SndParamChannel_t218));
    else if (parameter == 3 || parameter == 0x11)
        accepted = value < 2u;
    else if (parameter == 5)
        accepted = value < 3u;
    else if (parameter == 9 || parameter == 8)
        accepted = value < 0x100u;
    else if (parameter == 0xa || parameter == 0xf)
        accepted = !(0x7fffu < value);
    else if (parameter == 0xb || parameter == 0xe)
        accepted = value < 0x801u;
    else if (parameter == 0xc || parameter == 0xd)
    {
        if (value == 0u)
            value = 1u;
        accepted = value < 0x21u;
    }
    else if (parameter == 0x10)
        accepted = value < 0x11u;
    else if (parameter == 0x13)
    {
        if (0x7fffu < value)
            value = 0x7fffu;
    }
    else
        return -2;
    if (!accepted)
        return -1;
    (void)C04410();
    startCommand218(0x6du);
    addData218(sx16_218(first));
    addData218(sx16_218(static_cast<uint64_t>(parameter)));
    addData218(sx16_218(value));
    endCommand218();
    return 0;
}

// orig zettai 0x0020ec10, mugen-1 0x00228440, mugen-2 0x002106c0, eigou-1 0x00235140, eigou-2 0x002294b0; cluster C04271
// SOUND_WaitforFileToLoad: waits for stream channel (low byte of `channel`) to finish loading, reacting to the load
// events the sound processor posts. A non-zero high byte accepts only events of that channel. A zero `keep` sends
// command 0x49 first. -1 channel too high; event number + 1 when the four tables say the load stopped; else 0.
int32_t Game_SoundWaitForFileToLoad_C04271(uint32_t channel, uint64_t keep)
{
    const int32_t limit = ::ga2::load<int32_t>(kData_Word_SndValueLimit_t190);
    const uint32_t stream = channel & 0xffu;
    ::ga2::GuestFrame frame(0x160u);
    w114::save(frame, 0x120u, w114::kS2);
    w114::save(frame, 0x138u, w114::kS5);
    w114::save(frame, 0x110u, w114::kS0);
    w114::save(frame, 0x118u, w114::kS1);
    w114::save(frame, 0x128u, w114::kS3);
    w114::save(frame, 0x130u, w114::kS4);
    w114::save(frame, 0x140u, kS6_218);
    w114::save(frame, 0x148u, kS7_218);
    w114::save(frame, 0x150u, kFp_218);
    w114::save(frame, 0x158u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x100u, (channel & 0xff00u) >> 8);
    if (!(static_cast<int32_t>(stream) < limit))
    {
        print218(kData_Str_SndWaitError_t218, 0u);
        print218(kData_Str_SndWaitRange_t218, stream);
        return -1;
    }
    (void)C04410();
    uint32_t sending = Axl_GetGlobalWord_2cdc18();
    while (sending == 1u)
    {
        sending = Axl_GetGlobalWord_2cdc18();
        if (sending == 1u)
            ::ga2::abi::spin();
    }
    if (keep == 0u)
    {
        (void)C04410();
        startCommand218(0x49u);
        addLong218(kData_Buf_SndLoadEvent_t218);
        endCommand218();
    }
    (void)Game_SoundCommand9_C04231(-1, 0u);
    (void)Game_SoundFlushIOPCommand_C04241(0u);

    const uint32_t event = kData_Buf_SndLoadEvent_t218 | 0x20000000u; // the uncached view
    ::ga2::store<uint32_t>(kData_Word_SndLoadSeen_t218, ::ga2::load<uint32_t>(event));
    const uint32_t info = frame.addr();
    const uint32_t tables = frame.addr() + 0x50u;
    (void)Game_SoundGetStreamInfo_C04258(static_cast<int64_t>(stream), gptr<void>(info));
    while (::ga2::load<uint8_t>(info + 0x11u) != 0u)
    {
        if (::ga2::load<uint32_t>(event) != ::ga2::load<uint32_t>(kData_Word_SndLoadSeen_t218))
        {
            ::ga2::store<uint32_t>(kData_Word_SndLoadSeen_t218, ::ga2::load<uint32_t>(event));
            const uint32_t number = Axl_GetGlobalWord_2cdc5c();
            if (number != 0xffffffffu &&
                (::ga2::load<uint32_t>(frame.addr() + 0x100u) == 0u || number == stream))
            {
                (void)Game_CopyFourTables_C04259(gptr<void>(tables));
                if (::ga2::load<uint8_t>(tables + 4u) != 0x7cu)
                {
                    if (keep == 0u)
                    {
                        (void)Game_SoundCommand49_C04362();
                        (void)Game_SoundFlushIOPCommand_C04241(0u);
                    }
                    unlock218();
                    return static_cast<int32_t>(number + 1u);
                }
                (void)Game_SoundCommand9_C04231(static_cast<int64_t>(static_cast<int32_t>(number)), 0u);
            }
            (void)Game_SoundFlushIOPCommand_C04241(0u);
            (void)Game_SoundResetStep_C04262();
        }
        (void)Game_SoundGetStreamInfo_C04258(static_cast<int64_t>(stream), gptr<void>(info));
        if (::ga2::load<uint8_t>(info + 0x11u) != 0u)
            ::ga2::abi::spin();
    }
    if (keep == 0u)
    {
        (void)Game_SoundCommand49_C04362();
        (void)Game_SoundFlushIOPCommand_C04241(0u);
    }
    unlock218();
    return 0;
}

// orig zettai 0x00211360, mugen-1 0x0022ab90, mugen-2 0x00212e10, eigou-1 0x00237890, eigou-2 0x0022bc00; cluster C04291
// Resets the sound server: C04233 for every stream below the limit, commands 0x24, 0x26, 0x4f, then command 4 for the
// voices 0..0x2f, C04234(0), and frees the block the sound library holds. Unlocks once more by a final jump to C04409.
int32_t Game_SoundResetAll_C04291()
{
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kS5);
        w114::save(frame, 0x30u, kS6_218);
        w114::save(frame, 0x38u, kS7_218);
        w114::save(frame, 0x40u, kFp_218);
        w114::save(frame, 0x48u, w114::kRa);
        (void)C04410();
        if (::ga2::load<int32_t>(kData_Word_SndValueLimit_t190) > 0)
        {
            int32_t stream = 0;
            do
            {
                (void)C04233(static_cast<uint64_t>(static_cast<int64_t>(stream)));
                ++stream;
            } while (stream < ::ga2::load<int32_t>(kData_Word_SndValueLimit_t190));
        }
        (void)C04410();
        // the word is cleared in the delay slot of the pending-command test
        const uint32_t pending = ::ga2::load<uint32_t>(kData_Word_SndCmd_t185);
        ::ga2::store<uint32_t>(kData_Word_SndResetClear_t218, 0u);
        if (pending != 0xffffffffu)
        {
            print218(kData_Str_SndStartError_t185, 0u);
            print218(kData_Str_SndStartPrevious_t185, sx218(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            print218(kData_Str_SndStartMustEnd_t185, 0u);
        }
        else
        {
            ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, 0x24u);
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
        endCommand218();
        (void)C04410();
        startCommand218(0x26u);
        endCommand218();
        (void)C04410();
        startCommand218(0x4fu);
        endCommand218();
        int32_t voice = 0;
        do
        {
            (void)Common_SoundValueCommand_C04284(static_cast<uint64_t>(static_cast<int64_t>(voice)), 0u);
            if (static_cast<uint32_t>(voice) < 0x30u)
            {
                (void)C04410();
                startCommand218(4u);
                addData218(sx16_218(static_cast<uint64_t>(voice)));
                endCommand218();
            }
            ++voice;
        } while (voice < 0x30);
        (void)C04234(0u);
        (void)C04410();
        const uint32_t block = ::ga2::load<uint32_t>(kData_Ptr_SndBlock_t218);
        if (block != 0u)
        {
            (void)Libc_FreeOrCallHook_C04406(sx218(block));
            ::ga2::store<uint32_t>(kData_Ptr_SndBlock_t218, 0u);
        }
        unlock218();
    }
    return C04409();
}

GA2_END_DISC_NS
