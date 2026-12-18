// t66, game: containers of CTaskGroup trees (allocation tag "RA:CTaskGroup", common/repalloc.h): the 0x10 byte records hold a
// header node pointer at +4 (an _Rb_tree style header: +4 root, +8 leftmost, +0xc rightmost), a count at +8 and a byte at +0xc.
// C06113 assigns one record from another, C06119 and C06120 copy a range of records / one record count times with the
// record copy that allocates the header node (C00022, 0x14 bytes, align 0x10, line 0x7b) and copies the tree (C06118).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void put(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }

    // After a tree copy: the record's header node (+4) holds the root at +4. Its leftmost node (the +8 chain from the root) is stored
    // at header + 8; then the rightmost (the +0xc chain, from the root read again through the record) is found and returned with
    // the slot header + 0xc it belongs to (the caller stores it after its own load of the count).
    uint32_t walkExtremes(uint32_t record, uint32_t &rightSlot)
    {
        {
            const uint32_t head = word(record, 4);
            uint32_t a0 = word(head, 4);
            uint32_t step = word(a0, 8);
            if (step != 0u)
            {
                do
                {
                    a0 = step;
                    step = word(a0, 8);
                } while (step != 0u);
            }
            put(head + 8u, 0, a0);
        }
        const uint32_t head = word(record, 4);
        rightSlot = head + 0xCu;
        uint32_t a0 = word(head, 4);
        uint32_t step = word(a0, 0xC);
        if (step != 0u)
        {
            do
            {
                a0 = step;
                step = word(a0, 0xC);
            } while (step != 0u);
        }
        return a0;
    }

    // The record copy of C06119 / C06120 (the same listing body): `dstReg` is the destination record's register (s0, a0 of the
    // tree copy), `src` the source record.
    void copyRecord(uint64_t dstReg, uint32_t src)
    {
        const uint32_t dst = static_cast<uint32_t>(dstReg);
        put(dst, 4, 0u);
        const uint32_t label = at<uint32_t>(kData_Label_TaskGroupTag);
        const uint32_t node = C00022(gptr<void>(kData_Heap_Default), 0x14u, 0x10u, gptr<const char>(label),
                                     gptr<const char>(kData_File_Repalloc_2d8610), 0x7bu)
                                  .addr;
        put(dst, 8, 0u);
        put(dst, 4, node);
        field<uint8_t>(gptr<void>(dst), 0xC) = field<uint8_t>(gptr<void>(src), 0xC);
        const uint32_t root = word(word(src, 4), 4);
        if (root != 0u)
        {
            put(node, 0, 0u);
            const uint32_t copy = Game_CopyTaskGroupTree_C06118(dstReg, gptr<void>(root), gptr<void>(node)).addr;
            put(word(dst, 4), 4, copy);
            uint32_t slot = 0u;
            const uint32_t rightmost = walkExtremes(dst, slot);
            put(slot, 0, rightmost);
        }
        else
        {
            put(node, 4, 0u);
            put(node, 0, 0u);
            put(word(dst, 4), 8, word(dst, 4));
            put(word(dst, 4), 0xC, word(dst, 4));
        }
        put(dst, 8, word(src, 8));
    }
}

// orig zettai 0x27f2a8, mugen-1 0x29ae08, mugen-2 0x280d68, eigou-1 0x2a7b88, eigou-2 0x29be88; cluster C06113
// descriptive name (CTaskGroup records, source string common/repalloc.h line 0x86): assignment of the record `other` to the
// record `self` (both whole registers; nothing happens when equal). A non-empty destination (count at +8) first releases its
// tree: each node of the left chain (the root, header +4 -> +4, then the +8 links) has its right subtree (+0xc) released through
// C06121(self, right) and the node itself through C00024 (default heap, common/repalloc.h line 0x86), then
// the header is reset (+8 = +0xc = the header itself, +4 = 0, count 0). Then the byte at +0xc is copied; an empty source
// tree resets the header (root 0, leftmost = rightmost = header) and ends (the count stays 0), otherwise the tree is copied
// with C06118(self, source root, header), the header's leftmost and rightmost pointers are set and the count is copied.
// Returns self (the whole register).
uint64_t Game_AssignTaskGroupTree_C06113(uint64_t self, uint64_t other)
{
    if (self == other)
        return self;
    const uint32_t dst = static_cast<uint32_t>(self);
    const uint32_t src = static_cast<uint32_t>(other);
    if (word(dst, 8) == 0u)
    {
        put(dst, 8, 0u);
    }
    else
    {
        const uint32_t head = word(dst, 4);
        uint32_t node = word(head, 4);
        if (node == 0u)
        {
            put(head, 8, head);
        }
        else
        {
            uint32_t right = word(node, 0xC);
            for (;;)
            {
                C06121(gptr<void>(dst), gptr<void>(right));
                const uint32_t next = word(node, 8);
                C00024(gptr<void>(kData_Heap_Default), gptr<void>(node), kData_File_Repalloc_2d8610, 0x86u);
                node = next;
                if (node == 0u)
                    break;
                right = word(node, 0xC);
            }
            const uint32_t again = word(dst, 4);
            put(again, 8, again);
        }
        put(dst, 8, 0u);
        put(word(dst, 4), 4, 0u);
        put(word(dst, 4), 0xC, word(dst, 4));
        put(dst, 8, 0u);
    }
    field<uint8_t>(gptr<void>(dst), 0xC) = field<uint8_t>(gptr<void>(src), 0xC);
    const uint32_t root = word(word(src, 4), 4);
    if (root == 0u)
    {
        put(word(dst, 4), 4, 0u);
        put(word(dst, 4), 8, word(dst, 4));
        put(word(dst, 4), 0xC, word(dst, 4));
        return self;
    }
    const uint32_t headNow = word(dst, 4);
    const uint32_t copy = Game_CopyTaskGroupTree_C06118(self, gptr<void>(root), gptr<void>(headNow)).addr;
    put(word(dst, 4), 4, copy);
    uint32_t slot = 0u;
    const uint32_t rightmost = walkExtremes(dst, slot);
    const uint32_t count = word(src, 8);
    put(slot, 0, rightmost);
    put(dst, 8, count);
    return self;
}

// orig zettai 0x2800a0, mugen-1 0x29bc00, mugen-2 0x281b60, eigou-1 0x2a8980, eigou-2 0x29cc80; cluster C06119
// descriptive name (CTaskGroup records, allocation tag RA:CTaskGroup, common/repalloc.h line 0x7b): copies the 0x10 byte records
// [first, last) to the records starting at dest (all whole registers; the cursors step by 0x10). A null destination skips the
// copy but still advances. Each copy allocates the header node (C00022: default heap, 0x14, align 0x10, the word at
// kData_Label_TaskGroupTag as name), copies the byte at +0xc, builds the tree copy (C06118) or an empty header, and copies the
// count from +8. Returns the destination cursor after the last record.
uint64_t Game_CopyTaskGroupRecords_C06119(uint64_t first, uint64_t last, uint64_t dest)
{
    if (first == last)
        return dest;
    do
    {
        if (dest != 0u)
            copyRecord(dest, static_cast<uint32_t>(first));
        first = widen(static_cast<uint32_t>(first) + 0x10u);
        dest = widen(static_cast<uint32_t>(dest) + 0x10u);
    } while (first != last);
    return dest;
}

// orig zettai 0x280208, mugen-1 0x29bd68, mugen-2 0x281cc8, eigou-1 0x2a8ae8, eigou-2 0x29cde8; cluster C06120
// descriptive name (the fill beside Game_CopyTaskGroupRecords_C06119, same record copy): count copies of the record at src into
// the records starting at dest (count and dest are whole registers; the count steps down by one with a 32 bit add, the
// cursor by 0x10). A null destination skips the copy but still advances. Returns the destination cursor.
uint64_t Game_FillTaskGroupRecords_C06120(uint64_t dest, uint64_t count, gptr<const void> src)
{
    if (count == 0u)
        return dest;
    do
    {
        if (dest != 0u)
            copyRecord(dest, src.addr);
        count = widen(static_cast<uint32_t>(count) - 1u);
        dest = widen(static_cast<uint32_t>(dest) + 0x10u);
    } while (count != 0u);
    return dest;
}
GA2_END_DISC_NS
