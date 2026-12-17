// t46: vector<T>::insert(position, count, value) of the RA:FlyerVec container, a vector of 4 byte words (common/repalloc.h;
// Ghidra file gap/unknown/scream_to_end_05). The vector is the triple begin +4, end +8, capacity +0xc. The label string
// RA:FlyerVec and the source-file string are read from the program's data (per-disc addresses in data_addr_wave_t46.h).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t46.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // SRA 2 of a 32 bit register: the result is sign-extended into the 64 bit register the compares use.
    uint64_t widenWords(int32_t words)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(words));
    }
}

// orig zettai 0x0028e9d8, mugen-1 0x002aaf10, mugen-2 0x002904e8, eigou-1 0x002b8f38, eigou-2 0x002abf90; cluster C06448
// Inserts `count` copies of the word at *value before position. `count` is one 64 bit register: zero does nothing, and it
// is compared unsigned (with the signed free room in words) against 64 bit values, so any bit above 31 sends the call to
// the growing path, which then uses the low word.
//  - Room for count words: the word is first copied to a temporary (the filler reads it from there); when fewer than count
//    words follow position the last count words move up (memmove) and the rest of the tail moves behind them, and the
//    range [position, position + 4*count) is filled; otherwise the surplus copies are appended at the end (C06451), the
//    tail moves behind them and the old tail range [position, end) is filled.
//  - Otherwise a block of size + max(size, count) words (size when count is not above size) is allocated through C00022 (none
//    when that length is zero), the words before position are moved there, then the copies (from the caller's word) and
//    the tail; the old block is released through C00024 and the triple is updated (end, capacity, begin).
void Game_FlyerVecFillInsert_C06448(gptr<void> self, gptr<void> position, uint64_t count, gptr<const uint32_t> value)
{
    if (count == 0u)
        return;
    const uint32_t countLow = static_cast<uint32_t>(count);
    const uint32_t end = field<uint32_t>(self, 8);
    const int32_t roomWords = static_cast<int32_t>(field<uint32_t>(self, 0xC) - end) >> 2;
    if (!(widenWords(roomWords) < count))
    {
        ::ga2::GuestFrame frame(0x10);
        const gptr<void> temporary(frame.addr() + 4u);
        const uint32_t tailBytes = end - position.addr;
        const int32_t tailWords = static_cast<int32_t>(tailBytes) >> 2;
        field<uint32_t>(temporary, 0) = field<uint32_t>(gptr<void>(value.addr), 0);
        if (count < widenWords(tailWords))
        {
            const uint32_t countBytes = countLow << 2;
            Libc_memmove(gptr<void>(end), gptr<const void>(end - countBytes), countBytes);
            field<uint32_t>(self, 8) = field<uint32_t>(self, 8) + countBytes;
            const uint32_t moved = static_cast<uint32_t>(static_cast<int32_t>(end - countBytes - position.addr) >> 2) << 2;
            Libc_memmove(gptr<void>(end - moved), gptr<const void>(position.addr), moved);
            Game_FillWordsUntil_C06450(gptr<uint32_t>(position.addr), gptr<uint32_t>(position.addr + countBytes),
                                       gptr<const uint32_t>(temporary.addr));
            return;
        }
        (void)Game_CopyWordsCount_C06451(gptr<uint32_t>(end), static_cast<int32_t>(countLow - static_cast<uint32_t>(tailWords)),
                                         gptr<const uint32_t>(temporary.addr));
        const uint32_t newEnd = field<uint32_t>(self, 8) + ((countLow - static_cast<uint32_t>(tailWords)) << 2);
        field<uint32_t>(self, 8) = newEnd;
        Libc_memmove(gptr<void>(newEnd), gptr<const void>(position.addr), tailBytes);
        field<uint32_t>(self, 8) = field<uint32_t>(self, 8) + (static_cast<uint32_t>(tailWords) << 2);
        Game_FillWordsUntil_C06450(gptr<uint32_t>(position.addr), gptr<uint32_t>(end), gptr<const uint32_t>(temporary.addr));
        return;
    }

    const uint32_t begin = field<uint32_t>(self, 4);
    const uint32_t sizeWords = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2);
    const uint32_t grow = widenWords(static_cast<int32_t>(sizeWords)) < count ? countLow : sizeWords;
    const uint32_t lengthWords = sizeWords + grow;
    uint32_t buffer = 0u;
    uint32_t bytes = 0u;
    if (lengthWords != 0u)
    {
        bytes = lengthWords << 2;
        buffer = C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u,
                        gptr<const char>(::ga2::at<uint32_t>(kData_Label_FlyerVec)),
                        gptr<const char>(kData_File_Repalloc_2e0e78), 0x7bu)
                     .addr;
    }
    const uint32_t oldBegin = field<uint32_t>(self, 4);
    const uint32_t headBytes = position.addr - oldBegin;
    Libc_memmove(gptr<void>(buffer), gptr<const void>(oldBegin), headBytes);
    const uint32_t filled = Game_CopyWordsCount_C06451(gptr<uint32_t>(buffer + headBytes), static_cast<int32_t>(countLow), value).addr;
    const uint32_t tailBytes = field<uint32_t>(self, 8) - position.addr;
    const uint32_t newEnd = filled + tailBytes;
    Libc_memmove(gptr<void>(filled), gptr<const void>(position.addr), tailBytes);
    const uint32_t release = field<uint32_t>(self, 4);
    if (release != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(release), kData_File_Repalloc_2e0e78, 0x86u);
    field<uint32_t>(self, 8) = newEnd;
    field<uint32_t>(self, 0xC) = buffer + bytes;
    field<uint32_t>(self, 4) = buffer;
}

GA2_END_DISC_NS
