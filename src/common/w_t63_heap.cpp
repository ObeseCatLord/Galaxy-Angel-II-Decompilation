// t63: release of a heap node (memmgr.c family of the common library).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t63.h"
#include "ga2/field.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kTimerCount = 0x10000000u; // the hardware timer 0 count register the original reads and discards

    // A loaded word as the 64-bit register LW leaves it (sign-extended).
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x101808, mugen-1 0x101868, mugen-2 0x101890, eigou-1 0x101868, eigou-2 0x101868; cluster C00015
// descriptive name (sibling of C00016/C00018 of common/memmgr.c; node layout: owner heap at +0, next link at +8, block at
// +0x20 of the node; the owner's list head is its word +4). self is a whole register: it is passed on to C00033/C00044 and
// compared with the sign-extended list words; addresses use its low 32 bits.
// When the word at +0x30 is not zero (C00040) the debug checks run (C00020, C00044, the words at +0x34 / +0x38 and +0x30 read
// again) and 0 is returned. Else, with no owner (+0 is 0) 0 is returned; otherwise the node is unlinked from its owner's list
// (C00033, then the list at +4 of the owner is searched for it and its predecessor's +8 or the head is set to the next of the
// node), the block at +0x20 (when there is one) is released through C00014 on the owner heap (on the sub-heap word
// kData_Word_C00015 instead when the owner is the default heap, that word is set and bit 25 of the block's header word at -8 is
// set) with file kData_File_C00015 and line 0xb3d, the hardware timer is read once before and, unless the sub-heap was used,
// once after, the 0x70 bytes of the node are cleared and 1 is returned.
uint32_t Common_ReleaseHeapNode_C00015(uint64_t self)
{
    const gptr<void> node(static_cast<uint32_t>(self));
    if (Common_GetWord_C00040(node) != 0)
    {
        (void)Common_CheckHeapBlocks(node);
        Common_C00044(self);
        (void)Common_GetWord_C00041(node);
        (void)Common_GetWord_C00040(node);
        (void)Common_GetWord_C00042(node);
        return 0u;
    }
    if (field<uint32_t>(node, 0) == 0u)
        return 0u;
    Common_UnlinkFromOwner_C00033(self);
    uint32_t owner = field<uint32_t>(node, 0);
    const uint32_t head = field<uint32_t>(gptr<void>(owner), 4);
    if (head != 0u)
    {
        if (word(head) == self)
        {
            field<uint32_t>(gptr<void>(owner), 4) = field<uint32_t>(node, 8);
            owner = field<uint32_t>(node, 0);
        }
        else
        {
            uint32_t previous = 0u;
            uint32_t current = head;
            for (;;)
            {
                if (word(current) == self)
                {
                    field<uint32_t>(gptr<void>(previous), 8) = field<uint32_t>(node, 8);
                    owner = field<uint32_t>(node, 0);
                    break;
                }
                previous = current;
                current = field<uint32_t>(gptr<void>(current), 8);
                if (current == 0u)
                    break;
            }
        }
    }
    const uint32_t block = field<uint32_t>(node, 0x20);
    if (block != 0u)
    {
        (void)::ga2::load<uint32_t>(kTimerCount);
        uint32_t heap = owner;
        bool timerAgain = true;
        if (owner == kData_Heap_C00015)
        {
            const uint32_t subHeap = field<uint32_t>(gptr<void>(kData_Word_C00015), 0);
            if (subHeap != 0u && (field<uint32_t>(gptr<void>(block - 8u), 0) & 0x2000000u) != 0u)
            {
                heap = subHeap;
                timerAgain = false;
            }
        }
        (void)C00014(gptr<void>(heap), gptr<void>(block), kData_File_C00015, 0xb3du);
        if (timerAgain)
            (void)::ga2::load<uint32_t>(kTimerCount);
    }
    Libc_memset(node, 0, 0x70u);
    return 1u;
}
GA2_END_DISC_NS
