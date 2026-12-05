// Free block search of the common heap (N6, fast-path natives, group F). The originals divide by the alignment (`divu` with a
// `break 0, 7` check): an alignment of 0 is declined. Heap object words: +0x20 first block, +0x24 area size, +0x28 root of
// the free block tree (block links +4 and +8, parent +0, size +0xc, type in the low nibble of +8: 1 end, 3 free).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // A load of a heap word: a non-RAM address declines (no effect has happened yet at any load).
    inline uint32_t rd(uint32_t address)
    {
        if (Ps2IsSpecialAddress(address))
            ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
        return at<uint32_t>(address);
    }

    // The tree search shared by C00006 and C00007: `primary` is the link (+4 or +8) the two descents of the original read.
    // Never called with align == 0 (the divide trap): the callers decline first.
    template <uint32_t primary>
    uint32_t heapFind(uint32_t heap, uint32_t size, uint32_t align)
    {
        uint32_t t0 = 0, t1 = 0, a0, a3, v0;
        a0 = rd(heap + 0x28u);
        if (a0 == 0u)
            return 0u;
        a3 = rd(a0 + 0xcu);
        v0 = ((a0 + align - 1u) / align) * align - a0 + size;
        if (a3 < v0)
            goto L660;
        t0 = a0;
        v0 = rd(t0 + primary);
        goto L688;
    L660:
        if (t0 != 0u)
            return t0 - 0x10u;
        v0 = rd(a0 + 8u);
        if (v0 != 0u)
        {
            a0 = v0;
            goto L694;
        }
        if (a3 < size)
            goto L6dc;
        v0 = rd(a0 + 4u);
        t1 = 1;
    L688:
        if (v0 == 0u)
            goto L6dc;
        a0 = v0;
    L694:
        a3 = rd(a0 + 0xcu);
        v0 = ((a0 + align - 1u) / align) * align - a0 + size;
        if (a3 < v0)
            goto L660;
        t0 = a0;
        v0 = rd(a0 + primary);
        if (v0 != 0u)
        {
            a0 = v0;
            goto L694;
        }
    L6dc:
        if (t0 != 0u)
            return t0 - 0x10u;
        // no tree node fits: scan the block chain for a free block (type 3) that does
        {
            const uint32_t first = rd(heap + 0x20u);
            if (first == 0u)
                return 0u;
            uint32_t block = first;
            for (;;)
            {
                const uint32_t head = rd(block + 8u);
                if ((head & 0xfu) == 1u)
                    return 0u;
                uint32_t blockSize = rd(block + 0xcu);
                if ((head & 0xfu) == 3u)
                {
                    const uint32_t need = ((block + align + 0xfu) / align) * align - block - 0x10u + size;
                    if (!(blockSize < need))
                    {
                        if (t1 != 0u)
                            return block; // after the tree search found a node too small: no consistency check
                        Common_CheckHeapBlocks(gptr<void>(heap));
                        Common_CheckHeapTree(gptr<void>(heap), 1u);
                        return block;
                    }
                }
                block = block + blockSize + 0x10u;
            }
        }
    }
} // namespace

// orig zettai 0x001005f0, mugen-1 0x00100650, mugen-2 0x00100678, eigou-1 0x00100650, eigou-2 0x00100650; cluster 6
// Finds a free block of `size` bytes aligned to `align` in the heap: first the tree (root +0x28): a node fits when its size
// (+0xc) is at least (align-rounded address - address) + size; the search keeps the last fitting node on its way down the
// +4 links (and tries the +8 link when a node does not fit and no node fitted yet) and returns that node - 0x10; when
// no node fits it scans the block chain from +0x20 for a free block (type 3) whose size is at least (align-rounded
// (address + 0xf) - address - 0x10) + size and returns its address (0 at the end block). When the tree walk had found a node that was too small
// (flag t1), the scan returns without further work; otherwise the heap is checked (Common_CheckHeapBlocks, then
// Common_CheckHeapTree) before the address is returned. Descriptive name.
// Decline condition: align == 0 (the divide trap `break 0, 7`; UNVERIFIED), tested at entry: the original has no write
// before any of its divisions (its only effects are the two check calls at the very end, which do not write), so there is
// nothing to hoist. A non-RAM block address also declines (before any effect).
uint32_t Common_HeapFindBlockA(gptr<void> heap, uint32_t size, uint32_t align)
{
    if (align == 0u || Ps2IsSpecialAddress(heap.addr + 0x28u))
        ::ga2::decline("divide trap (break 7) or pointer not RAM"); // UNVERIFIED: the divide-by-zero trap, or not RAM
    return heapFind<4u>(heap.addr, size, align);
}

// orig zettai 0x00100850, mugen-1 0x001008b0, mugen-2 0x001008d8, eigou-1 0x001008b0, eigou-2 0x001008b0; cluster 7
// The twin of Common_HeapFindBlockA: the same search with the two descents of the original reading the +8 link where
// the first reads +4 (its other sites are identical). Declines like it.
uint32_t Common_HeapFindBlockB(gptr<void> heap, uint32_t size, uint32_t align)
{
    if (align == 0u || Ps2IsSpecialAddress(heap.addr + 0x28u))
        ::ga2::decline("divide trap (break 7) or pointer not RAM"); // UNVERIFIED: the divide-by-zero trap, or not RAM
    return heapFind<8u>(heap.addr, size, align);
}

GA2_END_DISC_NS
