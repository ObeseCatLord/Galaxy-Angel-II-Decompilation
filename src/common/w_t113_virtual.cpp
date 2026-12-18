// Wave t113, common: three small routines of the link-order gap blocks that call a virtual slot of the objects they walk
// (C00119, C06080, C06079). The objects have their vtable pointer at +4 (C06080, C06079) or +8 (C00119); a slot is a
// 8 byte entry whose halfword +0 is the this-adjustment and whose word +4 the function; every slot read is a jalr
// (::ga2::call, claimed signature spelled out at each call).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x001067f0, mugen-1 0x00106850, mugen-2 0x00106878, eigou-1 0x00106850, eigou-2 0x00106850; cluster C00119
// Sets bit 1 of the object's flag word at +0x3C, then calls the function of the vtable entry at +0x18 (the vtable pointer is the
// word at +8) with the object adjusted by the entry's halfword. The listing passes a0 = object + adjustment, a1 = the function
// and a2 = the adjustment (sign-extended halfword) to the callee; the callee's whole v0 is the result. Frame 0x10 with ra at +0.
uint64_t Common_SetFlag2AndCallVirtual_C00119(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31));
    const uint32_t entry = field<uint32_t>(self, 8) + 0x18u;
    const int32_t adjust = static_cast<int32_t>(field<int16_t>(gptr<void>(entry), 0));
    field<uint32_t>(self, 0x3C) = field<uint32_t>(self, 0x3C) | 2u;
    const uint32_t function = field<uint32_t>(gptr<void>(entry), 4);
    return ::ga2::call<uint64_t(gptr<void>, uint32_t, int32_t)>(function, gptr<void>(self.addr + static_cast<uint32_t>(adjust)),
                                                                function, adjust);
}

// orig zettai 0x0027dc90, mugen-1 0x002997f0, mugen-2 0x0027f750, eigou-1 0x002a6570, eigou-2 0x0029a870; cluster C06080
// Walks the 8 byte records from a0 up to a1 (exclusive; both whole registers: the walk ends only when the sign-extended cursor equals a1 exactly); for every record whose first word (an object pointer) is not zero it
// calls the function of the object's vtable entry at +0x18 (vtable pointer at +4 of the object) with a0 = object + the entry's
// halfword and a1 = the object. Returns the low byte of the third argument (the original keeps it in the byte at the frame base).
// The third argument is not reloaded for the callee (a callee may clobber a2), so only a0 and a1 are claimed. Frame 0x30 with
// s0 +0x10, s1 +0x18 and ra +0x20.
uint8_t Common_CallVirtualOnPointerRecords_C06080(uint64_t begin, uint64_t end, uint8_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint8_t>(frame.addr(), value);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(31));
    // begin and end are compared as whole registers (beq / bnel); the cursor is canonical (sign-extended) after the first addiu
    uint64_t cursor = begin;
    if (cursor != end)
    {
        for (;;)
        {
            const uint32_t object = field<uint32_t>(gptr<void>(static_cast<uint32_t>(cursor)), 0);
            cursor = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(cursor) + 8u)));
            if (object != 0u)
            {
                const uint32_t entry = field<uint32_t>(gptr<void>(object), 4) + 0x18u;
                const int32_t adjust = static_cast<int32_t>(field<int16_t>(gptr<void>(entry), 0));
                const uint32_t function = field<uint32_t>(gptr<void>(entry), 4);
                (void)::ga2::call<uint64_t(gptr<void>, gptr<void>)>(function, gptr<void>(object + static_cast<uint32_t>(adjust)),
                                                                    gptr<void>(object));
            }
            if (cursor == end)
                break;
        }
    }
    return ::ga2::load<uint8_t>(frame.addr());
}

// orig zettai 0x0027dc00, mugen-1 0x00299760, mugen-2 0x0027f6c0, eigou-1 0x002a64e0, eigou-2 0x0029a7e0; cluster C06079
// Pops pointer records off the end of an array: a0 is the address of the word holding the current end, a1 the address of the word
// holding the begin. While the two differ, the record 8 bytes below the end is taken; when its first word (an object pointer) is
// not zero the function of the object's vtable entry at +0x38 (vtable pointer at +4) is called with a0 = object + the entry's
// halfword, a1 = 3 and a2 = the object, and the word is cleared. The end word then drops by 8 (re-read after the call; the next
// record is the one below that value). Returns the low byte of the third argument. Frame 0x30 with s0 +0x10, s1 +0x18, s2 +0x20,
// ra +0x28.
uint8_t Common_ReleasePointerRecordsBackward_C06079(gptr<uint32_t> endWord, gptr<uint32_t> beginWord, uint8_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint8_t>(frame.addr(), value);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(18));
    ::ga2::store<uint64_t>(frame.addr() + 0x28u, gpr(31));
    uint32_t current = *endWord;
    if (current != *beginWord)
    {
        for (;;)
        {
            const uint32_t record = current - 8u;
            const uint32_t object = field<uint32_t>(gptr<void>(record), 0);
            if (object != 0u)
            {
                const uint32_t entry = field<uint32_t>(gptr<void>(object), 4) + 0x38u;
                const int32_t adjust = static_cast<int32_t>(field<int16_t>(gptr<void>(entry), 0));
                const uint32_t function = field<uint32_t>(gptr<void>(entry), 4);
                (void)::ga2::call<uint64_t(gptr<void>, uint32_t, gptr<void>)>(function, gptr<void>(object + static_cast<uint32_t>(adjust)), 3u,
                                                                              gptr<void>(object));
                field<uint32_t>(gptr<void>(record), 0) = 0u;
            }
            current = *endWord - 8u;
            *endWord = current;
            if (current == *beginWord)
                break;
        }
    }
    return ::ga2::load<uint8_t>(frame.addr());
}

GA2_END_DISC_NS
