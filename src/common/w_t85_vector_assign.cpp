// Vector assignment of 0x2a byte records (wave t85, C06642): the copy assignment of the std style vector whose elements are
// the 0x2a byte records of Common_UninitCopyRecords42_C06647 (begin +4, end +8, capacity end +0xc; heap tag, the allocation line
// 0x7b and the release line 0x86 of common/repalloc.h). Names are descriptive; there is no symbol.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / addu / lw / sll) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // 0x3CF3CF3D, the inverse of 21 modulo 2^32: (bytes >> 1) * it is the element count of 0x2a byte records.
    constexpr uint32_t kInverse21 = 0x3CF3CF3Du;

    // One record as the listing copies it: 4 doublewords loaded and then stored, then a doubleword at +0x20 and the halfword at +0x28
    // (both loaded before either is stored).
    void copyRecord(uint32_t from, uint32_t to)
    {
        uint8_t head[0x20];
        std::memcpy(head, &at<uint8_t>(from), 0x20);
        std::memcpy(&at<uint8_t>(to), head, 0x20);
        uint8_t tail[10];
        std::memcpy(tail, &at<uint8_t>(from + 0x20u), 8);
        std::memcpy(tail + 8, &at<uint8_t>(from + 0x28u), 2);
        std::memcpy(&at<uint8_t>(to + 0x20u), tail, 8);
        std::memcpy(&at<uint8_t>(to + 0x28u), tail + 8, 2);
    }

    // The walk over records that are destroyed with an empty destructor: only the cursor moves (the original loops with 0x2a steps
    // until it hits `end`, 32 bit arithmetic).
    void walkDestroyed(uint32_t first, uint32_t end)
    {
        if (first == end)
            return;
        uint32_t walk = first;
        do
        {
            walk += 0x2Au;
        } while (walk != end);
    }
}

// orig zettai 0x002975e0, mugen-1 0x002b3a98, mugen-2 0x002990f0, eigou-1 0x002c1b08, eigou-2 0x002b4b18; cluster C06642
// descriptive name: self = other for vectors of 0x2a byte records (self and other are whole registers; the same register returns at
// once, otherwise self is returned). n = element count of other, (bytes >> 1) * 0x3CF3CF3D (32 bit signed arithmetic):
//  - capacity of self < n (unsigned compare): a block of (other bytes >> 1) << 1 bytes is taken from the default heap (C00022, align
//    0x10, the name pointer word, common/repalloc.h, line 0x7b; none when n is 0), the records of other are copied into it with
//    C06647, the old records are destroyed (empty destructors) and the old block released with C00024 (line 0x86) when there was one,
//    then begin = the block, capacity end = block + 42 n;
//  - else when self already holds at least n records (unsigned compare of its element count with n) the first n are overwritten with
//    the records of other (n > 0 signed) and the rest of self destroyed;
//  - else every record of self is overwritten with the first records of other and the tail of other is copied behind them with
//    C06647 (to the old end).
// In all three the end becomes begin + 42 n.
uint64_t Common_AssignRecordVector42_C06642(uint64_t self, uint64_t other)
{
    if (other == self)
        return self;
    const gptr<void> dst(static_cast<uint32_t>(self));
    const gptr<void> src(static_cast<uint32_t>(other));
    const uint32_t srcEnd = field<uint32_t>(src, 8);
    const uint32_t srcBegin = field<uint32_t>(src, 4);
    const uint32_t dstBegin = field<uint32_t>(dst, 4);
    const uint32_t dstCapacityEnd = field<uint32_t>(dst, 0xC);
    const int32_t srcHalfBytes = static_cast<int32_t>(srcEnd - srcBegin) >> 1;
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(srcHalfBytes) * kInverse21);
    const int32_t dstCapacityHalf = static_cast<int32_t>(dstCapacityEnd - dstBegin) >> 1;
    const uint32_t capacity = static_cast<uint32_t>(dstCapacityHalf) * kInverse21;
    if (capacity < static_cast<uint32_t>(count))
    {
        uint32_t block = 0u;
        if (count != 0)
        {
            const uint32_t name = at<uint32_t>(kData_Ptr_2cdbc8_t85);
            block = C00022(gptr<void>(kData_Heap_Default), widen(static_cast<uint32_t>(srcHalfBytes) << 1), 0x10u,
                           gptr<const char>(name), gptr<const char>(kData_Str_2e6598_t85), 0x7bu)
                        .addr;
        }
        (void)Common_UninitCopyRecords42_C06647(widen(srcBegin), widen(srcEnd), widen(block));
        const uint32_t oldBegin = field<uint32_t>(dst, 4);
        walkDestroyed(oldBegin, field<uint32_t>(dst, 8));
        if (oldBegin != 0u)
            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(oldBegin), kData_Str_2e6598_t85, 0x86u);
        field<uint32_t>(dst, 4) = block;
        field<uint32_t>(dst, 0xC) = block + static_cast<uint32_t>(count) * 42u;
    }
    else
    {
        const uint32_t dstEnd = field<uint32_t>(dst, 8);
        const int32_t dstHalfBytes = static_cast<int32_t>(dstEnd - dstBegin) >> 1;
        const int32_t size = static_cast<int32_t>(static_cast<uint32_t>(dstHalfBytes) * kInverse21);
        if (!(static_cast<uint32_t>(size) < static_cast<uint32_t>(count)))
        {
            uint32_t from = srcBegin;
            uint32_t to = dstBegin;
            if (count > 0)
            {
                int32_t left = count;
                do
                {
                    copyRecord(from, to);
                    left -= 1;
                    from += 0x2Au;
                    to += 0x2Au;
                } while (left > 0);
            }
            const uint32_t after = field<uint32_t>(dst, 8);
            if (to != after)
                walkDestroyed(to, after);
        }
        else
        {
            uint32_t from = srcBegin;
            uint32_t to = dstBegin;
            if (size > 0)
            {
                int32_t left = size;
                do
                {
                    copyRecord(from, to);
                    left -= 1;
                    from += 0x2Au;
                    to += 0x2Au;
                } while (left > 0);
            }
            const uint32_t otherBegin = field<uint32_t>(src, 4);
            const uint32_t otherEnd = field<uint32_t>(src, 8);
            const uint32_t begin = field<uint32_t>(dst, 4);
            const uint32_t end = field<uint32_t>(dst, 8);
            const uint32_t bytes = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 1) << 1;
            (void)Common_UninitCopyRecords42_C06647(widen(otherBegin + bytes), widen(otherEnd), widen(end));
        }
    }
    field<uint32_t>(dst, 8) = field<uint32_t>(dst, 4) + static_cast<uint32_t>(count) * 42u;
    return self;
}
GA2_END_DISC_NS
