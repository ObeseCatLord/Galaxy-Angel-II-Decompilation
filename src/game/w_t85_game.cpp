// Small game-area routines of wave t85 (owners game and unknown; no symbols, so the names are descriptive unless a string gives one):
// the child list walk with a start depth C04538, the shrink of the other nodes' counters C02347 and the DTS-unavailable error banner
// C04365 (strings of the program, printed through the buffered diagnostic printer C05848).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x002218d0, mugen-1 0x0023b328, mugen-2 0x00223380, eigou-1 0x00248028, eigou-2 0x0023c398; cluster C04538
// descriptive name: when bit 1 of the halfword +8 of node is set, every child of the circular list whose sentinel is the word at
// node + 0x10 (links in the first word of each child; the sentinel is the node + 0x10 address itself) is walked with
// Game_WalkChildList_C04541(child, 1). The next link is read after the call returns.
void Game_WalkChildListFlagged_C04538(gptr<void> node)
{
    if ((field<uint16_t>(node, 8) & 2u) == 0u)
        return;
    const uint32_t sentinel = node.addr + 0x10u;
    uint32_t child = field<uint32_t>(gptr<void>(sentinel), 0);
    while (child != sentinel)
    {
        Game_WalkChildList_C04541(gptr<void>(child), 1);
        child = field<uint32_t>(gptr<void>(child), 0);
    }
}

// orig zettai 0x001904b0, mugen-1 0x0019db78, mugen-2 0x00191f50, eigou-1 0x001a3018, eigou-2 0x0019e700; cluster C02347
// descriptive name: a node whose signed word +0x8c is not positive and whose word +0x88 is zero is handed to
// Game_ClearWord8CTree_C02348(context, node) (tail call). With +0x88 non-zero every member of the pointer vector [context + 8,
// context + 0xc) other than the node itself whose word +0x8c is positive gets (that word * 2 as a 32 bit value) / 3 (signed
// division), or 1 when that is 0. A node with a positive +0x8c leaves everything alone. node is compared as a whole register with
// each (sign-extended) member, so it is a u64.
void Game_ShrinkOtherCounts_C02347(uint64_t context, uint64_t node)
{
    const gptr<void> self(static_cast<uint32_t>(node));
    if (static_cast<int32_t>(field<uint32_t>(self, 0x8c)) > 0)
        return;
    if (field<uint32_t>(self, 0x88) == 0u)
    {
        Game_ClearWord8CTree_C02348(context, self);
        return;
    }
    const gptr<void> vector(static_cast<uint32_t>(context));
    uint32_t cursor = field<uint32_t>(vector, 8);
    const uint32_t end = field<uint32_t>(vector, 0xc);
    if (cursor == end)
        return;
    do
    {
        const uint64_t member = widen(field<uint32_t>(gptr<void>(cursor), 0));
        cursor += 4u;
        if (member != node)
        {
            const gptr<void> entry(static_cast<uint32_t>(member));
            const int32_t count = static_cast<int32_t>(field<uint32_t>(entry, 0x8c));
            if (count > 0)
            {
                const int32_t doubled = static_cast<int32_t>(static_cast<uint32_t>(count) << 1);
                const int32_t third = doubled / 3;
                field<int32_t>(entry, 0x8c) = third != 0 ? third : 1;
            }
        }
    } while (cursor != end);
}

// orig zettai 0x002156c0, mugen-1 0x0022eef0, mugen-2 0x00217170, eigou-1 0x0023bbf0, eigou-2 0x0022ff60; cluster C04365
// The program's own message names it SOUND_Init_EE_DTS ("ERROR: SOUND_Init_EE_DTS", "DTS not enabled. Set SOUND_DTS_ENABLE to 1
// (in Sound.C)"): six buffered diagnostic prints of the six message lines (plain text, no directive, so the registers the original
// leaves in a1..t3 are never read by the formatter; the arguments are zero here). The last print is a tail call (j), so the
// result is its result (v0).
int64_t Game_SoundInitEeDts_C04365()
{
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7b28_t85), 0, 0, 0, 0, 0, 0, 0);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7b48_t85), 0, 0, 0, 0, 0, 0, 0);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7b88_t85), 0, 0, 0, 0, 0, 0, 0);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7bc0_t85), 0, 0, 0, 0, 0, 0, 0);
    (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7bf8_t85), 0, 0, 0, 0, 0, 0, 0);
    return Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7c28_t85), 0, 0, 0, 0, 0, 0, 0);
}
GA2_END_DISC_NS
