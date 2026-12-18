// Wave t89, record copies: four more members of the family of C06630..C06632 / C06647 (uninitialized fill / copy of a range of
// plain records by 32 byte pieces, each piece four unaligned doublewords that are all loaded before they are stored).
// C06626 fills [first, last) with copies of one 32 byte record, C06627 copies a range with a destination that may be 0 (skipped),
// C06628 fills `count` records (a destination of 0 is skipped), C06648 fills a range of 0x2a byte records. Names are descriptive
// (no symbols). The cursors are whole registers (beq/bne/beqz on them) and advance with ADDIU, so they are re-sign-extended.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // A 32 bit result (addiu) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // 32 bytes: four unaligned doubleword loads, then four unaligned doubleword stores
    void copy32(uint32_t to, uint32_t from)
    {
        uint8_t piece[0x20];
        std::memcpy(piece, &at<uint8_t>(from), 0x20);
        std::memcpy(&at<uint8_t>(to), piece, 0x20);
    }
} // namespace

// orig zettai 0x00296360, mugen-1 0x002b2818, mugen-2 0x00297e70, eigou-1 0x002c0860, eigou-2 0x002b3898; cluster C06626
// descriptive name: fills [first, last) with copies of the 32 byte block at src (every slot, 0x20 apart). first and last are whole
// registers (beq/bne). No value is returned (v0 is left over).
void Game_FillRecordRange32_C06626(uint64_t first, uint64_t last, gptr<const void> src)
{
    uint64_t cursor = first;
    if (cursor == last)
        return;
    do
    {
        copy32(static_cast<uint32_t>(cursor), src.addr);
        cursor = widen(static_cast<uint32_t>(cursor) + 0x20u);
    } while (cursor != last);
}

// orig zettai 0x002963c8, mugen-1 0x002b2880, mugen-2 0x00297ed8, eigou-1 0x002c08c8, eigou-2 0x002b3900; cluster C06627
// descriptive name: copies the 32 byte blocks [first, last) to dest (0x20 apart); a block whose destination register is exactly 0
// is skipped (the BEQL's delay slot advances the source), and the destination cursor advances by 0x20 with ADDIU either way (so a
// skipped 0 becomes 0x20). first, last and dest are whole registers. No value is returned (v0 is left over).
void Game_CopyRecordRange32_C06627(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t source = first;
    uint64_t target = dest;
    if (source == last)
        return;
    do
    {
        if (target != 0u)
            copy32(static_cast<uint32_t>(target), static_cast<uint32_t>(source));
        source = widen(static_cast<uint32_t>(source) + 0x20u);
        target = widen(static_cast<uint32_t>(target) + 0x20u);
    } while (source != last);
}

// orig zettai 0x00296438, mugen-1 0x002b28f0, mugen-2 0x00297f48, eigou-1 0x002c0938, eigou-2 0x002b3970; cluster C06628
// descriptive name: fills `count` 32 byte slots from dest with copies of the block at src; a slot whose address register is exactly
// 0 is skipped. dest and count are whole registers (BEQZ / BNEZ on them); the count is decremented with ADDIU (sign-extended low
// word), the cursor advances by 0x20 with ADDIU. No value is returned (v0 is left over).
void Game_FillRecords32_C06628(uint64_t dest, uint64_t count, gptr<const void> src)
{
    if (count == 0u)
        return;
    uint64_t target = dest;
    uint64_t left = count;
    do
    {
        left = widen(static_cast<uint32_t>(left) - 1u);
        if (target != 0u)
            copy32(static_cast<uint32_t>(target), src.addr);
        target = widen(static_cast<uint32_t>(target) + 0x20u);
    } while (left != 0u);
}

// orig zettai 0x002980f0, mugen-1 0x002b45a8, mugen-2 0x00299c00, eigou-1 0x002c2618, eigou-2 0x002b5628; cluster C06648
// descriptive name: fills [first, last) with copies of the 0x2a byte record at src, slots 0x2a apart. Per slot: 32 bytes (four
// unaligned doublewords, loaded then stored), then a doubleword at +0x20 and the halfword at +0x28 (both loaded before they are
// stored). first and last are whole registers (beq/bne); the cursor advances with ADDIU. No value is returned (v0 is left over).
void Game_FillRecordRange2A_C06648(uint64_t first, uint64_t last, gptr<const void> src)
{
    uint64_t cursor = first;
    if (cursor == last)
        return;
    do
    {
        const uint32_t to = static_cast<uint32_t>(cursor);
        copy32(to, src.addr);
        uint8_t tail[10];
        std::memcpy(tail, &at<uint8_t>(src.addr + 0x20u), 8);
        std::memcpy(tail + 8, &at<uint8_t>(src.addr + 0x28u), 2);
        std::memcpy(&at<uint8_t>(to + 0x20u), tail, 8);
        std::memcpy(&at<uint8_t>(to + 0x28u), tail + 8, 2);
        cursor = widen(static_cast<uint32_t>(cursor) + 0x2Au);
    } while (cursor != last);
}
GA2_END_DISC_NS
