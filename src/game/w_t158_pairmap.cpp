// Wave t158, game: std::map<int, T>::insert(value) (insert_unique) of two red-black tree instantiations with a signed 32 bit
// key, the "insert unique" template of w_t46_map_insert.cpp with the listing's 0x60 byte frame.
// Tree: header word at tree +4 (root +4, leftmost +8); node: colour +0 (red 0), parent +4, left +8, right +0xc, key +0x10.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t widen158(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word158(uint32_t at) { return ::ga2::load<uint32_t>(at); }

    // _Rb_tree_decrement as inlined: the header (red, its parent's parent is itself) goes to its rightmost, a node with a left
    // subtree to the rightmost of that subtree, any other node up until it is no longer a left child.
    uint32_t previous158(uint32_t node)
    {
        // UNVERIFIED: the header arm is reached only in a corrupt tree (the leftmost node is handled before the decrement).
        if (word158(node) == 0u && word158(word158(node + 4u) + 4u) == node)
            return word158(node + 0xcu);
        uint32_t below = word158(node + 8u);
        if (below != 0u)
        {
            for (uint32_t right = word158(below + 0xcu); right != 0u; right = word158(below + 0xcu))
                below = right;
            return below;
        }
        uint32_t parent = word158(node + 4u);
        while (node == word158(parent + 8u))
        {
            node = parent;
            parent = word158(parent + 4u);
        }
        return parent;
    }

    // The result pair {node, inserted} at `result`; returns result. insert(temp, tree, x, y, key) stores the new node at temp.
    template <class Insert>
    uint64_t insertUnique158(uint64_t result, ::ga2::gptr<void> tree, ::ga2::gptr<const void> key, Insert insert)
    {
        ::ga2::GuestFrame frame(0x60u);
        w114::save(frame, 0x48, w114::kS1);
        w114::save(frame, 0x40, w114::kS0);
        w114::save(frame, 0x50, w114::kRa);
        const uint32_t header = word158(tree.addr + 4u);
        uint32_t x = word158(header + 4u);
        uint32_t y = header;
        bool goLeft = true;
        if (x != 0u)
        {
            const int32_t wanted = static_cast<int32_t>(word158(key.addr));
            while (x != 0u)
            {
                y = x;
                goLeft = wanted < static_cast<int32_t>(word158(y + 0x10u));
                x = word158(y + (goLeft ? 8u : 0xcu));
            }
        }
        const uint32_t sp = frame.addr();
        const uint32_t out = static_cast<uint32_t>(result);
        ::ga2::store<uint32_t>(sp, y);
        uint32_t temp = sp + 0x30u;
        bool direct = false;
        if (goLeft)
        {
            const uint32_t leftmost = word158(header + 8u);
            ::ga2::store<uint32_t>(sp + 0x10u, leftmost);
            if (y == leftmost)
            {
                temp = sp + 0x20u;
                direct = true;
            }
            else
                ::ga2::store<uint32_t>(sp, previous158(y));
        }
        if (!direct)
        {
            const uint32_t found = word158(sp);
            const int32_t wanted = static_cast<int32_t>(word158(key.addr));
            if (!(static_cast<int32_t>(word158(found + 0x10u)) < wanted))
            {
                ::ga2::store<uint32_t>(out, found);
                ::ga2::store<uint32_t>(out + 4u, 0u);
                return result;
            }
        }
        insert(temp, tree, widen158(x), widen158(y), key);
        const uint32_t node = word158(temp);
        ::ga2::store<uint32_t>(out + 4u, 1u);
        ::ga2::store<uint32_t>(out, node);
        return result;
    }
}

// orig zettai 0x0028fd60, mugen-1 0x002ac290, mugen-2 0x00291870, eigou-1 0x002ba2d8, eigou-2 0x002ad310; cluster C06485
// insert_unique of the 8 byte value map (node insertion Game_PairTreeInsert_C06484).
uint64_t Game_PairMapInsertUnique_C06485(uint64_t result, ::ga2::gptr<void> tree, ::ga2::gptr<const void> key)
{
    return insertUnique158(result, tree, key,
                           [](uint32_t temp, ::ga2::gptr<void> t, uint64_t x, uint64_t y, ::ga2::gptr<const void> k) {
                               (void)Game_PairTreeInsert_C06484(temp, t, x, y, k);
                           });
}

// orig zettai 0x00294c38, mugen-1 0x002b10e8, mugen-2 0x00296748, eigou-1 0x002bf130, eigou-2 0x002b2168; cluster C06600
// insert_unique of the 0x108 byte value map (node insertion Game_RecordTreeInsert_C06601).
uint64_t Game_RecordMapInsertUnique_C06600(uint64_t result, ::ga2::gptr<void> tree, ::ga2::gptr<const void> key)
{
    return insertUnique158(result, tree, key,
                           [](uint32_t temp, ::ga2::gptr<void> t, uint64_t x, uint64_t y, ::ga2::gptr<const void> k) {
                               (void)Game_RecordTreeInsert_C06601(temp, t, x, y, k);
                           });
}

GA2_END_DISC_NS
