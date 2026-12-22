// Axl fixed-size memory pool: Free and its game wrapper, Init (N6 group F; complete since 2026-12-21, no fast path). A
// failed assertion prints and breaks like the original, then goes on (include/ga2/assert_trap.h).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00237220, mugen-1 0x00250c80, mugen-2 0x00238cd0, eigou-1 0x0025d980, eigou-2 0x00251cf0; cluster C04826
// AxlFixedMemPool_Free (assert string of the program, line 0x98): returns the block `p` to the pool: the block's first
// word takes the free-list head (pool +0x10), the free count (+0xc) is incremented, and `p` becomes the head. Asserts that
// `p` is a block of the pool. The two loads come before the first store.
void AxlFixedMemPool_Free(gptr<void> pool, gptr<void> p)
{
    if (AxlFixedMemPool_IsBlock(pool, p.addr) == 0u)
        trap::assertionFailed({kData_Str_PoolAssertFormat_fp, kData_Str_PoolAssertFile_fp, 0x98u, kData_Str_PoolFreeFunction_fp,
                               kData_Str_PoolFreeExpression_fp}, kAddr_AxlFixedMemPool_Free + 0x4cu);
    const uint32_t count = field<uint32_t>(pool, 0xc);
    const uint32_t head = field<uint32_t>(pool, 0x10);
    field<uint32_t>(p, 0x0) = head;
    field<uint32_t>(pool, 0xc) = count + 1u;
    field<uint32_t>(pool, 0x10) = p.addr;
}

// orig zettai 0x002030d0, mugen-1 0x0021c800, mugen-2 0x00204b78, eigou-1 0x002294b8, eigou-2 0x0021d870; cluster C04149
// Game wrapper: AxlFixedMemPool_Free of the pool embedded at +0xd4 of the object, with the block passed through (a1).
void Game_FreePoolBlockD4(gptr<void> obj, gptr<void> p)
{
    AxlFixedMemPool_Free(gptr<void>(obj.addr + 0xd4u), p);
}

// orig zettai 0x00236f70, mugen-1 0x002509d0, mugen-2 0x00238a20, eigou-1 0x0025d6d0, eigou-2 0x00251a40; cluster C04822
// AxlFixedMemPool_Init (assert string of the program, lines 0x48..0x4b): sets up a pool object (+0 first block, +4 block
// size, +8 block count, +0xc free count, +0x10 free list head, +0x14 zero) over `mem`, `total` bytes, blocks of `size`
// bytes; the blocks are pushed on the free list in address order (each block's first word links to the previous head).
// With mem == 0 the pool is cleared (+0x14, +0, +4, +8, +0xc). Asserts size >= 4 (unsigned), mem and size multiples of 4
// and total >= size, each on its own; the code goes on after a failed one, down to a divide trap when size is 0.
void AxlFixedMemPool_Init(gptr<void> pool, uint32_t mem, int32_t total, int32_t size)
{
    if (mem == 0u)
    {
        field<uint32_t>(pool, 0x14) = 0;
        field<uint32_t>(pool, 0x0) = 0;
        field<uint32_t>(pool, 0x4) = 0;
        field<uint32_t>(pool, 0x8) = 0;
        field<uint32_t>(pool, 0xc) = 0;
        return;
    }
    const auto failed = [](uint32_t line, uint32_t expression, uint32_t breakOffset) {
        trap::assertionFailed({kData_Str_PoolAssertFormat_fp, kData_Str_PoolAssertFile_fp, line, kData_Str_PoolInitFunction_fp,
                               expression}, kAddr_AxlFixedMemPool_Init + breakOffset);
    };
    if (static_cast<uint32_t>(size) < 4u)
        failed(0x48u, kData_Str_PoolInitExpression48_fp, 0x7cu);
    if ((mem & 3u) != 0u)
        failed(0x49u, kData_Str_PoolInitExpression49_fp, 0xb4u);
    if ((size & 3) != 0)
        failed(0x4au, kData_Str_PoolInitExpression4a_fp, 0xe8u);
    if (total < size)
        failed(0x4bu, kData_Str_PoolInitExpression4b_fp, 0x120u);
    const int32_t count = trap::divLo(total, size);
    field<uint32_t>(pool, 0x0) = mem;
    field<int32_t>(pool, 0x4) = size;
    if (size == 0)
        trap::breakAt(kAddr_AxlFixedMemPool_Init + 0x134u, kAddr_AxlFixedMemPool_Init + 0x130u);
    field<uint32_t>(pool, 0x14) = 0;
    field<uint32_t>(pool, 0x10) = 0;
    field<int32_t>(pool, 0x8) = count;
    if (count > 0)
    {
        uint32_t block = mem;
        int32_t left = count;
        do
        {
            const uint32_t head = field<uint32_t>(pool, 0x10);
            --left;
            field<uint32_t>(gptr<void>(block), 0x0) = head;
            field<uint32_t>(pool, 0x10) = block;
            block += static_cast<uint32_t>(size);
        } while (left != 0);
    }
    const uint32_t blocks = field<uint32_t>(pool, 0x8);
    field<uint32_t>(pool, 0xc) = blocks;
}

GA2_END_DISC_NS
