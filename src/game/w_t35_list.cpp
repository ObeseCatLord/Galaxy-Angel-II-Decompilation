// Wave t35, game: position search in a node list (cluster C04001).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001fb188, mugen-1 0x00214738, mugen-2 0x001fcc30, eigou-1 0x002210b0, eigou-2 0x00215498; cluster C04001
// descriptive name: finds the list node that covers position n. Every node counts 1 plus a weight by its halfword type at
// +0xa: type 1 the signed halfword at +0x5e (+0x6a mugen-1/eigou-2, +0x9e eigou-1), type 2 and 3 one, other types zero. The
// list is the object at self + 4 (count Game_GetWord18, nodes Common_ListNodeAt); the total is the word at self + 0x10 plus
// the count, less one. n <= 0 gives the first node (positions 0, 0); n >= total gives 0; n below half the total is searched
// from the front, otherwise from the back. outIndex (a2) and outPos (a3) are optional (tested as 64-bit registers): the
// node index and the position of its first slot. Returns the node (0 when there is none). Searching from the back, the node
// after the one that covers n is returned (Common_CallListNextOrNull_C04025) and the outputs are one more than its position.
gptr<void> Game_FindListNodeByPosition_C04001(gptr<void> self, int64_t n, uint64_t outIndex, uint64_t outPos)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOffSize = 0x6au;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffSize = 0x9eu;
#else
    constexpr uint32_t kOffSize = 0x5eu;
#endif
    auto nodeSize = [&](gptr<void> node) -> int32_t {
        const uint32_t type = field<uint16_t>(node, 0xa);
        if (type == 1u)
            return field<int16_t>(node, kOffSize);
        if (type == 0u)
            return 0;
        return type < 4u ? 1 : 0;
    };
    auto listOf = [&]() { return gptr<void>(field<uint32_t>(self, 4)); };
    auto writeOut = [](uint64_t out, uint32_t value) {
        if (out != 0u)
            at<uint32_t>(static_cast<uint32_t>(out)) = value;
    };

    const int32_t count = static_cast<int32_t>(Game_GetWord18(listOf()));
    if (count == 0)
        return gptr<void>(0u);
    const int32_t total = static_cast<int32_t>(field<uint32_t>(self, 0x10) + static_cast<uint32_t>(count)) - 1;
    if (n <= 0)
    {
        const gptr<void> node = Common_ListNodeAt(listOf(), 0u);
        writeOut(outIndex, 0u);
        writeOut(outPos, 0u);
        return node;
    }
    if (!(n < static_cast<int64_t>(total)))
        return gptr<void>(0u);
    const int32_t half = static_cast<int32_t>(static_cast<uint32_t>(total) + (static_cast<uint32_t>(total) >> 31)) >> 1;
    int32_t last = count - 1;
    if (n < static_cast<int64_t>(half))
    {
        // from the front
        int32_t pos = 0, index = 0;
        gptr<void> node = Common_ListNodeAt(listOf(), 0u);
        while (node.addr != 0u)
        {
            const int32_t size = nodeSize(node);
            const int32_t next = static_cast<int32_t>(static_cast<uint32_t>(pos) + static_cast<uint32_t>(size));
            if (!(static_cast<int64_t>(pos) < n))
            {
                writeOut(outIndex, static_cast<uint32_t>(index));
                writeOut(outPos, static_cast<uint32_t>(pos));
                return node;
            }
            pos = next + 1;
            node = Common_CallListNextOrNull_C04025(self, gptr<gptr<void>>(node.addr));
            ++index;
        }
        return gptr<void>(0u);
    }
    // from the back
    gptr<void> node(0u);
    if (last >= 0)
        node = Common_ListNodeAt(listOf(), static_cast<uint32_t>(last));
    int32_t index = last;
    int32_t pos = total;
    while (node.addr != 0u)
    {
        const int32_t size = nodeSize(node);
        const int32_t start = static_cast<int32_t>(static_cast<uint32_t>(pos) - static_cast<uint32_t>(size));
        if (static_cast<int64_t>(start) < n)
        {
            if (!(index < last))
                return gptr<void>(0u);
            if (outIndex != 0u)
                at<uint32_t>(static_cast<uint32_t>(outIndex)) = static_cast<uint32_t>(index + 1);
            const gptr<void> result = Common_CallListNextOrNull_C04025(self, gptr<gptr<void>>(node.addr));
            if (outPos != 0u)
                at<uint32_t>(static_cast<uint32_t>(outPos)) = static_cast<uint32_t>(pos + 1);
            return result;
        }
        pos = start - 1;
        node = gptr<void>(static_cast<uint32_t>(Unknown_CallXorWordOffset_C04026(self, node)));
        --index;
    }
    return gptr<void>(0u);
}

// orig zettai 0x001faee8, mugen-1 0x00214498, mugen-2 0x001fc990, eigou-1 0x00220e10, eigou-2 0x002151f8; cluster C04000
// descriptive name: the sibling of Game_FindListNodeByPosition_C04001 over the same list (same weights, same total): returns
// the node BEFORE the one that covers position n (n <= 0 gives 0; n >= total gives the last node and, in outIndex, its index
// count - 1 and, in outPos, total less its weight). From the front the node before the first one whose weight-end exceeds n
// is returned (0 when that is the first node); outIndex gets its index and outPos its start position. From the back
// (n at least half the total) the walk uses Unknown_CallXorWordOffset_C04026 (previous node) in the same way. outIndex (a2) and
// outPos (a3) are optional (tested as 64-bit registers).
gptr<void> Game_FindPrevListNodeByPosition_C04000(gptr<void> self, int64_t n, uint64_t outIndex, uint64_t outPos)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOffSize = 0x6au;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffSize = 0x9eu;
#else
    constexpr uint32_t kOffSize = 0x5eu;
#endif
    auto nodeSize = [&](gptr<void> node) -> int32_t {
        const uint32_t type = field<uint16_t>(node, 0xa);
        if (type == 1u)
            return field<int16_t>(node, kOffSize);
        if (type == 0u)
            return 0;
        return type < 4u ? 1 : 0;
    };
    auto listOf = [&]() { return gptr<void>(field<uint32_t>(self, 4)); };
    auto writeOut = [](uint64_t out, uint32_t value) {
        if (out != 0u)
            at<uint32_t>(static_cast<uint32_t>(out)) = value;
    };

    const int32_t count = static_cast<int32_t>(Game_GetWord18(listOf()));
    if (count == 0)
        return gptr<void>(0u);
    const int32_t total = static_cast<int32_t>(field<uint32_t>(self, 0x10) + static_cast<uint32_t>(count)) - 1;
    const int32_t last = count - 1;
    if (!(n < static_cast<int64_t>(total)))
    {
        gptr<void> node(0u);
        if (last >= 0)
            node = Common_ListNodeAt(listOf(), static_cast<uint32_t>(last));
        writeOut(outIndex, static_cast<uint32_t>(last));
        if (outPos == 0u)
            return node;
        at<uint32_t>(static_cast<uint32_t>(outPos)) = static_cast<uint32_t>(total - nodeSize(node));
        return node;
    }
    if (n <= 0)
        return gptr<void>(0u);
    const int32_t half = static_cast<int32_t>(static_cast<uint32_t>(total) + (static_cast<uint32_t>(total) >> 31)) >> 1;
    if (n < static_cast<int64_t>(half))
    {
        // from the front
        int32_t pos = 0, prevStart = 0, index = 0;
        gptr<void> prev(0u);
        gptr<void> node = Common_ListNodeAt(listOf(), 0u);
        if (node.addr == 0u)
            return gptr<void>(0u);
        for (;;)
        {
            const int32_t end = static_cast<int32_t>(static_cast<uint32_t>(pos) + static_cast<uint32_t>(nodeSize(node)));
            if (n < static_cast<int64_t>(end))
            {
                if (index <= 0)
                    return gptr<void>(0u);
                writeOut(outIndex, static_cast<uint32_t>(index - 1));
                writeOut(outPos, static_cast<uint32_t>(prevStart));
                return prev;
            }
            prev = node;
            prevStart = pos;
            pos = static_cast<int32_t>(static_cast<uint32_t>(end) + 1u);
            const gptr<void> next = Common_CallListNextOrNull_C04025(self, gptr<gptr<void>>(node.addr));
            ++index;
            if (next.addr == 0u)
                return gptr<void>(0u);
            node = next;
        }
    }
    // from the back
    gptr<void> node(0u);
    if (last >= 0)
        node = Common_ListNodeAt(listOf(), static_cast<uint32_t>(last));
    int32_t pos = total;
    int32_t index = last;
    while (node.addr != 0u)
    {
        const int32_t start = static_cast<int32_t>(static_cast<uint32_t>(pos) - static_cast<uint32_t>(nodeSize(node)));
        pos = static_cast<int32_t>(static_cast<uint32_t>(start) - 1u);
        if (!(n < static_cast<int64_t>(pos)))
        {
            if (index <= 0)
                return gptr<void>(0u);
            writeOut(outIndex, static_cast<uint32_t>(index - 1));
            const gptr<void> prev(static_cast<uint32_t>(Unknown_CallXorWordOffset_C04026(self, node)));
            if (outPos == 0u)
                return prev;
            at<uint32_t>(static_cast<uint32_t>(outPos)) =
                static_cast<uint32_t>(static_cast<int32_t>(static_cast<uint32_t>(start) - static_cast<uint32_t>(nodeSize(prev))) - 1);
            return prev;
        }
        --index;
        node = gptr<void>(static_cast<uint32_t>(Unknown_CallXorWordOffset_C04026(self, node)));
    }
    return gptr<void>(0u);
}
GA2_END_DISC_NS
