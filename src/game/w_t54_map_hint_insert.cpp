// t54: std::map<K, V>::insert(position, value) of the RA_* repalloc containers (common/repalloc.h; the hinted insertion of the
// same red-black tree instantiations as w_t46_map_insert.cpp): when the hint iterator is a correct neighbour of the key the node
// is inserted next to it without walking from the root, otherwise the key goes through the map's insert_unique. Four
// instantiations with a CFixString<64> key (strcmp order) and one with a signed 32 bit key.
// Tree: header word at tree+4 (root +4, leftmost +8, rightmost +0xc), element count at tree+8; node: colour +0 (red 0),
// parent +4, left +8, right +0xc, key at +0x10. `hint` points at the iterator (a node address); the iterator written at
// `result` is the node of the new element or of the one found.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }

    // A word loaded with LW is sign-extended in its 64-bit register, and the node insertion takes x and y as such.
    uint64_t widen(uint32_t word32)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word32)));
    }

    // The iterator decrement (_Rb_tree_decrement) as the listing inlines it: a red node whose parent's parent is the node
    // itself (the header's shape, reached by a corrupt tree with a red root) goes to its right child, a node with a left
    // subtree to the rightmost of that subtree, any other node up the tree until it is no longer a left child.
    uint32_t previousNode(uint32_t node)
    {
        if (word(node, 0) == 0u && word(word(node, 4), 4) == node)
            return word(node, 0xC);
        uint32_t below = word(node, 8);
        if (below != 0u)
        {
            for (uint32_t right = word(below, 0xC); right != 0u; right = word(below, 0xC))
                below = right;
            return below;
        }
        uint32_t parent = word(node, 4);
        while (node == word(parent, 8))
        {
            node = parent;
            parent = word(parent, 4);
        }
        return parent;
    }

    // insert(position, value), SGI form. `less(a, b)` orders the key at address a before the key at address b;
    // `insertUnique(temp, tree, key)` is the map's insert_unique (it stores its pair at temp); `insertNode(result, tree, x, y,
    // key)` is the map's node insertion (x the child slot's current node, y the parent; it stores the new node at *result).
    //  - position is the leftmost node (also the header of an empty tree): a key before it goes in as its left child
    //    (not when the tree is empty);
    //  - position is the header: a key after the rightmost node goes in as its right child;
    //  - otherwise a key between the node before position and position goes in as the right child of the node before when it
    //    has none, else as the left child of position.
    // Every other key is handed to insert_unique and its node is stored at *result.
    template <class Less, class InsertUnique, class InsertNode>
    uint64_t insertHint(uint64_t result, gptr<void> tree, gptr<void> hint, gptr<const void> key, Less less,
                        InsertUnique insertUnique, InsertNode insertNode)
    {
        const gptr<void> out(static_cast<uint32_t>(result));
        const uint32_t header = word(tree.addr, 4);
        const uint32_t position = word(hint.addr, 0);

        auto viaUnique = [&] {
            ::ga2::GuestFrame frame(0x10);
            insertUnique(frame.addr(), tree, key);
            field<uint32_t>(out, 0) = field<uint32_t>(gptr<void>(frame.addr()), 0);
            return result;
        };
        auto insertAt = [&](uint32_t x, uint32_t y) {
            insertNode(result, tree, widen(x), widen(y), key);
            return result;
        };

        if (position == word(header, 8))
        {
            if (word(tree.addr, 8) != 0u && less(key.addr, position + 0x10u))
                return insertAt(position, position);
            return viaUnique();
        }
        if (position == header)
        {
            const uint32_t rightmost = word(header, 0xC);
            if (less(rightmost + 0x10u, key.addr))
                return insertAt(0u, rightmost);
            return viaUnique();
        }
        const uint32_t before = previousNode(position);
        if (less(before + 0x10u, key.addr) && less(key.addr, position + 0x10u))
        {
            if (word(before, 0xC) == 0u)
                return insertAt(0u, before);
            return insertAt(position, position);
        }
        return viaUnique();
    }

    bool fixStringLess(uint32_t a, uint32_t b)
    {
        return Libc_strcmp(gptr<const char>(a), gptr<const char>(b)) < 0;
    }
    bool signedLess(uint32_t a, uint32_t b)
    {
        return static_cast<int32_t>(word(a, 0)) < static_cast<int32_t>(word(b, 0));
    }
}

// orig zettai 0x002829a0, mugen-1 0x0029e500, mugen-2 0x00284460, eigou-1 0x002ab280, eigou-2 0x0029f580; cluster C06169
// Hinted insert of the CFixString<64> keyed RA_ReferManager map (insert_unique C06173, node insertion C06172).
uint64_t Common_FixStringMapInsertHint_C06169(uint64_t result, gptr<void> tree, gptr<void> hint, gptr<const void> key)
{
    return insertHint(
        result, tree, hint, key, fixStringLess,
        [](uint32_t temp, gptr<void> t, gptr<const void> k) { (void)Common_FixStringMapInsertUnique_C06173(temp, t, k); },
        [](uint64_t r, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
            (void)Common_FixStringTreeInsert_C06172(r, t, x, y, k);
        });
}

// orig zettai 0x00282c20, mugen-1 0x0029e780, mugen-2 0x002846e0, eigou-1 0x002ab500, eigou-2 0x0029f800; cluster C06171
// The same hinted insert for the second instantiation (insert_unique C06175, node insertion C06174).
uint64_t Common_FixStringMapInsertHint_C06171(uint64_t result, gptr<void> tree, gptr<void> hint, gptr<const void> key)
{
    return insertHint(
        result, tree, hint, key, fixStringLess,
        [](uint32_t temp, gptr<void> t, gptr<const void> k) { (void)Common_FixStringMapInsertUnique_C06175(temp, t, k); },
        [](uint64_t r, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
            (void)Common_FixStringTreeInsert_C06174(r, t, x, y, k);
        });
}

// orig zettai 0x00289340, mugen-1 0x002a5428, mugen-2 0x0028ae50, eigou-1 0x002b30e0, eigou-2 0x002a64a8; cluster C06342
// The same hinted insert for the instantiation of Ghidra file gap/game/scream_to_end_02 (insert_unique C06344, node
// insertion C06343).
uint64_t Common_FixStringMapInsertHint_C06342(uint64_t result, gptr<void> tree, gptr<void> hint, gptr<const void> key)
{
    return insertHint(
        result, tree, hint, key, fixStringLess,
        [](uint32_t temp, gptr<void> t, gptr<const void> k) { (void)Common_FixStringMapInsertUnique_C06344(temp, t, k); },
        [](uint64_t r, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
            (void)Common_FixStringTreeInsert_C06343(r, t, x, y, k);
        });
}

// orig zettai 0x0028aac0, mugen-1 0x002a6d50, mugen-2 0x0028c5d0, eigou-1 0x002b4c00, eigou-2 0x002a7dd0; cluster C06375
// The same hinted insert where the value is copy-constructed (insert_unique C06377, node insertion C06376).
uint64_t Game_FixStringMapInsertHint_C06375(uint64_t result, gptr<void> tree, gptr<void> hint, gptr<const void> key)
{
    return insertHint(
        result, tree, hint, key, fixStringLess,
        [](uint32_t temp, gptr<void> t, gptr<const void> k) { (void)Game_FixStringMapInsertUnique_C06377(temp, t, k); },
        [](uint64_t r, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
            (void)Game_FixStringTreeInsert_C06376(r, t, x, y, k);
        });
}

// orig zettai 0x00288478, mugen-1 0x002a4560, mugen-2 0x00289f88, eigou-1 0x002b1520, eigou-2 0x002a55e0; cluster C06327
// The same hinted insert of the RA_UnitSectionName map, keyed by a signed 32 bit word at +0 of the value (insert_unique
// C06338, node insertion C06337).
uint64_t Game_UnitSectionNameMapInsertHint_C06327(uint64_t result, gptr<void> tree, gptr<void> hint, gptr<const void> key)
{
    return insertHint(
        result, tree, hint, key, signedLess,
        [](uint32_t temp, gptr<void> t, gptr<const void> k) { (void)Game_UnitSectionNameMapInsertUnique_C06338(temp, t, k); },
        [](uint64_t r, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
            (void)Game_UnitSectionNameTreeInsert_C06337(r, t, x, y, k);
        });
}

GA2_END_DISC_NS
