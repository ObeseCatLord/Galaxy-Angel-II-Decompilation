// t200: sorted insertion into a circular display list.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x11f968, mugen-1 0x11fb80, mugen-2 0x11f9e8, eigou-1 0x11fb80, eigou-2 0x11fb80; cluster C00548
// Builds an entry with CalcDisplayListBufferSize, stores `value` at +0xC and links the entry into the ring headed by
// `list` (+0 next, +4 previous) in front of the first node whose +0xC word is above `value`. The comparison is the
// unsigned 64-bit one against the sign-extended word. The entry is not tested for zero.
gptr<void> Common_InsertSortedDisplayList_C00548(gptr<void> list, int64_t kind, int64_t count, gptr<const void> points,
                                                 uint64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t head = list.addr;
    const uint32_t entry =
        CalcDisplayListBufferSize(kind, count, points, static_cast<uint32_t>(value)).addr;
    uint32_t node = ::ga2::load<uint32_t>(head);
    ::ga2::store<uint32_t>(entry + 0xcu, static_cast<uint32_t>(value));
    if (head == node)
    {
        ::ga2::store<uint32_t>(entry, node);
        ::ga2::store<uint32_t>(entry + 4u, node);
        const uint32_t first = ::ga2::load<uint32_t>(node);
        ::ga2::store<uint32_t>(first + 4u, entry);
        ::ga2::store<uint32_t>(node, entry);
        return gptr<void>(entry);
    }
    uint32_t previous;
    for (;;)
    {
        if (node == head ||
            value < static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(node + 0xcu))))
        {
            previous = ::ga2::load<uint32_t>(node + 4u);
            break;
        }
        node = ::ga2::load<uint32_t>(node);
    }
    ::ga2::store<uint32_t>(entry, node);
    ::ga2::store<uint32_t>(entry + 4u, previous);
    ::ga2::store<uint32_t>(::ga2::load<uint32_t>(node + 4u), entry);
    ::ga2::store<uint32_t>(node + 4u, entry);
    return gptr<void>(entry);
}

GA2_END_DISC_NS
