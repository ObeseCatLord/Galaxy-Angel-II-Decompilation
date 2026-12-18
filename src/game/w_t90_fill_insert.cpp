// vector<T>::insert(position, count, value) of repalloc containers with 0x20 byte (C06618) and 0x2a byte (C06643) records (wave t90). C06618: the listing of
// C06563 / C06602 (src/game/w_t87_fill_insert.cpp) with the record size 0x20 (element counts are plain `>> 5` of a byte
// difference) and the 32 byte copy / fill callees of wave t89. Those callees are void natives although the original leaves the
// destination cursor in v0 (C06627, C06628: v0 starts as the destination and advances by 0x20 per slot, also for a skipped slot)
// and this function uses it, so the cursors are worked out here from the arguments exactly as the callee loops advance them.
// Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's instruction listing
// (the data objects of db/wave/t90.data.tsv).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t90.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (lw / addiu / subu / sra) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // What Game_CopyRecordRange32_C06627 leaves in v0: the destination register, advanced by 0x20 (ADDIU, sign-extended) once for
    // every step of the source cursor (ADDIU 0x20 from first until it equals last as a whole register); `dest` itself for an
    // empty range.
    uint64_t copyEnd(uint64_t first, uint64_t last, uint64_t dest)
    {
        uint64_t source = first;
        uint64_t cursor = dest;
        if (source == last)
            return cursor;
        do
        {
            source = widen(static_cast<uint32_t>(source) + 0x20u);
            cursor = widen(static_cast<uint32_t>(cursor) + 0x20u);
        } while (source != last);
        return cursor;
    }

    // What Game_FillRecords32_C06628 leaves in v0: dest itself for a zero count (a whole register), else the low word of dest
    // advanced by 0x20 per count (sign-extended).
    uint64_t fillEnd(uint64_t dest, uint64_t count)
    {
        if (count == 0u)
            return dest;
        return widen(static_cast<uint32_t>(dest) + static_cast<uint32_t>(count) * 0x20u);
    }

    // 0x3CF3CF3D, the inverse of 21 modulo 2^32: (bytes >> 1) * it is the element count of 0x2a byte records (a mult keeps the low word).
    constexpr uint32_t kInverse21 = 0x3CF3CF3Du;
    uint32_t elements42(uint32_t bytes)
    {
        return static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 1) * kInverse21;
    }

    // One 0x2a byte record as the listing copies it: 4 doublewords loaded and then stored, then a doubleword at +0x20 and the halfword
    // at +0x28 (both loaded before either is stored).
    void copyRecord42(uint32_t from, uint32_t to)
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

    // 32 bytes: four unaligned doubleword loads, then four unaligned doubleword stores
    void copy32(uint32_t to, uint32_t from)
    {
        uint8_t piece[0x20];
        std::memcpy(piece, &at<uint8_t>(from), 0x20);
        std::memcpy(&at<uint8_t>(to), piece, 0x20);
    }
}

// orig zettai 0x00295da0, mugen-1 0x002b2258, mugen-2 0x002978b0, eigou-1 0x002c02a0, eigou-2 0x002b32d8; cluster C06618
// descriptive name: vector<T>::insert(position, count, value) of a container of 0x20 byte records (begin +4, end +8, capacity +0xc).
// `count` is the whole register (zero ends the function at once; the room test is an unsigned 64 bit compare of the sign-extended
// room against it). With room the value is saved in the frame (sp + 0x10) and either the last `count` records are copied up, the
// middle moved back record by record and the range filled (count below the number of records after the position), or the range past
// the end is filled with the value, the tail copied behind it and the old tail range filled. Otherwise a buffer of size +
// max(size, count) records is allocated (C00022 with the container label and file of the disc, line 0x7b), the head, `count` copies
// of the value and the tail are copied into it and the old block is released (C00024, line 0x86). The original walks the old
// records before the release with an empty destructor loop (kept).
void Game_VectorFillInsert32_C06618(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    if (count == 0u)
        return;
    const uint32_t n = static_cast<uint32_t>(count);              // sw a2, 0(sp)
    const uint32_t pos = static_cast<uint32_t>(position);
    const uint32_t finish = field<uint32_t>(self, 8);
    const uint32_t room = static_cast<uint32_t>(static_cast<int32_t>(field<uint32_t>(self, 0xC) - finish) >> 5);
    if (!(widen(room) < count))
    {
        // enough room: the value is saved in the frame first (the callees read it there)
        ::ga2::GuestFrame frame(0x80u);
        const gptr<void> saved = frame.ptr<void>(0x10);
        copy32(saved.addr, value.addr);
        const uint32_t after = static_cast<uint32_t>(static_cast<int32_t>(finish - pos) >> 5);
        if (widen(n) < widen(after))
        {
            Game_CopyRecordRange32_C06627(widen(finish - (n << 5)), widen(finish), widen(finish));
            const uint32_t newFinish = field<uint32_t>(self, 8) + (n << 5);
            uint32_t source = finish - (n << 5);
            uint32_t destination = finish;
            int32_t moves = static_cast<int32_t>(source - pos) >> 5;
            field<uint32_t>(self, 8) = newFinish;
            if (moves > 0)
            {
                do
                {
                    destination -= 0x20u;
                    source -= 0x20u;
                    copy32(destination, source);
                    --moves;
                } while (moves > 0);
            }
            Game_FillRecordRange32_C06626(position, widen(pos + (n << 5)), gptr<const void>(saved.addr));
        }
        else
        {
            Game_FillRecords32_C06628(widen(finish), widen(n - after), gptr<const void>(saved.addr));
            const uint32_t advanced = field<uint32_t>(self, 8) + ((n - after) << 5);
            field<uint32_t>(self, 8) = advanced;
            Game_CopyRecordRange32_C06627(position, widen(finish), widen(advanced));
            const uint32_t advancedAgain = field<uint32_t>(self, 8) + (after << 5);
            field<uint32_t>(self, 8) = advancedAgain;
            Game_FillRecordRange32_C06626(position, widen(finish), gptr<const void>(saved.addr));
        }
        return;
    }
    // not enough room: a new buffer of size + max(size, n) records
    uint32_t start = field<uint32_t>(self, 4);
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(finish - start) >> 5);
    const uint32_t larger = widen(size) < count ? n : size;
    const uint32_t total = size + larger;
    uint32_t buffer = 0;
    uint32_t bytes = 0;
    if (total != 0u)
    {
        bytes = total << 5;
        buffer = C00022(gptr<void>(kData_Heap_2b6420_t90), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(kData_Word_2cdb88_t90)),
                        gptr<const char>(kData_File_2e6130_t90), 0x7Bu)
                     .addr;
        start = field<uint32_t>(self, 4);
    }
    const uint64_t firstEnd = copyEnd(widen(start), position, widen(buffer));
    Game_CopyRecordRange32_C06627(widen(start), position, widen(buffer));
    Game_FillRecords32_C06628(firstEnd, widen(n), value);
    const uint64_t secondEnd = fillEnd(firstEnd, widen(n));
    const uint32_t oldFinish = field<uint32_t>(self, 8);
    const uint64_t lastEnd = copyEnd(position, widen(oldFinish), secondEnd);
    Game_CopyRecordRange32_C06627(position, widen(oldFinish), secondEnd);
    const uint32_t oldStart = field<uint32_t>(self, 4);
    const uint32_t oldEnd = field<uint32_t>(self, 8);
    if (oldStart != oldEnd)
    {
        uint32_t walk = oldStart;
        do
        {
            walk += 0x20u;
        } while (walk != oldEnd);
    }
    if (oldStart != 0u)
        (void)C00024(gptr<void>(kData_Heap_2b6420_t90), gptr<void>(oldStart), kData_File_2e6130_t90, 0x86u);
    field<uint32_t>(self, 8) = static_cast<uint32_t>(lastEnd);
    field<uint32_t>(self, 0xC) = buffer + bytes;
    field<uint32_t>(self, 4) = buffer;
}

// orig zettai 0x00297900, mugen-1 0x002b3db8, mugen-2 0x00299410, eigou-1 0x002c1e28, eigou-2 0x002b4e38; cluster C06643
// descriptive name: the same insertion for a container of 0x2a byte records. Element counts of a byte difference are (difference >> 1)
// * 0x3CF3CF3D (low word); the callees are Common_UninitCopyRecords42_C06649 (copy, returns the end), Game_FillRecordRange2A_C06648
// (fill a range) and Common_FillRecords42_C06650 (fill n, returns the end); the label and file are those of Common_AssignRecordVector42_C06642.
// The saved value (frame of 0xa0 bytes, sp + 0x10) is copied as 32 bytes, then 8 and 2.
void Game_VectorFillInsert42_C06643(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    if (count == 0u)
        return;
    const uint32_t n = static_cast<uint32_t>(count);              // sw t0, 0(sp)
    const uint32_t pos = static_cast<uint32_t>(position);
    const uint32_t finish = field<uint32_t>(self, 8);
    const uint32_t room = elements42(field<uint32_t>(self, 0xC) - finish);
    if (!(widen(room) < count))
    {
        ::ga2::GuestFrame frame(0xA0u);
        const gptr<void> saved = frame.ptr<void>(0x10);
        const uint32_t halfAfter = static_cast<uint32_t>(static_cast<int32_t>(finish - pos) >> 1);   // s5
        copyRecord42(value.addr, saved.addr);
        const uint32_t after = halfAfter * kInverse21;                                                // s1
        if (widen(n) < widen(after))
        {
            (void)Common_UninitCopyRecords42_C06649(widen(finish - n * 42u), widen(finish), widen(finish));
            const uint32_t newFinish = field<uint32_t>(self, 8) + n * 42u;
            uint32_t source = finish - n * 42u;
            uint32_t destination = finish;
            int32_t moves = static_cast<int32_t>(elements42(source - pos));
            field<uint32_t>(self, 8) = newFinish;
            if (moves > 0)
            {
                do
                {
                    destination -= 0x2Au;
                    source -= 0x2Au;
                    copyRecord42(source, destination);
                    --moves;
                } while (moves > 0);
            }
            Game_FillRecordRange2A_C06648(position, widen(pos + n * 42u), gptr<const void>(saved.addr));
        }
        else
        {
            (void)Common_FillRecords42_C06650(widen(finish), widen(n - after), gptr<const void>(saved.addr));
            const uint32_t advanced = field<uint32_t>(self, 8) + (n - after) * 42u;
            field<uint32_t>(self, 8) = advanced;
            (void)Common_UninitCopyRecords42_C06649(position, widen(finish), widen(advanced));
            const uint32_t advancedAgain = field<uint32_t>(self, 8) + (halfAfter << 1);
            field<uint32_t>(self, 8) = advancedAgain;
            Game_FillRecordRange2A_C06648(position, widen(finish), gptr<const void>(saved.addr));
        }
        return;
    }
    // not enough room: a new buffer of size + max(size, n) records
    uint32_t start = field<uint32_t>(self, 4);
    const uint32_t size = elements42(finish - start);
    const uint32_t larger = widen(size) < count ? n : size;
    const uint32_t total = size + larger;
    uint32_t buffer = 0;
    uint32_t bytes = 0;
    if (total != 0u)
    {
        bytes = total * 42u;
        buffer = C00022(gptr<void>(kData_Heap_2b6420_t90), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(kData_Ptr_2cdbc8_t85)),
                        gptr<const char>(kData_Str_2e6598_t85), 0x7Bu)
                     .addr;
        start = field<uint32_t>(self, 4);
    }
    const uint64_t firstEnd = Common_UninitCopyRecords42_C06649(widen(start), position, widen(buffer));
    const uint64_t secondEnd = Common_FillRecords42_C06650(firstEnd, widen(n), value);
    const uint64_t lastEnd = Common_UninitCopyRecords42_C06649(position, widen(field<uint32_t>(self, 8)), secondEnd);
    const uint32_t oldStart = field<uint32_t>(self, 4);
    const uint32_t oldEnd = field<uint32_t>(self, 8);
    if (oldStart != oldEnd)
    {
        uint32_t walk = oldStart;
        do
        {
            walk += 0x2Au;
        } while (walk != oldEnd);
    }
    if (oldStart != 0u)
        (void)C00024(gptr<void>(kData_Heap_2b6420_t90), gptr<void>(oldStart), kData_Str_2e6598_t85, 0x86u);
    field<uint32_t>(self, 8) = static_cast<uint32_t>(lastEnd);
    field<uint32_t>(self, 4) = buffer;
    field<uint32_t>(self, 0xC) = buffer + bytes;
}
GA2_END_DISC_NS
