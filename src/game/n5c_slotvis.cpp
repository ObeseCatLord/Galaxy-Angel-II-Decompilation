// A Cg state test over the slot records of a game object (N5, group C). Own file: it calls Cg_TestKind4Bit8 (group B, n5b_misc.cpp).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x00202f48, mugen-1 0x0021c638, mugen-2 0x002049f0, eigou-1 0x002292f0, eigou-2 0x0021d6a8; cluster 4144
// Slot idx (0..7) of the 16 byte records at +0x40: when the word at +0x10 of the record is not negative, 1 when
// Cg_TestKind4Bit8(word at +0x48, record word at +0x18) is 0, else 0; 0 for idx >= 8 or a negative record word.
uint32_t Game_IsSlotNotKind4WithBit8(gptr<void> self, uint32_t idx)
{
    if (idx >= 8u)
        return 0u;
    const uint32_t rec = self.addr + (idx << 4) + 0x40u;
    if (field<int32_t>(gptr<void>(rec), 0x10) < 0)
        return 0u;
    const uint32_t r = Cg_TestKind4Bit8(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(gptr<void>(rec), 0x18)));
    return r == 0u ? 1u : 0u;
}
GA2_END_DISC_NS
