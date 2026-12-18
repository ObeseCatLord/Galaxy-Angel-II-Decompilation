// Small functions of the common area (wave t88): the 0x2a byte record copy C06649 and fill C06650 (siblings of C06647 / C06645),
// the memory layout arithmetic C05013 (0x40 byte aligned sizes), the scaled table pair C04349 and the sound stream searches
// C04326 / C04398 (strings "SOUND_FindFreeStream" and "SOUND_FindFreeStreamRange(): Error, maximum exceeds available streams."
// at kData_Str_2e6ce8_t88 / kData_Str_2e6d18_t88). Names are descriptive (no symbols); every per-disc number comes from that
// disc's listing (addresses through the t88 data header, whose values were checked against each listing).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t88.h"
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

    // One 0x2a byte record the way the listings move it: four doublewords read and then written (ldl/ldr, sdl/sdr), then the
    // doubleword at +0x20 and the halfword at +0x28, both read before they are written.
    void copyRecord42(uint32_t to, uint32_t from)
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
}

// orig zettai 0x00298170, mugen-1 0x002b4628, mugen-2 0x00299c80, eigou-1 0x002c2698, eigou-2 0x002b56a8; cluster C06649
// The same uninitialized_copy of 0x2a byte records [first, last) to dest as C06647 (a record whose destination register is exactly 0
// is skipped, both cursors advance with addiu in 32 bit arithmetic; first, last and dest are whole registers). Returns the
// destination cursor (the whole register; dest itself when nothing is copied).
uint64_t Common_UninitCopyRecords42_C06649(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t source = first;
    uint64_t target = dest;
    if (source == last)
        return target;
    do
    {
        if (target != 0u)
            copyRecord42(static_cast<uint32_t>(target), static_cast<uint32_t>(source));
        source = widen(static_cast<uint32_t>(source) + 0x2Au);
        target = widen(static_cast<uint32_t>(target) + 0x2Au);
    } while (source != last);
    return target;
}

// orig zettai 0x002981f8, mugen-1 0x002b46b0, mugen-2 0x00299d08, eigou-1 0x002c2720, eigou-2 0x002b5730; cluster C06650
// Fills `count` 0x2a byte records from dest on with the record at src (std::uninitialized_fill_n shape: a destination cursor that is
// exactly 0 is skipped but still advances). count is tested as a whole register before the first record and after the decrement
// (addiu: 32 bit arithmetic) of every record, dest as a whole register. src is read again for every record. Returns the destination
// cursor (the whole register; dest itself for a count of 0).
uint64_t Common_FillRecords42_C06650(uint64_t dest, uint64_t count, gptr<const void> src)
{
    uint64_t target = dest;
    uint64_t remaining = count;
    if (remaining == 0u)
        return target;
    do
    {
        remaining = widen(static_cast<uint32_t>(remaining) - 1u);
        if (target != 0u)
            copyRecord42(static_cast<uint32_t>(target), src.addr);
        target = widen(static_cast<uint32_t>(target) + 0x2Au);
    } while (remaining != 0u);
    return target;
}

// orig zettai 0x00243888, mugen-1 0x0025d488, mugen-2 0x00245338, eigou-1 0x0026a190, eigou-2 0x0025e4f8; cluster C05013
// Memory layout arithmetic of a state block (mode word set to 2): the three words (+0x54 +0x58 +0x5c; +0x58 +0x5c +0x60 on eigou-1)
// take `size` rounded to a multiple of 0x40 (size + 0x3f, or size + 0x7e when that is negative, shifted down and up by 6); the last
// word (+0x50) takes that value plus (((w1c4 >> 4) * w1c8 >> 4) * w60 << 10), rounded the same way (w60 is +0x60, +0x64 on eigou-1).
// All arithmetic is 32 bit (srl logical, the products keep their low word, the right shifts by 6 are arithmetic). Returns the
// value stored last (v0 at the return; callers do not use it).
int32_t Common_LayoutAlignedBlock_C05013(int32_t size)
{
    uint32_t v1 = static_cast<uint32_t>(size) + 0x3Fu;
    const bool negative = static_cast<int32_t>(v1) < 0;
    uint32_t a1 = at<uint32_t>(kData_Word_2cfbec_t88);
    const uint32_t a0 = static_cast<uint32_t>(size) + 0x7Eu;
    const uint32_t v0 = at<uint32_t>(kData_Word_2cfbf0_t88);
    if (negative)
        v1 = a0;
    a1 = a1 >> 4;
    const uint32_t t0 = at<uint32_t>(kData_Word_2cfa88_t88);
    a1 = a1 * v0;
    v1 = static_cast<uint32_t>(static_cast<int32_t>(v1) >> 6);
    at<uint32_t>(kData_Word_2cfa28_t88) = 2u;
    v1 = v1 << 6;
    at<uint32_t>(kData_Word_2cfa7c_t88) = v1;
    a1 = a1 >> 4;
    at<uint32_t>(kData_Word_2cfa80_t88) = v1;
    a1 = a1 * t0;
    at<uint32_t>(kData_Word_2cfa84_t88) = v1;
    a1 = a1 << 10;
    v1 = v1 + a1;
    uint32_t end = v1 + 0x3Fu;
    v1 = v1 + 0x7Eu;
    if (static_cast<int32_t>(end) < 0)
        end = v1;
    end = static_cast<uint32_t>(static_cast<int32_t>(end) >> 6);
    end = end << 6;
    at<uint32_t>(kData_Word_2cfa78_t88) = end;
    return static_cast<int32_t>(end);
}

// orig zettai 0x00214990, mugen-1 0x0022e1c0, mugen-2 0x00216440, eigou-1 0x0023aec0, eigou-2 0x0022f230; cluster C04349
// Two Common_ScaleMirrored15 results into the words kData_Word_7edde8_t88 / kData_Word_7eddec_t88. With i = ((hi - 1) * 2) where hi
// is the arithmetic upper half of `packed` and j = slot * 2 (32 bit arithmetic), the first result is
// ScaleMirrored15(int16 table_2ce3d0[i], int16 table_2ce190[j]) and the second ScaleMirrored15(int16 table_2ce3d8[i],
// int16 table_2ce1f0[j]); the first word is stored before the second call (it is in that call's delay slot). Returns the second
// result (v0 at the return).
int32_t Common_StoreScaledTablePair_C04349(int32_t packed, int32_t slot)
{
    const uint32_t i = static_cast<uint32_t>((packed >> 16) - 1) << 1;
    const uint32_t j = static_cast<uint32_t>(slot) << 1;
    const int32_t x1 = at<int16_t>(kData_Table_2ce190_t88 + j);
    const int32_t scale1 = at<int16_t>(kData_Table_2ce3d0_t88 + i);
    const int32_t first = Common_ScaleMirrored15(scale1, x1);
    const int32_t scale2 = at<int16_t>(kData_Table_2ce3d8_t88 + i);
    const int32_t x2 = at<int16_t>(kData_Table_2ce1f0_t88 + j);
    at<int32_t>(kData_Word_7edde8_t88) = first;
    const int32_t second = Common_ScaleMirrored15(scale2, x2);
    at<int32_t>(kData_Word_7eddec_t88) = second;
    return second;
}

// orig zettai 0x00213b18, mugen-1 0x0022d348, mugen-2 0x002155c8, eigou-1 0x0023a048, eigou-2 0x0022e3b8; cluster C04326
// SOUND_FindFreeStream (string kData_Str_2e6ce8_t88): the index of the first of the kData_Word_2ce0f4_t88 stream status bytes (signed
// count, bytes at kData_Bytes_7ed708_t88) that is 0 or 3. With none, prints the string "SOUND_FindFreeStream" and then "No Spare
// streams free" (both have no conversions, so the printer's other registers are not observable) and returns -1.
int32_t Common_SoundFindFreeStream_C04326()
{
    const int32_t count = at<int32_t>(kData_Word_2ce0f4_t88);
    int32_t index = 0;
    if (count > 0)
    {
        do
        {
            const int32_t status = at<int8_t>(kData_Bytes_7ed708_t88 + static_cast<uint32_t>(index));
            if (status == 0)
                return index;
            if (status == 3)
                return index;
            index = index + 1;
        } while (index < count);
    }
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6ce8_t88), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6d00_t88), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    return -1;
}

// orig zettai 0x00216df8, mugen-1 0x00230628, mugen-2 0x002188a8, eigou-1 0x0023d328, eigou-2 0x00231698; cluster C04398
// SOUND_FindFreeStreamRange (string kData_Str_2e6d18_t88): the first stream index from `first` to `last` (inclusive) whose status byte
// is 0 or 3; both are whole registers (signed compares; `first` advances with addiu). A `last` that is not below the stream count
// prints the "maximum exceeds available streams" message and returns -1; a range with none prints the two strings of
// Common_SoundFindFreeStream_C04326 and returns -1. The index comes back as the whole register.
int64_t Common_SoundFindFreeStreamRange_C04398(int64_t first, int64_t last)
{
    if (!(last < static_cast<int64_t>(at<int32_t>(kData_Word_2ce0f4_t88))))
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6d18_t88), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        return -1;
    }
    int64_t index = first;
    while (!(last < index))
    {
        const int32_t status = at<int8_t>(kData_Bytes_7ed708_t88 + static_cast<uint32_t>(index));
        if (status == 0)
            return index;
        if (status == 3)
            return index;
        index = static_cast<int64_t>(widen(static_cast<uint32_t>(index) + 1u));
    }
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6ce8_t88), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6d00_t88), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    return -1;
}
GA2_END_DISC_NS
