// vector<T>::insert(position, count, value) of two repalloc containers with 0x100 byte (C06563) and 0x60 byte (C06602) records
// (wave t87). The two functions are the same listing with other record sizes: the element counts of a byte difference are
// (difference >> 8) for 0x100 and (difference >> 5) * 0xAAAAAAAB (32 bit low product) for 0x60. Names are descriptive (no symbols);
// every number that differs between the discs is taken from that disc's instruction listing (the data objects of
// db/wave/t87.data.tsv).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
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

    // The two record sizes: `shift` is the sra of the listing and `scaled` the multiplication by the inverse of the odd factor
    // (0xAAAAAAAB for 0x60 = 3 << 5; none for 0x100 = 1 << 8).
    template <uint32_t Record>
    struct Shape;
    template <>
    struct Shape<0x100u>
    {
        static constexpr uint32_t kShift = 8;
        static uint32_t scaled(int32_t shifted) { return static_cast<uint32_t>(shifted); }
    };
    template <>
    struct Shape<0x60u>
    {
        static constexpr uint32_t kShift = 5;
        static uint32_t scaled(int32_t shifted) { return static_cast<uint32_t>(shifted) * 0xAAAAAAABu; }
    };

    // The element count of a byte difference: (difference >> shift), then the low word of the product with the inverse.
    template <uint32_t Record>
    int32_t elementsOf(uint32_t difference)
    {
        return static_cast<int32_t>(Shape<Record>::scaled(static_cast<int32_t>(difference) >> Shape<Record>::kShift));
    }

    // What the fill-n callee (uninitialized_fill_n, the void natives C06569 / C06605) leaves in v0: the destination cursor, advanced
    // by one record per count (32 bit sums, sign-extended); `dest` itself for a zero count.
    template <uint32_t Record>
    uint64_t fillEnd(uint64_t dest, uint64_t count)
    {
        if (count == 0u)
            return dest;
        return widen(static_cast<uint32_t>(dest) + static_cast<uint32_t>(count) * Record);
    }

    struct Callees
    {
        gptr<void> (*copy)(uint64_t, uint64_t, uint64_t);               // uninitialized_copy(first, last, dest): the end
        void (*fill)(uint64_t, uint64_t, gptr<const void>);             // fill(first, last, value)
        void (*fillN)(uint64_t, uint64_t, uint64_t);                    // uninitialized_fill_n(dest, count, value)
        uint32_t labelWord, file;
    };

    template <uint32_t Record>
    void fillInsert(const Callees &c, gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
    {
        if (count == 0u)
            return;
        const uint32_t n = static_cast<uint32_t>(count);              // sw a2, 0(sp)
        const uint32_t pos = static_cast<uint32_t>(position);
        uint32_t finish = field<uint32_t>(self, 8);
        const uint32_t room = static_cast<uint32_t>(elementsOf<Record>(field<uint32_t>(self, 0xC) - finish));
        if (!(widen(room) < count))
        {
            // enough room: the value is saved in the frame first (the callees read it there)
            ::ga2::GuestFrame frame(Record == 0x100u ? 0x150u : 0xC0u);
            const gptr<void> saved = frame.ptr<void>(0x10);
            std::memcpy(&field<uint8_t>(saved, 0), &at<uint8_t>(value.addr), Record);
            const uint32_t afterRaw = (finish - pos);
            const uint32_t after = static_cast<uint32_t>(elementsOf<Record>(afterRaw));
            // the unscaled count the second case adds to the end (the sra without the multiplication)
            const uint32_t afterShifted = static_cast<uint32_t>(static_cast<int32_t>(afterRaw) >> Shape<Record>::kShift);
            if (widen(n) < widen(after))
            {
                (void)c.copy(widen(finish - n * Record), widen(finish), widen(finish));
                const uint32_t newFinish = field<uint32_t>(self, 8) + n * Record;
                uint32_t source = finish - n * Record;
                uint32_t destination = finish;
                int32_t moves = elementsOf<Record>(source - pos);
                field<uint32_t>(self, 8) = newFinish;
                if (moves > 0)
                {
                    do
                    {
                        source -= Record;
                        destination -= Record;
                        std::memcpy(&at<uint8_t>(destination), &at<uint8_t>(source), Record);
                        --moves;
                    } while (moves > 0);
                }
                c.fill(position, widen(pos + n * Record), gptr<const void>(saved.addr));
            }
            else
            {
                c.fillN(widen(finish), widen(n - after), saved.addr);
                const uint32_t advanced = field<uint32_t>(self, 8) + (n - after) * Record;
                field<uint32_t>(self, 8) = advanced;
                (void)c.copy(position, widen(finish), widen(advanced));
                const uint32_t advancedAgain = field<uint32_t>(self, 8) + (afterShifted << Shape<Record>::kShift);
                field<uint32_t>(self, 8) = advancedAgain;
                c.fill(position, widen(finish), gptr<const void>(saved.addr));
            }
            return;
        }
        // not enough room: a new buffer of size + max(size, n) records
        uint32_t start = field<uint32_t>(self, 4);
        const uint32_t size = static_cast<uint32_t>(elementsOf<Record>(finish - start));
        const uint32_t larger = widen(size) < count ? n : size;
        const uint32_t total = size + larger;
        uint32_t buffer = 0;
        uint32_t bytes = 0;
        if (total != 0u)
        {
            bytes = total * Record;
            buffer = C00022(gptr<void>(kData_Heap_2b6420), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(c.labelWord)),
                            gptr<const char>(c.file), 0x7Bu)
                         .addr;
            start = field<uint32_t>(self, 4);
        }
        const gptr<void> firstEnd = c.copy(widen(start), position, widen(buffer));
        c.fillN(widen(firstEnd.addr), widen(n), value.addr);
        const uint64_t secondEnd = fillEnd<Record>(widen(firstEnd.addr), widen(n));
        const gptr<void> lastEnd = c.copy(position, widen(field<uint32_t>(self, 8)), secondEnd);
        const uint32_t oldStart = field<uint32_t>(self, 4);
        // the listing walks the old records (the destructor loop of a plain record has no body) before releasing the block
        if (oldStart != 0u)
            (void)C00024(gptr<void>(kData_Heap_2b6420), gptr<void>(oldStart), c.file, 0x86u);
        field<uint32_t>(self, 8) = lastEnd.addr;
        field<uint32_t>(self, 0xC) = buffer + bytes;
        field<uint32_t>(self, 4) = buffer;
    }
}

// orig zettai 0x00293c48, mugen-1 0x002b00f8, mugen-2 0x00295758, eigou-1 0x002be140, eigou-2 0x002b1178; cluster C06563
// descriptive name: vector<T>::insert(position, count, value) of a container of 0x100 byte records (begin +4, end +8, capacity +0xc).
// `count` is the whole register (zero ends the function at once; the room test is an unsigned 64 bit compare of the sign-extended
// room against it). With room the value is saved in the frame and either the last `count` records are copied up, the middle moved
// back record by record and the range filled (count below the number of records after the position), or the range past the end is
// filled with the value, the tail copied behind it and the old tail range filled. Otherwise a buffer of size + max(size, count) records
// is allocated (C00022 with the container label and file of the disc), the head, `count` copies of the value and the tail are
// copied into it and the old block is released (C00024, line 0x86).
void Game_VectorFillInsert256_C06563(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    const Callees callees{&Game_UninitCopy100_C06568, &Game_FillRecordRange100_C06567, &Game_UninitCopy100_C06569,
                          kData_Word_2cda24, kData_File_2e4d98};
    fillInsert<0x100u>(callees, self, position, count, value);
}

// orig zettai 0x00295298, mugen-1 0x002b1748, mugen-2 0x00296da8, eigou-1 0x002bf790, eigou-2 0x002b27c8; cluster C06602
// descriptive name: the same insertion for a container of 0x60 byte records (C06604 copy, C06603 fill, C06605 fill-n callees).
void Game_VectorFillInsert96_C06602(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    const Callees callees{&Game_UninitCopy60_C06604, &Game_FillRecordRange60_C06603, &Game_UninitCopy60_C06605,
                          kData_Word_2cdb24, kData_File_2e5950};
    fillInsert<0x60u>(callees, self, position, count, value);
}
GA2_END_DISC_NS
