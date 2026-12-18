// Wave t95, game: vector<vector<RollText record>>::insert(position, count, value) (C06641). The outer container holds 0x10 byte vector
// headers (begin +4, end +8, capacity +0xc) of 0x2a byte RA:RollText records (allocation tags "RA:RollText" and, for the outer buffer, the
// word after it, common/repalloc.h). The listing has the shape of C06112 (src/game/w_t90_task_group_insert.cpp) with the vector
// header callees C06644 (copy), C06645 (fill), C06642 (assign), C06646 (assign range) and C06647 (record copy), and a temporary copy of
// the value built in the frame (sp + 0x10) and destroyed again. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/data_addr_wave_t95.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void put(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }

    void releaseBlock(uint32_t block)
    {
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(block), kData_File_Repalloc_2e6598, 0x86u);
    }
}

// orig zettai 0x002971e0, mugen-1 0x002b3698, mugen-2 0x00298cf0, eigou-1 0x002c1708, eigou-2 0x002b4718; cluster C06641
// descriptive name: vector::insert(position, count, value) of a container (begin +4, end +8, capacity +0xc) of 0x10 byte vector headers
// whose records are 0x2a bytes. count is a whole register (zero ends the function; the room test is an unsigned compare of the
// sign-extended room against it; the low word is the element count used in the arithmetic). With room a temporary copy of the value
// vector is made in the frame (a buffer of its record count * 0x2a bytes from C00022, tag RA:RollText, line 0x7b, filled by C06647), then
// either the last count headers are copied up (C06644), the middle assigned back one by one (C06642) and the range assigned the
// temporary (C06646), or the range past the end is filled (C06645), the tail copied behind it and the old tail range assigned. Without
// room a buffer of size + max(size, count) headers is allocated (C00022, the word kData_Label_RTVecTag_t95 as name), the head copied,
// count copies of the value (the original, not the temporary) and the tail copied into it, every old header's record buffer released
// (C00024, line 0x86) and the old block released. The loops of the original that step over the records to "destroy" them (stride 0x2a)
// do nothing and are not reproduced; the temporary's buffer is released at the end of the room path.
// UNVERIFIED: the frame word +0x10 of the temporary and the unused locals at +0x30 / +0x34 are never read.
void Game_VectorFillInsertRollText_C06641(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    if (count == 0u)
        return;
    const uint32_t n = static_cast<uint32_t>(count); // sw a2, 0(sp)
    const uint32_t pos = static_cast<uint32_t>(position);
    const uint32_t room = static_cast<uint32_t>(static_cast<int32_t>(word(self.addr, 0xC) - word(self.addr, 8)) >> 4);
    if (!(widen(room) < count))
    {
        ::ga2::GuestFrame frame(0x90u);
        const uint32_t temp = frame.addr() + 0x10u;
        const uint32_t valueEnd = word(value.addr, 8);
        const uint32_t valueBegin = word(value.addr, 4);
        put(temp, 4, 0u);
        put(temp, 8, 0u);
        const uint32_t half = static_cast<uint32_t>(static_cast<int32_t>(valueEnd - valueBegin) >> 1);
        const uint32_t records = half * 0x3CF3CF3Du; // mult: the low word, the inverse of 21 (size / 42)
        put(temp, 0xC, 0u);
        uint32_t buffer = 0;
        if (records != 0u)
            buffer = C00022(gptr<void>(kData_Heap_Default), widen(half << 1), 0x10u, gptr<const char>(at<uint32_t>(kData_Label_RollTextTag)),
                            gptr<const char>(kData_File_Repalloc_2e6598), 0x7Bu)
                         .addr;
        put(temp, 4, buffer);
        put(temp, 8, buffer);
        put(temp, 0xC, buffer + records * 42u);
        const uint64_t copied = Common_UninitCopyRecords42_C06647(widen(word(value.addr, 4)), widen(word(value.addr, 8)), widen(buffer));
        put(temp, 8, static_cast<uint32_t>(copied));
        const uint32_t finish = word(self.addr, 8);
        const uint32_t after = static_cast<uint32_t>(static_cast<int32_t>(finish - pos) >> 4);
        if (widen(n) < widen(after))
        {
            (void)Game_CopyRollTextVectors_C06644(widen(finish - (n << 4)), widen(finish), widen(finish));
            const uint32_t newFinish = word(self.addr, 8) + (n << 4);
            uint32_t destination = finish;
            uint32_t source = finish - (n << 4);
            int32_t moves = static_cast<int32_t>(source - pos) >> 4;
            put(self.addr, 8, newFinish);
            if (moves > 0)
            {
                do
                {
                    destination -= 0x10u;
                    source -= 0x10u;
                    --moves;
                    (void)Common_AssignRecordVector42_C06642(widen(destination), widen(source));
                } while (moves > 0);
            }
            Common_AssignRecordVectorRange_C06646(position, widen(pos + (n << 4)), widen(temp));
        }
        else
        {
            (void)Game_FillRollTextVectors_C06645(widen(finish), widen(n - after), gptr<const void>(temp));
            const uint32_t advanced = word(self.addr, 8) + ((n - after) << 4);
            put(self.addr, 8, advanced);
            (void)Game_CopyRollTextVectors_C06644(position, widen(finish), widen(advanced));
            put(self.addr, 8, word(self.addr, 8) + (after << 4));
            Common_AssignRecordVectorRange_C06646(position, widen(finish), widen(temp));
        }
        if (word(temp, 4) != 0u)
            releaseBlock(word(temp, 4));
        return;
    }
    // not enough room: a new buffer of size + max(size, n) headers
    uint32_t start = word(self.addr, 4);
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(word(self.addr, 8) - start) >> 4);
    const uint32_t larger = widen(size) < count ? n : size;
    const uint32_t total = size + larger;
    uint32_t buffer = 0;
    uint32_t bytes = 0;
    if (total != 0u)
    {
        bytes = total << 4;
        buffer = C00022(gptr<void>(kData_Heap_Default), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(kData_Label_RTVecTag_t95)),
                        gptr<const char>(kData_File_Repalloc_2e6598), 0x7Bu)
                     .addr;
        start = word(self.addr, 4);
    }
    const uint64_t firstEnd = Game_CopyRollTextVectors_C06644(widen(start), position, widen(buffer));
    const uint64_t secondEnd = Game_FillRollTextVectors_C06645(firstEnd, widen(n), value);
    const uint64_t lastEnd = Game_CopyRollTextVectors_C06644(position, widen(word(self.addr, 8)), secondEnd);
    const uint32_t oldStart = word(self.addr, 4);
    const uint32_t oldEnd = word(self.addr, 8);
    if (oldStart != oldEnd)
    {
        uint32_t element = oldStart;
        do
        {
            const uint32_t records = word(element, 4);
            if (records != 0u)
                releaseBlock(records);
            element += 0x10u;
        } while (element != oldEnd);
    }
    const uint32_t releaseStart = word(self.addr, 4);
    if (releaseStart != 0u)
        releaseBlock(releaseStart);
    put(self.addr, 8, static_cast<uint32_t>(lastEnd));
    put(self.addr, 0xC, buffer + bytes);
    put(self.addr, 4, buffer);
}
GA2_END_DISC_NS
