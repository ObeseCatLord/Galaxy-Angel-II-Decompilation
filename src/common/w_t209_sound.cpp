// t209: the sound command that queues one long value (C04355) and the wait for a multistream entry that is being opened
// (C04419).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t209.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx209(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void print209(uint32_t format, uint64_t arg1 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x00214dc8, mugen-1 0x0022e5f8, mugen-2 0x00216878, eigou-1 0x0023b2f8, eigou-2 0x0022f668; cluster C04355
// Under the sound lock: notes value, starts command 0x32 (or prints that the last one was not ended), queues value as two
// halfwords, the high one first (SOUND_AddLongData), ends the command and releases the lock (tail call of C04409, whose
// result is returned). The code after the tail call in this cluster's range is another function nothing refers to.
// Frame 0x20: s0, s1, ra +0x10.
int32_t Game_SoundCommand32_C04355(uint32_t value)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)C04410();
        const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t209);
        store<uint8_t>(kData_Byte_SndFlag_t209, 1u);
        store<uint32_t>(kData_Word_SndLastValue_t209, value);
        if (pending != 0xffffffffu)
        {
            print209(kData_Str_SndStartError_t209);
            print209(kData_Str_SndStartPrevious_t209, sx209(load<uint32_t>(kData_Word_SndCmd_t209)));
            print209(kData_Str_SndStartMustEnd_t209);
        }
        else
        {
            store<uint32_t>(kData_Word_SndCmd_t209, 0x32u);
            store<uint32_t>(kData_Word_SndCmdCount_t209, 0u);
        }
        if (load<int16_t>(kData_Half_SndCmdFull_t209) == 1)
        {
            print209(kData_Str_SndAddLongError_t209);
            print209(kData_Str_SndAddFull_t209);
        }
        else
        {
            const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t209);
            store<uint16_t>(kData_Buf_SndCmdData_t209 + (count << 1), static_cast<uint16_t>(value >> 16));
            store<uint32_t>(kData_Word_SndCmdCount_t209, count + 2u);
            store<uint16_t>(kData_Buf_SndCmdData_t209 + ((count + 1u) << 1), static_cast<uint16_t>(value));
        }
        (void)Game_SoundEndCommand_C04224();
    }
    return C04409();
}

// orig zettai 0x00218460, mugen-1 0x00231c90, mugen-2 0x00219f10, eigou-1 0x0023e990, eigou-2 0x00232d00; cluster C04419
// While an entry is pending (state +0x1d0 not negative): asks for the stream's state. While it is busy (bytes 0 or 2 of
// word +4) the sound driver is reset and flushed. Else command 9 stops it, and when the stream then reports byte +0x11
// zero, the entry records the folded timer time since state +0x1e8 at +0xb4, is marked 3 at +0x80 and is pending no
// longer. Each round ends with a vertical sync wait. Frame 0xe0: two 0x50 byte reports at +0 and +0x50, s0..s5 from
// +0xa0, ra +0xd0.
void Game_WaitPendingStreamEntry_C04419()
{
    ::ga2::GuestFrame frame(0xe0u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 0xa0u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0xd0u, w114::kRa);
    const uint32_t state = kData_State_Ms_t209;
    if (load<int32_t>(state + 0x1d0u) < 0)
        return;
    for (;;)
    {
        (void)Game_SoundGetStreamInfo_C04258(load<int32_t>(state + 0x1b4u), gptr<void>(sp));
        if ((load<uint32_t>(sp + 4u) & 0x00ff00ffu) != 0u)
        {
            (void)Game_SoundResetStep_C04262();
            (void)Game_SoundFlushIOPCommand_C04241(0u);
        }
        else
        {
            const uint32_t handle = Axl_GetGlobalWord_2cdc5c();
            (void)Game_SoundCommand9_C04231(static_cast<int32_t>(handle), 0u);
            (void)Game_SoundFlushIOPCommand_C04241(0u);
            if (load<int32_t>(state + 0x1d0u) >= 0)
            {
                (void)Game_SoundGetStreamInfo_C04258(load<int32_t>(state + 0x1b4u), gptr<void>(sp + 0x50u));
                if (load<uint8_t>(sp + 0x61u) == 0u)
                {
                    const uint32_t pending = load<uint32_t>(state + 0x1d0u);
                    const uint32_t entry = load<uint32_t>(state + 0x1a8u) + pending * 0xb8u;
                    const gptr<void> timer = Axl_GetStateMember98OrNull();
                    if (timer.addr != 0u)
                    {
                        const uint64_t now = Timer_ReadTicks(timer);
                        const uint64_t since = now - load<uint64_t>(state + 0x1e8u);
                        const uint32_t mode = Axl_GetLow2BitsOfIndirectWord(timer);
                        store<float>(entry + 0xb4u, Timer_ConvertTicksFolded(since, mode));
                    }
                    store<uint32_t>(entry + 0x80u, 3u);
                    store<uint32_t>(state + 0x1d0u, 0xffffffffu);
                }
            }
        }
        (void)Game_C04835();
        if (load<int32_t>(state + 0x1d0u) < 0)
            break;
        ::ga2::abi::spin();
    }
}
GA2_END_DISC_NS
