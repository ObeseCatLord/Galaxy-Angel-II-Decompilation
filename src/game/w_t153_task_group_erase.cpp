// t153, game: range erase of the CTaskGroup trees (allocation tag "RA:CTaskGroup", common/repalloc.h; node and header layout as
// in w_t153_task_group_insert.cpp: +0 colour (red 0, black 1), +4 parent, +8 left, +0xc right).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void put(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }

    void freeNode(uint32_t node)
    {
        C00024(gptr<void>(kData_Heap_Default), gptr<void>(node), kData_File_Repalloc_2d8610, 0x86u);
    }

    // Unlinks the node z from the tree whose root / leftmost / rightmost words are at the given addresses and rebalances (the STL
    // _Rb_tree_rebalance_for_erase shape). The node to release is z itself.
    void unlink(uint32_t z, uint32_t rootSlot, uint32_t leftSlot, uint32_t rightSlot)
    {
        uint32_t y = z;
        uint32_t x;      // the node that moves up (may be null)
        uint32_t parent; // its parent
        uint32_t removedColor;
        if (word(y, 8) == 0u)
            x = word(y, 0xC);
        else
        {
            x = word(y, 8);
            const uint32_t right = word(y, 0xC);
            if (right != 0u)
            {
                y = right;
                uint32_t step = word(y, 8);
                if (step != 0u)
                {
                    y = step;
                    step = word(y, 8);
                    while (step != 0u)
                    {
                        y = step;
                        step = word(y, 8);
                    }
                }
                x = word(y, 0xC);
            }
        }

        if (y != z)
        {
            // y, the successor of z, takes z's place
            put(word(z, 8), 4, y);
            put(y, 8, word(z, 8));
            if (y == word(z, 0xC))
                parent = y;
            else
            {
                parent = word(y, 4);
                uint32_t up = parent;
                if (x != 0u)
                {
                    put(x, 4, parent);
                    up = word(y, 4);
                }
                put(up, 8, x);
                put(y, 0xC, word(z, 0xC));
                put(word(z, 0xC), 4, y);
            }
            if (word(rootSlot, 0) != z)
            {
                const uint32_t p = word(z, 4);
                if (word(p, 8) != z)
                    put(p, 0xC, y);
                else
                    put(p, 8, y);
            }
            else
                put(rootSlot, 0, y);
            const uint32_t yColor = word(y, 0);
            const uint32_t zColor = word(z, 0);
            const uint32_t zParent = word(z, 4);
            put(y, 0, zColor);
            put(y, 4, zParent);
            put(z, 0, yColor);
            removedColor = word(z, 0);
        }
        else
        {
            parent = word(y, 4);
            if (x != 0u)
                put(x, 4, parent);
            if (word(rootSlot, 0) != y)
            {
                const uint32_t p = word(y, 4);
                if (word(p, 8) != y)
                    put(p, 0xC, x);
                else
                    put(p, 8, x);
            }
            else
                put(rootSlot, 0, x);

            if (word(leftSlot, 0) == z)
            {
                if (word(z, 0xC) == 0u)
                    put(leftSlot, 0, word(z, 4));
                else
                {
                    uint32_t m = x;
                    for (uint32_t step = word(x, 8); step != 0u; step = word(m, 8))
                        m = step;
                    put(leftSlot, 0, m);
                }
            }
            if (word(rightSlot, 0) == z)
            {
                if (word(z, 8) == 0u)
                    put(rightSlot, 0, word(z, 4));
                else
                {
                    uint32_t m = x;
                    for (uint32_t step = word(x, 0xC); step != 0u; step = word(m, 0xC))
                        m = step;
                    put(rightSlot, 0, m);
                }
            }
            removedColor = word(z, 0);
        }

        if (removedColor == 0u)
            return;

        while (x != word(rootSlot, 0) && (x == 0u || word(x, 0) == 1u))
        {
            uint32_t w = word(parent, 8);
            if (x == w)
            {
                w = word(parent, 0xC);
                uint32_t inner; // w->left
                if (word(w, 0) == 0u)
                {
                    const uint32_t wl = word(w, 8);
                    put(w, 0, 1u);
                    put(parent, 0xC, wl);
                    put(parent, 0, 0u);
                    const uint32_t child = word(w, 8);
                    if (child != 0u)
                        put(child, 4, parent);
                    put(w, 4, word(parent, 4));
                    if (parent == word(rootSlot, 0))
                        put(rootSlot, 0, w);
                    else
                    {
                        const uint32_t p = word(parent, 4);
                        if (parent != word(p, 8))
                            put(p, 0xC, w);
                        else
                            put(p, 8, w);
                    }
                    put(w, 8, parent);
                    put(parent, 4, w);
                    w = word(parent, 0xC);
                }
                inner = word(w, 8);
                uint32_t outer; // w->right
                bool blackChildren = false;
                if (inner == 0u || word(inner, 0) == 1u)
                {
                    outer = word(w, 0xC);
                    blackChildren = outer == 0u || word(outer, 0) == 1u;
                }
                else
                    outer = word(w, 0xC);
                if (blackChildren)
                {
                    const uint32_t up = parent;
                    put(w, 0, 0u);
                    x = up;
                    parent = word(up, 4);
                    continue;
                }
                if (outer == 0u || word(outer, 0) == 1u)
                {
                    // rotate right at the sibling
                    if (inner != 0u)
                        put(inner, 0, 1u);
                    const uint32_t ir = word(inner, 0xC);
                    put(w, 0, 0u);
                    put(w, 8, ir);
                    const uint32_t moved = word(inner, 0xC);
                    if (moved != 0u)
                        put(moved, 4, w);
                    put(inner, 4, word(w, 4));
                    if (w == word(rootSlot, 0))
                        put(rootSlot, 0, inner);
                    else
                    {
                        const uint32_t p = word(w, 4);
                        if (w != word(p, 0xC))
                            put(p, 8, inner);
                        else
                            put(p, 0xC, inner);
                    }
                    put(inner, 0xC, w);
                    put(w, 4, inner);
                    w = word(parent, 0xC);
                    outer = word(w, 0xC);
                }
                const uint32_t parentColor = word(parent, 0);
                put(w, 0, parentColor);
                put(parent, 0, 1u);
                if (outer != 0u)
                    put(outer, 0, 1u);
                // rotate left at the parent
                put(parent, 0xC, word(w, 8));
                const uint32_t child = word(w, 8);
                if (child != 0u)
                    put(child, 4, parent);
                put(w, 4, word(parent, 4));
                if (parent == word(rootSlot, 0))
                    put(rootSlot, 0, w);
                else
                {
                    const uint32_t p = word(parent, 4);
                    if (parent != word(p, 8))
                        put(p, 0xC, w);
                    else
                        put(p, 8, w);
                }
                put(w, 8, parent);
                put(parent, 4, w);
                break;
            }

            // the mirrored side: x is the right child
            const uint32_t sibling = w; // parent->left as first read
            if (word(w, 0) == 0u)
            {
                const uint32_t wr = word(w, 0xC);
                put(w, 0, 1u);
                put(parent, 8, wr);
                put(parent, 0, 0u);
                const uint32_t child = word(w, 0xC);
                if (child != 0u)
                    put(child, 4, parent);
                put(w, 4, word(parent, 4));
                if (parent == word(rootSlot, 0))
                    put(rootSlot, 0, w);
                else
                {
                    const uint32_t p = word(parent, 4);
                    if (parent != word(p, 0xC))
                        put(p, 8, w);
                    else
                        put(p, 0xC, w);
                }
                put(sibling, 0xC, parent);
                put(parent, 4, sibling);
                w = word(parent, 8);
            }
            const uint32_t inner = word(w, 0xC); // w->right
            uint32_t outer = 0u;                 // w->left
            bool blackChildren = false;
            if (inner == 0u || word(inner, 0) == 1u)
            {
                outer = word(w, 8);
                blackChildren = outer == 0u || word(outer, 0) == 1u;
            }
            else
                outer = word(w, 8);
            if (blackChildren)
            {
                const uint32_t up = parent;
                put(w, 0, 0u);
                x = up;
                parent = word(up, 4);
                continue;
            }
            if (outer == 0u || word(outer, 0) == 1u)
            {
                // rotate left at the sibling
                if (inner != 0u)
                    put(inner, 0, 1u);
                const uint32_t il = word(inner, 8);
                put(w, 0, 0u);
                put(w, 0xC, il);
                const uint32_t moved = word(inner, 8);
                if (moved != 0u)
                    put(moved, 4, w);
                put(inner, 4, word(w, 4));
                if (w == word(rootSlot, 0))
                    put(rootSlot, 0, inner);
                else
                {
                    const uint32_t p = word(w, 4);
                    if (w != word(p, 8))
                        put(p, 0xC, inner);
                    else
                        put(p, 8, inner);
                }
                put(inner, 8, w);
                put(w, 4, inner);
                w = word(parent, 8);
                outer = word(w, 8);
            }
            const uint32_t parentColor = word(parent, 0);
            put(w, 0, parentColor);
            put(parent, 0, 1u);
            if (outer != 0u)
                put(outer, 0, 1u);
            // rotate right at the parent
            w = word(parent, 8);
            put(parent, 8, word(w, 0xC));
            const uint32_t child = word(w, 0xC);
            if (child != 0u)
                put(child, 4, parent);
            put(w, 4, word(parent, 4));
            if (parent == word(rootSlot, 0))
                put(rootSlot, 0, w);
            else
            {
                const uint32_t p = word(parent, 4);
                if (parent != word(p, 0xC))
                    put(p, 8, w);
                else
                    put(p, 0xC, w);
            }
            put(w, 0xC, parent);
            put(parent, 4, w);
            break;
        }
        if (x != 0u)
            put(x, 0, 1u);
    }
}

// orig zettai 0x27f7a0, mugen-1 0x29b300, mugen-2 0x281260, eigou-1 0x2a8080, eigou-2 0x29c380; cluster C06115
// descriptive name (CTaskGroup tree, allocation tag RA:CTaskGroup): erases the nodes [*first, *last) (the STL
// _Rb_tree::erase(first, last) shape; the iterators are the caller's node words). When the range is the whole tree
// (*first == leftmost and *last == header) a non-empty tree is released node by node (C06121 for each right subtree, C00024
// for the left chain) and the header reset. Otherwise *first is advanced in place to the successor before each erased node is
// unlinked, rebalanced and released, and the count decremented, until *first == *last.
void Game_EraseTaskGroupTreeRange_C06115(gptr<void> tree, gptr<uint32_t> first, gptr<const uint32_t> last)
{
    const uint32_t self = tree.addr;
    const uint32_t entryHeader = word(self, 4);
    uint32_t node = word(first.addr, 0);
    const uint32_t begin = word(entryHeader, 8);
    if (node == begin && word(last.addr, 0) == entryHeader)
    {
        if (word(self, 8) == 0u)
            return;
        uint32_t cur = word(entryHeader, 4);
        if (cur != 0u)
        {
            do
            {
                C06121(tree, gptr<void>(word(cur, 0xC)));
                const uint32_t next = word(cur, 8);
                freeNode(cur);
                cur = next;
            } while (cur != 0u);
        }
        const uint32_t header = word(self, 4);
        put(header, 8, header);
        put(self, 8, 0u);
        put(word(self, 4), 4, 0u);
        const uint32_t again = word(self, 4);
        put(again, 0xC, again);
        return;
    }
    if (node == word(last.addr, 0))
        return;
    do
    {
        const uint32_t header = word(self, 4);
        const uint32_t old = node;
        // advance the caller's iterator to the successor
        const uint32_t right = word(node, 0xC);
        if (right != 0u)
        {
            put(first.addr, 0, right);
            if (word(right, 8) != 0u)
            {
                uint32_t left;
                do
                {
                    left = word(word(first.addr, 0), 8);
                    put(first.addr, 0, left);
                } while (word(left, 8) != 0u);
            }
        }
        else
        {
            uint32_t up = word(node, 4);
            uint32_t cur = node;
            if (cur == word(up, 0xC))
            {
                put(first.addr, 0, up);
                for (;;)
                {
                    cur = up;
                    up = word(up, 4);
                    if (cur != word(up, 0xC))
                        break;
                    put(first.addr, 0, up);
                }
            }
            if (word(cur, 0xC) != up)
                put(first.addr, 0, up);
        }
        unlink(old, header + 4u, header + 8u, header + 0xCu);
        freeNode(old);
        const uint32_t count = word(self, 8);
        node = word(first.addr, 0);
        const uint32_t end = word(last.addr, 0);
        put(self, 8, count - 1u);
        if (node == end)
            break;
    } while (true);
}
GA2_END_DISC_NS
