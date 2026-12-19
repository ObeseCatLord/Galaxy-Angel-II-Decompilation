// Wave t122, game: C03223, the clean-up of an object that holds an ordered tree (header, root, leftmost, rightmost words, node
// count) of value objects, an object with a virtual destructor at +0x150 and a database object at +0x14C.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t rd(uint32_t node, uint32_t offset) { return field<uint32_t>(gptr<void>(node), offset); }
    constexpr uint32_t kParent = 4u, kLeft = 8u, kRight = 0xCu;

    // The in-order successor of the listing: when the node has a right child, the leftmost node of that subtree; otherwise climb
    // while the node is the right child of its parent and then step to the parent unless the node's right word is that parent.
    uint32_t successor(uint32_t it)
    {
        const uint32_t right = rd(it, kRight);
        if (right != 0u)
        {
            uint32_t n = right;
            while (rd(n, kLeft) != 0u)
                n = rd(n, kLeft);
            return n;
        }
        uint32_t y = rd(it, kParent);
        if (it != rd(y, kRight))
            return y != 0u ? y : it; // `bnel right, y`: the word at +0xC (0 here) differs from the parent
        uint32_t n = y;
        y = rd(n, kParent);
        while (n == rd(y, kRight))
        {
            n = y;
            y = rd(n, kParent);
        }
        if (rd(n, kRight) != y)
            n = y;
        return n;
    }
}

// orig zettai 0x001cb7b8, mugen-1 0x001e32c0, mugen-2 0x001cd258, eigou-1 0x001ed200, eigou-2 0x001e3ea0; cluster C03223
// Descriptive name: the tree object sits at self + 4 (its header word at +4 of it, i.e. self + 8, whose words are root +4, leftmost
// +8, rightmost +0xC; the node count at self + 0xC). The nodes are walked in order from the leftmost to the header (parent at +4,
// left at +8, right at +0xC of a node, the value object at +0x14); each non-null value object goes through
// Game_DestroyTwoRecordVectorsObject_C03216(value, 3). A non-empty tree is then emptied: C06530(self + 4, root), count 0, the header's
// leftmost and rightmost words point at the header and its root is 0. The object at +0x150 (if any) is destroyed through its
// vtable (word at +0x10; entry +8: halfword adjustment, function at +0xC: (object + adjustment, 3)) and the word cleared; the
// object at +0x14C (if any) goes through Game_DestroyChapFlowDB_C03258(object, 3) and the word is cleared. Frame 0x40: s0 +0x20,
// s1 +0x28, s2 +0x30, ra +0x38 (the iterator words at +0 / +0x10 are dead).
void Game_ReleaseTreeValuesAndObjects_C03223(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 0x28u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(18));
    ::ga2::store<uint64_t>(frame.addr() + 0x38u, gpr(31));
    const uint32_t tree = self.addr + 4u; // s0
    const uint32_t end = rd(tree, 4);
    uint32_t it = rd(end, kLeft);
    if (it != end)
    {
        do
        {
            const uint32_t value = rd(it, 0x14);
            if (value != 0u)
                Game_DestroyTwoRecordVectorsObject_C03216(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))), 3u);
            it = successor(it);
        } while (it != end);
    }
    if (rd(tree, 8) != 0u)
    {
        C06530(gptr<void>(tree), gptr<void>(rd(rd(tree, 4), 4)));
        field<uint32_t>(gptr<void>(tree), 8) = 0u;
        field<uint32_t>(gptr<void>(rd(tree, 4)), 8) = rd(tree, 4);
        field<uint32_t>(gptr<void>(rd(tree, 4)), 4) = 0u;
        field<uint32_t>(gptr<void>(rd(tree, 4)), 0xC) = rd(tree, 4);
    }
    const uint32_t object = rd(self.addr, 0x150);
    if (object != 0u)
    {
        const uint32_t entry = rd(object, 0x10) + 8u;
        const int32_t adjust = static_cast<int32_t>(field<int16_t>(gptr<void>(entry), 0));
        const uint32_t function = rd(entry, 4);
        ::ga2::call<void(gptr<void>, int32_t)>(function, gptr<void>(object + static_cast<uint32_t>(adjust)), 3);
        field<uint32_t>(self, 0x150) = 0u;
    }
    const uint32_t database = rd(self.addr, 0x14C);
    if (database != 0u)
    {
        Game_DestroyChapFlowDB_C03258(gptr<void>(database), 3u);
        field<uint32_t>(self, 0x14C) = 0u;
    }
}
GA2_END_DISC_NS
