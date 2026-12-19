// Wave t116, common: the tail-call wrapper C00431 of the tree erase routine and the queue-and-notify routine C00081.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x00117ff0, mugen-1 0x00118108, mugen-2 0x00118070, eigou-1 0x00118108, eigou-2 0x00118108; cluster C00431
// Descriptive name: a 0x10-byte frame (ra at +0) around a call of C06162 (Common_RemoveTreeEntryByObject_C06162) with a0 and a1
// passed on untouched (object stays the whole register). The callee is a void native, so v0 is not meaningful.
void Common_RemoveTreeEntryByObjectWrapper_C00431(gptr<void> self, uint64_t object)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    Common_RemoveTreeEntryByObject_C06162(self, object);
}

// orig zettai 0x00105148, mugen-1 0x001051a8, mugen-2 0x001051d0, eigou-1 0x001051a8, eigou-2 0x001051a8; cluster C00081
// Descriptive name: unless bit 1 of the flag word at object + 0x3c is set (then the result is that masked value, 2, and nothing
// else happens): when Common_TestFlagBits3C(object) answers zero, the node object + 0x28 (0 when the whole register `object` is
// zero: MOVZ) is appended to the singly linked list of the owner at self + 0x1430 (head word, tail word at +0x1434, count word
// at +0x1438; the node's first word is its next link): with a tail the tail's link and then the node's link (0) are written, the
// tail word is set and the count read after the first store is incremented; without a tail an empty list gets head = tail = node
// and a non-empty list gets node->next = head, head = node (the tail word is not touched); the count word grows by one on
// every path. Finally Common_SetFlag2AndCallVirtual_C00119(object) and its whole v0 is the result. Frame 0x20: s0 +0, s1 +8, ra +0x10
// (the caller's values; the original saves them before it uses them).
uint64_t Common_QueueNodeAndNotify_C00081(gptr<void> self, uint64_t object)
{
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31));
    const gptr<void> target(static_cast<uint32_t>(object));
    if ((field<uint32_t>(target, 0x3c) & 2u) != 0u)
        return 2u;
    if (Common_TestFlagBits3C(target) == 0u)
    {
        const uint32_t list = self.addr + 0x1430u;
        const uint32_t node = object == 0u ? 0u : static_cast<uint32_t>(object) + 0x28u;
        const uint32_t tail = field<uint32_t>(gptr<void>(list), 4);
        uint32_t count;
        if (tail != 0u)
        {
            field<uint32_t>(gptr<void>(tail), 0) = node;
            count = field<uint32_t>(gptr<void>(list), 8);
            field<uint32_t>(gptr<void>(node), 0) = 0u;
            field<uint32_t>(gptr<void>(list), 4) = node;
            field<uint32_t>(gptr<void>(list), 8) = count + 1u;
        }
        else
        {
            const uint32_t head = field<uint32_t>(gptr<void>(list), 0);
            if (head == 0u)
            {
                field<uint32_t>(gptr<void>(list), 0) = node;
                field<uint32_t>(gptr<void>(list), 4) = node;
                field<uint32_t>(gptr<void>(node), 0) = 0u;
            }
            else
            {
                field<uint32_t>(gptr<void>(node), 0) = head;
                field<uint32_t>(gptr<void>(list), 0) = node;
            }
            count = field<uint32_t>(gptr<void>(list), 8);
            field<uint32_t>(gptr<void>(list), 8) = count + 1u;
        }
    }
    return Common_SetFlag2AndCallVirtual_C00119(target);
}

GA2_END_DISC_NS
