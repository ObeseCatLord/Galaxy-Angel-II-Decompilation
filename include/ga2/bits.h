#pragma once
// Bit-level views of floats, for functions that move a float through an integer register or memory word (the original
// does it with mfc1 / mtc1 or a store and a load; no float operation is involved, so no float semantics either).
#include <bit>
#include <cstdint>

namespace ga2
{
    inline uint32_t bitsOfFloat(float x) { return std::bit_cast<uint32_t>(x); }
    inline float floatFromBits(uint32_t b) { return std::bit_cast<float>(b); }
}
