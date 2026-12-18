// Wave t105, common: the small users of the lazily created handle table object (0x144C bytes, built by
// Common_InitRaHandleTables_C00077, pointer variable kData_Ptr_HandleTables_t105) in the link-order block repnew..fileio:
// C00093, C00120..C00123, C00127, C00128. Every one of them starts with the same prologue (the table is created when the
// pointer variable is still zero: C00059(0x144C), C00077, store). Names are descriptive (no symbols); every number that
// differs between the discs is a data address.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word(uint32_t base, uint32_t offset) { return at<uint32_t>(base + offset); }

    // The shared prologue: the table object of the pointer variable, created first when the variable is zero.
    uint32_t handleTables()
    {
        uint32_t tables = at<uint32_t>(kData_Ptr_HandleTables_t105);
        if (tables == 0u)
        {
            tables = C00059(0x144Cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            at<uint32_t>(kData_Ptr_HandleTables_t105) = tables;
        }
        return tables;
    }

    // The content of the slot of a handle (the node pointer), 0 when the handle does not resolve (the listing's
    // `beqz v0 / lw v1, 0(v0)` after HandleTable_Get).
    uint32_t slotContent(uint32_t tables, uint32_t handle)
    {
        const gptr<void> slot = HandleTable_Get(gptr<void>(tables), handle);
        return slot.addr != 0u ? at<uint32_t>(slot.addr) : 0u;
    }

    // In-order successor in the red-black tree whose header node is the word at +4 of the container (node: +4 parent, +8 left,
    // +0xC right; the header's +8 is the leftmost node), as C00127 / C00128 step it. The loop steps are the listing's loads, in
    // the listing's order.
    uint32_t treeNext(uint32_t cursor)
    {
        const uint32_t right = word(cursor, 0xC);
        if (right == 0u)
        {
            uint32_t a0 = cursor;
            uint32_t v1 = word(a0, 4);
            if (a0 == word(v1, 0xC))
            {
                cursor = v1;
                for (;;)
                {
                    a0 = v1;
                    v1 = word(v1, 4);
                    if (a0 != word(v1, 0xC))
                        break;
                    cursor = v1;
                }
            }
            if (word(a0, 0xC) != v1)
                cursor = v1;
            return cursor;
        }
        cursor = right;
        if (word(cursor, 8) != 0u)
        {
            do
            {
                cursor = word(cursor, 8);
            } while (word(cursor, 8) != 0u);
        }
        return cursor;
    }
}

// orig zettai 0x00105d50, mugen-1 0x00105db0, mugen-2 0x00105dd8, eigou-1 0x00105db0, eigou-2 0x00105db0; cluster C00093
// descriptive name: removes the node a handle resolves to from the intrusive list of its owner. The node's word +0xC is the owner
// (compared as a whole register with a0, sign extended word against the 64 bit argument: a mismatch returns 1 without a change);
// +0 / +4 are next / previous, the owner's head, tail and count are at +0x10, +0x14 and +0x18. The owner word and both links of the
// node are cleared and the count decremented. Returns 0 when the handle resolves to no node, otherwise 1.
int32_t Common_RemoveHandleFromOwnerList_C00093(uint64_t owner, uint32_t handle)
{
    const uint32_t tables = handleTables();
    const uint32_t node = slotContent(tables, handle);
    if (node == 0u)
        return 0;
    const uint32_t ownerWord = word(node, 0xC);
    if (widen(ownerWord) != owner)
        return 1;
    const uint32_t prev = word(node, 4);
    const uint32_t list = ownerWord + 0x10u;
    at<uint32_t>(node + 0xCu) = 0u;
    if (prev == 0u)
        at<uint32_t>(list) = word(node, 0);
    else
        at<uint32_t>(prev) = word(node, 0);
    const uint32_t next = word(node, 0);
    const uint32_t previous = word(node, 4);
    if (next == 0u)
        at<uint32_t>(list + 4u) = previous;
    else
        at<uint32_t>(next + 4u) = previous;
    const uint32_t count = list + 8u;
    at<uint32_t>(node + 4u) = 0u;
    const uint32_t value = at<uint32_t>(count);
    at<uint32_t>(node) = 0u;
    at<uint32_t>(count) = value - 1u;
    return 1;
}

// orig zettai 0x00106828, mugen-1 0x00106888, mugen-2 0x001068b0, eigou-1 0x00106888, eigou-2 0x00106888; cluster C00120
// descriptive name: 1 when the handle resolves to a non-zero node and the word +0xC of self is non-zero and equal to that node,
// otherwise 0.
int32_t Common_HandleIsWordC_C00120(gptr<void> self, uint32_t handle)
{
    const uint32_t tables = handleTables();
    const uint32_t node = slotContent(tables, handle);
    if (node == 0u)
        return 0;
    const uint32_t value = word(self.addr, 0xC);
    if (value == 0u)
        return 0;
    return value == node ? 1 : 0;
}

// orig zettai 0x001068c8, mugen-1 0x00106928, mugen-2 0x00106950, eigou-1 0x00106928, eigou-2 0x00106928; cluster C00121
// descriptive name: 1 when the handle resolves to a node whose word +0xC (its owner) is non-zero and equal to a0, otherwise 0.
// a0 is a whole register compared with the sign extended word (beq v1, s2), so it is a 64 bit argument.
int32_t Common_HandleOwnerIs_C00121(uint64_t owner, uint32_t handle)
{
    const uint32_t tables = handleTables();
    const uint32_t node = slotContent(tables, handle);
    if (node == 0u)
        return 0;
    const uint32_t value = word(node, 0xC);
    if (value == 0u)
        return 0;
    return widen(value) == owner ? 1 : 0;
}

// orig zettai 0x00106968, mugen-1 0x001069c8, mugen-2 0x001069f0, eigou-1 0x001069c8, eigou-2 0x001069c8; cluster C00122
// descriptive name: HandleTable_MoveToList(tables, word +0x30 of self, list). The listing leaves the callee's v0 untouched after
// the call; it is not returned (void, as the other leftover-v0 natives).
void Common_MoveWord30HandleToList_C00122(gptr<void> self, int32_t list)
{
    const uint32_t tables = handleTables();
    (void)HandleTable_MoveToList(gptr<void>(tables), word(self.addr, 0x30), list);
}

// orig zettai 0x001069e0, mugen-1 0x00106a40, mugen-2 0x00106a68, eigou-1 0x00106a40, eigou-2 0x00106a40; cluster C00123
// descriptive name: Common_QueueHandleObject_C00083(tables, word +0x30 of self, value); its result is a leftover v0 and not returned.
void Common_QueueWord30Handle_C00123(gptr<void> self, uint32_t value)
{
    const uint32_t tables = handleTables();
    (void)Common_QueueHandleObject_C00083(gptr<void>(tables), word(self.addr, 0x30), value);
}

// orig zettai 0x00106ad8, mugen-1 0x00106b38, mugen-2 0x00106b60, eigou-1 0x00106b38, eigou-2 0x00106b38; cluster C00127
// descriptive name: walks the red-black tree of the container (header node = word +4 of self, key word +0x10 of each node: a handle)
// in order and stores, for every key whose handle resolves to a non-zero slot content, that content to the output array. The table
// pointer variable is read (and created when zero) once per node, in the loop; an empty tree touches nothing. Returns the number
// of words stored.
int32_t Common_CollectHandleValues_C00127(gptr<void> self, gptr<uint32_t> out)
{
    int32_t count = 0;
    uint32_t dest = out.addr;
    const uint32_t header = word(self.addr, 4);
    uint32_t cursor = word(header, 8);
    if (cursor == header)
        return count;
    do
    {
        const uint32_t tables = handleTables();
        const uint32_t value = HandleTable_GetValue(gptr<void>(tables), word(cursor, 0x10));
        if (value != 0u)
        {
            at<uint32_t>(dest) = value;
            dest += 4u;
            ++count;
        }
        cursor = treeNext(cursor);
    } while (cursor != header);
    return count;
}

// orig zettai 0x00106c28, mugen-1 0x00106c88, mugen-2 0x00106cb0, eigou-1 0x00106c88, eigou-2 0x00106c88; cluster C00128
// descriptive name: as Common_CollectHandleValues_C00127 but stops as soon as the number of stored words equals max (a whole
// register compared with the sign extended count, beq s2, s5: max <= 0 never stops it). Returns the number stored.
int32_t Common_CollectHandleValuesMax_C00128(gptr<void> self, gptr<uint32_t> out, int64_t max)
{
    int32_t count = 0;
    uint32_t dest = out.addr;
    const uint32_t header = word(self.addr, 4);
    uint32_t cursor = word(header, 8);
    if (cursor == header)
        return count;
    do
    {
        const uint32_t tables = handleTables();
        const uint32_t value = HandleTable_GetValue(gptr<void>(tables), word(cursor, 0x10));
        if (value != 0u)
        {
            ++count;
            at<uint32_t>(dest) = value;
            dest += 4u;
            if (static_cast<int64_t>(count) == max)
                return count;
        }
        cursor = treeNext(cursor);
    } while (cursor != header);
    return count;
}
GA2_END_DISC_NS
