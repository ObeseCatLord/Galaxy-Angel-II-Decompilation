// t192: sound commands to the IOP: the stream buffer resize and the functions that each queue one command
// (SOUND_StartCommand, SOUND_AddData, SOUND_AddLongData, SOUND_EndCommand, all inlined or called as in the original).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx192(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void print192(uint32_t format, uint64_t arg1 = 0u, uint64_t arg2 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, arg2, 0u, 0u, 0u, 0u, 0u);
    }

    void release192()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }

    // SOUND_StartCommand: claims the pending command, or complains that the last one was not ended.
    void startCommand192(uint32_t number)
    {
        if (load<int32_t>(kData_Word_SndCmd_t185) == -1)
        {
            store<uint32_t>(kData_Word_SndCmd_t185, number);
            store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
            return;
        }
        print192(kData_Str_SndStartError_t185);
        print192(kData_Str_SndStartPrevious_t185, sx192(load<uint32_t>(kData_Word_SndCmd_t185)));
        print192(kData_Str_SndStartMustEnd_t185);
    }

    // SOUND_AddData: one halfword.
    void addData192(uint32_t value)
    {
        if (load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            print192(kData_Str_SndAddError_t185);
            print192(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t185);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value));
        store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // SOUND_AddLongData: two halfwords, the high one first.
    void addLong192(uint32_t value)
    {
        if (load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            print192(kData_Str_SndAddLongError_t192);
            print192(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t185);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1), static_cast<uint16_t>(value >> 16));
        store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1), static_cast<uint16_t>(value));
    }

    // The twin commands 0x65 and 0x66: two indices below 0x30 (whole registers, unsigned), the second not before the
    // first.
    int32_t rangeCommand192(uint32_t number, uint64_t first, uint64_t second)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        if (first >= 0x30u)
            return -1;
        if (second >= 0x30u)
            return -2;
        if (second < first)
            return -3;
        (void)C04410();
        startCommand192(number);
        addData192(static_cast<uint32_t>(first));
        addData192(static_cast<uint32_t>(second));
        (void)Game_SoundEndCommand_C04224();
        release192();
        return 0;
    }
}

// orig zettai 0x00209eb0, mugen-1 0x002236e0, mugen-2 0x0020b960, eigou-1 0x002303e0, eigou-2 0x00224750; cluster C04237
// SOUND_ResizeStreamBuffer: sets the buffer size of `stream` (below the stream count, else -1), not above the size it
// was created with (else -1); the recorded minimum follows a smaller size down. Sends command 0x47 and returns 0.
int32_t Game_SoundResizeStreamBuffer_C04237(int64_t stream, uint64_t size)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    if (!(stream < static_cast<int64_t>(load<int32_t>(kData_Word_SndMaxStreams_t192))))
    {
        print192(kData_Str_SndResizeError_t192);
        print192(kData_Str_SndStreamRange_t192, static_cast<uint64_t>(stream));
        print192(kData_Str_SndStreamLimit_t192);
        return -1;
    }
    const uint32_t offset = static_cast<uint32_t>(stream) << 2;
    const uint32_t original = load<uint32_t>(kData_Tbl_SndOrigSize_t192 + offset);
    if (sx192(original) < size)
    {
        print192(kData_Str_SndResizeError_t192);
        print192(kData_Str_SndSizeLarger_t192, size, sx192(original));
        return -1;
    }
    (void)C04410();
    store<uint32_t>(kData_Tbl_SndSize_t192 + offset, static_cast<uint32_t>(size));
    if (size < sx192(load<uint32_t>(kData_Tbl_SndMinSize_t192 + offset)))
        store<uint32_t>(kData_Tbl_SndMinSize_t192 + offset, static_cast<uint32_t>(size));
    startCommand192(0x47u);
    addData192(static_cast<uint32_t>(stream));
    addLong192(static_cast<uint32_t>(size));
    (void)Game_SoundEndCommand_C04224();
    release192();
    return 0;
}

// orig zettai 0x0020b930, mugen-1 0x00225160, mugen-2 0x0020d3e0, eigou-1 0x00231e60, eigou-2 0x002261d0; cluster C04245
// Sends command 0x1c with two words, then sets the value of the table entry keyed by `value1` to `value0` (C04411),
// whose result is returned.
int32_t Game_SoundCommand1C_C04245(uint32_t value0, int64_t value1)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        (void)C04410();
        startCommand192(0x1cu);
        addLong192(value0);
        addLong192(static_cast<uint32_t>(value1));
        (void)Game_SoundEndCommand_C04224();
        release192();
    }
    return Game_SetEntryValueByKey_C04411(static_cast<int32_t>(value0), value1);
}

// orig zettai 0x0020c2e8, mugen-1 0x00225b18, mugen-2 0x0020dd98, eigou-1 0x00232818, eigou-2 0x00226b88; cluster C04250
// Sends command 0x29 with three words; returns what the unlock (C04409) returns.
int32_t Game_SoundCommand29_C04250(uint32_t value0, uint32_t value1, uint32_t value2)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
        (void)C04410();
        startCommand192(0x29u);
        addLong192(value0);
        addLong192(value1);
        addLong192(value2);
        (void)Game_SoundEndCommand_C04224();
    }
    return C04409();
}

// orig zettai 0x00210370, mugen-1 0x00229ba0, mugen-2 0x00211e20, eigou-1 0x002368a0, eigou-2 0x0022ac10; cluster C04282
// Sends command 0x65 for a range of indices: -1 / -2 when the first / second is 0x30 or more, -3 when reversed, else 0.
int32_t Game_SoundCommand65_C04282(uint64_t first, uint64_t second)
{
    return rangeCommand192(0x65u, first, second);
}

// orig zettai 0x002104f0, mugen-1 0x00229d20, mugen-2 0x00211fa0, eigou-1 0x00236a20, eigou-2 0x0022ad90; cluster C04283
// Command 0x66, otherwise the same as C04282.
int32_t Game_SoundCommand66_C04283(uint64_t first, uint64_t second)
{
    return rangeCommand192(0x66u, first, second);
}

// orig zettai 0x00212db0, mugen-1 0x0022c5e0, mugen-2 0x00214860, eigou-1 0x002392e0, eigou-2 0x0022d650; cluster C04307
// Clears slot `index` in two tables and sends command 0x14 for it; returns what the unlock (C04409) returns.
int32_t Game_SoundCommand14_C04307(uint32_t index)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)C04410();
        const int32_t pending = load<int32_t>(kData_Word_SndCmd_t185);
        store<uint32_t>(kData_Tbl_SndSlotFirst_t192 + (index << 2), 0u);
        store<uint32_t>(kData_Tbl_SndSlotSecond_t192 + (index << 2), 0u);
        if (pending == -1)
        {
            store<uint32_t>(kData_Word_SndCmd_t185, 0x14u);
            store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
        else
        {
            print192(kData_Str_SndStartError_t185);
            print192(kData_Str_SndStartPrevious_t185, sx192(load<uint32_t>(kData_Word_SndCmd_t185)));
            print192(kData_Str_SndStartMustEnd_t185);
        }
        addData192(index);
        (void)Game_SoundEndCommand_C04224();
    }
    return C04409();
}
GA2_END_DISC_NS
