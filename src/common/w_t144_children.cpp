// t144: siblings of C00346 (src/common/w_t115_children.cpp): the loop over the sixteen child pointers at the start of a framework
// object, calling one vtable slot of every child that is set (slot 0x18 and slot 0x38 here).
#include "ga2gen.h"

#include "w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // The listing shared by C00348 and C00352; only the vtable slot differs.
    uint32_t anyChildSlot144(gptr<void> self, uint64_t arg, uint32_t slotOffset)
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
            arg &= 0xffffffffff00ffffull; // lui 0xFF00 / ori 0xFFFF / and: the whole register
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

// orig zettai 0x00114028, mugen-1 0x001140f0, mugen-2 0x001140a8, eigou-1 0x001140f0, eigou-2 0x001140f0; cluster C00348
// Descriptive name. Calls slot 0x18 (adjusted this at +0x18, function at +0x1c) of each of the 16 children (null ones skipped) and
// returns 1 when any call's whole v0 was not zero, else 0; nothing is called when the word at +0x40 is set. Bits 16..23 of the
// argument are cleared (whole register) when the word at +0x4c is zero. Same as C00346 with slot 0x18.
uint32_t Common_AnyChildSlot18_C00348(gptr<void> self, uint64_t arg)
{
    return anyChildSlot144(self, arg, 0x18u);
}

// orig zettai 0x00114308, mugen-1 0x001143d0, mugen-2 0x00114388, eigou-1 0x001143d0, eigou-2 0x001143d0; cluster C00352
// Descriptive name. As C00348 with slot 0x38 (function at +0x3c).
uint32_t Common_AnyChildSlot38_C00352(gptr<void> self, uint64_t arg)
{
    return anyChildSlot144(self, arg, 0x38u);
}
GA2_END_DISC_NS
