// t41: list position search and the record flag update of the game proper. Names are descriptive (no symbols); every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001fad28, mugen-1 0x002142d8, mugen-2 0x001fc7d0, eigou-1 0x00220c50, eigou-2 0x00215038; cluster C03999
// Finds the node of the list at +4 that covers the position `target`. The total is Game_GetWord18(list) + the word at +0x10 - 1:
// 0 for an empty list or a target not below the total. A target below half the total (rounded toward zero) is searched forward from
// node 0, the others backward from the node count - 1; each node covers nodeWidth positions plus one for the node itself. On a hit
// the node index goes to *outIndex and the first position of the node to *outStart (each when not null) and the node is returned,
// else 0. Forward steps use Common_CallListNextOrNull_C04025, backward ones Unknown_CallXorWordOffset_C04026 (the node as argument).
gptr<void> Game_FindListNodeAtPosition_C03999(gptr<void> self, int64_t target, gptr<int32_t> outIndex, gptr<int32_t> outStart)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kWidthOffset = 0x6A;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWidthOffset = 0x9E;
#else
    constexpr uint32_t kWidthOffset = 0x5E;
#endif
    // The number of positions a list node covers: the signed halfword at kWidthOffset for the kind 1 (halfword at +0xa), none for
    // kind 0, one for the kinds 2 and 3, none for the others.
    const auto nodeWidth = [](uint32_t node) -> uint32_t {
        const uint32_t kind = field<uint16_t>(gptr<void>(node), 0xA);
        if (kind == 1u)
            return static_cast<uint32_t>(static_cast<int32_t>(field<int16_t>(gptr<void>(node), kWidthOffset)));
        if (kind == 0u)
            return 0u;
        return kind < 4u ? 1u : 0u;
    };
    const uint32_t list = field<uint32_t>(self, 4);
    const uint32_t count = Game_GetWord18(gptr<void>(list));
    if (count == 0u)
        return gptr<void>(0u);
    const uint32_t total = field<uint32_t>(self, 0x10) + count - 1u;
    const int32_t totalSigned = static_cast<int32_t>(total);
    if (!(target < static_cast<int64_t>(totalSigned)))
        return gptr<void>(0u);
    const int32_t half = static_cast<int32_t>(total + (total >> 31)) >> 1;
    if (target < static_cast<int64_t>(half))
    {
        uint32_t position = 0u;
        int32_t index = 0;
        uint32_t node = Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4)), 0u).addr;
        if (node == 0u)
            return gptr<void>(0u);
        for (;;)
        {
            const uint32_t end = position + nodeWidth(node);
            if (target < static_cast<int64_t>(static_cast<int32_t>(end)))
            {
                if (outIndex)
                    field<int32_t>(outIndex, 0) = index;
                if (outStart)
                    field<int32_t>(outStart, 0) = static_cast<int32_t>(position);
                return gptr<void>(node);
            }
            position = end + 1u;
            node = Common_CallListNextOrNull_C04025(self, gptr<gptr<void>>(node)).addr;
            index = index + 1;
            if (node == 0u)
                return gptr<void>(0u);
        }
    }
    int32_t index = static_cast<int32_t>(count - 1u);
    if (index < 0)
        return gptr<void>(0u);
    uint32_t node = Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4)), static_cast<uint32_t>(index)).addr;
    if (node == 0u)
        return gptr<void>(0u);
    uint32_t position = total;
    for (;;)
    {
        const uint32_t start = position - nodeWidth(node);
        position = start - 1u;
        if (!(target < static_cast<int64_t>(static_cast<int32_t>(position))))
        {
            if (outIndex)
                field<int32_t>(outIndex, 0) = index;
            if (outStart)
                field<int32_t>(outStart, 0) = static_cast<int32_t>(start);
            return gptr<void>(node);
        }
        index = index - 1;
        node = static_cast<uint32_t>(Unknown_CallXorWordOffset_C04026(self, gptr<void>(node)));
        if (node == 0u)
            return gptr<void>(0u);
    }
}

// orig zettai 0x001f2b38, mugen-1 0x0020bf60, mugen-2 0x001f45f0, eigou-1 0x00218588, eigou-2 0x0020ccc0; cluster C03894
// Four groups of records: the word +4 * g of the table is the record count of group g, the 0x58 byte records of group g start at
// +0x10 + 0x580 g. Every record whose key word (+4) equals `key` has its bits 1 .. 3 cleared and the pointer word +0x54 set to
// `source`; for a non-null source the bit 1 is set when (word at source & 3) is 3, else bit 2 when bit 3 of that word is set; and
// bit 3 is set when (the word at source & 5) is 5.
void Game_UpdateRecordFlags_C03894(gptr<void> self, int64_t key, uint64_t source)
{
    const uint32_t src = static_cast<uint32_t>(source);
    uint32_t groupOffset = 0u; // 11 * g, in 128 byte units
    for (int32_t group = 0; group < 4; ++group)
    {
        const int32_t count = field<int32_t>(self, static_cast<uint32_t>(group) * 4u);
        if (count > 0)
        {
            uint32_t record = self.addr + (groupOffset << 7) + 0x10u;
            int32_t i = 0;
            int32_t remaining = count;
            do
            {
                if (static_cast<int64_t>(field<int32_t>(gptr<void>(record), 4)) == key)
                {
                    const uint32_t flags = field<uint32_t>(gptr<void>(record), 0);
                    field<uint32_t>(gptr<void>(record), 0x54) = src;
                    const uint32_t cleared = flags & 0xFFFFFFF1u;
                    field<uint32_t>(gptr<void>(record), 0) = cleared;
                    if (source != 0u)
                    {
                        const uint32_t word = field<uint32_t>(gptr<void>(src), 0);
                        if ((word & 3u) == 3u)
                            field<uint32_t>(gptr<void>(record), 0) = cleared | 2u;
                        else if ((word & 8u) != 0u)
                            field<uint32_t>(gptr<void>(record), 0) = cleared | 4u;
                        const uint32_t again = field<uint32_t>(gptr<void>(src), 0);
                        if ((again & 5u) == 5u)
                            field<uint32_t>(gptr<void>(record), 0) = field<uint32_t>(gptr<void>(record), 0) | 8u;
                    }
                }
                remaining = field<int32_t>(self, static_cast<uint32_t>(group) * 4u); // the count word is read again per record
                i = i + 1;
                record += 0x58u;
            } while (i < remaining);
        }
        groupOffset += 0xBu;
    }
}
GA2_END_DISC_NS
