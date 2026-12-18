// Small functions of the common area (wave t81): the record range copy with a null destination check C06647, the recursive release
// of a tree through the heap C06334 and the counting walk over link chains C06108. Names are descriptive (no symbols); the
// per-disc heap and file string of C06334 are the t36 wave constants (checked against each disc's listing).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / lw) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x00298068, mugen-1 0x002b4520, mugen-2 0x00299b78, eigou-1 0x002c2590, eigou-2 0x002b55a0; cluster C06647
// uninitialized_copy of 0x2a byte records [first, last) to dest (std construct shape: a record whose destination register is
// exactly 0 is skipped; both cursors advance with addiu in 32 bit arithmetic, so the destination cursor of a skipped record is 0x2a
// afterwards and is not special again until it wraps to 0). Each record
// is copied as 32 bytes (4 unaligned doublewords, loaded then stored) and then 8 + 2 bytes (a doubleword at +0x20 and the halfword
// at +0x28, both loaded before they are stored). Returns the end of the destination (the whole register, 0x2a past a skipped 0).
uint64_t Common_UninitCopyRecords42_C06647(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t source = first;
    uint64_t target = dest;
    if (source == last)
        return target;
    do
    {
        if (target != 0u)
        {
            const uint32_t from = static_cast<uint32_t>(source);
            const uint32_t to = static_cast<uint32_t>(target);
            uint8_t head[0x20];
            std::memcpy(head, &at<uint8_t>(from), 0x20);
            std::memcpy(&at<uint8_t>(to), head, 0x20);
            uint8_t tail[10];
            std::memcpy(tail, &at<uint8_t>(from + 0x20u), 8);
            std::memcpy(tail + 8, &at<uint8_t>(from + 0x28u), 2);
            std::memcpy(&at<uint8_t>(to + 0x20u), tail, 8);
            std::memcpy(&at<uint8_t>(to + 0x28u), tail + 8, 2);
        }
        source = widen(static_cast<uint32_t>(source) + 0x2Au);
        target = widen(static_cast<uint32_t>(target) + 0x2Au);
    } while (source != last);
    return target;
}

// orig zettai 0x00288b10, mugen-1 0x002a4bf8, mugen-2 0x0028a620, eigou-1 0x002b2360, eigou-2 0x002a5c78; cluster C06334
// Releases a binary tree (right link +0xc, left link +8; common/repalloc.h line 0x86): for every node the right subtree is
// released first (recursively, `heap` passed through unchanged), then the left link is read, the bytes +0x51 and +0x10 of the
// node are cleared and the node goes to C00024 on the default heap with the repalloc.h file string; the walk goes on with the
// left node. `node` is tested as a whole register.
void Common_ReleaseTreeNodes_C06334(uint64_t heap, uint64_t node)
{
    while (node != 0u)
    {
        const uint32_t address = static_cast<uint32_t>(node);
        Common_ReleaseTreeNodes_C06334(heap, widen(field<uint32_t>(gptr<void>(address), 0xC)));
        const uint64_t left = widen(field<uint32_t>(gptr<void>(address), 8));
        field<uint8_t>(gptr<void>(address), 0x51) = 0;
        field<uint8_t>(gptr<void>(address), 0x10) = 0;
        C00024(gptr<void>(kData_Heap_Default), gptr<void>(address), kData_File_Repalloc_2dee68, 0x86u);
        node = left;
    }
}

// orig zettai 0x0027e9f0, mugen-1 0x0029a550, mugen-2 0x002804b0, eigou-1 0x002a72d0, eigou-2 0x0029b5d0; cluster C06108
// For every link entry index in [first, last) (signed compare of the whole registers; the index advances with addiu): the object
// of entry `index` (Common_ObjectOfLink, which takes the low word) and, while there is one, the counter word is incremented
// (read and written back before the step) and the next object of the chain is taken with Common_OffsetNullableMember_C06092.
void Common_CountChainObjects_C06108(gptr<void> self, gptr<void> counter, int64_t first, int64_t last)
{
    int64_t index = first;
    while (index < last)
    {
        gptr<void> object = Common_ObjectOfLink(self, static_cast<int32_t>(index));
        if (object.addr != 0u)
        {
            do
            {
                field<int32_t>(counter, 0) = field<int32_t>(counter, 0) + 1;
                object = Common_OffsetNullableMember_C06092(object);
            } while (object.addr != 0u);
        }
        index = static_cast<int64_t>(widen(static_cast<uint32_t>(index) + 1u));
    }
}
GA2_END_DISC_NS
