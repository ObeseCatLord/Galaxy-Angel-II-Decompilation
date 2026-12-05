// Path queue and name search of the common layer (N6, group A). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_n6_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00109260, mugen-1 0x001092c0, mugen-2 0x001092e0, eigou-1 0x001092c0, eigou-2 0x001092c0; cluster 156
// Takes a node (0xbc bytes) from the free list kData_NodeListFree_4e8898 (count +0, head +4, tail +8; the next link is the
// word at +0xb8), normalises `path` into a 0x400 byte local buffer (Sjis_NormalizePath) and gives up with -1 when it ends in
// a path separator (the node is not returned to the list). Otherwise fills the node (path copy at +0x10, at most 0x7f
// bytes with a 0 at +0x8f; counter in the upper half of the flags word at +0; +4 = 1, +8 = p4, +0xc = p5, +0x90 = 0,
// +0x94 = 1, +0x98 = -1, +0x9c = p2, +0xa0 = p3, +0xa4/+0xa8/+0xac/+0xb4/+0xb8 = 0, +0xb0 = p1), appends it to the used list
// kData_NodeListUsed_4e8888 and returns its flags word. An empty free list makes the node pointer 0 in the original too
// (the stores then go to low addresses). UNVERIFIED: empty free list.
int32_t Common_QueuePathEntry(gptr<const char> path, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4, uint32_t p5)
{
    const uint32_t freeList = kData_NodeListFree_4e8898;
    const uint32_t usedList = kData_NodeListUsed_4e8888;
    uint32_t node = 0u;
    const uint32_t count = at<uint32_t>(freeList);
    if (count != 0u)
    {
        const uint32_t remaining = count - 1u;
        const uint32_t head = at<uint32_t>(freeList + 4u);
        at<uint32_t>(freeList) = remaining;
        if (remaining != 0u)
        {
            at<uint32_t>(freeList + 4u) = at<uint32_t>(head + 0xb8u);
        }
        else
        {
            at<uint32_t>(freeList + 8u) = 0u;
            at<uint32_t>(freeList + 4u) = 0u;
        }
        node = head;
    }
    ::ga2::GuestFrame frame(0x440); // the original's frame size; the buffer is at sp + 0
    const gptr<char> buffer = frame.ptr<char>(0);
    Sjis_NormalizePath(buffer, path, 0x400);
    if (Sjis_EndsWithPathSeparator(gptr<const char>(buffer.addr)) != 0u)
        return -1;
    Libc_strncpy(gptr<char>(node + 0x10u), gptr<const char>(buffer.addr), 0x7fu);
    at<uint8_t>(node + 0x8fu) = 0;
    const uint32_t flags = at<uint32_t>(node);
    const uint32_t counter = (0x10000u + (flags & 0x7fff0000u)) & 0x7fff0000u;
    at<uint32_t>(node + 0x98u) = 0xffffffffu;
    at<uint32_t>(node + 0x9cu) = p2;
    at<uint32_t>(node + 0xa0u) = p3;
    at<uint32_t>(node + 4u) = 1u;
    at<uint32_t>(node) = (flags & 0x8000ffffu) | counter;
    at<uint32_t>(node + 0x90u) = 0u;
    at<uint32_t>(node + 0x94u) = 1u;
    at<uint32_t>(node + 0xacu) = 0u;
    at<uint32_t>(node + 0xa4u) = 0u;
    at<uint32_t>(node + 0xa8u) = 0u;
    at<uint32_t>(node + 0xb0u) = p1;
    const uint32_t usedCount = at<uint32_t>(usedList);
    at<uint32_t>(node + 8u) = p4;
    at<uint32_t>(node + 0xcu) = p5;
    at<uint32_t>(node + 0xb4u) = 0u;
    at<uint32_t>(node + 0xb8u) = 0u;
    if (usedCount == 0u)
    {
        at<uint32_t>(usedList + 4u) = node;
    }
    else
    {
        const uint32_t tail = at<uint32_t>(usedList + 8u);
        at<uint32_t>(tail + 0xb8u) = node;
    }
    at<uint32_t>(usedList + 8u) = node;
    at<uint32_t>(usedList) = usedCount + 1u;
    return at<int32_t>(node);
}

// orig zettai 0x0010aeb8, mugen-1 0x0010af18, mugen-2 0x0010af38, eigou-1 0x0010af18, eigou-2 0x0010af18; cluster 185
// Binary search of the table of entry pointers kData_SortedNames_2b6518 (word 0: the table, word 1: the count; sorted
// case-insensitively by the string whose pointer is the first word of each entry) for `name` (Libc_strcasecmp); returns
// the entry or 0.
gptr<void> Common_FindEntryByName(gptr<const char> name)
{
    const uint32_t table = at<uint32_t>(kData_SortedNames_2b6518);
    if (table == 0u)
        return gptr<void>(0u);
    uint32_t lo = table;
    const uint32_t count = at<uint32_t>(kData_SortedNames_2b6518 + 4u);
    uint32_t hi = lo + (count << 2);
    while (lo < hi)
    {
        const int32_t bytes = static_cast<int32_t>(hi - lo);
        const uint32_t half = static_cast<uint32_t>(((bytes >> 2) + static_cast<int32_t>(static_cast<uint32_t>(bytes) >> 31)) >> 1) << 2;
        const uint32_t mid = lo + half;
        const uint32_t entry = at<uint32_t>(mid);
        const int32_t cmp = Libc_strcasecmp(gptr<const char>(at<uint32_t>(entry)), name);
        if (cmp == 0)
            return gptr<void>(at<uint32_t>(mid));
        if (cmp >= 0)
            hi = mid;
        else
            lo = mid + 4u;
    }
    return gptr<void>(0u);
}
GA2_END_DISC_NS
