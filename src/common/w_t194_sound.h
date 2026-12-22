// Shared pieces of the t194 sound command natives: the diagnostics, the inlined SOUND_StartCommand and SOUND_AddData
// (one, two halfwords) and the tail release of the sound lock. The globals are those of the t185 command buffer.
#pragma once
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w194snd
{
    using ::ga2::gptr;

    inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    inline int64_t print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        return Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u);
    }

    // jal / j C04409: it leaves ctx->pc at its own return address; keep the caller's.
    inline int32_t release()
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        const int32_t result = C04409();
        ::ga2::g_env.ctx->pc = pc;
        return result;
    }

    // SOUND_StartCommand, inlined: refused (three prints) while a command is pending.
    inline void start(uint32_t command)
    {
        if (::ga2::load<int32_t>(kData_Word_SndCmd_t185) != -1)
        {
            (void)print(kData_Str_SndStartError_t185);
            (void)print(kData_Str_SndStartPrevious_t185, sx(::ga2::load<uint32_t>(kData_Word_SndCmd_t185)));
            (void)print(kData_Str_SndStartMustEnd_t185);
        }
        else
        {
            ::ga2::store<uint32_t>(kData_Word_SndCmd_t185, command);
            ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, 0u);
        }
    }

    inline bool full() { return ::ga2::load<int16_t>(kData_Half_SndCmdFull_t185) == 1; }

    // SOUND_AddData, inlined: one halfword.
    inline void add(uint32_t value)
    {
        if (full())
        {
            (void)print(kData_Str_SndAddError_t185);
            (void)print(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 1u);
    }

    // The 32 bit form: one full check, the high half then the low half.
    inline void add32(uint32_t value)
    {
        if (full())
        {
            (void)print(kData_Str_SndAdd32Error_t194);
            (void)print(kData_Str_SndAddFull_t185);
            return;
        }
        const uint32_t count = ::ga2::load<uint32_t>(kData_Word_SndCmdCount_t185);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + (count << 1u), static_cast<uint16_t>(value >> 16u));
        ::ga2::store<uint32_t>(kData_Word_SndCmdCount_t185, count + 2u);
        ::ga2::store<uint16_t>(kData_Buf_SndCmdData_t185 + ((count + 1u) << 1u), static_cast<uint16_t>(value));
    }
}
GA2_END_DISC_NS
