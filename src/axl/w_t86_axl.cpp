// AXL routines of wave t86 (no symbols, so the names are descriptive): the keyed search of the 0xc0 byte entries of a clump
// C04854 (axl/axl_clump.c) and the page count of a width x height image per storage format C04699 (axl/axl_tex). Every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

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
}

// orig zettai 0x002397d0, mugen-1 0x00253250, mugen-2 0x0023b280, eigou-1 0x0025ff50, eigou-2 0x002542c0; cluster C04854
// Descriptive name (axl/axl_clump.c): searches the entries of 0xc0 bytes that start at the word +4 of self (count: the word +8) for
// the first whose word +0 is equal to `key` (the sign-extended word against the whole register); returns the entry or 0.
gptr<void> Axl_FindClumpEntry_C04854(gptr<void> self, uint64_t key)
{
    const uint64_t count = widen(field<uint32_t>(self, 8u));
    if (static_cast<uint32_t>(count) == 0u)
        return gptr<void>(0u);
    uint64_t entry = widen(field<uint32_t>(self, 4u));
    uint64_t index = 0u;
    for (;;)
    {
        const uint64_t found = entry;
        if (widen(at<uint32_t>(static_cast<uint32_t>(entry))) == key)
            return gptr<void>(static_cast<uint32_t>(found));
        entry = widen(static_cast<uint32_t>(entry) + 0xC0u);
        index = widen(static_cast<uint32_t>(index) + 1u);
        if (!(index < count))
            return gptr<void>(0u);
    }
}

namespace
{
    // The jump table of the listing (0x3b words, identical on all five discs; the targets are the five code blocks at +0x28, +0x40,
    // +0x50, +0x68 and +0x80 of the function): 'A' 64 x 32 pages, 'B' 64 x 64, 'C' 128 x 64, 'D' 128 x 128, '0' no pages.
    constexpr char kPageShape[0x3B + 1] = "AAB0000000B00000000CD000000A00000000A0000000A000AAB0000000B";
}

// orig zettai 0x0022e8a0, mugen-1 0x002482f8, mugen-2 0x00230350, eigou-1 0x00254ff8, eigou-2 0x00249368; cluster C04699
// Descriptive name: for the format number `format` (a whole register; 0 when it is 0x3b or more; the table words are the same on
// every disc, kPageShape above) returns the number of pages of a width x height image: ceil(width / pw) * ceil(height / ph) for the
// page shape of the table entry (64 x 32, 64 x 64, 128 x 64 or 128 x 128; 0 for an entry without one) as a 32 bit product. width and
// height enter through addiu: only their low words count.
int32_t Axl_PageCountForFormat_C04699(uint64_t format, uint32_t width, uint32_t height)
{
    if (format >= 0x3Bu)
        return 0;
    uint32_t columns = 0u, rows = 0u;
    switch (kPageShape[format])
    {
    case 'A':
        columns = (width + 0x3Fu) >> 6;
        rows = (height + 0x1Fu) >> 5;
        break;
    case 'B':
        columns = (width + 0x3Fu) >> 6;
        rows = (height + 0x3Fu) >> 6;
        break;
    case 'C':
        columns = (width + 0x7Fu) >> 7;
        rows = (height + 0x3Fu) >> 6;
        break;
    case 'D':
        columns = (width + 0x7Fu) >> 7;
        rows = (height + 0x7Fu) >> 7;
        break;
    default:
        return 0;
    }
    return static_cast<int32_t>(columns * rows);
}
GA2_END_DISC_NS
