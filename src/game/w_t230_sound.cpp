// t230: sound command 0x17 and the entry that opens a sound command. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    inline void report230(uint32_t format, uint64_t arg1 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u);
    }
    inline uint64_t sxSound230(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00212a10, mugen-1 0x0022c240, mugen-2 0x002144c0, eigou-1 0x00238f40, eigou-2 0x0022d2b0; cluster C04303
// Descriptive name. Under the sound lock: opens command 0x17 (a command that is still open is reported and kept), adds the
// low half of `id` (reported and left out when the buffer is full) and ends the command. v0: the unlock's (a tail call).
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_SoundCommand17_C04303(uint32_t id)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)C04410();
        const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t230);
        if (pending != 0xffffffffu)
        {
            report230(kData_Str_SndStartError_t230);
            report230(kData_Str_SndStartPrevious_t230, sxSound230(load<uint32_t>(kData_Word_SndCmd_t230)));
            report230(kData_Str_SndStartMustEnd_t230);
        }
        else
        {
            store<uint32_t>(kData_Word_SndCmd_t230, 0x17u);
            store<uint32_t>(kData_Word_SndCmdCount_t230, 0u);
        }
        if (load<int16_t>(kData_Half_SndCmdFull_t230) == 1)
        {
            report230(kData_Str_SndAddError_t230);
            report230(kData_Str_SndAddFull_t230);
        }
        else
        {
            const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t230);
            store<uint16_t>(kData_Buf_SndCmdData_t230 + (count << 1), static_cast<uint16_t>(id));
            store<uint32_t>(kData_Word_SndCmdCount_t230, count + 1u);
        }
        (void)Game_SoundEndCommand_C04224();
    }
    return C04409();
}

// orig zettai 0x00213fd0, mugen-1 0x0022d800, mugen-2 0x00215a80, eigou-1 0x0023a500, eigou-2 0x0022e870; cluster C04335
// SOUND_StartCommand by its messages. Opens the command with the sign extended low half of `id` as its number and no data;
// a command that is still open is reported and kept. Frame 0x10: s0 +0, ra +8. The words after the return (0x214050 on
// zettai, a call of C04225) are a second routine inside this function's range that nothing in this function reaches.
void Game_SoundStartCommand_C04335(uint32_t id)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kRa);
        const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t230);
        if (pending == 0xffffffffu)
        {
            store<uint32_t>(kData_Word_SndCmd_t230,
                            static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(id))));
            store<uint32_t>(kData_Word_SndCmdCount_t230, 0u);
            return;
        }
        report230(kData_Str_SndStartError_t230);
        report230(kData_Str_SndStartPrevious_t230, sxSound230(load<uint32_t>(kData_Word_SndCmd_t230)));
    }
    report230(kData_Str_SndStartMustEnd_t230);
}
GA2_END_DISC_NS
