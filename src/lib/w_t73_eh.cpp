// t73, lib: the lookup of the old (pre dwarf2) exception table of libgcc (SDK symbol old_find_exception_handler).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // lw: the word of a 64 bit register (sign extended)
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x260648, mugen-1 0x27c1b0, mugen-2 0x2620f8, eigou-1 0x288f30, eigou-2 0x27d220; cluster C05531
// SDK symbol old_find_exception_handler (libgcc exception.c): `table` is an array of 12 byte entries (start, end, handler) that
// ends with a start word of -1; `pc` is a whole register compared unsigned with the sign extended entry words (so is the
// table pointer, which is only tested against 0; the entries are read at its low word). Returns the handler word of the
// innermost entry that contains pc, or 0. The scan keeps the index of the best entry so far: an entry containing pc replaces
// it unless its end lies beyond the best's end or its start lies before the best's start; an entry that does not contain
// pc ends the scan when a best exists and pc lies below its start.
uint32_t Libgcc_old_find_exception_handler(uint64_t pc, uint64_t table)
{
    using ::ga2::field;
    using ::ga2::gptr;
    if (table == 0u)
        return 0u;
    const uint32_t base = static_cast<uint32_t>(table);
    const auto word = [&](uint32_t entry, uint32_t offset) { return field<uint32_t>(gptr<void>(entry), offset); };
    int32_t best = -1;
    int32_t index = 0;
    if (word(base, 0) == 0xFFFFFFFFu)
        return 0u;
    uint32_t entry = base;
    for (;;)
    {
        const uint64_t start = widen(word(entry, 0));
        bool inside = false;
        uint64_t end = 0u;
        if (!(pc < start))
        {
            end = widen(word(entry, 4));
            inside = pc < end;
        }
        if (inside)
        {
            bool replace = true;
            if (best != -1)
            {
                const uint32_t bestEntry = base + static_cast<uint32_t>(best) * 12u;
                if (widen(word(bestEntry, 4)) < end)
                    replace = false;
                else if (start < widen(word(bestEntry, 0)))
                    replace = false;
            }
            if (replace)
                best = index;
            entry += 12u;
        }
        else
        {
            if (best >= 0)
            {
                if (pc < widen(word(entry, 0)))
                    break;
            }
            entry += 12u;
        }
        const uint32_t next = word(entry, 0);
        ++index;
        if (next == 0xFFFFFFFFu)
            break;
    }
    if (best == -1)
        return 0u;
    return word(base + static_cast<uint32_t>(best) * 12u, 8);
}
GA2_END_DISC_NS
