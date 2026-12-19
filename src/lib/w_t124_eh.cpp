// t124, lib: the lookup of the (dwarf2 era) exception table of libgcc (SDK symbol find_exception_handler).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    // lw: the word of a 64 bit register (sign extended)
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
}

// orig zettai 0x00260718, mugen-1 0x0027c280, mugen-2 0x002621c8, eigou-1 0x00289000, eigou-2 0x0027d2f0; cluster C05533
// SDK symbol find_exception_handler (libgcc): `table` (a1, a whole register tested against 0) points at a header whose entries
// start at +8: 16 byte entries (start, end, handler, matcher) ended by a start word of -1. pc is the return address (a0); with
// `flag` (a3, whole register) nonzero a0 is itself a pointer into the entry array: the pc becomes the word +4 of the object
// it names and the scan starts after the entry that index selects (an end word -1 there returns 0). The pc to look up is the
// word minus 1. For every entry with start <= pc < end (unsigned): without a matcher the first such handler is remembered;
// with a matcher the function at word +0 of the context (a2) is called (jalr: a0 = context, a1 = matcher, a2 = table) and,
// when it returns nonzero (the whole register), the remembered handler (or this entry's, when none yet) is returned and the
// word at status (t0) is cleared. status is set to 1 on entry. Returns the remembered handler, 0 when there is none.
// The original keeps s0 .. s6 at +0 .. +0x30 and ra at +0x38 of a 0x40 byte frame around the callbacks.
uint32_t Libgcc_find_exception_handler_C05533(uint32_t pc, uint64_t table, uint64_t context, uint64_t flag, gptr<void> status)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 7u; ++i)
        ::ga2::store<uint64_t>(frame.addr() + 8u * i, gpr(16u + i));
    ::ga2::store<uint64_t>(frame.addr() + 0x38u, gpr(31));
    uint32_t handler = 0u; // s2
    field<uint32_t>(status, 0) = 1u;
    if (table == 0u)
        return 0u;
    const uint32_t entries = static_cast<uint32_t>(table) + 8u;
    uint32_t lookup; // s1: the pc minus 1
    uint32_t cursor; // v0: the first entry
    if (flag == 0u)
    {
        lookup = pc - 1u;
        cursor = entries;
    }
    else
    {
        const int32_t index = static_cast<int32_t>(pc - entries) >> 4;
        lookup = word(pc, 4) - 1u;
        if (word((static_cast<uint32_t>(index) << 4) + entries, 0) == 0xffffffffu)
            return 0u;
        cursor = (static_cast<uint32_t>(index + 1) << 4) + entries;
    }
    if (word(cursor, 0) == 0xffffffffu)
        return 0u;
    uint32_t s0 = cursor;
    bool below = lookup < word(s0, 0); // the sltu of the loop's first test
    for (;;)
    {
        if (!below)
        {
            if (lookup < word(s0, 4))
            {
                const uint32_t matcher = word(s0, 0xc);
                if (matcher != 0u)
                {
                    const uint32_t callback = word(static_cast<uint32_t>(context), 0);
                    if (callback != 0u)
                    {
                        const uint64_t answer = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(callback, context, widen(matcher), table);
                        if (answer != 0u)
                        {
                            if (handler == 0u)
                                handler = word(s0, 8);
                            field<uint32_t>(status, 0) = 0u;
                            return handler;
                        }
                    }
                }
                else if (handler == 0u)
                    handler = word(s0, 8);
            }
        }
        s0 += 0x10u;
        const uint32_t next = word(s0, 0);
        if (next == 0xffffffffu)
            break;
        below = lookup < next;
    }
    return handler;
}

GA2_END_DISC_NS
