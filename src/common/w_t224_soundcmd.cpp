// t224: nine sound commands of the EE side command buffer (t185). Each takes the sound lock (C04410), starts a command
// (the inlined SOUND_StartCommand), appends halfwords (SOUND_AddData / SOUND_AddLongData, with their diagnostics when the
// buffer is full), ends it (C04224) and releases the lock (C04409). Names come from the printed strings where there is
// one, else from the command number.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t224.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sxw224(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint64_t sxh224(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(value))); }
    // The %hi value the listings load into a2 around the SOUND_AddLongData test (the upper half of the command words).
    constexpr uint32_t kUpper224 = (kData_Word_SndCmdCount_t185 + 0x8000u) & 0xffff0000u;

    void say224(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, a3, 0u, 0u, 0u, 0u);
    }

    // SOUND_StartCommand. a1..a3 are what the caller leaves in those registers at the first diagnostic. True when started.
    bool start224(uint32_t command, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u)
    {
        if (load<int32_t>(kData_Word_SndCmd_t185) != -1)
        {
            say224(kData_Str_SndStartError_t185, a1, a2, a3);
            say224(kData_Str_SndStartPrevious_t185, sxw224(load<uint32_t>(kData_Word_SndCmd_t185)));
            say224(kData_Str_SndStartMustEnd_t185);
            return false;
        }
        store<uint32_t>(kData_Word_SndCmd_t185, command);
        store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        return true;
    }

    // SOUND_AddData: the low half of `value`; a1 / a2 as they stand at the buffer-full diagnostic. True when appended.
    bool add224(uint64_t value, uint64_t a1, uint64_t a2 = 0u)
    {
        if (load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            say224(kData_Str_SndAddError_t185, a1, a2);
            say224(kData_Str_SndAddFull_t185);
            return false;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t185);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value));
        store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
        return true;
    }

    // SOUND_AddLongData: high half, then low half.
    void addLong224(uint32_t value, uint64_t a1)
    {
        if (load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            say224(kData_Str_SndAddLongError_t224, a1, kUpper224);
            say224(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t185);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value >> 16u));
        store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1u), static_cast<uint16_t>(value));
    }

    // jal / j C04409: C04409 leaves ctx->pc at its return address; keep the caller's own.
    int32_t unlock224()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        const int32_t result = C04409();
        ::ga2::g_env.ctx->pc = pc;
        return result;
    }

    void finish224()
    {
        (void)Game_SoundEndCommand_C04224();
        (void)unlock224();
    }

    // The two frame shapes: s1 +8, s0 +0, ra +0x10, and s1 +8, s2 +0x10, s0 +0, ra +0x18.
    void savePair224(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
    }
    void saveThree224(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x18u, w114::kRa);
    }
    void saveFour224(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
    }

    // The three-value body of commands 0x15 and 0x45, without the end and release.
    void threeValues224(uint32_t command, uint32_t first, uint32_t second, uint32_t third)
    {
        (void)C04410();
        (void)start224(command);
        (void)add224(sxh224(first), sxh224(first));
        const bool stored = add224(sxh224(second), sxh224(second));
        (void)add224(sxh224(third), stored ? sxh224(second) : 0u, sxh224(third));
    }
}

// orig zettai 0x00212170, mugen-1 0x0022b9a0, mugen-2 0x00213c20, eigou-1 0x002386a0, eigou-2 0x0022ca10; cluster C04297
// Command 0x6d with 0, 6 and first | (second << 1), when both arguments (whole registers) are 0 or 1; else -1.
int32_t Game_SoundCommand6DValue6_C04297(uint64_t first, uint64_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    savePair224(frame);
    if (!(first < 2u) || !(second < 2u))
        return -1;
    (void)C04410();
    const uint32_t value = static_cast<uint32_t>(first) | (static_cast<uint32_t>(second) << 1u);
    (void)start224(0x6du);
    (void)add224(0u, 0u);
    (void)add224(6u, 0u);
    (void)add224(value, sxh224(value));
    finish224();
    return 0;
}

// orig zettai 0x00212338, mugen-1 0x0022bb68, mugen-2 0x00213de8, eigou-1 0x00238868, eigou-2 0x0022cbd8; cluster C04298
// Command 0x6d with 0, 7 and value, when value (whole register) is 0 or 1; else -1.
int32_t Game_SoundCommand6DValue7_C04298(uint64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    savePair224(frame);
    if (!(value < 2u))
        return -1;
    (void)C04410();
    (void)start224(0x6du);
    (void)add224(0u, 0u);
    (void)add224(7u, 0u);
    (void)add224(value, sxh224(static_cast<uint32_t>(value)));
    finish224();
    return 0;
}

// orig zettai 0x0020e4a8, mugen-1 0x00227cd8, mugen-2 0x0020ff58, eigou-1 0x002349d8, eigou-2 0x00228d48; cluster C04267
// Command 0x45 with the low halves of the three arguments. Returns 0.
int32_t Game_SoundCommand45_C04267(uint32_t first, uint32_t second, uint32_t third)
{
    ::ga2::GuestFrame frame(0x30u);
    saveFour224(frame);
    threeValues224(0x45u, first, second, third);
    finish224();
    return 0;
}

// orig zettai 0x0020b450, mugen-1 0x00224c80, mugen-2 0x0020cf00, eigou-1 0x00231980, eigou-2 0x00225cf0; cluster C04243
// Command 0x15 with the low halves of the three arguments. Ends in a tail call of the release: returns its -1.
int32_t Game_SoundCommand15_C04243(uint32_t first, uint32_t second, uint32_t third)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        saveFour224(frame);
        threeValues224(0x15u, first, second, third);
        (void)Game_SoundEndCommand_C04224();
    }
    return unlock224();
}

// orig zettai 0x0020ea58, mugen-1 0x00228288, mugen-2 0x00210508, eigou-1 0x00234f88, eigou-2 0x002292f8; cluster C04270
// SOUND_SetStreamStartPosition: command 0x4a with the channel and the 32-bit position. -1 (with diagnostics) when the
// channel (whole register, signed) is not below the channel count.
int32_t Game_SoundSetStreamStartPosition_C04270(int64_t channel, uint32_t position)
{
    ::ga2::GuestFrame frame(0x20u);
    saveThree224(frame);
    const int32_t limit = load<int32_t>(kData_Word_SndLimit_t224);
    if (!(channel < static_cast<int64_t>(limit)))
    {
        say224(kData_Str_SndStreamStartError_t224, sxw224(position)); // a1 is still the caller's position
        say224(kData_Str_SndStreamRange_t224, static_cast<uint64_t>(channel));
        say224(kData_Str_SndStreamLimit_t224);
        return -1;
    }
    (void)C04410();
    (void)start224(0x4au);
    const uint64_t half = sxh224(static_cast<uint32_t>(channel));
    const bool stored = add224(half, half);
    addLong224(position, stored ? half : 0u);
    finish224();
    return 0;
}

// orig zettai 0x0020dd00, mugen-1 0x00227530, mugen-2 0x0020f7b0, eigou-1 0x00234230, eigou-2 0x002285a0; cluster C04263
// Command 0x42 with the channel and a 32-bit value. -1 for a negative channel or one not below the channel count.
int32_t Game_SoundCommand42_C04263(int64_t channel, uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    saveThree224(frame);
    if (channel < 0 || !(channel < static_cast<int64_t>(load<int32_t>(kData_Word_SndLimit_t224))))
        return -1;
    (void)C04410();
    (void)start224(0x42u);
    const uint64_t half = sxh224(static_cast<uint32_t>(channel));
    const bool stored = add224(half, half);
    addLong224(value, stored ? half : 0u);
    finish224();
    return 0;
}

// orig zettai 0x0020e320, mugen-1 0x00227b50, mugen-2 0x0020fdd0, eigou-1 0x00234850, eigou-2 0x00228bc0; cluster C04266
// Command 0x44 with the channel and value (0 or 1). -1 for a channel outside the channel count, -2 for another value.
int32_t Game_SoundCommand44_C04266(int64_t channel, uint64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    saveThree224(frame);
    if (channel < 0 || !(channel < static_cast<int64_t>(load<int32_t>(kData_Word_SndLimit_t224))))
        return -1;
    if (!(value < 2u))
        return -2;
    (void)C04410();
    (void)start224(0x44u);
    const uint64_t half = sxh224(static_cast<uint32_t>(channel));
    (void)add224(half, half);
    const uint64_t second = sxh224(static_cast<uint32_t>(value));
    (void)add224(second, second);
    finish224();
    return 0;
}

// orig zettai 0x00210a70, mugen-1 0x0022a2a0, mugen-2 0x00212520, eigou-1 0x00236fa0, eigou-2 0x0022b310; cluster C04286
// SOUND_SetFastLoadNext: command 0x51 with 5 and the channel. -1 (with diagnostics) when the channel (whole register,
// signed; a negative one passes) is not below the channel count, -2 when the sound state word +0x14 is not 1.
int32_t Game_SoundSetFastLoadNext_C04286(int64_t channel)
{
    ::ga2::GuestFrame frame(0x20u);
    savePair224(frame);
    const int32_t limit = load<int32_t>(kData_Word_SndLimit_t224);
    if (!(channel < static_cast<int64_t>(limit)))
    {
        say224(kData_Str_SndFastLoadError_t224);
        say224(kData_Str_SndStreamRange_t224, static_cast<uint64_t>(channel));
        say224(kData_Str_SndStreamLimit_t224);
        return -1;
    }
    if (load<uint32_t>(kData_Obj_SndState_t224 + 0x14u) != 1u)
        return -2;
    (void)C04410();
    (void)start224(0x51u);
    (void)add224(5u, 0u);
    const uint64_t half = sxh224(static_cast<uint32_t>(channel));
    (void)add224(half, half);
    finish224();
    return 0;
}

// orig zettai 0x0020d788, mugen-1 0x00226fb8, mugen-2 0x0020f238, eigou-1 0x00233cb8, eigou-2 0x00228028; cluster C04260
// Command 0x33 with a sequence number (a byte counter, advanced by one) and the 32-bit value. Returns the number used.
int32_t Game_SoundCommand33_C04260(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    (void)C04410();
    const uint32_t sequence = load<uint8_t>(kData_Byte_SndSequence_t224);
    const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t185);
    store<uint8_t>(kData_Byte_SndSequence_t224, static_cast<uint8_t>(sequence + 1u));
    // the first start diagnostic still holds the counter, the pending command and -1
    (void)start224(0x33u, sequence, sxw224(pending), ~0ull);
    const bool stored = add224(sequence, sequence);
    addLong224(value, stored ? static_cast<uint64_t>(sequence) : 0u);
    finish224();
    return static_cast<int32_t>(sequence);
}
GA2_END_DISC_NS
