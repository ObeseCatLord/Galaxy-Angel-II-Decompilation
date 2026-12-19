// t125, common: C00857, the sweep that releases every object on the global handle list (generation bump of the handle slot,
// unlink, destructor call through vtable slot 0x18). The name is descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t125.h"
#include "w_t115_vcall.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x001311c8, mugen-1 0x00131b48, mugen-2 0x00131888, eigou-1 0x00131ca8, eigou-2 0x00131b48; cluster C00857
// Descriptive name. The global object (kData_Ptr_C00857_t125) holds a list whose head is at +0x20 and whose nodes are the words
// at +4 of the listed objects (node - 4 is the object). For each node, from the first to the head again (the head address is read
// once, the global again for every node): the object's handle word (node + 8) selects slot handle & 0x1ff of the table at
// +0x2c; when the table word at +0x82c + 4 * slot equals the handle, the slot is freed: the free-list word at +0x28 goes into
// the slot (+0x2c + 4 * slot), the table word becomes (generation + 1, wrapping from 0x7fffff to 1) << 9 | slot, the slot is
// appended to the array at +0x102c (count at +0x182c, which is incremented). The node is then unlinked (the neighbours
// are read from the node again after the first store) and the object's vtable slot 0x18 (adjust halfword at +0, function at
// +4) is called with 3 unless the object address is 0. The "slot < 0x200" test of the original is always true. No arguments or
// result. Frame 0x40: s0..s5 at 0..0x28, ra at 0x30.
void Common_ReleaseHandleListObjects_C00857()
{
    ::ga2::GuestFrame frame(0x40u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 21u);
    t115::spill(frame, 0x30u, 31u);
    const uint32_t first = at<uint32_t>(kData_Ptr_C00857_t125);
    const uint32_t sentinel = first + 0x20u; // s1
    uint32_t node = at<uint32_t>(first + 0x20u);
    if (node == sentinel)
        return;
    do
    {
        const uint32_t object = node - 4u; // t5
        const uint32_t list = at<uint32_t>(kData_Ptr_C00857_t125); // a2
        const uint32_t handle = at<uint32_t>(object + 0xcu);
        const uint32_t table = list + 0x2cu;  // t3
        const uint32_t next = at<uint32_t>(node); // s0
        const uint32_t slot = handle & 0x1ffu;    // t1
        const uint32_t offset = slot << 2;        // t2
        const uint32_t cell = table + (offset + 0x800u); // t4
        const uint32_t word = at<uint32_t>(cell);
        if (word == handle)
        {
            const uint32_t generation = word >> 9;
            const uint32_t bumped = generation != 0x7fffffu ? generation + 1u : 1u;
            const uint32_t freeHead = at<uint32_t>(list + 0x28u);
            at<uint32_t>(table + offset) = freeHead;
            at<uint32_t>(cell) = (bumped << 9) | slot;
            const uint32_t count = at<uint32_t>(list + 0x28u + 0x1804u);
            at<uint32_t>(table + (count << 2) + 0x1000u) = slot;
            at<uint32_t>(list + 0x182cu) = at<uint32_t>(list + 0x182cu) + 1u;
        }
        const uint32_t before = at<uint32_t>(node + 4u);
        at<uint32_t>(before) = next;
        const uint32_t previous = at<uint32_t>(node + 4u);
        const uint32_t following = at<uint32_t>(node);
        at<uint32_t>(following + 4u) = previous;
        if (object != 0u)
        {
            const t115::Slot destructor = t115::slotOf(object, 0x18u);
            ::ga2::call<void(gptr<void>, int32_t)>(destructor.function, gptr<void>(destructor.self), 3);
        }
        node = next;
    } while (node != sentinel);
}
GA2_END_DISC_NS
