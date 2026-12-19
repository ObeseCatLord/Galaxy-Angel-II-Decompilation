// Wave t121, axl: the room check of the node ring buffer (C04523).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

namespace
{
    // lw / addu / subu results as the registers hold them: the 32-bit value sign-extended (the listing compares them with sltu
    // as whole 64-bit registers).
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t low(uint64_t reg) { return static_cast<uint32_t>(reg); }
}

// orig zettai 0x2212b8, mugen-1 0x23ad10, mugen-2 0x222d68, eigou-1 0x247a10, eigou-2 0x23bd80; cluster C04523
// Descriptive name (the owner is the node ring of Axl_ReleaseNodesInRange_C04522): makes room for `size` more bytes at the end of
// the used part of the ring buffer. Fields of self: +0x24 a protected address (0 = none), +0x28 the buffer start, +0x2c its size,
// +0x30 the first used address, +0x34 the end of the used part, +0x38 the used span (0 = nothing used: result 1). Result 1 when the
// space is (or was made) free, 0 when the protected address blocks it; the nodes in the way are released with
// Axl_ReleaseNodesInRange_C04522(self, lo, hi). `size` is the whole register (0 = result 1; only its low word is added). All
// address compares are unsigned compares of the sign-extended words. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Axl_MakeRoomInRing_C04523(::ga2::gptr<void> self, uint64_t size)
{
    using ::ga2::field;
    ::ga2::GuestFrame frame(0x20u);
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::store<uint64_t>(frame.addr(), reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, reg(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    if (field<uint32_t>(self, 0x38u) == 0u)
        return 1;
    if (size == 0u)
        return 1;
    const uint64_t end = widen(field<uint32_t>(self, 0x34u));   // a0
    const uint64_t first = widen(field<uint32_t>(self, 0x30u)); // a1
    const uint32_t sizeLow = low(size);
    if (!(first < end))
    {
        // the used part does not wrap: first <= end
        const uint64_t after = widen(low(end) + sizeLow); // a3
        if (!(first < after))
            return 1;
        const uint64_t start = widen(field<uint32_t>(self, 0x28u));  // a2
        const uint64_t bufferSize = widen(field<uint32_t>(self, 0x2cu)); // t1
        const uint64_t bufferEnd = widen(low(start) + low(bufferSize)); // v1
        if (bufferEnd < after)
        {
            // the new end runs past the buffer: it wraps to start + (after - bufferEnd)
            const uint64_t guard = widen(field<uint32_t>(self, 0x24u)); // a0
            const uint64_t wrapped = widen(low(start) + (low(after) - low(bufferEnd))); // s1
            if (guard != 0u)
            {
                if (!(guard < first))
                    return 0;
                if (guard < wrapped)
                    return 0;
            }
            Axl_ReleaseNodesInRange_C04522(self, first, widen(low(start) + low(bufferSize)));
            Axl_ReleaseNodesInRange_C04522(self, widen(field<uint32_t>(self, 0x28u)), wrapped);
            return 1;
        }
        const uint64_t guard = widen(field<uint32_t>(self, 0x24u)); // v1
        const uint64_t limit = widen(low(end) + sizeLow);            // a2
        if (guard != 0u)
        {
            if (!(guard < first) && guard < after)
                return 0;
        }
        Axl_ReleaseNodesInRange_C04522(self, first, limit);
        return 1;
    }
    // the used part wraps: first > end
    const uint64_t start = widen(field<uint32_t>(self, 0x28u));          // a3
    uint64_t limit = widen(low(end) + sizeLow);                            // a2
    const uint64_t bufferEnd = widen(low(start) + field<uint32_t>(self, 0x2cu)); // v0
    if (!(bufferEnd < limit))
        return 1;
    limit = widen(low(start) + (low(limit) - low(bufferEnd)));
    if (!(first < limit))
        return 1;
    const uint64_t guard = widen(field<uint32_t>(self, 0x24u)); // v1
    if (guard != 0u)
    {
        if (!(guard < first) && guard < limit)
            return 0;
    }
    Axl_ReleaseNodesInRange_C04522(self, first, limit);
    return 1;
}

GA2_END_DISC_NS
