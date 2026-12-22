#pragma once
// t183: the sign extension LW applies to a word held in a 64-bit register. Private to the t183 files.
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t183
{
    inline uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}
GA2_END_DISC_NS
