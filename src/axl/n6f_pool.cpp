// Axl fixed-size memory pool: Free and its game wrapper (N6, fast-path natives, group F). The original asserts (C05648,
// then `break`) on a block address that is not a block of the pool: those calls are declined.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // Would AxlFixedMemPool_Free assert (or touch a non-RAM address) for this pool and block? Reads only.
    bool freeDeclines(uint32_t pool, uint32_t p)
    {
        if (Ps2IsSpecialAddress(pool) || Ps2IsSpecialAddress(pool + 0x13u) || Ps2IsSpecialAddress(p) || Ps2IsSpecialAddress(p + 3u))
            return true; // UNVERIFIED: not RAM
        return AxlFixedMemPool_IsBlock(gptr<void>(pool), p) == 0u; // UNVERIFIED: the assert (not a block of the pool)
    }

    // The effects of the original after the check: the block's first word takes the free-list head (+0x10), the free
    // count (+0xc) grows, the block becomes the free-list head. The two loads come before the first store.
    void freeBody(uint32_t pool, uint32_t p)
    {
        const int32_t count = field<int32_t>(gptr<void>(pool), 0xc);
        const uint32_t head = field<uint32_t>(gptr<void>(pool), 0x10);
        field<uint32_t>(gptr<void>(p), 0x0) = head;
        field<int32_t>(gptr<void>(pool), 0xc) = static_cast<int32_t>(static_cast<uint32_t>(count) + 1u);
        field<uint32_t>(gptr<void>(pool), 0x10) = p;
    }
} // namespace

// orig zettai 0x00237220, mugen-1 0x00250c80, mugen-2 0x00238cd0, eigou-1 0x0025d980, eigou-2 0x00251cf0; cluster 4826
// AxlFixedMemPool_Free (assert string of the program, line 0x98): returns the block `p` to the pool: the block's first
// word takes the free-list head (pool +0x10), the free count (+0xc) is incremented, and `p` becomes the head.
// Decline condition: AxlFixedMemPool_IsBlock(pool, p) is false (the assert). Hoisting: nothing is written before the
// check (it reads pool +0..+8 and p only), so the check is made at entry; a non-RAM address also declines.
void AxlFixedMemPool_Free(gptr<void> pool, gptr<void> p)
{
    if (freeDeclines(pool.addr, p.addr))
        ::ga2::decline("assert C05648"); // UNVERIFIED: the assert
    freeBody(pool.addr, p.addr);
}

// orig zettai 0x002030d0, mugen-1 0x0021c800, mugen-2 0x00204b78, eigou-1 0x002294b8, eigou-2 0x0021d870; cluster 4149
// Game wrapper: AxlFixedMemPool_Free of the pool embedded at +0xd4 of the object, with the block passed through (a1).
// Decline condition and hoisting: those of AxlFixedMemPool_Free (called through its predicate and body, same file).
void Game_FreePoolBlockD4(gptr<void> obj, gptr<void> p)
{
    if (freeDeclines(obj.addr + 0xd4u, p.addr))
        ::ga2::decline("assert C05648"); // UNVERIFIED: the assert of AxlFixedMemPool_Free
    freeBody(obj.addr + 0xd4u, p.addr);
}

// orig zettai 0x00236f70, mugen-1 0x002509d0, mugen-2 0x00238a20, eigou-1 0x0025d6d0, eigou-2 0x00251a40; cluster 4822
// AxlFixedMemPool_Init (assert string of the program, lines 0x48..0x4b): sets up a pool object (+0 first block, +4 block
// size, +8 block count, +0xc free count, +0x10 free list head, +0x14 zero) over `mem`, `total` bytes, blocks of `size`
// bytes; the blocks are pushed on the free list in address order (each block's first word links to the previous head).
// With mem == 0 the pool is cleared (+0x14, +0, +4, +8, +0xc). Arguments are compared as the 64-bit registers they are
// (sign-extended ints). Decline conditions (asserts, UNVERIFIED), all decided from the arguments alone, so nothing needs
// hoisting: mem != 0 and any of: size < 4 (unsigned), mem & 3, size & 3, total < size (signed). (The original's divide
// trap, size == 0, is unreachable after the size < 4 test.) The stores and loads of the free-list build follow the
// original's order literally, since the pool object and the memory may alias; non-RAM addresses decline.
void AxlFixedMemPool_Init(gptr<void> pool, uint32_t mem, int32_t total, int32_t size)
{
    if (Ps2IsSpecialAddress(pool.addr) || Ps2IsSpecialAddress(pool.addr + 0x17u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (mem == 0u)
    {
        field<uint32_t>(pool, 0x14) = 0;
        field<uint32_t>(pool, 0x0) = 0;
        field<uint32_t>(pool, 0x4) = 0;
        field<uint32_t>(pool, 0x8) = 0;
        field<uint32_t>(pool, 0xc) = 0;
        return;
    }
    const int64_t s1 = size;
    const int64_t s3 = total;
    if (static_cast<uint64_t>(s1) < 4u || (mem & 3u) != 0u || (s1 & 3) != 0 || s3 < s1)
        ::ga2::decline("assert C05648"); // UNVERIFIED: the asserts of AxlFixedMemPool_Init
    const int32_t count = size == -1 ? static_cast<int32_t>(0u - static_cast<uint32_t>(total)) : total / size; // LO of div
    if (count > 0 && (Ps2IsSpecialAddress(mem) || Ps2IsSpecialAddress(mem + static_cast<uint32_t>(count - 1) * static_cast<uint32_t>(size) + 3u)))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    field<uint32_t>(pool, 0x0) = mem;
    field<int32_t>(pool, 0x4) = size;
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
