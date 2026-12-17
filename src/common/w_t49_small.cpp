// t49: small routines of the common library (a word flag range, a base name copy, a named entry setter, two list node
// builders, a file cache read, two state tables).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t49.h"
#include "ga2/field.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The pointer vector of a list object: begin +4, end +8, capacity end +0xc. When it is full C06133 inserts the node
    // at the end (it reads the node pointer from the guest stack slot), else the node pointer is stored at the end
    // (unless that is null) and the end advances by one element. Then C00388 refreshes the width of the vector.
    void appendNode(gptr<void> self, uint32_t end, uint32_t capacity, uint32_t node, gptr<uint32_t> slot)
    {
        if (end == capacity)
            C06133(self, gptr<void>(end), gptr<const uint32_t>(slot.addr));
        else
        {
            if (end != 0u)
                field<uint32_t>(gptr<void>(end), 0) = node;
            field<uint32_t>(self, 8) = end + 4u;
        }
        Common_UpdateNameWidth_C00388(self);
    }
}

// orig zettai 0x1064e8, mugen-1 0x106548, mugen-2 0x106570, eigou-1 0x106548, eigou-2 0x106548; cluster C00110
// Sets (set non-zero, a whole register) or clears bit 0 of the words first .. last - 1 of the array at +0xc30 of self.
// first and last are compared as whole signed registers; the word count last - first and the address are 32 bit sums, and
// the loop runs until that 32-bit count reaches zero (a difference of 0 modulo 2^32 with first < last runs 2^32 times).
void Common_SetWordBit0Range_C00110(gptr<void> self, int64_t set, int64_t first, int64_t last)
{
    if (!(first < last))
        return;
    uint32_t count = static_cast<uint32_t>(last) - static_cast<uint32_t>(first);
    uint32_t word = self.addr + (static_cast<uint32_t>(first) << 2) + 0xc30u;
    do
    {
        uint32_t value = field<uint32_t>(gptr<void>(word), 0);
        if (set != 0)
            value |= 1u;
        else
            value &= 0xfffffffeu;
        field<uint32_t>(gptr<void>(word), 0) = value;
        --count;
        word += 4u;
    } while (count != 0u);
}

// orig zettai 0x10a638, mugen-1 0x10a698, mugen-2 0x10a6b8, eigou-1 0x10a698, eigou-2 0x10a698; cluster C00176
// Copies the last component of path (the text after the last '/', else after the last '\\', else the whole path) into the
// buffer dst of size bytes: when the component fits (its length < size, size compared as a whole signed register) it is
// copied with strcpy (a tail call: the result is strcpy's), else with strncpy of size - 1 bytes (32 bit) and a zero byte
// at dst + size - 1. Returns dst (the callee's result).
gptr<char> Common_CopyBaseName_C00176(gptr<char> dst, gptr<const char> path, int64_t size)
{
    gptr<char> separator = Libc_strrchr(path, 0x2f);
    if (separator.addr == 0u)
        separator = Libc_strrchr(path, 0x5c);
    const uint32_t length = Libc_strlen(path);
    const uint32_t limit = static_cast<uint32_t>(size) - 1u;
    uint32_t source = path.addr;
    if (separator.addr != 0u)
    {
        const int32_t remaining = static_cast<int32_t>(length + (path.addr - separator.addr) - 1u);
        source = separator.addr + 1u;
        if (static_cast<int64_t>(remaining) < size)
            return Libc_strcpy(dst, gptr<const char>(source));
    }
    const gptr<char> result = Libc_strncpy(dst, gptr<const char>(source), limit);
    field<uint8_t>(gptr<void>(dst.addr + static_cast<uint32_t>(size) - 1u), 0) = 0u;
    return result;
}

// orig zettai 0x115be8, mugen-1 0x115cb0, mugen-2 0x115c68, eigou-1 0x115cb0, eigou-2 0x115cb0; cluster C00380
// Over the pointer vector at +4 .. +8 of self: finds the first entry whose name (the string at +4 of the entry) equals
// name (strcmp 0) and sets it up: +0x28 = value, +0x14 = 1, +0xc = 0, +0x10 = max(count - 1, 0) and +8 = max(min(+8,
// +0x10), 0) (signed). Nothing happens without a match. (v0 at the return is not a result of the original.)
void Common_SetNamedEntryRange_C00380(gptr<void> self, gptr<const char> name, int32_t count, uint32_t value)
{
    uint32_t cursor = field<uint32_t>(self, 4);
    if (cursor == field<uint32_t>(self, 8))
        return;
    const int32_t last = static_cast<int32_t>(static_cast<uint32_t>(count) - 1u);
    uint32_t entry = field<uint32_t>(gptr<void>(cursor), 0);
    for (;;)
    {
        cursor += 4u;
        if (Libc_strcmp(gptr<const char>(field<uint32_t>(gptr<void>(entry), 4)), name) == 0)
            break;
        if (cursor == field<uint32_t>(self, 8))
            return;
        entry = field<uint32_t>(gptr<void>(cursor), 0);
    }
    const gptr<void> item(entry);
    const int32_t high = last < 0 ? 0 : last;
    int32_t current = field<int32_t>(item, 8);
    field<uint32_t>(item, 0x28) = value;
    field<uint32_t>(item, 0x14) = 1u;
    if (!(current < high))
        current = high;
    field<uint32_t>(item, 0xc) = 0u;
    field<int32_t>(item, 0x10) = high;
    if (current < 0)
        current = 0;
    field<int32_t>(item, 8) = current;
}

// orig zettai 0x115fb0, mugen-1 0x116078, mugen-2 0x116030, eigou-1 0x116078, eigou-2 0x116078; cluster C00384
// Appends a 0x2c byte node of type 4 (word +0) to the pointer vector at +4 of self: +4 = key, +0x18 = a2, +0x1c = a3,
// +0x20 = t0, +0x24 = counter (a pointer); then refreshes the vector's width and adds 1 to the word at +0x24 of counter
// (v0 at the return is the new count; the original has no result).
void Common_PushType4Node_C00384(gptr<void> self, uint32_t key, uint32_t a2, uint32_t a3, uint32_t t0, gptr<void> counter)
{
    ::ga2::GuestFrame frame(0x50u); // the original's frame size; the node pointer is at its sp + 0
    const gptr<uint32_t> slot = frame.ptr<uint32_t>(0);
    const gptr<void> node = C00059(0x2cu);
    const uint32_t end = field<uint32_t>(self, 8);
    const uint32_t capacity = field<uint32_t>(self, 0xc);
    field<uint32_t>(node, 4) = key;
    field<uint32_t>(node, 0) = 4u;
    field<uint32_t>(node, 0x18) = a2;
    field<uint32_t>(node, 0x1c) = a3;
    field<uint32_t>(node, 0x20) = t0;
    *slot = node.addr;
    field<uint32_t>(node, 0x24) = counter.addr;
    appendNode(self, end, capacity, node.addr, slot);
    field<uint32_t>(counter, 0x24) = field<uint32_t>(counter, 0x24) + 1u;
}

// orig zettai 0x1179d8, mugen-1 0x117ab0, mugen-2 0x117a58, eigou-1 0x117ab0, eigou-2 0x117ab0; cluster C00421
// Creates a CCallbackDrawObj (vtbl_CCallbackDrawObj at +0x1c, from the program's symbol): a 0x28 byte object of type 3 with
// zeros in the other words, and links it in the ring list whose head is the word at +0x2c of self: a 0xc byte node named
// RA_DrawObj (common/repalloc.h, line 0x7b; +8 holds the object, +0 the head and +4 the previous node) is inserted before
// the head. Returns the object.
gptr<void> Common_NewCallbackDrawObj_C00421(gptr<void> self)
{
    const gptr<void> object = C00059(0x28u);
    field<uint32_t>(object, 0) = 3u;
    field<uint32_t>(object, 8) = 0u;
    field<uint32_t>(object, 4) = 0u;
    field<uint32_t>(object, 0xc) = 0u;
    field<uint32_t>(object, 0x1c) = kData_Vtbl_CCallbackDrawObj;
    const uint32_t head = field<uint32_t>(self, 0x2c);
    field<uint32_t>(object, 0x10) = 0u;
    field<uint32_t>(object, 0x14) = 0u;
    field<uint32_t>(object, 0x18) = 0u;
    field<uint32_t>(object, 0x20) = 0u;
    field<uint32_t>(object, 0x24) = 0u;
    const uint32_t name = field<uint32_t>(gptr<void>(kData_Ptr_RA_DrawObj_Name), 0);
    const gptr<void> node = C00022(gptr<void>(kData_Heap_Default), 0xcu, 0x10u, gptr<const char>(name),
                                   gptr<const char>(kData_File_Repalloc_2d9ed0), 0x7bu);
    // UNVERIFIED: node + 8 is zero only for a node at 0xfffffff8 (the store is skipped then)
    if (node.addr + 8u != 0u)
        field<uint32_t>(node, 8) = object.addr;
    field<uint32_t>(node, 0) = head;
    const uint32_t previous = field<uint32_t>(gptr<void>(head), 4);
    field<uint32_t>(node, 4) = previous;
    const uint32_t previousAgain = field<uint32_t>(gptr<void>(head), 4);
    field<uint32_t>(gptr<void>(previousAgain), 0) = node.addr;
    field<uint32_t>(gptr<void>(head), 4) = node.addr;
    return object;
}

// orig zettai 0x129ad0, mugen-1 0x12a348, mugen-2 0x12a190, eigou-1 0x12a4a8, eigou-2 0x12a348; cluster C00726
// File cache read (file common/filecache.cpp by the link order; entries as in Common_FcacheRead: name at +0, size +0x80,
// packed size +0x84, data +0xc0): looks the entry named name up in the ring list at +0x78 of self (the links are at +0x88
// of the entries). Returns 0 when there is none or its size, sign-extended, is above limit (unsigned 64 bit compare);
// else copies the data into dst (memcpy of size bytes when the packed size is 0, else Arz_Decompress with limit, low 32
// bits, as the capacity) and returns 1.
uint32_t Common_ReadCacheEntry_C00726(gptr<void> self, gptr<const char> name, gptr<void> dst, uint64_t limit)
{
    const uint32_t sentinel = self.addr + 0x78u;
    uint32_t link = field<uint32_t>(self, 0x78);
    uint32_t entry = 0u;
    if (link != sentinel)
    {
        for (;;)
        {
            const uint32_t candidate = link - 0x88u;
            if (Libc_strcmp(gptr<const char>(candidate), name) == 0)
            {
                entry = candidate;
                break;
            }
            link = field<uint32_t>(gptr<void>(link), 0);
            if (link == sentinel)
                break;
        }
    }
    if (entry == 0u)
        return 0u;
    const gptr<void> item(entry);
    const uint64_t size = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(item, 0x80)));
    if (limit < size)
        return 0u;
    const uint32_t packed = field<uint32_t>(item, 0x84);
    if (packed == 0u)
    {
        Libc_memcpy(dst, gptr<const void>(entry + 0xc0u), field<uint32_t>(item, 0x80));
        return 1u;
    }
    ::ga2::GuestFrame frame(0x50u); // the original's frame size; the capacity word is at its sp + 0
    const gptr<int32_t> capacity = frame.ptr<int32_t>(0);
    *capacity = static_cast<int32_t>(static_cast<uint32_t>(limit));
    Arz_Decompress(gptr<uint8_t>(dst.addr), capacity, gptr<const char>(entry + 0xc0u), static_cast<int32_t>(packed));
    return 1u;
}

// orig zettai 0x134d80, mugen-1 0x1357d8, mugen-2 0x135518, eigou-1 0x135938, eigou-2 0x1358b0; cluster C00949
// Sets up program state words (3 / 7 / 0x31 / -1 / -1 / 0 / 0 in the block at kData_Word_2bca80, the word 3 is 4 on eigou-2;
// 0x24 / 1 / 0 at kData_Word_7ead44), then clears the word +0x20 of each of the 0x24-byte entries of the table (pointer
// after the count word at kData_Word_2bce90; the count is read first, and again after every entry; signed compare),
// clears one more word and returns 1. Sibling of Common_InitStateWordsAndClearEntries (C07342).
int32_t Common_InitStateWordsAndClearEntries_C00949()
{
    const int32_t count = field<int32_t>(gptr<void>(kData_Word_2bce90), 0);
#if GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kValue80 = 4u;
#else
    constexpr uint32_t kValue80 = 3u;
#endif
    field<uint32_t>(gptr<void>(kData_Word_2bca88), 0) = 0x31u;
    field<uint32_t>(gptr<void>(kData_Word_2bca80), 0) = kValue80;
    field<uint32_t>(gptr<void>(kData_Word_2bca84), 0) = 7u;
    field<uint32_t>(gptr<void>(kData_Word_2bca9c), 0) = 0xffffffffu;
    field<uint32_t>(gptr<void>(kData_Word_7ead48), 0) = 1u;
    field<uint32_t>(gptr<void>(kData_Word_7ead44), 0) = 0x24u;
    field<uint32_t>(gptr<void>(kData_Word_2bcab0), 0) = 0u;
    field<uint32_t>(gptr<void>(kData_Word_2bcabc), 0) = 0u;
    field<uint32_t>(gptr<void>(kData_Word_2bca98), 0) = 0xffffffffu;
    field<uint32_t>(gptr<void>(kData_Word_7ead4c), 0) = 0u;
    if (count > 0)
    {
        uint32_t entry = field<uint32_t>(gptr<void>(kData_Word_2bce90), 4) + 0x20u;
        int32_t index = 0;
        int32_t more;
        do
        {
            field<uint32_t>(gptr<void>(entry), 0) = 0u;
            index = index + 1;
            more = index < field<int32_t>(gptr<void>(kData_Word_2bce90), 0) ? 1 : 0;
            entry += 0x24u;
        } while (more != 0);
    }
    field<uint32_t>(gptr<void>(kData_Word_7ea940), 0) = 0u;
    return 1;
}

// orig zettai 0x138330, mugen-1 0x138ea8, mugen-2 0x138b58, eigou-1 0x139008, eigou-2 0x139bc0; cluster C00968
// Stores value and the text name in a table of 0x14 slots of 0x40 bytes (value word at +0 of the slot, text at +0x10, a
// slot is free when the text's first byte is 0; the number of used slots is the signed word kData_Word_2bcaa4). The first
// free slot among the first count slots takes the text (strcpy), then the value; otherwise, when count < 0x14, slot number
// count is taken (strcpy, the count incremented, the value) and a full table changes nothing.
void Common_StoreNameInSlot_C00968(gptr<const char> name, uint32_t value)
{
    const int32_t count = field<int32_t>(gptr<void>(kData_Word_2bcaa4), 0);
    if (count > 0)
    {
        uint32_t slot = kData_Table_7ea410;
        int32_t index = 0;
        do
        {
            const uint32_t used = field<uint8_t>(gptr<void>(slot), 0x10);
            if (used == 0u)
            {
                Libc_strcpy(gptr<char>(slot + 0x10u), name);
                field<uint32_t>(gptr<void>(slot), 0) = value;
                return;
            }
            ++index;
            slot += 0x40u;
        } while (index < field<int32_t>(gptr<void>(kData_Word_2bcaa4), 0));
    }
    const int32_t next = field<int32_t>(gptr<void>(kData_Word_2bcaa4), 0);
    if (!(next < 0x14))
        return;
    const uint32_t texts = kData_Table_7ea410 + 0x10u;
    Libc_strcpy(gptr<char>((static_cast<uint32_t>(next) << 6) + texts), name);
    const uint32_t used = static_cast<uint32_t>(field<int32_t>(gptr<void>(kData_Word_2bcaa4), 0));
    field<uint32_t>(gptr<void>(kData_Word_2bcaa4), 0) = used + 1u;
    field<uint32_t>(gptr<void>(texts + (used << 6) - 0x10u), 0) = value;
}
GA2_END_DISC_NS
