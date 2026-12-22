#pragma once
// t160 test support: restores the native-call environment, and observes the assertion's printf through a string stream and the
// break through the COP0 registers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "w_t115_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace t160test
{
    using namespace ::t115test;

    struct SavedEnv
    {
        const ::ga2::Env saved = ::ga2::g_env;
        ~SavedEnv() { ::ga2::g_env = saved; }
    };

    // The environment is saved first and restored last.
    struct World
    {
        SavedEnv saved;
        Env env;
    };

    constexpr uint32_t kReent = 0x00900000u, kOut = 0x00901000u, kPoint = 0x00905000u, kBuffer = 0x00910000u;

    inline void putString(uint32_t addr, const char *text) { std::memcpy(mem(addr), text, std::strlen(text) + 1u); }

    // stdout of the current reent is a string stream over kBuffer.
    inline void seedPrintf()
    {
        constexpr uint32_t locale[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
        std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
        std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
        putString(kData_Str_Null_t151, "(null)");
        putString(kData_Str_HexLower_t151, "0123456789abcdef");
        putString(kData_Str_HexUpper_t151, "0123456789ABCDEF");
        put32(kData_Word_MbCurMax_t151, 1u);
        put32(kData_Ptr_Reent_t151, kReent);
        put32(locale[GA2_DISC], kPoint);
        putString(kPoint, ".");
        std::memset(mem(kReent), 0, 0x100u);
        put32(kReent + 8u, kOut);
        put32(kReent + 0x38u, 1u);
        std::memset(mem(kOut), 0, 0x60u);
        std::memset(mem(kBuffer), 0, 0x400u);
        put32(kOut, kBuffer);
        put32(kOut + 8u, 0x400u);
        put16(kOut + 0xcu, 0x208u);
        put16(kOut + 0xeu, 1u);
        put32(kOut + 0x10u, kBuffer);
        put32(kOut + 0x14u, 0x400u);
    }

    inline std::string printed() { return std::string(reinterpret_cast<const char *>(mem(kBuffer)), get32(kOut) - kBuffer); }

    inline bool brokeAt(const R5900Context &ctx, uint32_t address)
    {
        return ctx.cop0_epc == address && ((ctx.cop0_cause >> 2) & 0x1Fu) == 9u;
    }
}
GA2_END_DISC_NS
