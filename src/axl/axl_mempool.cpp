// Axl fixed-size memory pool (N1; axl_mempool.c). A pool is a free list of equal blocks.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x002371f0, mugen-1 0x00250c50, mugen-2 0x00238ca0, eigou-1 0x0025d950, eigou-2 0x00251cc0; cluster 4825
// Takes a block from the pool's free list (+0x10 is the first free block, whose first word links to the next; +0xc counts
// the free blocks). 0 when none is free. Its mates are AxlFixedMemPool_Init and AxlFixedMemPool_Free (assert-def names).
gptr<void> AxlFixedMemPool_Alloc(gptr<void> pool)
{
    gptr<void> block(0u);
    if (field<int32_t>(pool, 0xc) != 0)
    {
        block = gptr<void>(field<uint32_t>(pool, 0x10));
        field<int32_t>(pool, 0xc) = field<int32_t>(pool, 0xc) - 1;
        field<uint32_t>(pool, 0x10) = field<uint32_t>(block, 0);
    }
    return block;
}
GA2_END_DISC_NS
