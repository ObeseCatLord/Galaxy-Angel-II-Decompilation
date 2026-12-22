// t162 test support: a real printf into a string stream (the formats at the natives' data addresses are the test's own, so
// the output shows the argument registers), and helpers for the assertion arm (printf, then `break`, then the code goes on).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t162.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"

#include <cstdio>
#include <string>

GA2_BEGIN_DISC_NS
namespace t162test
{
    using namespace ::t115test;

    constexpr uint32_t kReent = 0x00900000u, kOut = 0x00901000u, kBuffer = 0x00910000u, kPoint = 0x00905000u;

    inline void text(uint32_t address, const char *s) { std::memcpy(mem(address), s, std::strlen(s) + 1u); }

    inline uint32_t localeAddress()
    {
        constexpr uint32_t table[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
        return table[GA2_DISC];
    }

    struct World
    {
        Env env;
        World()
        {
            if (!env.ok)
                return;
            text(kData_Str_Blanks_t151, "                ");
            text(kData_Str_Zeroes_t151, "0000000000000000");
            text(kData_Str_HexLower_t151, "0123456789abcdef");
            text(kData_Str_HexUpper_t151, "0123456789ABCDEF");
            text(kData_Str_Null_t151, "(null)");
            text(kData_Str_Zero_t151, "0");
            text(kData_Str_Point_t151, ".");
            put32(kData_Word_MbCurMax_t151, 1u);
            put32(kData_Ptr_Reent_t151, kReent);
            put32(localeAddress(), kPoint);
            text(kPoint, ".");
            tests::strtodenv::seedDivisionTables();
            put32(kReent + 8u, kOut);
            put32(kReent + 0x38u, 1u);
            put32(kOut, kBuffer);
            put32(kOut + 8u, 0x4000u);
            put16(kOut + 0xcu, 0x208u);
            put16(kOut + 0xeu, 1u);
            put32(kOut + 0x10u, kBuffer);
            put32(kOut + 0x14u, 0x4000u);
            env.prepare();
            env.ctx.cop0_epc = 0u;
        }
        // Everything printed so far.
        std::string out() const
        {
            return std::string(reinterpret_cast<const char *>(mem(kBuffer)), get32(kOut) - kBuffer);
        }
        // The address of the last `break` raised (0: none).
        uint32_t lastBreak() const { return env.ctx.cop0_epc; }
    };

    inline std::string format(const char *f, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0, uint32_t d = 0)
    {
        char line[160];
        std::snprintf(line, sizeof line, f, a, b, c, d);
        return line;
    }

    // Argument `n` (1..7) of the last printf call made below a native whose frame is `frameBytes` big: printf spills a1..t3
    // at +0x38 of its own 0x70 byte frame.
    inline uint64_t lastArgument(uint32_t frameBytes, unsigned n)
    {
        return get64(kStack - frameBytes - 0x70u + 0x38u + 8u * (n - 1u));
    }
}
GA2_END_DISC_NS
