// t54: the slow path of std::vector<T>::insert(position, value) for a vector of 8 byte elements (common/repalloc.h, the
// allocation names come from the program's data). The vector is the triple start +4, finish +8, end of storage +0xc.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t54.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // ldl/ldr and sdl/sdr pairs: an unaligned 8-byte load and store (little endian).
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v)
    {
        std::memcpy(&at<uint8_t>(addr), &v, 8);
    }

    // A word loaded with LW (or made by ADDIU/ADDU) lives sign-extended in its 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x0027d770, mugen-1 0x002992d0, mugen-2 0x0027f230, eigou-1 0x002a6050, eigou-2 0x0029a350; cluster C06064
// std::vector<8 byte element>::_M_insert_aux(position, value): inserts one element before position. `position` is one 64 bit
// register: the growing path compares it with the (sign-extended) element addresses as such; the value is read from `value`.
//  - Room left (finish != end of storage): the last element is copied to finish (when finish is not null), finish moves up by
//    one element, the value is saved, the elements [position, old finish - 1) move up by one (backward, count from the signed
//    difference in elements) and the saved value is stored at position.
//  - Full: a block of twice the elements (one when empty) is allocated with C00022 (default heap, 0x10 alignment, the label word
//    of the program, the repalloc.h file string, line 0x7b); [start, position), the value and [position, finish) are copied into
//    it, each element only when its destination is not null (also tested per element, so a null block loses just the first
//    one); the old block is released with C00024 (line 0x86) when there was one, and the triple becomes (new block, end of
//    the copies, block + size).
void Common_VectorInsertAux8_C06064(gptr<void> self, uint64_t position, gptr<const void> value)
{
    const uint32_t positionAddr = static_cast<uint32_t>(position);
    const uint32_t finish = field<uint32_t>(self, 8);
    if (finish != field<uint32_t>(self, 0xC))
    {
        if (finish != 0u)
            store64(finish, load64(finish - 8u));
        const uint32_t oldFinish = field<uint32_t>(self, 8);
        const uint32_t last = oldFinish - 8u;
        field<uint32_t>(self, 8) = oldFinish + 8u;
        const uint64_t saved = load64(value.addr);
        int32_t count = static_cast<int32_t>(last - positionAddr) >> 3;
        uint32_t destination = oldFinish, source = last;
        for (; count > 0; --count)
        {
            destination -= 8u;
            source -= 8u;
            store64(destination, load64(source));
        }
        store64(positionAddr, saved);
        return;
    }

    const uint32_t start = field<uint32_t>(self, 4);
    const int32_t elements = static_cast<int32_t>(finish - start) >> 3;
    const uint32_t newElements = elements != 0 ? static_cast<uint32_t>(elements) << 1 : 1u;
    uint32_t buffer = 0u, bytes = 0u;
    // UNVERIFIED: the length is zero only when twice the element count wraps to zero, which a 32 bit address range cannot hold.
    if (newElements != 0u)
    {
        bytes = newElements << 3;
        buffer = C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(::ga2::at<uint32_t>(kData_Label_VecAux8)),
                        gptr<const char>(kData_File_Repalloc_2d7478), 0x7bu)
                     .addr;
    }
    // the head: [start, position); the loop is entered only when start is not position (whole register compare)
    uint32_t destination = buffer;
    uint32_t source = field<uint32_t>(self, 4);
    if (widen(source) != position)
    {
        do
        {
            if (destination != 0u)
                store64(destination, load64(source));
            source += 8u;
            destination += 8u;
        } while (widen(source) != position);
    }
    // the value itself
    if (destination != 0u)
        store64(destination, load64(value.addr));
    const uint32_t currentFinish = field<uint32_t>(self, 8);
    destination += 8u;
    // the tail: [position, finish)
    uint64_t tail = position;
    uint32_t end = destination;
    if (tail != widen(currentFinish))
    {
        do
        {
            if (end != 0u)
                store64(end, load64(static_cast<uint32_t>(tail)));
            tail = widen(static_cast<uint32_t>(tail) + 8u);
            end += 8u;
        } while (tail != widen(currentFinish));
    }
    // the old elements need no destructor (the original only walks start..finish); release the old block
    const uint32_t oldStart = field<uint32_t>(self, 4);
    if (oldStart != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(oldStart), kData_File_Repalloc_2d7478, 0x86u);
    field<uint32_t>(self, 8) = end;
    field<uint32_t>(self, 0xC) = buffer + bytes;
    field<uint32_t>(self, 4) = buffer;
}

GA2_END_DISC_NS
