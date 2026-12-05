// Consistency checks of the common heap (N6, group F, ordinary natives): the block chain and the free block tree.
// Heap object words: +0x20 first block, +0x24 size of the heap area, +0x28 root of the free block tree. A block has a
// 0x10 byte header: +0 the size of the previous block, +4 and +8 the tree links (left, right; low nibble 0 when valid),
// +8 also holds the block type in its low nibble (1 end, 3 free, <4 valid), +0xc the size.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00101e28, mugen-1 0x00101e88, mugen-2 0x00101eb0, eigou-1 0x00101e88, eigou-2 0x00101e88; cluster 20
// Walks the block chain from +0x20: 1 when a block lies before the first block or beyond the heap area, has a type of 4
// or more (word +8 low nibble), or its previous-size word (+0) is not the size of the block before; 0 when the chain
// ends with an end block (type 1) consistently; 0 for a null object. Descriptive name.
uint32_t Common_CheckHeapBlocks(gptr<void> heap)
{
    if (heap.addr == 0u)
        return 0u;
    const uint32_t first = at<uint32_t>(heap.addr + 0x20u);
    uint32_t prevSize = 0;
    uint32_t block = first;
    for (;;)
    {
        if (block < first)
            return 1u;
        if (!(block < first + at<uint32_t>(heap.addr + 0x24u)))
            return 1u;
        if ((at<uint32_t>(block + 8u) & 0xfu) >= 4u)
            return 1u;
        if (at<uint32_t>(block) != prevSize)
            return 1u;
        const uint32_t type = at<uint32_t>(block + 8u) & 0xfu;
        prevSize = at<uint32_t>(block + 0xcu);
        block = block + prevSize + 0x10u;
        if (type == 1u)
            return 0u;
    }
}

// orig zettai 0x00102170, mugen-1 0x001021d0, mugen-2 0x001021f8, eigou-1 0x001021d0, eigou-2 0x001021d0; cluster 21
// Walks the free block tree from the root (+0x28; links +4 left, +8 right, +0 the parent) depth first, left before right:
// returns 0 when every link is valid, else the number of invalid child links of the first node that has one (1 or 2): a
// link is invalid when it is not 16-byte aligned, lies outside the heap area (+0x20, +0x24), or the child's word +0
// is not this node. The root's parent word must be 0 (else 1); an empty tree is 0. `flag` selects a countdown the original
// runs for the depth (a delay loop without effect: not reproduced). Descriptive name.
uint32_t Common_CheckHeapTree(gptr<void> heap, uint32_t flag)
{
    (void)flag;
    uint32_t t0 = at<uint32_t>(heap.addr + 0x28u);
    if (t0 == 0u)
        return 0u;
    if (at<uint32_t>(t0) != 0u)
        return 1u;
    for (;;)
    {
        const uint32_t a3 = at<uint32_t>(t0 + 4u); // left child
        uint32_t bad = 0;
        auto invalid = [&](uint32_t child) -> uint32_t {
            if ((child & 0xfu) != 0u)
                return 1u;
            const uint32_t start = at<uint32_t>(heap.addr + 0x20u);
            if (child < start)
                return 1u;
            if (!(child < start + at<uint32_t>(heap.addr + 0x24u)))
                return 1u;
            return at<uint32_t>(child) != t0 ? 1u : 0u;
        };
        if (a3 != 0u)
            bad = invalid(a3);
        const uint32_t a2 = at<uint32_t>(t0 + 8u); // right child
        if (a2 != 0u)
            bad += invalid(a2);
        if (bad != 0u)
            return bad;
        if (a3 != 0u)
        {
            t0 = a3;
            continue;
        }
        if (a2 != 0u)
        {
            t0 = a2;
            continue;
        }
        uint32_t parent = at<uint32_t>(t0);
        for (;;)
        {
            if (parent == 0u)
                return 0u;
            const uint32_t left = at<uint32_t>(parent + 4u);
            const uint32_t came = t0;
            t0 = parent;
            if (left != came)
            {
                parent = at<uint32_t>(parent);
                continue;
            }
            const uint32_t right = at<uint32_t>(t0 + 8u);
            if (right == 0u)
            {
                parent = at<uint32_t>(t0);
                continue;
            }
            t0 = right;
            break;
        }
    }
}

GA2_END_DISC_NS
