// t114, common: C00085, the drain of the pending-node list of a handle-table owner. The list head is the word +0x1430 of the
// owner, its tail +0x1434 and its count +0x1438; a node is the word at +0x28 of its object.
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x105508, mugen-1 0x105568, mugen-2 0x105590, eigou-1 0x105568, eigou-2 0x105568; cluster C00085
// descriptive name: while the list head word +0x1430 is non-zero, its node (object = node - 0x28; the next link is the node's
// word +0) is unlinked as the first entry (head = next, count at +0x1438 decremented, the tail word +0x1434 cleared when the
// count reaches 0; the node's link is cleared), then, by the object's flags (word +0x3C): bit 1 calls the node's vtable entry
// +8 (word +4 of the node: i16 adjustment, function) with (node + adjustment, 3) and leaves the flags; otherwise bit 4 (and bit 1 clear)
// calls HandleTable_MoveToList(self, object word +0x30, object word +0x38) and clears the bit again (the flags are read again
// after the call). The head is read again after each round. The original's frame is 0x30 bytes (s0..s4, ra).
void Common_DrainPendingList_C00085(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kRa);
    const uint32_t list = self.addr + 0x1430u;
    const uint32_t countAddress = self.addr + 0x1438u;
    uint32_t node = at<uint32_t>(list);
    if (node == 0u)
        return;
    for (;;)
    {
        const uint32_t head = at<uint32_t>(list);
        const uint32_t object = node - 0x28u; // node is never 0 here (the loop and the entry test it)
        if (head == node)
        {
            const uint32_t count = at<uint32_t>(countAddress);
            const uint32_t next = at<uint32_t>(node);
            at<uint32_t>(countAddress) = count - 1u;
            at<uint32_t>(list) = next;
            const uint32_t countNow = at<uint32_t>(list + 8u);
            at<uint32_t>(node) = 0u;
            if (countNow == 0u)
                at<uint32_t>(list + 4u) = 0u;
        }
        else if (head != 0u)
        {
            // UNVERIFIED: unreachable (head and node are both the word at `list`, read twice with no write between)
            uint32_t previous = 0u;
            uint32_t cursor = head;
            for (;;)
            {
                if (cursor == node)
                {
                    if (at<uint32_t>(list + 4u) == node)
                        at<uint32_t>(list + 4u) = previous;
                    const uint32_t count = at<uint32_t>(countAddress);
                    const uint32_t next = at<uint32_t>(node);
                    at<uint32_t>(previous) = next;
                    at<uint32_t>(countAddress) = count - 1u;
                    at<uint32_t>(node) = 0u;
                    break;
                }
                previous = cursor;
                cursor = at<uint32_t>(cursor);
                if (cursor == 0u)
                    break;
            }
        }
        const uint32_t flags = field<uint32_t>(gptr<void>(object), 0x3C);
        if ((flags & 2u) != 0u)
        {
            if (node != 0u) // UNVERIFIED: always true here
            {
                const uint32_t entry = field<uint32_t>(gptr<void>(node), 4) + 8u;
                const int16_t adjust = field<int16_t>(gptr<void>(entry), 0);
                const uint32_t handler = field<uint32_t>(gptr<void>(entry), 4);
                ::ga2::call<void(gptr<void>, int32_t)>(handler, gptr<void>(node + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 3);
            }
        }
        else if ((flags & 4u) != 0u)
        {
            (void)HandleTable_MoveToList(self, field<uint32_t>(gptr<void>(object), 0x30), field<int32_t>(gptr<void>(object), 0x38));
            field<uint32_t>(gptr<void>(object), 0x3C) = field<uint32_t>(gptr<void>(object), 0x3C) & 0xFFFFFFFBu;
        }
        node = at<uint32_t>(list);
        if (node == 0u)
            return;
    }
}
GA2_END_DISC_NS
