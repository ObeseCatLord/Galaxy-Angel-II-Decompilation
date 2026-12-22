#pragma once
// t157 test support: a minimal stdout for the real printf (a string stream), so that the arguments of an assertion can be
// read back from the text it prints.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t157.h"
#include "w_t115_support.h"

#include <cstdio>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace t157test
{
    using namespace ::t115test;
    constexpr uint32_t kReent = 0x00900000u, kOut = 0x00901000u, kText = 0x00910000u;

    inline void seedStdio()
    {
        constexpr uint32_t kLocale[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
        std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
        std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
        std::memcpy(mem(kData_Str_HexLower_t151), "0123456789abcdef", 17u);
        std::memcpy(mem(kData_Str_Null_t151), "(null)", 7u);
        put32(kData_Word_MbCurMax_t151, 1u);
        put32(kData_Ptr_Reent_t151, kReent);
        put32(kLocale[GA2_DISC], 0x00905000u);
        std::memcpy(mem(0x00905000u), ".", 2u);
        put32(kReent + 8u, kOut);
        put32(kReent + 0x38u, 1u);
        put32(kOut, kText);
        put32(kOut + 8u, 0x4000u);
        put16(kOut + 0xcu, 0x208u);
        put16(kOut + 0xeu, 1u);
        put32(kOut + 0x10u, kText);
        put32(kOut + 0x14u, 0x4000u);
    }
    inline std::string printed()
    {
        return std::string(reinterpret_cast<const char *>(mem(kText)), get32(kOut) - kText);
    }
    // "file,line,function,expression|" as the format "%x,%x,%x,%x|" prints an assertion.
    inline std::string assertText(uint32_t file, uint32_t line, uint32_t function, uint32_t expression)
    {
        char text[64];
        std::snprintf(text, sizeof text, "%x,%x,%x,%x|", file, line, function, expression);
        return text;
    }
    inline void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
}
GA2_END_DISC_NS
