// A handle table of the common library (N4, group C): handles are 32 bits, the low halfword indexes the slot array
// (pointer words at +4 .. +8 of the table) and the high halfword must equal the word of the generation array (pointer at
// +0x14) for the same index; the slot content is a node that sits in one of the table's lists (12 bytes each from +0x30:
// first, last, count). Names are descriptive; the layout is read from the code.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x0027ea88, mugen-1 0x0029a5e8, mugen-2 0x00280548, eigou-1 0x002a7368, eigou-2 0x0029b668; cluster 6109
// The address of the slot for a handle: low halfword is the index, which must be below the slot count; the high halfword
// must equal the generation word of that index. 0 for handle 0 or any mismatch.
gptr<void> HandleTable_Find(gptr<void> self, uint32_t handle)
{
    if (handle == 0u)
        return gptr<void>(0u);
    const uint32_t first = field<uint32_t>(self, 4);
    const int32_t count = (static_cast<int32_t>(field<uint32_t>(self, 8) - first)) >> 2;
    const uint32_t idx = handle & 0xffffu;
    const uint32_t slot = first + (idx << 2);
    if (!(static_cast<uint64_t>(idx) < static_cast<uint64_t>(static_cast<int64_t>(count))))
        return gptr<void>(0u);
    const uint32_t gen = field<uint32_t>(self, 0x14) + (idx << 2);
    const uint32_t hi = handle >> 16;
    if (::ga2::load<uint32_t>(gen) != hi)
        return gptr<void>(0u);
    return gptr<void>(slot);
}

// orig zettai 0x0027e510, mugen-1 0x0029a070, mugen-2 0x0027ffd0, eigou-1 0x002a6df0, eigou-2 0x0029b0f0; cluster 6099
// Calls HandleTable_Find with its arguments (the original spills the handle to its own stack first).
gptr<void> HandleTable_Get(gptr<void> self, uint32_t handle)
{
    return HandleTable_Find(self, handle);
}

// orig zettai 0x001060c8, mugen-1 0x00106128, mugen-2 0x00106150, eigou-1 0x00106128, eigou-2 0x00106128; cluster 97
// The slot content (the node pointer) for a handle; 0 when the handle does not resolve.
uint32_t HandleTable_GetValue(gptr<void> self, uint32_t handle)
{
    const gptr<void> slot = HandleTable_Get(self, handle);
    if (!slot)
        return 0u;
    return field<uint32_t>(slot, 0);
}

// orig zettai 0x00105200, mugen-1 0x00105260, mugen-2 0x00105288, eigou-1 0x00105260, eigou-2 0x00105260; cluster 82
// Moves the node of a handle to list `list` of the table: 0 when the handle does not resolve or its slot holds no node;
// 1 without changes when the node is already in that list (the list number is the word at +0x34 of the node). Otherwise
// unlinks the node (links at +0x1c: next, previous) from its old list, decrements that list's count, appends it to the
// new list and increments the count.
int32_t HandleTable_MoveToList(gptr<void> self, uint32_t handle, int32_t list)
{
    const gptr<void> slot = HandleTable_Get(self, handle);
    uint32_t node = 0;
    if (slot)
        node = field<uint32_t>(slot, 0);
    if (node == 0)
        return 0;
    const gptr<void> n(node);
    const int32_t oldList = field<int32_t>(n, 0x34);
    if (oldList == list)
        return 1;
    uint32_t link = node + 0x1cu;
    const uint32_t prev = field<uint32_t>(gptr<void>(link), 4);
    const uint32_t oldHead = self.addr + 0x30u + static_cast<uint32_t>(oldList) * 12u;
    if (prev == 0)
        field<uint32_t>(gptr<void>(oldHead), 0) = field<uint32_t>(gptr<void>(link), 0);
    else
        field<uint32_t>(gptr<void>(prev), 0) = field<uint32_t>(gptr<void>(link), 0);
    const uint32_t next = field<uint32_t>(gptr<void>(link), 0);
    if (next == 0)
        field<uint32_t>(gptr<void>(oldHead), 4) = field<uint32_t>(gptr<void>(link), 4);
    else
        field<uint32_t>(gptr<void>(next), 4) = field<uint32_t>(gptr<void>(link), 4);
    field<uint32_t>(gptr<void>(link), 0) = 0;
    field<uint32_t>(gptr<void>(link), 4) = 0;
    const uint32_t newHead = self.addr + static_cast<uint32_t>(list) * 12u + 0x30u;
    field<int32_t>(gptr<void>(oldHead), 8) = field<int32_t>(gptr<void>(oldHead), 8) - 1;
    const uint32_t last = field<uint32_t>(gptr<void>(newHead), 4);
    field<int32_t>(n, 0x34) = list;
    if (last != 0)
    {
        field<uint32_t>(gptr<void>(link), 4) = last;
        field<uint32_t>(gptr<void>(link), 0) = 0;
        field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(newHead), 4)), 0) = link;
        field<uint32_t>(gptr<void>(newHead), 4) = link;
    }
    else
    {
        field<uint32_t>(gptr<void>(newHead), 4) = link;
        field<uint32_t>(gptr<void>(newHead), 0) = link;
        field<uint32_t>(gptr<void>(link), 4) = 0;
        field<uint32_t>(gptr<void>(link), 0) = 0;
    }
    field<int32_t>(gptr<void>(newHead), 8) = field<int32_t>(gptr<void>(newHead), 8) + 1;
    return 1;
}

// orig zettai 0x00220890, mugen-1 0x0023a2b0, mugen-2 0x00222340, eigou-1 0x00246fb0, eigou-2 0x0023b320; cluster 4506
// The word at +0x30.
uint32_t Common_GetWord30(gptr<void> self)
{
    return field<uint32_t>(self, 0x30);
}

// orig zettai 0x00220d88, mugen-1 0x0023a7b0, mugen-2 0x00222838, eigou-1 0x002474b0, eigou-2 0x0023b820; cluster 4517
// The word at +0x18 minus the word at +4 (32 bits).
int32_t Common_GetSpan4To18(gptr<void> self)
{
    const uint32_t a = field<uint32_t>(self, 4);
    const uint32_t b = field<uint32_t>(self, 0x18);
    return static_cast<int32_t>(b - a);
}
GA2_END_DISC_NS
