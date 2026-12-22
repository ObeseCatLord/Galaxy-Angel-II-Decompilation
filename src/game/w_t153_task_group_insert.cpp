// t153, game: the node insertion of the CTaskGroup trees (allocation tag "RA:CTaskGroup", common/repalloc.h; see
// w_t66_task_group_trees.cpp). The tree object holds a header node pointer at +4 (header: +4 root, +8 leftmost, +0xc rightmost)
// and the node count at +8; a node is 0x14 bytes: +0 colour (red 0, black 1), +4 parent, +8 left, +0xc right, +0x10 key.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t widen(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void put(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }

    // The new node: 0x14 bytes, 16-byte aligned, default heap (line 0x7b); the key word is stored unless node + 0x10 is null.
    uint32_t newNode(gptr<const uint32_t> key)
    {
        const uint32_t label = at<uint32_t>(kData_Label_TaskGroupTag);
        const uint32_t node = C00022(gptr<void>(kData_Heap_Default), 0x14u, 0x10u, gptr<const char>(label),
                                     gptr<const char>(kData_File_Repalloc_2d8610), 0x7bu)
                                  .addr;
        if (node + 0x10u != 0u)
            put(node, 0x10, word(key.addr, 0));
        return node;
    }
}

// orig zettai 0x27f428, mugen-1 0x29af88, mugen-2 0x280ee8, eigou-1 0x2a7d08, eigou-2 0x29c008; cluster C06114
// descriptive name (CTaskGroup tree, allocation tag RA:CTaskGroup): inserts a node holding *key below `parent` (the STL
// _Rb_tree::_M_insert shape) and rebalances. The node goes to the left when parent is the header, when addLeft (whole
// register) is not 0, or when *key < parent's key (unsigned); else to the right. parent is compared as a whole register
// with the sign-extended header / leftmost / rightmost words. Stores the new node at *out and returns out (whole register).
uint64_t Game_InsertTaskGroupTreeNode_C06114(uint64_t out, gptr<void> tree, uint64_t addLeft, uint64_t parent,
                                             gptr<const uint32_t> key)
{
    const uint32_t self = tree.addr;
    const uint32_t y = static_cast<uint32_t>(parent);
    uint32_t z;
    if (parent == widen(word(self, 4)) || addLeft != 0u || word(key.addr, 0) < word(y, 0x10))
    {
        z = newNode(key);
        put(y, 8, z);
        const uint32_t head = word(self, 4);
        if (parent == widen(head))
        {
            put(y, 4, z);
            put(word(self, 4), 0xC, z);
        }
        else if (parent == widen(word(head, 8)))
            put(head, 8, z);
    }
    else
    {
        z = newNode(key);
        put(y, 0xC, z);
        const uint32_t head = word(self, 4);
        if (parent == widen(word(head, 0xC)))
            put(head, 0xC, z);
    }
    put(z, 0, 0u);
    put(z, 4, y);
    put(z, 8, 0u);
    put(z, 0xC, 0u);

    const uint32_t rootSlot = word(self, 4) + 4u;
    uint32_t root = word(rootSlot, 0);
    uint32_t x = z;
    if (z != root && word(word(z, 4), 0) == 0u)
    {
        uint32_t a0 = word(z, 4); // the red parent of x
        for (;;)
        {
            uint32_t a1 = word(a0, 4); // grandparent
            const uint32_t v1 = word(a1, 8);
            if (a0 == v1)
            {
                const uint32_t uncle = word(a1, 0xC);
                if (uncle != 0u && word(uncle, 0) == 0u)
                {
                    put(a0, 0, 1u);
                    x = a1;
                    put(uncle, 0, 1u);
                    put(a1, 0, 0u);
                }
                else
                {
                    a1 = word(a0, 0xC);
                    if (x != a1)
                        a1 = word(a0, 4);
                    else
                    {
                        // rotate left at the parent
                        put(a0, 0xC, word(a1, 8));
                        const uint32_t inner = word(a1, 8);
                        if (inner != 0u)
                            put(inner, 4, a0);
                        x = a0;
                        put(a1, 4, word(a0, 4));
                        if (a0 == word(rootSlot, 0))
                            put(rootSlot, 0, a1);
                        else
                        {
                            const uint32_t p = word(a0, 4);
                            if (a0 != word(p, 8))
                                put(p, 0xC, a1);
                            else
                                put(p, 8, a1);
                        }
                        put(a1, 8, a0);
                        put(a0, 4, a1);
                        a0 = a1;
                        a1 = word(a0, 4);
                    }
                    // recolour and rotate right at the grandparent
                    put(a0, 0, 1u);
                    a0 = word(a1, 8);
                    put(a1, 0, 0u);
                    put(a1, 8, word(a0, 0xC));
                    const uint32_t inner = word(a0, 0xC);
                    if (inner != 0u)
                        put(inner, 4, a1);
                    put(a0, 4, word(a1, 4));
                    if (a1 == word(rootSlot, 0))
                        put(rootSlot, 0, a0);
                    else
                    {
                        const uint32_t p = word(a1, 4);
                        if (a1 != word(p, 0xC))
                            put(p, 8, a0);
                        else
                            put(p, 0xC, a0);
                    }
                    put(a0, 0xC, a1);
                    put(a1, 4, a0);
                    root = word(rootSlot, 0);
                }
            }
            else
            {
                const uint32_t uncle = v1;
                if (uncle != 0u && word(uncle, 0) == 0u)
                {
                    put(a0, 0, 1u);
                    x = a1;
                    put(uncle, 0, 1u);
                    put(a1, 0, 0u);
                }
                else
                {
                    a1 = word(a0, 8);
                    if (x != a1)
                        a1 = word(a0, 4);
                    else
                    {
                        // rotate right at the parent
                        put(a0, 8, word(a1, 0xC));
                        const uint32_t inner = word(a1, 0xC);
                        if (inner != 0u)
                            put(inner, 4, a0);
                        x = a0;
                        put(a1, 4, word(a0, 4));
                        if (a0 == word(rootSlot, 0))
                            put(rootSlot, 0, a1);
                        else
                        {
                            const uint32_t p = word(a0, 4);
                            if (a0 != word(p, 0xC))
                                put(p, 8, a1);
                            else
                                put(p, 0xC, a1);
                        }
                        put(a1, 0xC, a0);
                        put(a0, 4, a1);
                        a0 = a1;
                        a1 = word(a0, 4);
                    }
                    // recolour and rotate left at the grandparent
                    put(a0, 0, 1u);
                    a0 = word(a1, 0xC);
                    put(a1, 0, 0u);
                    put(a1, 0xC, word(a0, 8));
                    const uint32_t inner = word(a0, 8);
                    if (inner != 0u)
                        put(inner, 4, a1);
                    put(a0, 4, word(a1, 4));
                    if (a1 == word(rootSlot, 0))
                        put(rootSlot, 0, a0);
                    else
                    {
                        const uint32_t p = word(a1, 4);
                        if (a1 != word(p, 8))
                            put(p, 0xC, a0);
                        else
                            put(p, 8, a0);
                    }
                    put(a0, 8, a1);
                    put(a1, 4, a0);
                    root = word(rootSlot, 0);
                }
            }
            if (x == root)
                break;
            a0 = word(x, 4);
            if (word(a0, 0) != 0u)
                break;
        }
    }
    const uint32_t count = word(self, 8);
    put(root, 0, 1u);
    put(static_cast<uint32_t>(out), 0, z);
    put(self, 8, count + 1u);
    return out;
}
GA2_END_DISC_NS
