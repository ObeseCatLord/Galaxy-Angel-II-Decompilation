#pragma once
// t161 test support: a string stream as the C library's stdout, so that a native's printf calls are read back as text.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t161.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"

#include <cstring>
#include <string>

namespace t161test
{
    using namespace ::t115test;
    constexpr uint32_t kReent = 0x00900000u, kStdout = 0x00901000u, kPoint = 0x00905000u, kText = 0x00910000u;
    constexpr uint32_t kFreeTables = 0x00908000u;

    inline void putString(uint32_t addr, const char *s) { std::memcpy(mem(addr), s, std::strlen(s) + 1u); }
}
