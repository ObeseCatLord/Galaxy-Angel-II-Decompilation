// t123, common: C00856, the pass over the keyed slot table (kData_Ptr_2badf0_t119, the table of Common_ReleaseKeyedSlot_C00855 and
// Common_UpdateKeyedSlotObjects_C00852) that releases the objects whose vtable slot +0x30 answers 0.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/field.h"
#include "common/w_t115_vcall.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00131068, mugen-1 0x001319e8, mugen-2 0x00131728, eigou-1 0x00131b48, eigou-2 0x001319e8; cluster C00856
// Descriptive name. Walks the list of the keyed slot table (head word +0x20, sentinel = table + 0x20; a link is the word at +0 of the
// node, the object is node - 4; the next link is read before the object is touched). Per object the vtable slot +0x30 (halfword
// adjustment at +0, function at +4; ga2::call returning the whole v0) is asked: a non-zero answer leaves the object alone; 0 gives its
// key back as C00855 does (key word of the object +0xC; index key & 0x1FF; the table word at table + 0x82C + 4 * index equal to the key:
// the generation key >> 9 is advanced, 0x7FFFFF wrapping to 1, and the word becomes (generation << 9) | index; the slot's pointer
// (table + 0x2C + 4 * index) gets the free head (+0x28), the index is pushed on the free stack (table + 0x102C + 4 * count, count
// word +0x182C, read through the free head address + 0x1804) and counted), then the node is unlinked (previous.next = next,
// next.previous = previous) and the slot +0x18 is called with (adjusted this, 3). The table pointer is read again wherever the
// listing reads it again (after the ask). v0 is not meaningful. Frame 0x50: s0 .. s7 at +0 .. +0x38, ra +0x40.
void Common_ReleaseKeyedSlotObjectsAnsweringZero_C00856()
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 8u; ++i)
        t115::spill(frame, 8u * i, 16u + i);
    t115::spill(frame, 0x40u, 31u);
    const uint32_t tableWord = kData_Ptr_2badf0_t119;
    const uint32_t table = at<uint32_t>(tableWord);
    const uint32_t sentinel = table + 0x20u; // s3
    uint32_t node = at<uint32_t>(sentinel);  // s0
    while (node != sentinel)
    {
        const uint32_t object = node - 4u;        // s1
        const uint32_t next = at<uint32_t>(node); // s2
        const t115::Slot ask = t115::slotOf(object, 0x30u);
        const uint64_t answer = ::ga2::call<uint64_t(gptr<void>)>(ask.function, gptr<void>(ask.self));
        if (answer == 0u)
        {
            const uint32_t key = at<uint32_t>(object + 0xCu);   // t2
            const uint32_t base = at<uint32_t>(tableWord);      // a1
            const uint32_t index = key & 0x1FFu;                // a3
            const uint32_t offset = index << 2;                 // t3
            const uint32_t pointers = base + 0x2Cu;             // t0
            const uint32_t head = base + 0x28u;                 // t4
            const uint32_t keyWord = pointers + offset + 0x800u; // t1
            // sltiu index, 0x200 is always true after the mask
            const uint32_t current = at<uint32_t>(keyWord);
            const uint32_t generation = current >> 9;
            const uint32_t advanced = (generation != 0x7FFFFFu) ? generation + 1u : 1u;
            if (current == key)
            {
                const uint32_t freeHead = at<uint32_t>(head);
                at<uint32_t>(keyWord) = (advanced << 9) | index;
                at<uint32_t>(pointers + offset) = freeHead;
                const uint32_t count = at<uint32_t>(head + 0x1804u);
                at<uint32_t>(pointers + (count << 2) + 0x1000u) = index;
                const uint32_t counter = base + 0x182Cu;
                at<uint32_t>(counter) = at<uint32_t>(counter) + 1u;
            }
            // unlink the node
            uint32_t following = at<uint32_t>(node);
            uint32_t previous = at<uint32_t>(node + 4u);
            at<uint32_t>(previous) = following;
            previous = at<uint32_t>(node + 4u);
            following = at<uint32_t>(node);
            at<uint32_t>(following + 4u) = previous;
            const t115::Slot release = t115::slotOf(object, 0x18u);
            ::ga2::call<void(gptr<void>, int32_t)>(release.function, gptr<void>(release.self), 3);
        }
        node = next;
    }
}

GA2_END_DISC_NS
