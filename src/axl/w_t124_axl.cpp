// t124, axl: release of the tail of a node list (C04525).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    // lw: the word of a 64 bit register (sign extended)
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word(uint32_t address, uint32_t offset = 0u) { return field<uint32_t>(gptr<void>(address), offset); }
}

// orig zettai 0x00221558, mugen-1 0x0023afb0, mugen-2 0x00223008, eigou-1 0x00247cb0, eigou-2 0x0023c020; cluster C04525
// Descriptive name (sibling of Axl_ReleaseNodesInRange_C04522, same owner layout: node list head at +0x10, count +0x18, hook +0x3c
// with its argument +0x40): the node found by Common_ListNodeAt(self, index) names where the release starts: its first word is
// the first node released (nothing happens when there is no such node or that word is the head). Every node from there to the
// head: its children (the list at node + 0x10, when bit 1 of the halfword at +8 is set) are released one by one with
// Axl_UnlinkNodeTree_C04540(owner, child) (the next child read before the call); the node is unlinked (*prev = next,
// next->prev = prev); the hook (when set) is called (jalr: a0 = 0, a1 = the node, a2 = the word at +0x40); the count at +0x18
// drops by one. Afterwards the bounds are recomputed as in C04522: an empty list sets +0x30 and +0x34 to the word at +0x28 and +0x38
// to 0; otherwise +0x30 is the first node, +0x34 the end of the last node (its address plus its word +0xc, or Common_C04539(owner,
// the word at +0x14 of the node) when bit 1 of its halfword at +8 is set) and +0x38 the span (end - first when the first is below
// the end, else the word at +0x2c less (first - end)). Nothing is returned. Frame 0x40: s0 .. s5 at +0 .. +0x28, ra at +0x30.
void Axl_ReleaseNodesFromIndex_C04525(uint64_t self, uint32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned k = 0; k < 6u; ++k)
        ::ga2::store<uint64_t>(frame.addr() + 8u * k, gpr(16u + k));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(31));
    const gptr<void> owner(static_cast<uint32_t>(self));
    const uint32_t s3 = owner.addr;
    const uint32_t head = s3 + 0x10u; // s5
    const gptr<void> found = Common_ListNodeAt(owner, index);
    if (found.addr == 0u)
        return;
    uint32_t s2 = word(found.addr);
    if (s2 != head)
    {
        do
        {
            const uint32_t flags = field<uint16_t>(gptr<void>(s2), 8);
            const uint32_t s4 = word(s2);
            uint32_t v1 = s4;
            if ((flags & 2u) != 0u)
            {
                const uint32_t children = s2 + 0x10u; // s1
                uint32_t child = word(children);
                if (child != children)
                {
                    uint32_t next = word(child); // s0
                    for (;;)
                    {
                        (void)Axl_UnlinkNodeTree_C04540(owner, gptr<void>(child));
                        child = next;
                        if (child == children)
                            break;
                        next = word(child);
                    }
                    v1 = word(s2);
                }
            }
            const uint32_t previous = word(s2, 4);
            field<uint32_t>(gptr<void>(previous), 0) = v1;
            field<uint32_t>(gptr<void>(word(s2)), 4) = word(s2, 4);
            const uint32_t hook = word(s3, 0x3c);
            if (hook != 0u)
                ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(hook, 0u, widen(s2), widen(word(s3, 0x40)));
            const uint32_t count = word(s3, 0x18) - 1u;
            s2 = s4;
            field<uint32_t>(owner, 0x18) = count;
        } while (s2 != head);
    }
    const uint32_t first = word(s3, 0x10);
    const uint32_t last = word(s3, 0x14);
    if (first == head)
    {
        const uint32_t base = word(s3, 0x28);
        field<uint32_t>(owner, 0x38) = 0u;
        field<uint32_t>(owner, 0x34) = base;
        field<uint32_t>(owner, 0x30) = base;
        return;
    }
    uint32_t end;
    if ((field<uint16_t>(gptr<void>(last), 8) & 2u) != 0u)
        end = static_cast<uint32_t>(Common_C04539(self, gptr<void>(word(last, 0x14))));
    else
        end = last + word(last, 0xc);
    field<uint32_t>(owner, 0x30) = first;
    field<uint32_t>(owner, 0x34) = end;
    if (first < end)
        field<uint32_t>(owner, 0x38) = end - first;
    else
        field<uint32_t>(owner, 0x38) = word(s3, 0x2c) - (first - end);
}

GA2_END_DISC_NS
