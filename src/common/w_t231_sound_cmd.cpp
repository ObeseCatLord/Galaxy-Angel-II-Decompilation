// t231: more senders of the sound command family (see w_t185_sound_cmd.cpp and w_t193_sound_cmd.cpp): under the sound lock
// (C04410 / C04409) they start a numbered command (SOUND_StartCommand, inlined), append one halfword (SOUND_AddData,
// inlined) and finish it with C04224. All return C04409's result (tail jump). Names are descriptive: owner and symbols are
// unknown. SOUND_MemFindLargest is named by its own error message.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t231.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx231(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void print231(uint32_t format, uint64_t arg1 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // jal / j C04409: it leaves ctx->pc at its return address; keep the caller's own.
    int32_t release231()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        const int32_t result = C04409();
        ::ga2::g_env.ctx->pc = pc;
        return result;
    }

    // SOUND_StartCommand: the pending word must be -1, else three diagnostics and the data goes to the pending command.
    void start231(uint32_t command)
    {
        if (load<uint32_t>(kData_Word_SndCmd_t185) != 0xffffffffu)
        {
            print231(kData_Str_SndStartError_t185);
            print231(kData_Str_SndStartPrevious_t185, sx231(load<uint32_t>(kData_Word_SndCmd_t185)));
            print231(kData_Str_SndStartMustEnd_t185);
        }
        else
        {
            store<uint32_t>(kData_Word_SndCmd_t185, command);
            store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
    }

    // SOUND_AddData. The original stores the count before the data in the senders of the value 0 (C04341, C04344) and after
    // it in the others.
    void add231(uint32_t value, bool countFirst)
    {
        if (load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            print231(kData_Str_SndAddError_t185);
            print231(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t185);
        if (countFirst)
            store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
        store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value));
        if (!countFirst)
            store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // Frame 0x20: s0 +0, s1 +8, ra +0x10.
    int32_t sendValue231(uint32_t command, uint32_t value)
    {
        {
            ::ga2::GuestFrame frame(0x20u);
            w114::save(frame, 0x00u, w114::kS0);
            w114::save(frame, 0x08u, w114::kS1);
            w114::save(frame, 0x10u, w114::kRa);
            (void)C04410();
            start231(command);
            add231(value, false);
            (void)Game_SoundEndCommand_C04224();
        }
        return release231();
    }

    // Frame 0x10: s0 +0, ra +8.
    int32_t sendConstant231(uint32_t command, uint32_t value, bool countFirst)
    {
        {
            ::ga2::GuestFrame frame(0x10u);
            w114::save(frame, 0x00u, w114::kS0);
            w114::save(frame, 0x08u, w114::kRa);
            (void)C04410();
            start231(command);
            add231(value, countFirst);
            (void)Game_SoundEndCommand_C04224();
        }
        return release231();
    }
}

// orig zettai 0x212af8, mugen-1 0x22c328, mugen-2 0x2145a8, eigou-1 0x239028, eigou-2 0x22d398; cluster C04304
// Command 0x16 with the low half of value.
int32_t Game_SoundCommand16_C04304(uint32_t value) { return sendValue231(0x16u, value); }

// orig zettai 0x2150d8, mugen-1 0x22e908, mugen-2 0x216b88, eigou-1 0x23b608, eigou-2 0x22f978; cluster C04357
// Command 0x25 with the low half of value.
int32_t Game_SoundCommand25_C04357(uint32_t value) { return sendValue231(0x25u, value); }

// orig zettai 0x2154d8, mugen-1 0x22ed08, mugen-2 0x216f88, eigou-1 0x23ba08, eigou-2 0x22fd78; cluster C04363
// Command 0x23 with the low half of value.
int32_t Game_SoundCommand23_C04363(uint32_t value) { return sendValue231(0x23u, value); }

// orig zettai 0x215b38, mugen-1 0x22f368, mugen-2 0x2175e8, eigou-1 0x23c068, eigou-2 0x2303d8; cluster C04374
// Command 0x54 with the low half of value.
int32_t Game_SoundCommand54_C04374(uint32_t value) { return sendValue231(0x54u, value); }

// orig zettai 0x215c20, mugen-1 0x22f450, mugen-2 0x2176d0, eigou-1 0x23c150, eigou-2 0x2304c0; cluster C04375
// Command 0x53 with the low half of value.
int32_t Game_SoundCommand53_C04375(uint32_t value) { return sendValue231(0x53u, value); }

// orig zettai 0x215d08, mugen-1 0x22f538, mugen-2 0x2177b8, eigou-1 0x23c238, eigou-2 0x2305a8; cluster C04376
// Command 0x56 with the low half of value.
int32_t Game_SoundCommand56_C04376(uint32_t value) { return sendValue231(0x56u, value); }

// orig zettai 0x217708, mugen-1 0x230f38, mugen-2 0x2191b8, eigou-1 0x23dc38, eigou-2 0x231fa8; cluster C04408
// Command 0x2a with the halfword 6.
int32_t Game_SoundCommand2A_C04408() { return sendConstant231(0x2au, 6u, false); }

// orig zettai 0x214380, mugen-1 0x22dbb0, mugen-2 0x215e30, eigou-1 0x23a8b0, eigou-2 0x22ec20; cluster C04341
// Command 0x3e with the halfword 0.
int32_t Game_SoundCommand3E0_C04341() { return sendConstant231(0x3eu, 0u, true); }

// orig zettai 0x214460, mugen-1 0x22dc90, mugen-2 0x215f10, eigou-1 0x23a990, eigou-2 0x22ed00; cluster C04342
// Command 0x3e with the halfword 1.
int32_t Game_SoundCommand3E1_C04342() { return sendConstant231(0x3eu, 1u, false); }

// orig zettai 0x214570, mugen-1 0x22dda0, mugen-2 0x216020, eigou-1 0x23aaa0, eigou-2 0x22ee10; cluster C04344
// Command 0x41 with the halfword 0.
int32_t Game_SoundCommand410_C04344() { return sendConstant231(0x41u, 0u, true); }

// orig zettai 0x214650, mugen-1 0x22de80, mugen-2 0x216100, eigou-1 0x23ab80, eigou-2 0x22eef0; cluster C04345
// Command 0x41 with the halfword 1.
int32_t Game_SoundCommand411_C04345() { return sendConstant231(0x41u, 1u, false); }

// orig zettai 0x217228, mugen-1 0x230a58, mugen-2 0x218cd8, eigou-1 0x23d758, eigou-2 0x231ac8; cluster C04402
// SOUND_MemFindLargest: under the sound lock, walks the block records of the sound memory allocator (20 bytes: start +0,
// size +4, next index +8), as many steps as the number of the last record plus one, and returns the largest unsigned gap
// between the end of a block and the start of the next; 0 with two diagnostics before the allocator is set up. Frame 0x10:
// s0 +0, ra +8. (The three instructions after jr ra in the cluster's range have no caller or pointer and are not
// translated.)
int32_t SOUND_MemFindLargest()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    (void)C04410();
    const uint32_t blocks = load<uint32_t>(kData_Ptr_SndMemBlocks_t231);
    uint32_t largest = 0u;
    if (blocks == 0u)
    {
        print231(kData_Str_SndMemLargestError_t231);
        print231(kData_Str_SndMemNoInit_t231);
        (void)release231();
        return 0;
    }
    uint32_t count = static_cast<uint32_t>(load<uint16_t>(kData_Half_SndMemTail_t231)) + 1u;
    uint32_t record = blocks;
    do
    {
        const uint32_t next = load<uint32_t>(record + 8u);
        --count;
        const uint32_t size = load<uint32_t>(record + 4u);
        const uint32_t end = load<uint32_t>(record) + size;
        record = blocks + next * 20u;
        const uint32_t gap = load<uint32_t>(record) - end;
        if (largest < gap)
            largest = gap;
    } while (count != 0u);
    (void)release231();
    return static_cast<int32_t>(largest);
}
GA2_END_DISC_NS
