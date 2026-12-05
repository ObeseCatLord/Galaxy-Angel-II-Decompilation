// Axl fixed-size memory pool: the block-address test (N6, group F, ordinary native).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x002372b8, mugen-1 0x00250d18, mugen-2 0x00238d68, eigou-1 0x0025da18, eigou-2 0x00251d88; cluster 4829
// Is `p` the address of a block of the pool? Pool words: +0 first block, +4 block size, +8 block count. True when
// first <= p < first + count * size (32-bit product and sum, unsigned compares) and (p - first) % size == 0.
// The original's divide trap (`break 0, 7`, size == 0) is unreachable: size 0 makes the product 0, so the range test
// `first <= p < first` has already failed. Returns 1 or 0.
uint32_t AxlFixedMemPool_IsBlock(gptr<void> pool, uint32_t p)
{
    const uint32_t size = field<uint32_t>(pool, 0x4);
    const uint32_t count = field<uint32_t>(pool, 0x8);
    const uint32_t first = field<uint32_t>(pool, 0x0);
    const uint32_t end = first + count * size;
    if (p < first)
        return 0u;
    if (!(p < end))
        return 0u;
    // size != 0 here: p < end = first + count * size with p >= first needs a nonzero product (size 0 gives end == first)
    return (p - first) % size == 0u ? 1u : 0u;
}

GA2_END_DISC_NS
