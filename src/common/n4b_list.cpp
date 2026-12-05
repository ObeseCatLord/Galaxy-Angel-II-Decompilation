// A binary tree of blocks keyed on size and a three-list queue of the common library (N4, group B). The classes are not
// decompiled; members are named by offset and the descriptions say what the code does.
//
// Size tree (pool object `self`, block `item`): the block's size word is at +0xc and its flag word at +8 (low nibble 2 =
// removed, 3 = in the tree); the tree links live in a 0x10 byte header at item + 0x10: +0 parent, +4 left (smaller),
// +8 right, +0xc the size copy. self: +0x28 root, +0x3c sum of sizes, +0x40 sum of (size + 0x10), +0x44 largest size,
// +0x48 block count.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00100ab0, mugen-1 0x00100b10, mugen-2 0x00100b38, eigou-1 0x00100b10, eigou-2 0x00100b10; cluster 8
// Removes a block from the size tree: counters updated, the node unlinked (a node with two children is replaced by its
// right subtree and the left subtree hung under the right subtree's leftmost node), then the largest size (+0x44) is
// recomputed from the rightmost node (0 when the tree is empty). The original's value in v0 at return is not defined.
void Common_SizeTreeRemove(gptr<void> self, gptr<void> item)
{
    const uint32_t it = item.addr;
    const uint32_t node = it + 0x10u;
    uint32_t a2 = at<uint32_t>(it + 0xcu);
    uint32_t v0 = field<uint32_t>(self, 0x3c);
    uint32_t a0 = field<uint32_t>(self, 0x40);
    v0 = v0 - a2;
    a2 = at<uint32_t>(node);
    field<uint32_t>(self, 0x3c) = v0;
    uint32_t v1 = field<uint32_t>(self, 0x48);
    v0 = at<uint32_t>(it + 0xcu);
    v1 = v1 - 1u;
    const uint32_t left = at<uint32_t>(node + 4u);
    v0 = v0 + 0x10u;
    field<uint32_t>(self, 0x48) = v1;
    a0 = a0 - v0;
    field<uint32_t>(self, 0x40) = a0;
    v0 = at<uint32_t>(it + 8u);
    v0 = (v0 & 0xfffffff0u) | 2u;
    at<uint32_t>(it + 8u) = v0; // the delay slot of the branch on `left`
    const uint32_t parent = a2;
    if (left == 0u)
    {
        const uint32_t right = at<uint32_t>(node + 8u);
        if (right == 0u)
        {
            // a leaf
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = 0u;
            }
            else if (at<uint32_t>(parent + 4u) != node)
            {
                at<uint32_t>(parent + 8u) = 0u;
            }
            else
            {
                at<uint32_t>(parent + 4u) = 0u;
            }
        }
        else
        {
            // only a right child
            at<uint32_t>(right) = parent;
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = at<uint32_t>(node + 8u);
            }
            else
            {
                const uint32_t pl = at<uint32_t>(parent + 4u);
                v0 = at<uint32_t>(node + 8u);
                if (pl != node)
                    at<uint32_t>(parent + 8u) = v0;
                else
                    at<uint32_t>(parent + 4u) = v0;
            }
        }
    }
    else
    {
        const uint32_t right = at<uint32_t>(node + 8u);
        if (right == 0u)
        {
            // only a left child
            at<uint32_t>(left) = parent;
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = at<uint32_t>(node + 4u);
            }
            else
            {
                const uint32_t pl = at<uint32_t>(parent + 4u);
                v0 = at<uint32_t>(node + 4u);
                if (pl != node)
                    at<uint32_t>(parent + 8u) = v0;
                else
                    at<uint32_t>(parent + 4u) = v0;
            }
        }
        else
        {
            // two children: the left subtree goes under the leftmost node of the right subtree
            a0 = at<uint32_t>(right + 4u);
            v1 = right;
            if (a0 == 0u)
            {
                at<uint32_t>(right + 4u) = left;
            }
            else
            {
                do
                {
                    v1 = a0;
                    v0 = at<uint32_t>(v1 + 4u);
                    a0 = v0;
                } while (v0 != 0u);
                at<uint32_t>(v1 + 4u) = left;
            }
            v0 = at<uint32_t>(node + 4u);
            at<uint32_t>(v0) = v1;
            v1 = at<uint32_t>(node + 8u);
            at<uint32_t>(v1) = parent;
            if (parent == 0u)
            {
                field<uint32_t>(self, 0x28) = at<uint32_t>(node + 8u);
            }
            else
            {
                v0 = at<uint32_t>(parent + 4u);
                const uint32_t r = at<uint32_t>(node + 8u);
                if (v0 != node)
                    at<uint32_t>(parent + 8u) = r;
                else
                    at<uint32_t>(parent + 4u) = r;
            }
        }
    }
    // the largest size: the rightmost node of the tree
    const uint32_t root = field<uint32_t>(self, 0x28);
    if (root == 0u)
    {
        field<uint32_t>(self, 0x44) = 0u;
        return;
    }
    v1 = root;
    a0 = at<uint32_t>(v1 + 8u);
    if (a0 != 0u)
    {
        do
        {
            v1 = a0;
            v0 = at<uint32_t>(v1 + 8u);
            a0 = v0;
        } while (v0 != 0u);
    }
    field<uint32_t>(self, 0x44) = at<uint32_t>(v1 + 0xcu);
}

// orig zettai 0x00100c30, mugen-1 0x00100c90, mugen-2 0x00100cb8, eigou-1 0x00100c90, eigou-2 0x00100c90; cluster 9
// Inserts a block into the size tree: low nibble of its flag word 3 and the top byte cleared, counters updated (largest
// size raised when exceeded), its header initialised (no children, size copy at +0xc), then it is hung under the node
// found by descending by size (a smaller size goes left, a larger right, an equal size by comparing the addresses).
// The original's value in v0 at return is not defined.
void Common_SizeTreeInsert(gptr<void> self, gptr<void> item)
{
    const uint32_t it = item.addr;
    uint32_t v0 = at<uint32_t>(it + 8u);
    v0 = (v0 & 0xfffffff0u) | 3u;
    v0 = v0 & 0x00ffffffu;
    at<uint32_t>(it + 8u) = v0;
    uint32_t v1 = field<uint32_t>(self, 0x48);
    uint32_t a0 = field<uint32_t>(self, 0x3c);
    v1 = v1 + 1u;
    uint32_t a1 = field<uint32_t>(self, 0x40);
    field<uint32_t>(self, 0x48) = v1;
    const uint32_t a2 = field<uint32_t>(self, 0x44);
    v0 = at<uint32_t>(it + 0xcu);
    a0 = a0 + v0;
    field<uint32_t>(self, 0x3c) = a0;
    v0 = at<uint32_t>(it + 0xcu);
    v0 = v0 + 0x10u;
    a1 = a1 + v0;
    field<uint32_t>(self, 0x40) = a1;
    v0 = at<uint32_t>(it + 0xcu);
    const uint32_t node = it + 0x10u;
    if (a2 < v0)
    {
        field<uint32_t>(self, 0x44) = v0;
        v0 = at<uint32_t>(it + 0xcu);
    }
    at<uint32_t>(node + 4u) = 0u;
    at<uint32_t>(node + 8u) = 0u;
    at<uint32_t>(node + 0xcu) = v0;
    v0 = field<uint32_t>(self, 0x28);
    if (v0 == 0u)
    {
        at<uint32_t>(node) = 0u;
        field<uint32_t>(self, 0x28) = node;
        return;
    }
    const uint32_t size = at<uint32_t>(it + 0xcu);
    uint32_t cur = v0;
    for (;;)
    {
        v1 = at<uint32_t>(cur + 0xcu);
        bool goLeft;
        if (size < v1)
            goLeft = true;
        else if (v1 < size)
            goLeft = false;
        else
            goLeft = node < cur; // equal sizes: by address
        if (goLeft)
        {
            v0 = at<uint32_t>(cur + 4u);
            if (v0 == 0u)
            {
                at<uint32_t>(cur + 4u) = node;
                at<uint32_t>(node) = cur;
                return;
            }
        }
        else
        {
            v0 = at<uint32_t>(cur + 8u);
            if (v0 == 0u)
            {
                at<uint32_t>(cur + 8u) = node;
                at<uint32_t>(node) = cur;
                return;
            }
        }
        cur = v0;
    }
}

// orig zettai 0x00117da8, mugen-1 0x00117ec0, mugen-2 0x00117e28, eigou-1 0x00117ec0, eigou-2 0x00117ec0; cluster 425
// Links an entry (`link`, the second and third words of an object that starts 4 bytes lower) into one of two circular
// lists of self (a sentinel's word 0 is the next entry, word 1 the previous): the one at +0x30 (sentinel self + 0x30,
// last-entry word at +0x34) or the one at +0x38 (sentinel self + 0x38, last-entry word at +0x3c).
//   - object word +0x14 set: at the front of the +0x30 list;
//   - else object word +0x18 set: at the end of the +0x38 list;
//   - else entry word +0xc clear: at the end of the +0x30 list;
//   - else by the float at link +8: -1.0 at the front of the +0x38 list, otherwise before the first entry of that list
//     whose float is not smaller or whose object word +0x18 is set, else at its end.
void Common_QueueInsert(gptr<void> self, gptr<void> link)
{
    const uint32_t a1 = link.addr;
    const uint32_t base = a1 - 4u;
    const uint32_t a2 = self.addr;
    uint32_t v0 = at<uint32_t>(base + 0x14u);
    uint32_t v1;
    uint32_t a0;
    if (v0 != 0u)
    {
        a0 = at<uint32_t>(a2 + 0x30u);
        v1 = a2 + 0x30u;
        goto front;
    }
    v0 = at<uint32_t>(base + 0x18u);
    if (v0 != 0u)
    {
        v1 = a2 + 0x38u;
        v0 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(a1) = v1;
        at<uint32_t>(a1 + 4u) = v0;
        v1 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(v1) = a1;
        at<uint32_t>(a2 + 0x3cu) = a1;
        return;
    }
    v0 = at<uint32_t>(a1 + 0xcu);
    if (v0 == 0u)
    {
        v0 = at<uint32_t>(a2 + 0x34u);
        v1 = a2 + 0x30u;
        at<uint32_t>(a1) = v1;
        at<uint32_t>(a1 + 4u) = v0;
        v1 = at<uint32_t>(a2 + 0x34u);
        at<uint32_t>(v1) = a1;
        at<uint32_t>(a2 + 0x34u) = a1;
        return;
    }
    {
        const float f1 = at<float>(a1 + 8u);
        const float f0 = ::ga2::floatFromBits(0xbf800000u);
        const uint32_t a3 = a2 + 0x38u;
        if (f1 == f0)
        {
            a0 = at<uint32_t>(a2 + 0x38u);
            v1 = a2 + 0x38u;
            goto front;
        }
        a0 = at<uint32_t>(a2 + 0x38u);
        while (a0 != a3)
        {
            const float g0 = at<float>(a0 + 8u);
            if (g0 <= f1)
                goto before;
            v0 = at<uint32_t>(a0 + 0x14u); // word +0x18 of the object that starts at a0 - 4
            if (v0 != 0u)
                goto before;
            a0 = at<uint32_t>(a0);
        }
        v1 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(a1) = a3;
        at<uint32_t>(a1 + 4u) = v1;
        v0 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(v0) = a1;
        at<uint32_t>(a2 + 0x3cu) = a1;
        return;
    }
before:
    v1 = at<uint32_t>(a0 + 4u);
    at<uint32_t>(a1) = a0;
    at<uint32_t>(a1 + 4u) = v1;
    v0 = at<uint32_t>(a0 + 4u);
    at<uint32_t>(v0) = a1;
    at<uint32_t>(a0 + 4u) = a1;
    return;
front:
    at<uint32_t>(a1 + 4u) = v1;
    at<uint32_t>(a1) = a0;
    v0 = at<uint32_t>(v1);
    at<uint32_t>(v0 + 4u) = a1;
    at<uint32_t>(v1) = a1;
}
GA2_END_DISC_NS
