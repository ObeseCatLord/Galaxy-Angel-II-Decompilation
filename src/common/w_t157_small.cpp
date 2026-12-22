// Wave t157, common: the counting release of asn/asn_mem.c and the unique insert / erase-by-key of the CTaskGroup key tree
// (std::_Rb_tree<u32>: header at tree+4, header->parent = root, header->left = leftmost; node +8 left, +0xc right, +0x10 key).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t157.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t load32(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void store32(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
}

// orig zettai 0x21c470, mugen-1 0x235e60, mugen-2 0x21df20, eigou-1 0x242b60, eigou-2 0x236ed0; cluster C04487
// descriptive name (string asn/asn_mem.c): releases the block to the default heap (C00024, line 0x3d) and counts the release;
// v0 is left holding the new count.
int32_t Asn_FreeBlock_C04487(::ga2::gptr<void> block)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    (void)C00024(gptr<void>(kData_Heap_Default_t157), block, kData_Str_AsnMemFile_t157, 0x3du);
    const uint32_t count = load32(kData_Word_AsnFreeCount_t157) + 1u;
    store32(kData_Word_AsnFreeCount_t157, count);
    return static_cast<int32_t>(count);
}

// orig zettai 0x27eae8, mugen-1 0x29a648, mugen-2 0x2805a8, eigou-1 0x2a73c8, eigou-2 0x29b6c8; cluster C06110
// descriptive name: unique insert of *key; stores {node, inserted} at out and returns out (a0 whole).
uint64_t Game_InsertUniqueTaskGroupKey_C06110(uint64_t out, ::ga2::gptr<void> tree, ::ga2::gptr<const uint32_t> key)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x48, w114::kS1);
    w114::save(frame, 0x40, w114::kS0);
    w114::save(frame, 0x50, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t result = static_cast<uint32_t>(out);

    const uint32_t header = load32(tree.addr + 4u);
    uint32_t parent = header;
    uint32_t node = load32(header + 4u);
    bool below = true;
    if (node != 0u)
    {
        const uint32_t wanted = load32(key.addr);
        do
        {
            parent = node;
            below = wanted < load32(node + 0x10u);
            node = below ? load32(node + 8u) : load32(node + 0xcu);
        } while (node != 0u);
    }
    store32(sp, parent);

    uint32_t slot = 0u; // nonzero: the frame word C06114 returns the new node through
    uint32_t previous = parent;
    if (below)
    {
        const uint32_t leftmost = load32(header + 8u);
        store32(sp + 0x10u, leftmost);
        if (parent == leftmost)
            slot = sp + 0x20u;
        else
        {
            // predecessor of parent
            if (load32(parent) == 0u && load32(load32(parent + 4u) + 4u) == parent)
                previous = load32(parent + 0xcu);
            // UNVERIFIED: the left-child arm cannot be taken, the descent stopped going left only at an empty link.
            else if (const uint32_t left = load32(parent + 8u); left != 0u)
            {
                previous = left;
                while (const uint32_t right = load32(previous + 0xcu))
                    previous = right;
            }
            else
            {
                uint32_t child = parent;
                previous = load32(child + 4u);
                while (child == load32(previous + 8u))
                {
                    child = previous;
                    previous = load32(previous + 4u);
                }
            }
            store32(sp, previous);
        }
    }
    if (slot == 0u)
    {
        const uint32_t wanted = load32(key.addr);
        if (load32(previous + 0x10u) < wanted)
            slot = sp + 0x30u;
    }
    if (slot == 0u)
    {
        store32(result, previous);
        store32(result + 4u, 0u);
        return out;
    }
    (void)Game_InsertTaskGroupTreeNode_C06114(slot, tree, 0u,
                                              static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(parent))), key);
    const uint32_t inserted = load32(slot);
    store32(result + 4u, 1u);
    store32(result, inserted);
    return out;
}

// orig zettai 0x27ec60, mugen-1 0x29a7c0, mugen-2 0x280720, eigou-1 0x2a7540, eigou-2 0x29b840; cluster C06111
// descriptive name: erases every node with *key (equal range by C06116 / C06117, counted, then C06115); returns the count.
int32_t Game_EraseTaskGroupKey_C06111(::ga2::gptr<void> tree, ::ga2::gptr<const uint32_t> key)
{
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0xa0, w114::kS0);
    w114::save(frame, 0xa8, w114::kS1);
    w114::save(frame, 0xb0, w114::kS2);
    w114::save(frame, 0xb8, w114::kS3);
    w114::save(frame, 0xc0, w114::kRa);
    const uint32_t sp = frame.addr();

    (void)Common_C06116(gptr<void>(sp + 0x10u), tree, key);
    (void)Game_StoreUnsignedPredecessor_C06117(gptr<void>(sp + 0x20u), tree, key);
    const uint32_t first = load32(sp + 0x10u);
    store32(sp, first);
    const uint32_t last = load32(sp + 0x20u);
    store32(sp + 0x30u, 0u);
    store32(sp + 4u, last);

    uint32_t it = first;
    while (it != last)
    {
        if (const uint32_t right = load32(it + 0xcu); right != 0u)
        {
            it = right;
            while (const uint32_t left = load32(it + 8u))
                it = left;
        }
        else
        {
            uint32_t child = it;
            uint32_t up = load32(child + 4u);
            while (child == load32(up + 0xcu))
            {
                child = up;
                up = load32(up + 4u);
            }
            if (load32(child + 0xcu) != up)
                child = up;
            it = child;
        }
        store32(sp + 0x30u, load32(sp + 0x30u) + 1u);
    }

    store32(sp + 0x80u, load32(sp));
    store32(sp + 0x90u, load32(sp + 4u));
    Game_EraseTaskGroupTreeRange_C06115(tree, gptr<uint32_t>(sp + 0x80u), gptr<const uint32_t>(sp + 0x90u));
    return static_cast<int32_t>(load32(sp + 0x30u));
}
GA2_END_DISC_NS
