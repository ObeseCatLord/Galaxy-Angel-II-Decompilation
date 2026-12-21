// Wave t145, common: C00091 (queues the trees of the node list behind a handle) and C00106 (applies a flag word to the link chains of
// the listed indices), both in the link-order block repnew..fileio next to C00090 / C00107. Names are descriptive (no symbols); every
// number that differs between the discs is a data address or a callee address.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t145.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x105b70, mugen-1 0x105bd0, mugen-2 0x105bf8, eigou-1 0x105bd0, eigou-2 0x105bd0; cluster C00091
// descriptive name: the handle word +0x30 of self is resolved on the lazily created handle table object (kData_Ptr_C00091_HandleTables_t145,
// 0x144C bytes from C00059, Common_InitRaHandleTables_C00077, stored back) with HandleTable_Get; when the slot holds a non-zero node,
// every element of the singly linked list at node +0x10 (next link: word +0) goes to Common_QueueTreeOfWord30_C00090. Void. Frame 0x30:
// handle words +0 / +4, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28.
void Common_QueueTreesOfHandleNodeList_C00091(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x28, w114::kRa);
    uint32_t tables = at<uint32_t>(kData_Ptr_C00091_HandleTables_t145);
    if (tables == 0u)
    {
        tables = C00059(0x144Cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(tables));
        at<uint32_t>(kData_Ptr_C00091_HandleTables_t145) = tables;
    }
    const uint32_t handle = at<uint32_t>(self.addr + 0x30u);
    at<uint32_t>(frame.addr()) = handle;
    at<uint32_t>(frame.addr() + 4u) = handle;
    const gptr<void> slot = HandleTable_Get(gptr<void>(tables), handle);
    const uint32_t node = slot.addr != 0u ? at<uint32_t>(slot.addr) : 0u;
    if (node == 0u)
        return;
    for (uint32_t element = at<uint32_t>(node + 0x10u); element != 0u; element = at<uint32_t>(element))
        Common_QueueTreeOfWord30_C00090(gptr<void>(element));
}

// orig zettai 0x1062e0, mugen-1 0x106340, mugen-2 0x106368, eigou-1 0x106340, eigou-2 0x106340; cluster C00106
// descriptive name: the mirror of Common_ApplyFlagWordSkipListed_C00107: for every index 0..255 that is one of the `count` words at
// `list`, Common_ApplyFlagWordToLinkChain_C06107(self, pointer to the word `flags` (stored at the base of the frame), index) runs.
// The listed words are compared as sign-extended 32 bit values against the 64 bit index, `count` is a 64 bit signed count (SLT).
// The original's frame is 0x40 bytes (flags +0, s0..s3 +0x10..+0x28, ra +0x30).
void Common_ApplyFlagWordToListed_C00106(gptr<void> self, int32_t flags, gptr<void> list, int64_t count)
{
    ::ga2::GuestFrame frame(0x40u);
    at<uint32_t>(frame.addr()) = static_cast<uint32_t>(flags);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kRa);
    int64_t index = 0;
    do
    {
        int64_t i = 0;
        uint32_t entry = list.addr;
        while (i < count)
        {
            const int32_t word = at<int32_t>(entry);
            ++i;
            entry += 4u;
            if (static_cast<int64_t>(word) == index)
            {
                Common_ApplyFlagWordToLinkChain_C06107(self, gptr<void>(frame.addr()), static_cast<int32_t>(index));
                break;
            }
        }
        ++index;
    } while (index < 0x100);
}
GA2_END_DISC_NS
