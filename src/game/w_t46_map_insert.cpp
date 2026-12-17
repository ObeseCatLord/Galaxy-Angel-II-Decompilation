// t46: std::map<K, V>::insert(value) of the RA_* repalloc containers (common/repalloc.h; Ghidra files gap/common/scream_to_end_04,
// gap/game/scream_to_end_02, _03 and gap/unknown/scream_to_end_12), the "insert unique" template over a red-black tree: find the
// insertion parent, then either insert through the node-insertion routine of that map type or report the existing node.
// Seven instantiations: four with a CFixString<64> key (strcmp order) and three with a signed 32 bit key.
// Tree: header word at tree+4 (root +4, leftmost +8, rightmost +0xc); node: colour +0 (red 0), parent +4, left +8, right +0xc,
// key at +0x10. The result pair (iterator, inserted) is written at `result`.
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

    // The iterator decrement (_Rb_tree_decrement) as the listing inlines it: the header (red, and its parent's parent is
    // itself) goes to its rightmost, a node with a left subtree to the rightmost of that subtree, any other node up the
    // tree until it is no longer a left child.
    uint32_t previousNode(uint32_t node)
    {
        if (word(node, 0) == 0u && word(word(node, 4), 4) == node)
            return word(node, 0xC); // reached only by a corrupt tree (a red root); tested with a hand-built one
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

    // insert_unique(value): walk down from the root with `less(key, node key)` (left when smaller); the last node y is the
    // parent. A key that went left past a node other than the leftmost one is compared with its predecessor, any other
    // key with y itself; when that node is smaller the key is new and `insertNode(temp, tree, x, y, key)` (the map type's
    // node insertion, which stores the new node at *temp; x is the null child where the walk ended) runs. The result pair
    // is (new node, 1) or (the node found, 0). `kIteratorFirst` selects which of the two result words the duplicate
    // arm stores first (the instantiations differ in that store order only).
    template <bool kIteratorFirst, class Less, class InsertNode>
    uint64_t insertUnique(uint64_t result, gptr<void> tree, gptr<const void> key, Less less, InsertNode insertNode)
    {
        const uint32_t header = word(tree.addr, 4);
        uint32_t x = word(header, 4);
        uint32_t y = header;
        bool goLeft = true;
        while (x != 0u)
        {
            y = x;
            goLeft = less(key.addr, y + 0x10u);
            x = word(y, goLeft ? 8u : 0xCu);
        }
        const gptr<void> out(static_cast<uint32_t>(result));
        uint32_t found = y;
        bool isNew = true;
        if (!goLeft || y != word(header, 8))
        {
            if (goLeft)
                found = previousNode(y);
            isNew = less(found + 0x10u, key.addr);
        }
        if (!isNew)
        {
            if (kIteratorFirst)
            {
                field<uint32_t>(out, 0) = found;
                field<uint32_t>(out, 4) = 0u;
            }
            else
            {
                field<uint32_t>(out, 4) = 0u;
                field<uint32_t>(out, 0) = found;
            }
            return result;
        }
        ::ga2::GuestFrame frame(0x10);
        insertNode(frame.addr(), tree, widen(x), widen(y), key);
        const uint32_t node = field<uint32_t>(gptr<void>(frame.addr()), 0);
        field<uint32_t>(out, 4) = 1u;
        field<uint32_t>(out, 0) = node;
        return result;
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

// orig zettai 0x00283200, mugen-1 0x0029ed60, mugen-2 0x00284cc0, eigou-1 0x002abae0, eigou-2 0x0029fde0; cluster C06173
// insert_unique of the CFixString<64> keyed RA_ReferManager map (node insertion Common_FixStringTreeInsert_C06172).
uint64_t Common_FixStringMapInsertUnique_C06173(uint64_t result, gptr<void> tree, gptr<const void> key)
{
    return insertUnique<false>(result, tree, key, fixStringLess,
                               [](uint32_t temp, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
                                   (void)Common_FixStringTreeInsert_C06172(temp, t, x, y, k);
                               });
}

// orig zettai 0x00283778, mugen-1 0x0029f2d8, mugen-2 0x00285238, eigou-1 0x002ac058, eigou-2 0x002a0358; cluster C06175
// The same insert_unique with the node insertion Common_FixStringTreeInsert_C06174 (a second instantiation).
uint64_t Common_FixStringMapInsertUnique_C06175(uint64_t result, gptr<void> tree, gptr<const void> key)
{
    return insertUnique<false>(result, tree, key, fixStringLess,
                               [](uint32_t temp, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
                                   (void)Common_FixStringTreeInsert_C06174(temp, t, x, y, k);
                               });
}

// orig zettai 0x00289920, mugen-1 0x002a5a08, mugen-2 0x0028b430, eigou-1 0x002b36c0, eigou-2 0x002a6a88; cluster C06344
// The same insert_unique with the node insertion Common_FixStringTreeInsert_C06343 (Ghidra file gap/game/scream_to_end_02).
uint64_t Common_FixStringMapInsertUnique_C06344(uint64_t result, gptr<void> tree, gptr<const void> key)
{
    return insertUnique<false>(result, tree, key, fixStringLess,
                               [](uint32_t temp, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
                                   (void)Common_FixStringTreeInsert_C06343(temp, t, x, y, k);
                               });
}

// orig zettai 0x0028b068, mugen-1 0x002a72f8, mugen-2 0x0028cb78, eigou-1 0x002b51a8, eigou-2 0x002a8378; cluster C06377
// The same insert_unique with the node insertion Game_FixStringTreeInsert_C06376 (the value is copy-constructed).
uint64_t Game_FixStringMapInsertUnique_C06377(uint64_t result, gptr<void> tree, gptr<const void> key)
{
    return insertUnique<false>(result, tree, key, fixStringLess,
                               [](uint32_t temp, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
                                   (void)Game_FixStringTreeInsert_C06376(temp, t, x, y, k);
                               });
}

// orig zettai 0x00289150, mugen-1 0x002a5238, mugen-2 0x0028ac60, eigou-1 0x002b29a0, eigou-2 0x002a62b8; cluster C06338
// insert_unique of the RA_UnitSectionName map, keyed by a signed 32 bit word at +0 of the value (node insertion
// Game_UnitSectionNameTreeInsert_C06337).
uint64_t Game_UnitSectionNameMapInsertUnique_C06338(uint64_t result, gptr<void> tree, gptr<const void> key)
{
    return insertUnique<true>(result, tree, key, signedLess,
                              [](uint32_t temp, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
                                  (void)Game_UnitSectionNameTreeInsert_C06337(temp, t, x, y, k);
                              });
}

// orig zettai 0x0028c050, mugen-1 0x002a82e0, mugen-2 0x0028db60, eigou-1 0x002b6238, eigou-2 0x002a9360; cluster C06408
// The same for the RA_TexPair map (node insertion Game_TexPairTreeInsert_C06413).
uint64_t Game_TexPairMapInsertUnique_C06408(uint64_t result, gptr<void> tree, gptr<const void> key)
{
    return insertUnique<true>(result, tree, key, signedLess,
                              [](uint32_t temp, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
                                  (void)Game_TexPairTreeInsert_C06413(temp, t, x, y, k);
                              });
}

// orig zettai 0x002913f0, mugen-1 0x002ad8a0, mugen-2 0x00292f00, eigou-1 0x002bb8e8, eigou-2 0x002ae920; cluster C06525
// The same for the RA_CharResPair map (node insertion Game_CharResPairTreeInsert_C06526).
uint64_t Game_CharResPairMapInsertUnique_C06525(uint64_t result, gptr<void> tree, gptr<const void> key)
{
    return insertUnique<true>(result, tree, key, signedLess,
                              [](uint32_t temp, gptr<void> t, uint64_t x, uint64_t y, gptr<const void> k) {
                                  (void)Game_CharResPairTreeInsert_C06526(temp, t, x, y, k);
                              });
}

GA2_END_DISC_NS
