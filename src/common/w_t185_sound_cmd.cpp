// The sound command buffer of the EE side (t185): finish the pending command, send one command with two values, and flush
// the buffer to the IOP by RPC. The three call each other. Names are descriptive, from the diagnostics they print
// (SOUND_StartCommand, SOUND_EndCommand, SOUND_AddData, SOUND_FlushIOPCommand).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // The RPC end function C04241 hands to sceSifCallRpc (still recompiled: only its address is used).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFlushEnd185 = 0x00216820u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFlushEnd185 = 0x00230050u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFlushEnd185 = 0x002182d0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlushEnd185 = 0x0023cd50u;
#else
    constexpr uint32_t kFlushEnd185 = 0x002310c0u;
#endif

    uint64_t sx185(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    int64_t print185(uint32_t format, uint64_t arg1 = 0u)
    {
        return Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // jal / j C04409 (release of the sound lock): C04409 leaves ctx->pc at its return address; keep the caller's own.
    void release185()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    }

    // The flush call in EndCommand saves these live registers in its own frame.
    struct EndFlushRegs185
    {
        uint64_t saved[4];
        static unsigned reg(unsigned i) { return i == 3u ? 31u : 17u + i; }
        static void set(unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], v); }
        EndFlushRegs185()
        {
            for (unsigned i = 0; i < 4u; ++i) saved[i] = w114::reg(reg(i));
            const uint32_t upper = (kData_Word_SndCmdOffset_t185 + 0x8000u) & 0xffff0000u;
            constexpr uint32_t returns[]{0x208020u, 0x221850u, 0x209ad0u, 0x22e550u, 0x2228c0u};
            set(17, upper); set(18, upper); set(19, upper);
            set(31, returns[GA2_DISC]);
        }
        ~EndFlushRegs185() { for (unsigned i = 0; i < 4u; ++i) set(reg(i), saved[i]); }
    };

    // The busy loop on the word C04394 reads: while it is 1.
    void waitSent185()
    {
        while (Axl_GetGlobalWord_2cdc18() == 1u)
            ::ga2::abi::spin();
    }

    // Appends the low half of `value` to the pending command, or prints that the buffer is full.
    void addData185(uint64_t value)
    {
        if (::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1)
        {
            (void)print185(kData_Str_SndAddError_t185);
            (void)print185(kData_Str_SndAddFull_t185);
        }
        else
        {
            const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
            ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value));
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
        }
    }
}

// orig zettai 0x207f48, mugen-1 0x221778, mugen-2 0x2099f8, eigou-1 0x22e478, eigou-2 0x2227e8; cluster C04224
// SOUND_EndCommand: moves the pending command (number, count, halfwords) into the command buffer, flushing the buffer
// first when it has no room. Returns the new offset; after a diagnostic, what the last print returned.
// Frame 0x30: s0..s4 +0..+0x20, ra +0x28.
int64_t Game_SoundEndCommand_C04224()
{
    bool noCommand = false, busy = false;
    int64_t result = 0;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x28, w114::kRa);
        if (::ga2::load<int32_t>(kData_Word_SndCmd_t185) == -1)
        {
            (void)print185(kData_Str_SndEndError_t185);
            (void)print185(kData_Str_SndEndBeforeStart_t185);
            noCommand = true;
        }
        else
        {
            const uint32_t needed = ::ga2::load<uint32_t>(kData_Word_SndCmdOffset_t185) +
                                    ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185) + 3u;
            if (!(sx185(needed) < 0x400u))
            {
                (void)print185(kData_Str_SndEndFull_t185);
                ::ga2::store<uint8_t>(kData_Byte_SndCmdBusy_t185, 1u);
                waitSent185();
                int32_t flushed;
                {
                    EndFlushRegs185 live;
                    flushed = Game_SoundFlushIOPCommand_C04241(0u);
                }
                ::ga2::store<uint8_t>(kData_Byte_SndCmdBusy_t185, 0u);
                if (flushed == -1)
                {
                    ::ga2::store<uint16_t>(kData_Half_SndCmdFull_t185, 1u);
                    busy = true;
                }
                else
                    (void)print185(kData_Str_SndFlushDone_t185);
            }
            if (!busy)
            {
                const uint32_t start = ::ga2::load<uint32_t>(kData_Word_SndCmdOffset_t185);
                const uint32_t countLow = ::ga2::load<uint16_t>(kData_Word_SndCmdCount_t185);
                const int32_t count = ::ga2::load<int32_t>(kData_Word_SndCmdCount_t185);
                const uint32_t record = (start << 1u) + kData_Buf_SndCmd_t185;
                const uint16_t command = ::ga2::load<uint16_t>(kData_Word_SndCmd_t185);
                ::ga2::store<uint16_t>(record + 4u, command);
                ::ga2::store<uint16_t>(record + 6u, static_cast<uint16_t>(countLow));
                ::ga2::store<uint16_t>(kData_Half_SndCmdFull_t185, 0u);
                if (count > 0)
                {
                    uint32_t to = record + 8u, from = kData_Buf_SndCmdData_t185;
                    uint32_t left = static_cast<uint32_t>(count);
                    do
                    {
                        const uint16_t half = ::ga2::load<uint16_t>(from);
                        from += 2u;
                        --left;
                        ::ga2::store<uint16_t>(to, half);
                        to += 2u;
                    } while (left != 0u);
                }
                const uint32_t offset = ::ga2::load<uint32_t>(kData_Word_SndCmdOffset_t185);
                const uint32_t added = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
                const uint32_t serial = ::ga2::load<uint32_t>(kData_Word_SndCmdSerial_t185);
                ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, 0xffffffffu);
                const uint32_t end = offset + 2u + added;
                ::ga2::store<uint32_t>(kData_Word_SndCmdOffset_t185, end);
                ::ga2::store<uint32_t>(kData_Word_SndCmdSerial_t185, serial + 1u);
                ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
                result = static_cast<int64_t>(static_cast<int32_t>(end));
            }
        }
    }
    // the diagnostic tail jumps run after the frame is gone
    if (noCommand)
        return print185(kData_Str_SndEndExiting_t185);
    if (busy)
        return print185(kData_Str_SndFlushBusy_t185);
    return result;
}

// orig zettai 0x2092c0, mugen-1 0x222af0, mugen-2 0x20ad70, eigou-1 0x22f7f0, eigou-2 0x223b60; cluster C04231
// Command 9 with two halfword values (StartCommand, two AddData, EndCommand, inlined) under the sound lock, then the busy
// byte is set. value0 is compared with -1 as a whole register. Returns C04409's -1 (tail jump).
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int64_t Game_SoundCommand9_C04231(int64_t value0, uint64_t value1)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x18, w114::kRa);
        (void)C04410();
        if (value0 != -1)
        {
            ::ga2::store<uint32_t>(kData_Word_SndOwnerA_t185, 1u);
            ::ga2::store<uint32_t>(kData_Word_SndOwnerB_t185, 0xffffffffu);
        }
        if (::ga2::load<int32_t>(kData_Word_SndCmd_t185) != -1)
        {
            (void)print185(kData_Str_SndStartError_t185);
            (void)print185(kData_Str_SndStartPrevious_t185, sx185(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            (void)print185(kData_Str_SndStartMustEnd_t185);
        }
        else
        {
            ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, 9u);
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
        addData185(static_cast<uint64_t>(value0));
        addData185(value1);
        (void)Game_SoundEndCommand_C04224();
        ::ga2::store<uint8_t>(kData_Byte_SndCmdBusy_t185, 1u);
    }
    release185();
    return -1;
}

// orig zettai 0x20aec8, mugen-1 0x2246f8, mugen-2 0x20c978, eigou-1 0x2313f8, eigou-2 0x225768; cluster C04241
// SOUND_FlushIOPCommand: with mode 0 waits for the previous flush, else gives up when it is still running; sends the
// command buffer by SIF RPC (function 0) and empties it. Returns the offset it had, or -1 when the RPC is busy.
// Frame 0x50: the ninth RPC argument at +0, s0..s5 +0x10..+0x38, ra +0x40.
int32_t Game_SoundFlushIOPCommand_C04241(uint64_t mode)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kS4);
    w114::save(frame, 0x38, w114::kS5);
    w114::save(frame, 0x40, w114::kRa);
    (void)C04410();
    if (mode == 0u)
        waitSent185();
    else if (Axl_GetGlobalWord_2cdc18() == 1u)
    {
        release185();
        return -1;
    }
    const gptr<void> client(kData_Obj_SndRpcClient_t185);
    const int32_t running = sceSifCheckStatRpc(client);
    if (running != 0)
    {
        release185();
        return -1;
    }
    if (::ga2::load<int8_t>(kData_Byte_SndCmdBusy_t185) == 0)
        (void)Game_SoundCommand9_C04231(-1, 0u);

    const uint32_t offset = ::ga2::load<uint32_t>(kData_Word_SndCmdOffset_t185);
    const uint16_t serial = ::ga2::load<uint16_t>(kData_Word_SndCmdSerial_t185);
    const int32_t halves = static_cast<int32_t>(offset + 2u);
    int32_t index = 0; // the register holding the (zero) status is the index
    ::ga2::store<uint8_t>(kData_Byte_SndCmdBusy_t185, 0u);
    ::ga2::store<uint16_t>(kData_Buf_SndCmd_t185, 0x48u);
    ::ga2::store<uint16_t>(kData_Buf_SndCmd_t185 + 2u, serial);
    if (index < halves)
    {
        do
        {
            const uint32_t at = static_cast<uint32_t>(index) << 1u;
            ++index;
            const uint16_t half = ::ga2::load<uint16_t>(kData_Buf_SndCmd_t185 + at);
            ::ga2::store<uint16_t>(kData_Buf_SndRpcSend_t185 + at, half);
        } while (index < halves);
    }
    const uint32_t state = ::ga2::load<uint32_t>(kData_Word_SndRpcState_t185);
    ::ga2::store<uint32_t>(kData_Word_SndRpcSent_t185, 1u);
    if (state == 1u)
        ::ga2::store<uint32_t>(kData_Word_SndRpcState_t185, 2u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    (void)sceSifCallRpc(client, 0u, static_cast<uint32_t>(mode), kData_Buf_SndRpcSend_t185, 0x800,
                        kData_Buf_SndRpcReceive_t185, 0x800, kFlushEnd185, 0u);
    ::ga2::store<uint32_t>(kData_Word_SndCmdSerial_t185, 0u);
    const int32_t sent = ::ga2::load<int32_t>(kData_Word_SndCmdOffset_t185);
    ::ga2::store<uint32_t>(kData_Word_SndCmdOffset_t185, 0u);
    release185();
    return sent;
}
GA2_END_DISC_NS
