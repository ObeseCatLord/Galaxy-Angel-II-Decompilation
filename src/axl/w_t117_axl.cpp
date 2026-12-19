// Wave t117, axl: C04522 (releases the nodes of an owner's list whose address lies in a range and recomputes the list's bounds).
// No symbols: the name is descriptive; the callees are Axl_UnlinkNodeTree_C04540 and Common_C04539. The listings of the five discs
// differ in addresses only.
#include "ga2gen.h"

#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00221130, mugen-1 0x0023ab88, mugen-2 0x00222be0, eigou-1 0x00247888, eigou-2 0x0023bbf8; cluster C04522
// Descriptive name. The owner's node list has its head at +0x10 (word +0 the first node, +4 the last; +0x18 the count). Starting at
// the first node, as long as the node is not the head and lies in [lo, hi) (unsigned compares of the sign-extended node word with
// the whole registers a1 and a2): its children (the list at node + 0x10, when bit 1 of the halfword at +8 is set) are released one by
// one with Axl_UnlinkNodeTree_C04540(owner, child); the node is unlinked from the list (*prev = next, next->prev = prev); the
// hook at +0x3c of the owner (when set) is called with (0, node, the word at +0x40); the count at +0x18 drops by one; the walk goes
// on with the next node as read before the children were released (as read again after them when it had children). Afterwards the
// bounds of what is left are recomputed: an empty list sets +0x30 and +0x34 to the word at +0x28 and +0x38 to 0; otherwise +0x30 is
// the first node, +0x34 the end of the last node (its address plus its word +0xc, or Common_C04539(owner, the word at +0x14 of the
// node) when bit 1 of its halfword at +8 is set) and +0x38 the span (end - first when the first is below the end, else the word at
// +0x2c less (first - end)). Nothing is returned. Frame 0x50: s0..s7 at +0 .. +0x38 (s0 s1 s2 s3 s4 s5 s6 s7 in order), ra at +0x40.
void Axl_ReleaseNodesInRange_C04522(gptr<void> self, uint64_t lo, uint64_t hi)
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned k = 0; k < 8u; ++k)
        t115::spill(frame, 8u * k, 16u + k);
    t115::spill(frame, 0x40u, 31u);
    const uint32_t head = self.addr + 0x10u;
    uint32_t node = ::ga2::at<uint32_t>(head);
    if (node != head)
    {
        for (;;)
        {
            const uint64_t address = t115::word(node);
            if (address < lo)
                break;
            if (!(address < hi))
                break;
            const uint32_t flags = ::ga2::at<uint16_t>(node + 8u);
            const uint32_t following = ::ga2::at<uint32_t>(node);
            uint32_t next = following;
            if ((flags & 2u) != 0u)
            {
                const uint32_t children = node + 0x10u;
                uint32_t child = ::ga2::at<uint32_t>(children);
                if (child != children)
                {
                    uint32_t after = ::ga2::at<uint32_t>(child);
                    for (;;)
                    {
                        (void)Axl_UnlinkNodeTree_C04540(self, gptr<void>(child));
                        child = after;
                        if (child == children)
                            break;
                        after = ::ga2::at<uint32_t>(child);
                    }
                    next = ::ga2::at<uint32_t>(node);
                }
            }
            ::ga2::at<uint32_t>(::ga2::at<uint32_t>(node + 4u)) = next;
            ::ga2::at<uint32_t>(::ga2::at<uint32_t>(node) + 4u) = ::ga2::at<uint32_t>(node + 4u);
            const uint32_t hook = ::ga2::field<uint32_t>(self, 0x3cu);
            if (hook != 0u)
                ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(hook, 0u, t115::word(node), t115::word(::ga2::field<uint32_t>(self, 0x40u)));
            const uint32_t count = ::ga2::field<uint32_t>(self, 0x18u) - 1u;
            ::ga2::field<uint32_t>(self, 0x18u) = count;
            node = following;
            if (node == head)
                break;
        }
    }
    const uint32_t first = ::ga2::field<uint32_t>(self, 0x10u);
    if (first == head)
    {
        const uint32_t base = ::ga2::field<uint32_t>(self, 0x28u);
        ::ga2::field<uint32_t>(self, 0x38u) = 0u;
        ::ga2::field<uint32_t>(self, 0x34u) = base;
        ::ga2::field<uint32_t>(self, 0x30u) = base;
        return;
    }
    const uint32_t last = ::ga2::field<uint32_t>(self, 0x14u);
    uint32_t end;
    if ((::ga2::at<uint16_t>(last + 8u) & 2u) != 0u)
        end = static_cast<uint32_t>(Common_C04539(self.addr, gptr<void>(::ga2::at<uint32_t>(last + 0x14u))));
    else
        end = last + ::ga2::at<uint32_t>(last + 0xCu);
    ::ga2::field<uint32_t>(self, 0x30u) = first;
    ::ga2::field<uint32_t>(self, 0x34u) = end;
    if (first < end)
        ::ga2::field<uint32_t>(self, 0x38u) = end - first;
    else
        ::ga2::field<uint32_t>(self, 0x38u) = ::ga2::field<uint32_t>(self, 0x2Cu) - (first - end);
}

GA2_END_DISC_NS
