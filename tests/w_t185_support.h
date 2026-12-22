// t185 test support: printf captured from a string stream behind stdout (as tests/w_t163_tests.cpp seeds it), small
// guest accessors and the break check.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "w_strtod_env.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace t185test
{
    using ::ga2::gptr;
    using namespace ::t128test;

    constexpr uint32_t kOutReent = 0x00900000u, kOutStream = 0x00901000u, kPoint = 0x00905000u, kBuffer = 0x00910000u;

    inline void put8(uint32_t at, uint32_t v) { *mem(at) = static_cast<uint8_t>(v); }
    inline void put16x(uint32_t at, uint32_t v)
    {
        const uint16_t h = static_cast<uint16_t>(v);
        std::memcpy(mem(at), &h, 2);
    }
    inline uint32_t get16x(uint32_t at)
    {
        uint16_t h;
        std::memcpy(&h, mem(at), 2);
        return h;
    }
    inline void put64x(uint32_t at, uint64_t v) { std::memcpy(mem(at), &v, 8); }
    inline uint64_t get64x(uint32_t at)
    {
        uint64_t v;
        std::memcpy(&v, mem(at), 8);
        return v;
    }
    inline void putF(uint32_t at, float f) { put32(at, floatBitsOf(f)); }
    inline float getF(uint32_t at) { return floatOf(get32(at)); }
    inline void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

    inline void seedStdout()
    {
        constexpr uint32_t locales[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
        putText(kData_Str_Blanks_t151, "                ");
        std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
        putText(kData_Str_HexLower_t151, "0123456789abcdef");
        putText(kData_Str_Null_t151, "(null)");
        put32(kData_Word_MbCurMax_t151, 1u);
        put32(kData_Ptr_Reent_t151, kOutReent);
        put32(locales[GA2_DISC], kPoint);
        putText(kPoint, ".");
        tests::strtodenv::seedDivisionTables();
        std::memset(mem(kOutReent), 0, 0x100u);
        put32(kOutReent + 8u, kOutStream);
        put32(kOutReent + 0x38u, 1u);
        std::memset(mem(kOutStream), 0, 0x60u);
        std::memset(mem(kBuffer), 0, 0x1000u);
        put32(kOutStream, kBuffer);
        put32(kOutStream + 8u, 0x1000u);
        put16x(kOutStream + 0xcu, 0x208u);
        put16x(kOutStream + 0xeu, 1u);
        put32(kOutStream + 0x10u, kBuffer);
        put32(kOutStream + 0x14u, 0x1000u);
    }
    inline std::string printed()
    {
        return std::string(reinterpret_cast<const char *>(mem(kBuffer)), get32(kOutStream) - kBuffer);
    }
    inline bool brokeAt(Env &env, uint32_t at)
    {
        return ((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u && env.ctx.cop0_epc == at;
    }
    inline void clearBreak(Env &env)
    {
        env.ctx.cop0_cause = 0u;
        env.ctx.cop0_epc = 0u;
    }
    // Every byte of [at, at + size) still is `value`.
    inline bool allBytes(uint32_t at, uint32_t size, uint8_t value)
    {
        for (uint32_t i = 0; i < size; ++i)
            if (*mem(at + i) != value)
                return false;
        return true;
    }
}
GA2_END_DISC_NS
