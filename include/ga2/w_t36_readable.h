#pragma once
// Readable (plain C++) bodies shared by the t36 natives: vector insertion/growth and red-black tree insertion over guest
// memory, as the std::vector / std::map templates of the game's STL (SGI/libstdc++ style, "RA_*" repalloc containers)
// compile to. Each native uses these when it is called from C++; the guest-entry path of the same function keeps the
// stock register and frame state. Callers pass the allocator and the element copy routines as callables.
#include "ga2/guest.h"

#include <cstdint>

namespace ga2::t36::rd
{
    inline uint32_t ld32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
    inline void st32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }

    // Copies `bytes` (a multiple of 4) from src to dst; overlapping ranges behave like memmove.
    inline void moveBytes(uint32_t dst, uint32_t src, uint32_t bytes)
    {
        if (dst <= src)
            for (uint32_t o = 0; o < bytes; o += 4u)
                st32(dst + o, ld32(src + o));
        else
            for (uint32_t o = bytes; o > 0; o -= 4u)
                st32(dst + o - 4u, ld32(src + o - 4u));
    }

    // vector<T>::insert_aux(position, value) for records of `Rec` bytes. The vector is begin +4, end +8, capacity +0xc.
    // With room the last record is duplicated into the free slot (as the stock code does, even for an empty vector),
    // the tail shifts up one record and the saved value lands at `position`. At capacity a buffer of twice the size
    // (one record when empty) is allocated; [begin, position), the value and [position, end) are copied into it
    // through `uninitCopy(first, last, dest) -> dest end` and the old buffer is released.
    template <uint32_t Rec, class Alloc, class Free, class Copy>
    void vectorInsertAux(uint32_t self, uint32_t position, uint32_t value, Alloc allocate, Free release, Copy uninitCopy)
    {
        const uint32_t end = ld32(self + 8u);
        if (end == ld32(self + 0xcu))
        {
            const uint32_t begin = ld32(self + 4u);
            const uint32_t count = (end - begin) / Rec;
            const uint32_t grown = count ? count * 2u : 1u;
            const uint32_t buffer = allocate(grown * Rec);
            uint32_t cursor = uninitCopy(begin, position, buffer);
            if (cursor)
                moveBytes(cursor, value, Rec);
            cursor = uninitCopy(position, ld32(self + 8u), cursor + Rec);
            if (begin)
                release(begin);
            st32(self + 8u, cursor);
            st32(self + 4u, buffer);
            st32(self + 0xcu, buffer + grown * Rec);
            return;
        }
        uint32_t tmp[0x40]; // the saved copy of the value (Rec <= 0x100)
        for (uint32_t o = 0; o < Rec; o += 4u)
            tmp[o / 4u] = ld32(value + o);
        if (end)
            moveBytes(end, end - Rec, Rec);
        st32(self + 8u, end + Rec);
        for (uint32_t p = end - Rec; p > position; p -= Rec)
            moveBytes(p, p - Rec, Rec);
        for (uint32_t o = 0; o < Rec; o += 4u)
            st32(position + o, tmp[o / 4u]);
    }

    // vector<T>::insert(position, count, value). `count` is the whole 64-bit register: any bit above 31 forces the
    // reallocation path (the stock unsigned compare against the free room), the element count is its low word.
    // In place: the tail moves up by `count` records and the run is filled; otherwise a buffer of size + max(size, count)
    // records is allocated and filled around the new run.
    template <uint32_t Rec, class Alloc, class Free>
    void vectorFillInsert(uint32_t self, uint32_t position, uint64_t count64, uint32_t value, Alloc allocate, Free release)
    {
        if (count64 == 0u)
            return;
        const uint32_t count = static_cast<uint32_t>(count64);
        const uint32_t begin = ld32(self + 4u), end = ld32(self + 8u), capacity = ld32(self + 0xcu);
        const int32_t room = static_cast<int32_t>(capacity - end) / static_cast<int32_t>(Rec);
        uint32_t tmp[0x40];
        if (static_cast<uint64_t>(static_cast<int64_t>(room)) < count64)
        {
            const uint32_t size = (end - begin) / Rec;
            const uint32_t length = size + (size < count64 ? count : size); // the whole 64-bit register is compared
            const uint32_t buffer = length ? allocate(length * Rec) : 0u;
            const uint32_t head = position - begin;
            moveBytes(buffer, begin, head);
            for (uint32_t i = 0; i < count; ++i)
                moveBytes(buffer + head + i * Rec, value, Rec);
            const uint32_t tail = ld32(self + 8u) - position;
            moveBytes(buffer + head + count * Rec, position, tail);
            if (ld32(self + 4u))
                release(ld32(self + 4u));
            st32(self + 8u, buffer + head + count * Rec + tail);
            st32(self + 0xcu, buffer + length * Rec);
            st32(self + 4u, buffer);
            return;
        }
        for (uint32_t o = 0; o < Rec; o += 4u)
            tmp[o / 4u] = ld32(value + o);
        const auto fill = [&](uint32_t first, uint32_t n) {
            for (uint32_t i = 0; i < n; ++i)
                for (uint32_t o = 0; o < Rec; o += 4u)
                    st32(first + i * Rec + o, tmp[o / 4u]);
        };
        const uint32_t after = (end - position) / Rec;
        if (count < after)
        {
            moveBytes(end, end - count * Rec, count * Rec);
            st32(self + 8u, end + count * Rec);
            moveBytes(position + count * Rec, position, (after - count) * Rec);
            fill(position, count);
        }
        else
        {
            fill(end, count - after);
            st32(self + 8u, end + (count - after) * Rec);
            moveBytes(end + (count - after) * Rec, position, after * Rec);
            st32(self + 8u, ld32(self + 8u) + after * Rec);
            fill(position, after);
        }
    }

    // _Rb_tree_insert_and_rebalance: colours red 0 / black 1; node: colour +0, parent +4, left +8, right +0xc; the
    // header (tree+4) keeps root +4, leftmost +8, rightmost +0xc. `node` is already linked below its parent.
    inline void rbRebalance(uint32_t header, uint32_t node)
    {
        const auto color = [](uint32_t n) { return ld32(n); };
        const auto parent = [](uint32_t n) { return ld32(n + 4u); };
        const auto left = [](uint32_t n) { return ld32(n + 8u); };
        const auto right = [](uint32_t n) { return ld32(n + 0xcu); };
        const auto relink = [&](uint32_t old, uint32_t replacement) { // the parent link that pointed at `old`
            const uint32_t p = parent(old);
            if (old == ld32(header + 4u))
                st32(header + 4u, replacement);
            else if (old == left(p))
                st32(p + 8u, replacement);
            else
                st32(p + 0xcu, replacement);
        };
        const auto rotateLeft = [&](uint32_t x) {
            const uint32_t y = right(x);
            st32(x + 0xcu, left(y));
            if (left(y))
                st32(left(y) + 4u, x);
            st32(y + 4u, parent(x));
            relink(x, y);
            st32(y + 8u, x);
            st32(x + 4u, y);
        };
        const auto rotateRight = [&](uint32_t x) {
            const uint32_t y = left(x);
            st32(x + 8u, right(y));
            if (right(y))
                st32(right(y) + 4u, x);
            st32(y + 4u, parent(x));
            relink(x, y);
            st32(y + 0xcu, x);
            st32(x + 4u, y);
        };
        while (node != ld32(header + 4u) && color(parent(node)) == 0u)
        {
            const uint32_t p = parent(node), g = parent(p);
            const bool parentIsLeft = p == left(g);
            const uint32_t uncle = parentIsLeft ? right(g) : left(g);
            if (uncle && color(uncle) == 0u)
            {
                st32(p, 1u);
                st32(uncle, 1u);
                st32(g, 0u);
                node = g;
                continue;
            }
            if (parentIsLeft)
            {
                if (node == right(p))
                {
                    node = p;
                    rotateLeft(node);
                }
                st32(parent(node), 1u);
                st32(parent(parent(node)), 0u);
                rotateRight(parent(parent(node)));
            }
            else
            {
                if (node == left(p))
                {
                    node = p;
                    rotateRight(node);
                }
                st32(parent(node), 1u);
                st32(parent(parent(node)), 0u);
                rotateLeft(parent(parent(node)));
            }
        }
        st32(ld32(header + 4u), 1u);
    }

    // std::map-style node insertion below `parent` (the original's _M_insert(x, y, v)): left when `forceLeft`, when the
    // parent is the header, or when `lessThanParent`; `makeNode()` allocates and fills the node (returns its address).
    // Returns nothing; the node is stored at *result by the caller. Keeps the header's leftmost/rightmost and the node
    // count at tree+8.
    template <class MakeNode>
    uint32_t rbInsert(uint32_t tree, uint64_t parent64, bool parentIsHeader, bool insertLeft, MakeNode makeNode)
    {
        const uint32_t header = ld32(tree + 4u);
        const uint32_t parent = static_cast<uint32_t>(parent64);
        const uint32_t node = makeNode();
        if (insertLeft)
        {
            st32(parent + 8u, node);
            if (parentIsHeader)
            {
                st32(parent + 4u, node);
                st32(header + 0xcu, node);
            }
            else if (parent == ld32(header + 8u))
                st32(header + 8u, node);
        }
        else
        {
            st32(parent + 0xcu, node);
            if (parent == ld32(header + 0xcu))
                st32(header + 0xcu, node);
        }
        st32(node, 0u);
        st32(node + 4u, parent);
        st32(node + 8u, 0u);
        st32(node + 0xcu, 0u);
        rbRebalance(header, node);
        st32(tree + 8u, ld32(tree + 8u) + 1u);
        return node;
    }
}
