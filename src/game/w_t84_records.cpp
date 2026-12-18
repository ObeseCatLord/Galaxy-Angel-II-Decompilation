// Small routine of wave t84 from the gap/game area: the 0x28 byte record range copy (C06363, only on eigou-1).
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::load;
    using ::ga2::store;

    // a 32-bit result of addu/addiu in a 64-bit register
    uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig eigou-1 0x002b4290; cluster C06363
// Descriptive name: copies the 0x28 byte records [first, last) to `dest` (uninitialized_copy shape): the first record is
// skipped when dest is 0 (the destination still advances), every record is copied as five unaligned doublewords (four
// loaded, four stored, then the fifth). The pointers step with addiu (32-bit result, sign-extended) and the range test
// compares whole registers. Returns v0: the destination after the last record (dest itself for an empty range).
#if GA2_DISC_IS(EIGOU_1)
uint64_t Game_CopyRecords40_C06363(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t src = first;
    uint64_t dst = dest;
    if (first == last)
        return dst;
    do
    {
        if (dst != 0u)
        {
            const uint32_t s = static_cast<uint32_t>(src);
            const uint32_t d = static_cast<uint32_t>(dst);
            const uint64_t w0 = load<uint64_t>(s);
            const uint64_t w1 = load<uint64_t>(s + 0x8u);
            const uint64_t w2 = load<uint64_t>(s + 0x10u);
            const uint64_t w3 = load<uint64_t>(s + 0x18u);
            store<uint64_t>(d, w0);
            store<uint64_t>(d + 0x8u, w1);
            store<uint64_t>(d + 0x10u, w2);
            store<uint64_t>(d + 0x18u, w3);
            const uint64_t w4 = load<uint64_t>(s + 0x20u);
            store<uint64_t>(d + 0x20u, w4);
        }
        src = sx(static_cast<uint32_t>(src) + 0x28u);
        dst = sx(static_cast<uint32_t>(dst) + 0x28u); // delay slot of the loop branch: runs on both paths
    } while (src != last);
    return dst;
}
#endif

GA2_END_DISC_NS
