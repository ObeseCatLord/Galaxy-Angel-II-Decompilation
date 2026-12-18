// Wave t113, common: C06162, the erase-by-object routine of the same tree container as C06148 / C06322 (w_t113_tree_clear.cpp):
// container at +4 of the object (header node pointer +4, node count +8; nodes: color +0 (0 red, 1 black), parent +4, left +8,
// right +0xC, mapped object pointer +0x58). The inlined _Rb_tree_rebalance_for_erase of the program's STL (SGI) follows the listing's
// blocks one for one (the rotations are inlined at five places in the listing and are a helper here).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t84.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kColor = 0, kParent = 4, kLeft = 8, kRight = 0xC;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t rd(uint32_t node, uint32_t offset) { return field<uint32_t>(gptr<void>(node), offset); }
    void wr(uint32_t node, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(node), offset) = value; }

    // The in-order successor (right subtree's leftmost node, else climb while the node is a right child): the listing's loop.
    uint32_t successor(uint32_t node)
    {
        const uint32_t right = rd(node, kRight);
        if (right != 0u)
        {
            node = right;
            for (uint32_t left = rd(node, kLeft); left != 0u; left = rd(node, kLeft))
                node = left;
            return node;
        }
        uint32_t parent = rd(node, kParent);
        while (node == rd(parent, kRight))
        {
            node = parent;
            parent = rd(parent, kParent);
        }
        if (rd(node, kRight) != parent)
            node = parent;
        return node;
    }

    // rootRef: the address of the word that holds the root (header + 4)
    void rotateLeft(uint32_t x, uint32_t rootRef)
    {
        const uint32_t y = rd(x, kRight);
        wr(x, kRight, rd(y, kLeft));
        if (rd(y, kLeft) != 0u)
            wr(rd(y, kLeft), kParent, x);
        wr(y, kParent, rd(x, kParent));
        if (x == field<uint32_t>(gptr<void>(rootRef), 0))
            field<uint32_t>(gptr<void>(rootRef), 0) = y;
        else if (x == rd(rd(x, kParent), kLeft))
            wr(rd(x, kParent), kLeft, y);
        else
            wr(rd(x, kParent), kRight, y);
        wr(y, kLeft, x);
        wr(x, kParent, y);
    }

    void rotateRight(uint32_t x, uint32_t rootRef)
    {
        const uint32_t y = rd(x, kLeft);
        wr(x, kLeft, rd(y, kRight));
        if (rd(y, kRight) != 0u)
            wr(rd(y, kRight), kParent, x);
        wr(y, kParent, rd(x, kParent));
        if (x == field<uint32_t>(gptr<void>(rootRef), 0))
            field<uint32_t>(gptr<void>(rootRef), 0) = y;
        else if (x == rd(rd(x, kParent), kRight))
            wr(rd(x, kParent), kRight, y);
        else
            wr(rd(x, kParent), kLeft, y);
        wr(y, kRight, x);
        wr(x, kParent, y);
    }

    bool isBlack(uint32_t node) { return node == 0u || rd(node, kColor) == 1u; }
}

// orig zettai 0x00281d38, mugen-1 0x0029d898, mugen-2 0x002837f8, eigou-1 0x002aa618, eigou-2 0x0029e918; cluster C06162
// Descriptive name: finds the first node in order whose mapped object pointer (+0x58, compared sign-extended with the whole
// register `object`) equals it (the end node when there is none: nothing happens), releases the object through its virtual function
// (vtable at +8 of the object, entry +8: halfword adjustment, function at +0xC; a0 = object + adjustment, a1 = 3, a2 = the object;
// only when the pointer is not null), unlinks the node with the red-black erase rebalance, then releases the node: C06179(node +
// 0x10, 2) and C00024 on the repalloc heap (file string common/repalloc.h, line 0x86); finally the node count (+8) drops by one.
// The original's 0x80 byte frame: s0 +0x60, s1 +0x68, ra +0x70 (the iterator words below are dead).
void Common_RemoveTreeEntryByObject_C06162(gptr<void> self, uint64_t object)
{
    ::ga2::GuestFrame frame(0x80u);
    ::ga2::store<uint64_t>(frame.addr() + 0x60u, gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 0x68u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x70u, gpr(31));
    const uint32_t tree = self.addr + 4u;
    const uint32_t end = rd(tree, 4);
    uint32_t node = rd(end, kLeft); // the leftmost node
    if (node != end)
    {
        for (;;)
        {
            if (widen(rd(node, 0x58)) == object)
                break;
            node = successor(node);
            if (node == end)
                break;
        }
    }
    if (node == rd(tree, 4))
        return;

    const uint32_t entryObject = rd(node, 0x58);
    if (entryObject != 0u)
    {
        const uint32_t entry = rd(entryObject, 8) + 8u;
        const int32_t adjust = static_cast<int32_t>(field<int16_t>(gptr<void>(entry), 0));
        const uint32_t function = rd(entry, 4);
        ::ga2::call<void(gptr<void>, uint32_t, gptr<void>)>(function, gptr<void>(entryObject + static_cast<uint32_t>(adjust)), 3u,
                                                            gptr<void>(entryObject));
    }

    const uint32_t z = node;
    uint32_t y = z;
    const uint32_t header = rd(tree, 4);
    const uint32_t rootRef = header + 4u, leftmostRef = header + 8u, rightmostRef = header + 0xCu;
    auto word = [](uint32_t address) -> uint32_t & { return field<uint32_t>(gptr<void>(address), 0); };
    uint32_t x;
    uint32_t xParent;
    if (rd(y, kLeft) == 0u)
        x = rd(y, kRight);
    else if (rd(y, kRight) == 0u)
        x = rd(y, kLeft);
    else
    {
        y = rd(y, kRight);
        for (uint32_t left = rd(y, kLeft); left != 0u; left = rd(y, kLeft))
            y = left;
        x = rd(y, kRight);
    }
    if (y != z)
    {
        // y, the successor, takes the place of z
        wr(rd(z, kLeft), kParent, y);
        wr(y, kLeft, rd(z, kLeft));
        if (y == rd(z, kRight))
            xParent = y;
        else
        {
            xParent = rd(y, kParent);
            if (x != 0u)
                wr(x, kParent, xParent);
            wr(rd(y, kParent), kLeft, x);
            wr(y, kRight, rd(z, kRight));
            wr(rd(z, kRight), kParent, y);
        }
        if (word(rootRef) == z)
            word(rootRef) = y;
        else if (rd(rd(z, kParent), kLeft) == z)
            wr(rd(z, kParent), kLeft, y);
        else
            wr(rd(z, kParent), kRight, y);
        const uint32_t yColor = rd(y, kColor), zColor = rd(z, kColor), zParent = rd(z, kParent);
        wr(y, kColor, zColor);
        wr(y, kParent, zParent);
        wr(z, kColor, yColor);
        y = z;
    }
    else
    {
        xParent = rd(z, kParent);
        if (x != 0u)
            wr(x, kParent, xParent);
        if (word(rootRef) == z)
            word(rootRef) = x;
        else if (rd(rd(z, kParent), kLeft) == z)
            wr(rd(z, kParent), kLeft, x);
        else
            wr(rd(z, kParent), kRight, x);
        if (word(leftmostRef) == z)
        {
            if (rd(z, kRight) == 0u)
                word(leftmostRef) = rd(z, kParent);
            else
            {
                uint32_t least = x;
                for (uint32_t left = rd(least, kLeft); left != 0u; left = rd(least, kLeft))
                    least = left;
                word(leftmostRef) = least;
            }
        }
        if (word(rightmostRef) == z)
        {
            if (rd(z, kLeft) == 0u)
                word(rightmostRef) = rd(z, kParent);
            else
            {
                uint32_t most = x;
                for (uint32_t right = rd(most, kRight); right != 0u; right = rd(most, kRight))
                    most = right;
                word(rightmostRef) = most;
            }
        }
    }
    if (rd(y, kColor) != 0u)
    {
        while (x != word(rootRef) && isBlack(x))
        {
            if (x == rd(xParent, kLeft))
            {
                uint32_t w = rd(xParent, kRight);
                if (rd(w, kColor) == 0u)
                {
                    wr(w, kColor, 1u);
                    wr(xParent, kColor, 0u);
                    rotateLeft(xParent, rootRef);
                    w = rd(xParent, kRight);
                }
                if (isBlack(rd(w, kLeft)) && isBlack(rd(w, kRight)))
                {
                    wr(w, kColor, 0u);
                    x = xParent;
                    xParent = rd(xParent, kParent);
                }
                else
                {
                    if (isBlack(rd(w, kRight)))
                    {
                        if (rd(w, kLeft) != 0u)
                            wr(rd(w, kLeft), kColor, 1u);
                        wr(w, kColor, 0u);
                        rotateRight(w, rootRef);
                        w = rd(xParent, kRight);
                    }
                    wr(w, kColor, rd(xParent, kColor));
                    wr(xParent, kColor, 1u);
                    if (rd(w, kRight) != 0u)
                        wr(rd(w, kRight), kColor, 1u);
                    rotateLeft(xParent, rootRef);
                    break;
                }
            }
            else
            {
                uint32_t w = rd(xParent, kLeft);
                if (rd(w, kColor) == 0u)
                {
                    wr(w, kColor, 1u);
                    wr(xParent, kColor, 0u);
                    rotateRight(xParent, rootRef);
                    w = rd(xParent, kLeft);
                }
                if (isBlack(rd(w, kRight)) && isBlack(rd(w, kLeft)))
                {
                    wr(w, kColor, 0u);
                    x = xParent;
                    xParent = rd(xParent, kParent);
                }
                else
                {
                    if (isBlack(rd(w, kLeft)))
                    {
                        if (rd(w, kRight) != 0u)
                            wr(rd(w, kRight), kColor, 1u);
                        wr(w, kColor, 0u);
                        rotateLeft(w, rootRef);
                        w = rd(xParent, kLeft);
                    }
                    wr(w, kColor, rd(xParent, kColor));
                    wr(xParent, kColor, 1u);
                    if (rd(w, kLeft) != 0u)
                        wr(rd(w, kLeft), kColor, 1u);
                    rotateRight(xParent, rootRef);
                    break;
                }
            }
        }
        if (x != 0u)
            wr(x, kColor, 1u);
    }
    C06179(gptr<void>(z + 0x10u), 2u);
    (void)C00024(gptr<void>(kData_RepallocHeap_2b6420), gptr<void>(z), kData_RepallocFile_2d9ed0, 0x86u);
    wr(tree, 8, rd(tree, 8) - 1u);
}

GA2_END_DISC_NS
