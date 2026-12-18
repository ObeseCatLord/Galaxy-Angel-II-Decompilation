// t115: two small routines that call a function pointer stored in a record (C04725: the callback at +0x18 of the object it
// makes current; C04540: the unlink hook of its owner at +0x3c).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t115.h"
#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x0022f7c8, mugen-1 0x00249220, mugen-2 0x00231278, eigou-1 0x00255f20, eigou-2 0x0024a290; cluster C04725
// Descriptive name. Makes `object` the current object (the word at +0 of the state record kData_Obj_C04725) and calls its
// callback (the word at +0x18) when the force word at +0x4c is set or the first word of the current object differs from the
// first word of `object` (compared as sign-extended words); the pointer is stored and the force word cleared before the call.
// The callback takes no declared argument: the original leaves a0 as it was on the force path and loads it with the first
// word of `object` (sign-extended) on the compare path, so the call is typed with one u64 and passes that register. `object`
// is a u64 because it is passed on whole on the force path.
void Axl_SetCurrentObject_C04725(uint64_t object)
{
    ::ga2::GuestFrame frame(0x10u);
    t115::spill(frame, 0x00u, 31u);
    const gptr<void> state(kData_Obj_C04725);
    const gptr<void> node(static_cast<uint32_t>(object));
    uint64_t a0 = object;
    if (::ga2::field<uint32_t>(state, 0x4cu) == 0u)
    {
        const uint64_t first = t115::word(::ga2::field<uint32_t>(node, 0u));
        const uint32_t current = ::ga2::field<uint32_t>(state, 0u);
        a0 = first;
        if (t115::word(::ga2::at<uint32_t>(current)) == first)
            return;
    }
    ::ga2::field<uint32_t>(state, 0u) = node.addr;
    ::ga2::field<uint32_t>(state, 0x4cu) = 0u;
    ::ga2::call<void(uint64_t)>(::ga2::field<uint32_t>(node, 0x18u), a0);
}

// orig zettai 0x00221960, mugen-1 0x0023b3b8, mugen-2 0x00223410, eigou-1 0x002480b8, eigou-2 0x0023c428; cluster C04540
// Descriptive name. Unlinks `node` from its doubly linked list (the word at +0 is the next node, the word at +4 the previous
// one: *prev = next and next->prev = prev), after unlinking the same way, recursively and in list order, every node of the
// list headed at node + 0x10 when bit 1 of the halfword at +8 is set (the list is empty when its first word is its own
// address). Then calls the hook at +0x3c of `owner` (when set) with (0, node, the word at owner + 0x40). Returns the word
// at +0 of `node` read on entry.
gptr<void> Axl_UnlinkNodeTree_C04540(gptr<void> owner, gptr<void> node)
{
    ::ga2::GuestFrame frame(0x30u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 31u);
    const uint32_t entryNext = ::ga2::field<uint32_t>(node, 0u);
    uint32_t next = entryNext;
    if ((::ga2::field<uint16_t>(node, 8u) & 2u) != 0u)
    {
        const uint32_t head = node.addr + 0x10u;
        uint32_t child = ::ga2::at<uint32_t>(head);
        if (child != head)
        {
            uint32_t following = ::ga2::at<uint32_t>(child);
            for (;;)
            {
                (void)Axl_UnlinkNodeTree_C04540(owner, gptr<void>(child));
                child = following;
                if (child == head)
                    break;
                following = ::ga2::at<uint32_t>(child);
            }
            next = ::ga2::field<uint32_t>(node, 0u);
        }
    }
    const uint32_t previous = ::ga2::field<uint32_t>(node, 4u);
    ::ga2::store<uint32_t>(previous, next);
    const uint32_t after = ::ga2::field<uint32_t>(node, 0u);
    ::ga2::store<uint32_t>(after + 4u, ::ga2::field<uint32_t>(node, 4u));
    const uint32_t hook = ::ga2::field<uint32_t>(owner, 0x3cu);
    if (hook != 0u)
        ::ga2::call<void(uint64_t, gptr<void>, uint64_t)>(hook, 0u, node, t115::word(::ga2::field<uint32_t>(owner, 0x40u)));
    return gptr<void>(entryNext);
}
GA2_END_DISC_NS
