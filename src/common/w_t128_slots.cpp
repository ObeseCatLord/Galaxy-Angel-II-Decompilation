// t128, common: three routines over an object whose first sixteen (C00367, C00368) or six (C00461) words are pointers to
// sub-objects with a virtual entry (halfword this adjustment at +0, function word at +4; the call is a jalr, ga2::call). Names are
// descriptive (no symbol, string or RTTI evidence for these three).
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The shared body of C00367 and C00368 (they differ only in the vtable entry: +0x48 / +0x50 of the sub-object's table).
    // The frame is 0x30 bytes: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20 (stored before anything is tested); the callee runs below.
    void broadcastTableWord(gptr<void> self, int32_t index, uint32_t entryOffset)
    {
        ::ga2::GuestFrame frame(0x30u);
        t115::spill(frame, 0x00u, 16u);
        t115::spill(frame, 0x08u, 17u);
        t115::spill(frame, 0x10u, 18u);
        t115::spill(frame, 0x18u, 19u);
        t115::spill(frame, 0x20u, 31u);
        // a1 = *(table + index * 4): the word of the table at +0x48 (sll, addu, lw); zero ends the routine
        const uint32_t table = field<uint32_t>(self, 0x48u);
        const uint32_t word = at<uint32_t>(table + (static_cast<uint32_t>(index) << 2));
        if (word == 0u)
            return;
        if (field<uint32_t>(self, 0x40u) != 0u)
            return;
        // with the word +0x4c of self clear the third byte of the argument is masked out (lui 0xff00 / ori 0xffff)
        uint32_t argument = word;
        if (field<uint32_t>(self, 0x4Cu) == 0u)
            argument &= 0xFF00FFFFu;
        for (uint32_t i = 0; i < 16u; ++i)
        {
            const uint32_t object = field<uint32_t>(self, i * 4u); // read again each turn: a callee may change the array
            if (object != 0u)
            {
                const t115::Slot target = t115::slotOf(object, entryOffset);
                // a0 = object + adjustment, a1 = the (sign-extended) word
                ::ga2::call<void(gptr<void>, int32_t)>(target.function, gptr<void>(target.self), static_cast<int32_t>(argument));
            }
        }
    }
}

// orig zettai 0x00114d08, mugen-1 0x00114dd0, mugen-2 0x00114d88, eigou-1 0x00114dd0, eigou-2 0x00114dd0; cluster C00367
// Descriptive name. self has sixteen sub-object pointers at +0 .. +0x3c, a flag word +0x40, a table of words at +0x48 and a mode
// word +0x4c. When the table word `index` is not 0 and the flag is 0, every non-null sub-object gets the table word (with 0x00ff0000
// cleared when the mode word is 0) through its virtual entry at +0x48 of its table (a1; a0 = the adjusted object). Returns nothing.
void Common_BroadcastTableWord_C00367(gptr<void> self, int32_t index)
{
    broadcastTableWord(self, index, 0x48u);
}

// orig zettai 0x00114db8, mugen-1 0x00114e80, mugen-2 0x00114e38, eigou-1 0x00114e80, eigou-2 0x00114e80; cluster C00368
// Descriptive name. The sibling of C00367 that uses the virtual entry at +0x50 of each sub-object's table.
void Common_BroadcastTableWord_C00368(gptr<void> self, int32_t index)
{
    broadcastTableWord(self, index, 0x50u);
}

// orig zettai 0x001192f8, mugen-1 0x00119450, mugen-2 0x00119378, eigou-1 0x00119450, eigou-2 0x00119450; cluster C00461
// Descriptive name. The six words at +0 .. +0x14 point to sub-objects (null ones are skipped; the pointer is read again each turn)
// whose table pointer at +0xC8 has the virtual entry at +8, called with a1 = 3 (a0 = the adjusted object). Bit 0 of flags (a whole
// register in the original, only that bit is tested) then tail-calls C00060(self) after the frame is popped, and its result
// is returned; otherwise v0 is that bit, 0. The frame is 0x30 bytes: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint64_t Common_DeleteSubObjectsAndMaybeFree_C00461(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        t115::spill(frame, 0x00u, 16u);
        t115::spill(frame, 0x08u, 17u);
        t115::spill(frame, 0x10u, 18u);
        t115::spill(frame, 0x18u, 19u);
        t115::spill(frame, 0x20u, 31u);
        for (uint32_t i = 0; i < 6u; ++i)
        {
            const uint32_t object = field<uint32_t>(self, i * 4u);
            if (object != 0u)
            {
                const t115::Slot target = t115::slotIn(object, at<uint32_t>(object + 0xC8u) + 8u);
                ::ga2::call<void(gptr<void>, int32_t)>(target.function, gptr<void>(target.self), 3);
            }
        }
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}
GA2_END_DISC_NS
