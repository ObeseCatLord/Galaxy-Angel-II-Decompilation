// t47: record nodes appended to the pointer vector of a list object (a type 1 integer range, a type 1 clamped index range
// and a type 2 float range, each followed by the name width update) and a sub-heap constructor.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t47.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The tail the three node builders share: the pointer vector of self has begin +4, end +8, capacity end +0xc. When it is
    // full C06133 inserts the node at the end (it reads the node from the guest stack slot `slot`), else the node pointer is
    // stored at the end (unless that is null) and the end advances by one element. Then C00388 refreshes the vector's width.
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

// orig zettai 0x115a10, mugen-1 0x115ad8, mugen-2 0x115a90, eigou-1 0x115ad8, eigou-2 0x115ad8; cluster C00378
// Appends a 0x2c byte node of type 1 (word +0) to the pointer vector at +4 of self: +4 = key, +0x14 = extra (the ninth
// argument, on the stack), +0xc = t2, +0x10 = max(t2, t3), +8 = max(min(t1, max(t2, t3)), t2) (the three are compared as
// whole signed registers), +0x18 .. +0x20 = a2, a3, t0, +0x24 and +0x28 = 0.
void Common_PushIntRangeNode_C00378(gptr<void> self, uint32_t key, uint32_t a2, uint32_t a3, uint32_t t0, int64_t t1,
                                    int64_t t2, int64_t t3, uint32_t extra)
{
    ::ga2::GuestFrame frame(0x60u); // the original's frame size; the node pointer is at its sp + 0
    const gptr<uint32_t> slot = frame.ptr<uint32_t>(0);
    const gptr<void> node = C00059(0x2cu);
    *slot = node.addr;
    int64_t high = t2;
    if (!(t3 < t2))
        high = t3;
    field<uint32_t>(node, 0x14) = extra;
    field<uint32_t>(node, 0x10) = static_cast<uint32_t>(high);
    int64_t low = t1;
    if (!(t1 < high))
        low = high;
    field<uint32_t>(node, 0xc) = static_cast<uint32_t>(t2);
    if (low < t2)
        low = t2;
    field<uint32_t>(node, 0) = 1u;
    field<uint32_t>(node, 8) = static_cast<uint32_t>(low);
    field<uint32_t>(node, 4) = key;
    field<uint32_t>(node, 0x18) = a2;
    field<uint32_t>(node, 0x1c) = a3;
    field<uint32_t>(node, 0x20) = t0;
    field<uint32_t>(node, 0x24) = 0u;
    field<uint32_t>(node, 0x28) = 0u;
    appendNode(self, node, slot);
}

// orig zettai 0x115cb8, mugen-1 0x115d80, mugen-2 0x115d38, eigou-1 0x115d80, eigou-2 0x115d80; cluster C00381
// Appends a 0x2c byte node of type 1 for an index range clamped to [0, t2 - 1] (t2 - 1 is a 32-bit sum): +0xc = 0,
// +0x10 = max(t2 - 1, 0), +8 = max(min(t1, +0x10), 0) (t1 is compared as a whole signed register), +0x14 = 1,
// +4 = key, +0x18 .. +0x20 = a2, a3, t0, +0x24 = 0, +0x28 = t3.
void Common_PushClampedIndexNode_C00381(gptr<void> self, uint32_t key, uint32_t a2, uint32_t a3, uint32_t t0, int64_t t1,
                                        int32_t t2, uint32_t t3)
{
    ::ga2::GuestFrame frame(0x60u); // the original's frame size; the node pointer is at its sp + 0
    const gptr<uint32_t> slot = frame.ptr<uint32_t>(0);
    const gptr<void> node = C00059(0x2cu);
    *slot = node.addr;
    const int32_t decremented = static_cast<int32_t>(static_cast<uint32_t>(t2) - 1u);
    int64_t high = 0;
    if (!(decremented < 0))
        high = decremented;
    field<uint32_t>(node, 0x14) = 1u;
    field<uint32_t>(node, 0xc) = 0u;
    int64_t low = t1;
    if (!(t1 < high))
        low = high;
    field<uint32_t>(node, 0x10) = static_cast<uint32_t>(high);
    if (low < 0)
        low = 0;
    field<uint32_t>(node, 8) = static_cast<uint32_t>(low);
    field<uint32_t>(node, 4) = key;
    field<uint32_t>(node, 0x18) = a2;
    field<uint32_t>(node, 0x1c) = a3;
    field<uint32_t>(node, 0x20) = t0;
    field<uint32_t>(node, 0x28) = t3;
    field<uint32_t>(node, 0) = 1u;
    field<uint32_t>(node, 0x24) = 0u;
    appendNode(self, node, slot);
}

// orig zettai 0x115dd0, mugen-1 0x115e98, mugen-2 0x115e50, eigou-1 0x115e98, eigou-2 0x115e98; cluster C00382
// Appends a 0x2c byte node of type 2 for a float range: +4 = key, +0xc = x1, +0x10 = x2, +0x14 = x3, +0x18 .. +0x20 = a2,
// a3, a4, +0x24 = 0, and +8 = max(x1, min(x0, x2)) by the listing's compares (c.lt.s on each pair, so a NaN picks the
// other branch). The floats are f12 .. f15 in order; the integers are a0, a1, a2, a3 and t0.
void Common_PushFloatRangeNode_C00382(gptr<void> self, uint32_t key, float x0, float x1, float x2, float x3, uint32_t a2,
                                      uint32_t a3, uint32_t a4)
{
    ::ga2::GuestFrame frame(0x60u); // the original's frame size; the node pointer is at its sp + 0
    const gptr<uint32_t> slot = frame.ptr<uint32_t>(0);
    const gptr<void> node = C00059(0x2cu);
    field<uint32_t>(node, 0) = 2u;
    field<uint32_t>(node, 4) = key;
    *slot = node.addr;
    float low;
    if (x0 < x2)
        low = (x0 < x1) ? x1 : x0;
    else
        low = (x2 < x1) ? x1 : x2;
    field<float>(node, 8) = low;
    field<float>(node, 0xc) = x1;
    field<float>(node, 0x10) = x2;
    field<float>(node, 0x14) = x3;
    field<uint32_t>(node, 0x18) = a2;
    field<uint32_t>(node, 0x1c) = a3;
    field<uint32_t>(node, 0x20) = a4;
    field<uint32_t>(node, 0x24) = 0u;
    appendNode(self, node, slot);
}

// orig zettai 0x1025b8, mugen-1 0x102618, mugen-2 0x102640, eigou-1 0x102618, eigou-2 0x102618; cluster C00030
// Creates a sub-heap in the block of `size` bytes that C00013 allocates from `heap` (alignment 0x10, file and line as
// given): the block is named by label when that (a whole register) is non-zero, else by a 16 byte name made of the
// program's prefix string and tag (a string; the default suffix string when tag is 0). A zero size allocates nothing.
// When a block came back, C00012 initialises the sub-heap descriptor at node from it (size, tag) and the node is linked in
// front of the heap's list: +0 = heap, +8 = old word +4 of heap, heap +4 = node. Returns 1 then, else 0.
uint32_t Common_CreateSubHeap_C00030(gptr<void> heap, gptr<void> node, uint64_t size, uint64_t tag,
                                     gptr<const char> file, uint32_t line, uint64_t label)
{
    ::ga2::GuestFrame frame(0x70u); // the original's frame size; the name buffer is at its sp + 0
    gptr<void> block(0u);
    if (label != 0u)
    {
        if (size != 0u)
            block = C00013(heap, static_cast<uint32_t>(size), 0x10u, gptr<const char>(static_cast<uint32_t>(label)), file,
                           line, 0u, 0u);
    }
    else
    {
        const gptr<char> name = frame.ptr<char>(0);
        const gptr<const char> prefix(kData_Str_C00030_prefix);
        const gptr<const char> suffix = tag != 0u ? gptr<const char>(static_cast<uint32_t>(tag))
                                                  : gptr<const char>(kData_Str_C00030_default);
        Libc_strcpy(name, prefix);
        const uint32_t placed = Libc_strlen(prefix); // the first result places the copy, the second one sizes it
        const uint32_t sized = Libc_strlen(prefix);
        Libc_strncpy(gptr<char>(name.addr + placed), suffix, 0x10u - sized);
        field<uint8_t>(name, 0x10) = 0u;
        if (size != 0u)
            block = C00013(heap, static_cast<uint32_t>(size), 0x10u, gptr<const char>(name.addr), file, line, 0u, 0u);
    }
    if (block.addr == 0u)
        return 0u;
    Common_HeapInit_C00012(node, block.addr, static_cast<uint32_t>(size), static_cast<uint32_t>(tag));
    field<uint32_t>(node, 0) = heap.addr;
    field<uint32_t>(node, 8) = field<uint32_t>(heap, 4);
    field<uint32_t>(heap, 4) = node.addr;
    return 1u;
}

GA2_END_DISC_NS
