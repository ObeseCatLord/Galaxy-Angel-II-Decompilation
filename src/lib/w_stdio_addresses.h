#pragma once

#include "ga2/disc.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// Function pointers stored by the stock stdio setup routines.
inline constexpr uint32_t kStdioCleanupAddrs[]{
    0x265810u, 0x281418u, 0x2672c0u, 0x28e198u, 0x282488u,
};
inline constexpr uint32_t kStdioSeekAddrs[]{
    0x268950u, 0x284558u, 0x26a400u, 0x2912d8u, 0x2855c8u,
};
inline constexpr uint32_t kStdioCleanup = kStdioCleanupAddrs[GA2_DISC]; // C05623
inline constexpr uint32_t kStdioSeek = kStdioSeekAddrs[GA2_DISC];       // C05666

GA2_END_DISC_NS
