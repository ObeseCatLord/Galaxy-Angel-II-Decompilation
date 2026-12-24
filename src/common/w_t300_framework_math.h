#pragma once
#include <cstdint>

namespace t300framework
{
constexpr uint32_t clockSeed(uint8_t year, uint8_t month, uint8_t day)
{
    return 3600u + (year >> 4) * 10u + ((month >> 4) * 10u + (month & 15u)) * 60u +
           (year & 15u) + (day >> 4) * 10u + (day & 15u);
}
}
