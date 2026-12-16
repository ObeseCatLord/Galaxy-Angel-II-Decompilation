// t43: small routines of the common library (memmgr pool pages, memory file seek, cgman, handle table, record release).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t43.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x102b10, mugen-1 0x102b70, mugen-2 0x102b98, eigou-1 0x102b70, eigou-2 0x102b70; cluster C00039
// While the pool has fewer pages at +0x1c than the limit at +0x18 (unsigned), frees one page; only when +0x10 is 0.
void Common_FreePoolPages_C00039(gptr<void> self)
{
    if (field<uint32_t>(self, 0x10) != 0u)
        return;
    while (field<uint32_t>(self, 0x1c) < field<uint32_t>(self, 0x18))
        Common_FreePoolPage_C00018(self);
}

// orig zettai 0x21c1f0, mugen-1 0x235be0, mugen-2 0x21dca0, eigou-1 0x2428e0, eigou-2 0x236c50; cluster C04483
// Seek on a memory file (asn_fileio/asn_mem): size +0x14, position +0x18, flags +0xc (bit 1 cleared), +0x1c = -1.
// whence 0 = start, 1 = current, 2 = end. offset and whence are whole registers (SLTI/BEQ/SLTU/BLTZ on them).
// Returns -1 when the size is 0, else 0.
int32_t Common_SeekMemFile_C04483(gptr<void> self, int64_t offset, int64_t whence)
{
    const uint32_t flags = field<uint32_t>(self, 0xc);
    const int64_t size = static_cast<int32_t>(field<uint32_t>(self, 0x14));
    field<int32_t>(self, 0x1c) = -1;
    field<uint32_t>(self, 0xc) = flags & 0xfffffffdu;
    if (size == 0)
        return -1;
    uint32_t &position = field<uint32_t>(self, 0x18);
    const uint64_t usize = static_cast<uint64_t>(size);
    if (whence == 1)
    {
        const int64_t current = static_cast<int32_t>(position);
        if (offset >= 0)
        {
            const int64_t remaining = static_cast<int32_t>(static_cast<uint32_t>(size) - static_cast<uint32_t>(current));
            if (static_cast<uint64_t>(remaining) < static_cast<uint64_t>(offset))
            {
                position = static_cast<uint32_t>(size);
                return 0;
            }
            position = static_cast<uint32_t>(current) + static_cast<uint32_t>(offset);
        }
        else if (current < 0)
            position = static_cast<uint32_t>(current) + static_cast<uint32_t>(offset);
        else
        {
            int32_t moved = static_cast<int32_t>(static_cast<uint32_t>(current) + static_cast<uint32_t>(offset));
            if (moved < 0)
                moved = 0;
            position = static_cast<uint32_t>(moved);
        }
    }
    else if (whence == 0)
    {
        if (offset < 0)
            position = 0u;
        else
        {
            uint64_t target = static_cast<uint64_t>(offset);
            if (!(target < usize))
                target = usize;
            position = static_cast<uint32_t>(target);
        }
    }
    else if (whence == 2)
    {
        if (offset > 0)
            position = static_cast<uint32_t>(size);
        else
        {
            const int64_t negated = static_cast<int32_t>(0u - static_cast<uint32_t>(offset));
            if (usize < static_cast<uint64_t>(negated))
                position = 0u;
            else
                position = static_cast<uint32_t>(size) + static_cast<uint32_t>(offset);
        }
    }
    return 0;
}

// orig zettai 0x1201b8, mugen-1 0x1203d0, mugen-2 0x120238, eigou-1 0x1203d0, eigou-2 0x1203d0; cluster C00553
// cgman: for an object of type 4 (+8), walks the entries of the table at +0x28 (count +0x14, 0x40 bytes each from +0x18)
// whose flag bit 1 (+0x28) is set and whose slot pointer (array at +0x2c) is non-null: clears bit 24 of the slot object's
// +0x10 and remembers the smallest non-negative key (+0x2c of the entry; the first wins on ties). Sets bit 24 on the
// object of the winner and returns its key, -1 when none. obj is tested as a whole register.
int32_t Common_SelectLowestKey_C00553(gptr<void> unused, uint64_t obj)
{
    (void)unused;
    if (obj == 0u)
        return -1;
    const gptr<void> object(static_cast<uint32_t>(obj));
    if (field<uint32_t>(object, 8) != 4u)
        return -1;
    const gptr<void> table(field<uint32_t>(object, 0x28));
    const uint32_t count = field<uint32_t>(table, 0x14);
    int32_t best = -1;
    uint32_t bestIndex = count;
    for (uint32_t i = 0; i < count; ++i)
    {
        const gptr<void> entry(table.addr + 0x18u + (i << 6));
        if ((field<uint32_t>(entry, 0x28) & 2u) == 0u)
            continue;
        const gptr<void> slot(field<uint32_t>(object, 0x2c) + (i << 2));
        const uint32_t target = field<uint32_t>(slot, 0);
        if (target == 0u)
            continue;
        const int32_t key = field<int32_t>(entry, 0x2c);
        if (key >= 0 && (best == -1 || key < best))
        {
            best = key;
            bestIndex = i;
        }
        field<uint32_t>(gptr<void>(target), 0x10) &= 0xfeffffffu;
    }
    if (bestIndex != count)
    {
        const uint32_t target = field<uint32_t>(gptr<void>(field<uint32_t>(object, 0x2c) + (bestIndex << 2)), 0);
        field<uint32_t>(gptr<void>(target), 0x10) |= 0x1000000u;
    }
    return best;
}

// orig zettai 0x105320, mugen-1 0x105380, mugen-2 0x1053a8, eigou-1 0x105380, eigou-2 0x105380; cluster C00083
// Looks the handle up, stores value at +0x38 of the object, and unless bit 2 of its +0x3c is already set (returns 4) queues
// the node at +0x28 of the object on the list (head +0x1430, tail +0x1434, count +0x1438) of self. An object whose
// flag test (Common_TestFlagBits3C) is true is not queued. Sets bit 2 and returns 1; returns 0 for an unknown handle.
int32_t Common_QueueHandleObject_C00083(gptr<void> self, uint32_t handle, uint32_t value)
{
    const gptr<void> slot = HandleTable_Get(self, handle);
    uint32_t objectAddr = 0u;
    if (slot.addr != 0u)
        objectAddr = field<uint32_t>(slot, 0);
    if (objectAddr == 0u)
        return 0;
    const gptr<void> object(objectAddr);
    const uint32_t flagsBefore = field<uint32_t>(object, 0x3c) & 4u;
    field<uint32_t>(object, 0x38) = value;
    if (flagsBefore != 0u)
        return static_cast<int32_t>(flagsBefore);
    if (Common_TestFlagBits3C(object) == 0u)
    {
        const gptr<void> list(self.addr + 0x1430u);
        const uint32_t node = objectAddr + 0x28u;
        const uint32_t tail = field<uint32_t>(list, 4);
        if (tail != 0u)
        {
            field<uint32_t>(gptr<void>(tail), 0) = node;
            field<uint32_t>(gptr<void>(node), 0) = 0u;
            field<uint32_t>(list, 4) = node;
        }
        else
        {
            const uint32_t head = field<uint32_t>(list, 0);
            if (head == 0u)
            {
                field<uint32_t>(list, 0) = node;
                field<uint32_t>(list, 4) = node;
                field<uint32_t>(gptr<void>(node), 0) = 0u;
            }
            else
            {
                field<uint32_t>(gptr<void>(node), 0) = head;
                field<uint32_t>(list, 0) = node;
            }
        }
        field<uint32_t>(list, 8) = field<uint32_t>(list, 8) + 1u;
    }
    field<uint32_t>(object, 0x3c) = field<uint32_t>(object, 0x3c) | 4u;
    return 1;
}

// orig zettai 0x106ea8, mugen-1 0x106f08, mugen-2 0x106f30, eigou-1 0x106f08, eigou-2 0x106f08; cluster C00130
// Releases a table of 0x10 byte records (begin +4, end +8): for each record with a node at +8 the node's tree is released
// (C06121) and the links of the node at +4 are reset, then the payload at +4 goes back to the default heap (C00024, source
// string D01568, line 0x86). Then the table itself at +4 (also when begin == end, without the null check), and with bit 0
// of flags the object itself through C00060.
void Common_ReleaseRecordTable_C00130(gptr<void> self, uint64_t flags)
{
    const gptr<void> heap(kData_Heap_Default);
    const gptr<const char> file(kData_Str_C00130_file);
    uint32_t record = field<uint32_t>(self, 4);
    const uint32_t end = field<uint32_t>(self, 8);
    if (record == end)
    {
        C00024(heap, gptr<void>(field<uint32_t>(self, 4)), file.addr, 0x86u);
    }
    else
    {
        do
        {
            const gptr<void> r(record);
            if (field<uint32_t>(r, 8) != 0u)
            {
                const uint32_t payload = field<uint32_t>(r, 4);
                C06121(r, gptr<void>(field<uint32_t>(gptr<void>(payload), 4)));
                field<uint32_t>(r, 8) = 0u;
                field<uint32_t>(gptr<void>(field<uint32_t>(r, 4)), 8) = field<uint32_t>(r, 4);
                field<uint32_t>(gptr<void>(field<uint32_t>(r, 4)), 4) = 0u;
                field<uint32_t>(gptr<void>(field<uint32_t>(r, 4)), 0xc) = field<uint32_t>(r, 4);
            }
            const uint32_t payload = field<uint32_t>(r, 4);
            record += 0x10u;
            C00024(heap, gptr<void>(payload), file.addr, 0x86u);
        } while (record != end);
        const uint32_t table = field<uint32_t>(self, 4);
        if (table != 0u)
            C00024(heap, gptr<void>(table), file.addr, 0x86u);
    }
    if ((flags & 1u) != 0u)
        C00060(self);
}

// orig zettai 0x113150, mugen-1 0x1131e0, mugen-2 0x1131d0, eigou-1 0x1131e0, eigou-2 0x1131e0; cluster C00302
// Destructor with the delete flag (bit 0 of flags, whole register): sets the vtable word, [family B: releases the buffer at
// +0x38 and clears it,] releases +0x28, destroys the array at +0x24 back to front (0x50 byte elements, count at array-8)
// with C00345(element, 2), releases the array block (array-8), and with the flag releases self (tail call, its result).
uint64_t Common_DestroyArrayObject_C00302(gptr<void> self, uint64_t flags)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    field<uint32_t>(self, 0) = kData_Vtbl_C00302_A;
#else
    field<uint32_t>(self, 0) = kData_Vtbl_C00302_B;
    const uint32_t buffer = field<uint32_t>(self, 0x38);
    if (buffer != 0u)
        C00060(gptr<void>(buffer));
    field<uint32_t>(self, 0x38) = 0u;
#endif
    const uint32_t block = field<uint32_t>(self, 0x28);
    if (block != 0u)
        C00062(gptr<void>(block));
    uint32_t array = field<uint32_t>(self, 0x24);
    if (array != 0u)
    {
        const uint32_t count = field<uint32_t>(gptr<void>(array - 8u), 0);
        uint32_t element = array + count * 0x50u;
        const bool any = array != element;
        element -= 0x50u;
        if (any)
        {
            for (;;)
            {
                C00345(gptr<void>(element), 2u);
                array = field<uint32_t>(self, 0x24);
                const bool last = array == element;
                element -= 0x50u;
                if (last)
                    break;
            }
        }
        C00062(gptr<void>(array - 8u));
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}
GA2_END_DISC_NS
