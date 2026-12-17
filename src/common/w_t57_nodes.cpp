// t57: node builders and a named entry setter of the common library's framework / model gap (a type 0 and a type 3 node
// appended to the pointer vector of a list object, an integer range setter, a draw object constructor).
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
    // The tail the node builders share: the pointer vector of self has begin +4, end +8, capacity end +0xc. When it is full
    // C06133 inserts the node at the end (it reads the node from the guest stack slot `slot`), else the node pointer is stored
    // at the end (unless that is null) and the end advances by one element. Then C00388 refreshes the vector's width.
    void appendNode(gptr<void> self, gptr<void> node, gptr<uint32_t> slotPtr)
    {
        const gptr<const uint32_t> slot(slotPtr.addr);
        const uint32_t end = field<uint32_t>(self, 8);
        const uint32_t capacity = field<uint32_t>(self, 0xc);
        if (end == capacity)
        {
            C06133(self, gptr<void>(end), slot);
        }
        else
        {
            if (end != 0u)
                field<uint32_t>(gptr<void>(end), 0) = node.addr;
            field<uint32_t>(self, 8) = end + 4u;
        }
        Common_UpdateNameWidth_C00388(self);
    }
}

// orig zettai 0x115948, mugen-1 0x115a10, mugen-2 0x1159c8, eigou-1 0x115a10, eigou-2 0x115a10; cluster C00377
// Appends a 0x2c byte node of type 0 (word +0) to the pointer vector at +4 of self: +4 = key, +8 = t1, +0x18 = a2, +0x1c = a3,
// +0x20 = t0, +0x24 = 0; then refreshes the vector's width (the original has no result).
void Common_PushType0Node_C00377(gptr<void> self, uint32_t key, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1)
{
    ::ga2::GuestFrame frame(0x50u); // the original's frame size; the node pointer is at its sp + 0
    const gptr<uint32_t> slot = frame.ptr<uint32_t>(0);
    const gptr<void> node = C00059(0x2cu);
    *slot = node.addr;
    field<uint32_t>(node, 8) = t1;
    field<uint32_t>(node, 4) = key;
    field<uint32_t>(node, 0x18) = a2;
    field<uint32_t>(node, 0x1c) = a3;
    field<uint32_t>(node, 0x20) = t0;
    field<uint32_t>(node, 0) = 0u;
    field<uint32_t>(node, 0x24) = 0u;
    appendNode(self, node, slot);
}

// orig zettai 0x115ef8, mugen-1 0x115fc0, mugen-2 0x115f78, eigou-1 0x115fc0, eigou-2 0x115fc0; cluster C00383
// Appends a 0x2c byte node of type 3 (word +0) to the pointer vector at +4 of self: +4 = key, +0x18 = a2, +0x1c = a3,
// +0x20 = t0, +0x24 = 0 (the other words are not written); then refreshes the vector's width (the original has no result).
void Common_PushType3Node_C00383(gptr<void> self, uint32_t key, uint32_t a2, uint32_t a3, uint32_t t0)
{
    ::ga2::GuestFrame frame(0x40u); // the original's frame size; the node pointer is at its sp + 0
    const gptr<uint32_t> slot = frame.ptr<uint32_t>(0);
    const gptr<void> node = C00059(0x2cu);
    field<uint32_t>(node, 0) = 3u;
    field<uint32_t>(node, 4) = key;
    field<uint32_t>(node, 0x18) = a2;
    field<uint32_t>(node, 0x1c) = a3;
    field<uint32_t>(node, 0x20) = t0;
    *slot = node.addr;
    field<uint32_t>(node, 0x24) = 0u;
    appendNode(self, node, slot);
}

// orig zettai 0x115b28, mugen-1 0x115bf0, mugen-2 0x115ba8, eigou-1 0x115bf0, eigou-2 0x115bf0; cluster C00379
// Over the pointer vector at +4 .. +8 of self (the end is read again for every entry): finds the first entry whose name (the
// string at +4 of the entry) equals name (strcmp 0) and sets it up: +0x14 = value, +0xc = low, +0x10 = high = max(low, a3) and
// +8 = max(min(+8, high), low); low and a3 are compared as whole signed registers (+8 as a signed word). Nothing happens
// without a match or for an empty vector. (v0 at the return is not a result of the original.)
void Common_SetNamedIntRange_C00379(gptr<void> self, gptr<const char> name, int64_t low, int64_t a3, uint32_t value)
{
    uint32_t cursor = field<uint32_t>(self, 4);
    if (cursor == field<uint32_t>(self, 8))
        return;
    const int64_t high = a3 < low ? low : a3;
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
    int64_t current = field<int32_t>(item, 8);
    field<uint32_t>(item, 0x14) = value;
    if (!(current < high))
        current = high;
    field<uint32_t>(item, 0xc) = static_cast<uint32_t>(low);
    field<uint32_t>(item, 0x10) = static_cast<uint32_t>(high);
    if (current < low)
        current = low;
    field<uint32_t>(item, 8) = static_cast<uint32_t>(current);
}

// orig zettai 0x117918, mugen-1 0x1179f0, mugen-2 0x117998, eigou-1 0x1179f0, eigou-2 0x1179f0; cluster C00420
// descriptive name: creates a 0x24 byte object (C00059, set up by C00412, the word value stored through C00414) and links it
// in the ring list whose head is the word at +0x2c of self: a 0xc byte node named RA_DrawObj (common/repalloc.h, line 0x7b;
// +8 holds the object, +0 the head and +4 the previous node) is inserted before the head, as C00421 does for its object.
// Returns the object.
gptr<void> Common_NewDrawObj_C00420(gptr<void> self, uint32_t value)
{
    const gptr<void> object = C00059(0x24u);
    Unknown_C00412(object);
    Common_SetWord_C00414(object, value);
    const uint32_t head = field<uint32_t>(self, 0x2c);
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
GA2_END_DISC_NS
