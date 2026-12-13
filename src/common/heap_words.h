#pragma once

#include "ga2/guest.h"

namespace ga2
{
    // The allocator uses LDL/LDR and SDL/SDR pairs, with the high fragment first.
    inline uint64_t loadHeapWord(uint32_t address)
    {
        const uint32_t shift = (address & 7u) * 8u;
        const uint64_t high = load<uint64_t>((address + 7u) & ~7u);
        const uint64_t low = load<uint64_t>(address & ~7u);
        return shift == 0u ? low : (high << (64u - shift)) | (low >> shift);
    }

    inline void storeHeapWord(uint32_t address, uint64_t value)
    {
        const uint32_t highAddress = (address + 7u) & ~7u;
        const uint32_t lowAddress = address & ~7u;
        const uint32_t shift = (address & 7u) * 8u;
        const uint32_t highShift = shift == 0u ? 0u : 64u - shift;
        const uint64_t highMask = UINT64_MAX >> highShift;
        const uint64_t lowMask = UINT64_MAX << shift;
        const uint64_t highOld = load<uint64_t>(highAddress);
        store<uint64_t>(highAddress, (highOld & ~highMask) | ((value >> highShift) & highMask));
        const uint64_t lowOld = load<uint64_t>(lowAddress);
        store<uint64_t>(lowAddress, (lowOld & ~lowMask) | ((value << shift) & lowMask));
    }
}
