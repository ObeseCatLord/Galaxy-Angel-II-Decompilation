// vector<T>::insert_aux of the repalloc container of 0x28 byte records (eigou-1 only, wave t87): C06331. Name is descriptive (no
// symbol; the label string of the container is RA_RevivalUnitParam, common/repalloc.h). Every number is that listing's.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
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

    // One 0x28 byte record: four unaligned doublewords loaded, then stored, then the fifth.
    void copyRecord(uint32_t destination, uint32_t source)
    {
        uint8_t head[0x20];
        std::memcpy(head, &at<uint8_t>(source), 0x20);
        std::memcpy(&at<uint8_t>(destination), head, 0x20);
        uint8_t tail[8];
        std::memcpy(tail, &at<uint8_t>(source + 0x20u), 8);
        std::memcpy(&at<uint8_t>(destination + 0x20u), tail, 8);
    }

    // The low word of (byte difference >> 3) * 0xCCCCCCCD: the number of 0x28 byte records of an exact difference.
    int32_t records(uint32_t difference)
    {
        return static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(difference) >> 3) * 0xCCCCCCCDu);
    }
}

// orig eigou-1 0x002b1b30; cluster C06331
// descriptive name: vector<T>::insert_aux(position, value) of a container of 0x28 byte records (begin +4, end +8, capacity +0xc).
// With room: the last record is copied to the end (unless the end is 0), the end moves up one record, the value is saved, the
// records from the position up to the old last one move up by one (from the back) and the value is stored at the position. At
// capacity: a buffer of twice the count (one record when empty) is allocated (C00022 with the container label and file, line 0x7b),
// [begin, position) is copied into it (Game_UninitCopy28_C06368), the value is placed after it (not when that copy returned 0),
// [position, end) follows, the old block is released (C00024, line 0x86) and the three words are stored (end, begin, capacity).
// `position` is a whole register (it is passed on to the copy routine as one).
void Game_VectorInsertAux40_C06331(gptr<void> self, uint64_t position, gptr<const void> value)
{
    const uint32_t pos = static_cast<uint32_t>(position);
    const uint32_t finish = field<uint32_t>(self, 8);
    if (finish != field<uint32_t>(self, 0xC))
    {
        uint32_t last = finish;
        if (finish != 0u)
        {
            copyRecord(finish, finish - 0x28u);
            last = field<uint32_t>(self, 8);
        }
        uint32_t source = last - 0x28u;
        int32_t moves = records(source - pos);
        field<uint32_t>(self, 8) = last + 0x28u;
        uint8_t saved[0x28];
        std::memcpy(saved, &at<uint8_t>(value.addr), 0x28);
        uint32_t destination = last;
        if (moves > 0)
        {
            do
            {
                destination -= 0x28u;
                source -= 0x28u;
                copyRecord(destination, source);
                --moves;
            } while (moves > 0);
        }
        std::memcpy(&at<uint8_t>(pos), saved, 0x28);
        return;
    }
    const uint32_t start = field<uint32_t>(self, 4);
    const int32_t count = records(finish - start);
    uint32_t grown = 1u;
    if (count != 0)
        grown = static_cast<uint32_t>(count) << 1;
    uint32_t buffer = 0;
    uint32_t fiveGrown = 0;
    uint32_t oldStart = start;
    if (grown != 0u)
    {
        fiveGrown = grown << 2;
        buffer = C00022(gptr<void>(kData_Heap_2b6420), widen((fiveGrown + grown) << 3), 0x10u,
                        gptr<const char>(at<uint32_t>(kData_Word_2f7050)), gptr<const char>(kData_File_309fe0), 0x7Bu)
                     .addr;
        oldStart = field<uint32_t>(self, 4);
    }
    const uint64_t copied = Game_UninitCopy28_C06368(widen(oldStart), position, widen(buffer));
    if (copied != 0u)
        copyRecord(static_cast<uint32_t>(copied), value.addr);
    const uint32_t afterValue = static_cast<uint32_t>(copied) + 0x28u;
    const uint64_t tailEnd = Game_UninitCopy28_C06368(position, widen(field<uint32_t>(self, 8)), widen(afterValue));
    const uint32_t releasedStart = field<uint32_t>(self, 4);
    if (releasedStart != 0u)
        (void)C00024(gptr<void>(kData_Heap_2b6420), gptr<void>(releasedStart), kData_File_309fe0, 0x86u);
    field<uint32_t>(self, 8) = static_cast<uint32_t>(tailEnd);
    field<uint32_t>(self, 4) = buffer;
    field<uint32_t>(self, 0xC) = buffer + ((fiveGrown + grown) << 3);
}
#endif
GA2_END_DISC_NS
