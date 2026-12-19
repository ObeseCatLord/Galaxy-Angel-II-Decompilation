// t118: siblings of C00346 (src/common/w_t115_children.cpp): the loop over the sixteen child pointers at the start of a
// framework object, calling one vtable slot of every child that is set.
#include "ga2gen.h"

#include "w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // The listing shared by C00350 and C00351; only the vtable slot differs.
    uint32_t anyChildSlot(gptr<void> self, uint64_t arg, uint32_t slotOffset)
    {
        ::ga2::GuestFrame frame(0x40u);
        t115::spill(frame, 0x00u, 16u);
        t115::spill(frame, 0x08u, 17u);
        t115::spill(frame, 0x10u, 18u);
        t115::spill(frame, 0x18u, 19u);
        t115::spill(frame, 0x20u, 20u);
        t115::spill(frame, 0x28u, 21u);
        t115::spill(frame, 0x30u, 31u);
        uint32_t result = 0u;
        if (::ga2::field<uint32_t>(self, 0x40u) != 0u)
            return result;
        if (::ga2::field<uint32_t>(self, 0x4cu) == 0u)
            arg &= 0xffffffffff00ffffull;
        for (uint32_t index = 0u; index != 16u; ++index)
        {
            const uint32_t child = ::ga2::field<uint32_t>(self, index * 4u);
            if (child == 0u)
                continue;
            const t115::Slot slot = t115::slotOf(child, slotOffset);
            if (::ga2::call<uint64_t(gptr<void>, uint64_t)>(slot.function, gptr<void>(slot.self), arg) != 0u)
                result = 1u;
        }
        return result;
    }
}

// orig zettai 0x00114198, mugen-1 0x00114260, mugen-2 0x00114218, eigou-1 0x00114260, eigou-2 0x00114260; cluster C00350
// Descriptive name. Calls slot 0x28 (adjusted this at +0x28, function at +0x2c) of each of the 16 children (null ones
// skipped) and returns 1 when any call's whole v0 was not zero, else 0; nothing is called when the word at +0x40 is set.
// Bits 16..23 of the argument are cleared (whole register) when the word at +0x4c is zero. Same as C00346 with slot 0x28.
uint32_t Common_AnyChildSlot28_C00350(gptr<void> self, uint64_t arg)
{
    return anyChildSlot(self, arg, 0x28u);
}

// orig zettai 0x00114250, mugen-1 0x00114318, mugen-2 0x001142d0, eigou-1 0x00114318, eigou-2 0x00114318; cluster C00351
// Descriptive name. As C00350 with slot 0x30 (function at +0x34).
uint32_t Common_AnyChildSlot30_C00351(gptr<void> self, uint64_t arg)
{
    return anyChildSlot(self, arg, 0x30u);
}
GA2_END_DISC_NS
