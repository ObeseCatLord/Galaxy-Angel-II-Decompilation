// Wave t150, common: C00031 (links a child into an owner's list; the mirror of C00033) and C00884
// (CSpaceSoundSourceControlShot2::vfn_5). No indirect calls here (C00356, which has one, is in w_t150_slot.cpp).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x102738, mugen-1 0x102798, mugen-2 0x1027c0, eigou-1 0x102798, eigou-2 0x102798; cluster C00031
// descriptive name (mirror of Common_UnlinkFromOwner_C00033): owner = self, child = the second argument. A null child returns 1 at
// once. Else the child's current owner (Common_GetWord_C00034, word +0x10, a sign-extended whole register) must be null or self,
// otherwise 0 is returned. Then self+0xc = child and child+0x10 = self; when the child had no owner it is pushed on the list head:
// child+0x18 = self+0x14, self+0x14 = child. Returns 1. Both arguments are compared as whole registers.
uint32_t Common_LinkChildToOwner_C00031(uint64_t self, uint64_t child)
{
    if (child == 0u)
        return 1u;
    const gptr<void> childPtr(static_cast<uint32_t>(child));
    const gptr<void> selfPtr(static_cast<uint32_t>(self));
    const uint64_t owner = static_cast<uint64_t>(static_cast<int64_t>(Common_GetWord_C00034(childPtr)));
    if (owner != 0u && owner != self)
        return 0u;
    field<uint32_t>(selfPtr, 0xCu) = static_cast<uint32_t>(child);
    field<uint32_t>(childPtr, 0x10u) = static_cast<uint32_t>(self);
    if (owner != self)
    {
        field<uint32_t>(childPtr, 0x18u) = field<uint32_t>(selfPtr, 0x14u);
        field<uint32_t>(selfPtr, 0x14u) = static_cast<uint32_t>(child);
    }
    return 1u;
}

// orig zettai 0x131c20, mugen-1 0x1325a0, mugen-2 0x1322e0, eigou-1 0x132700, eigou-2 0x1325a0; cluster C00884
// CSpaceSoundSourceControlShot2::vfn_5 (vtable name hint, db/vtables.tsv): 1 when bit 1 of the flag word +0x14 is set; 0 when the
// float +0x18 is not negative; else Common_CheckOptionalTypeFive_C00827(self+0x24) and, when that is non-zero, the same for self+0x28
// (its result is non-zero); 0 otherwise.
uint32_t CSpaceSoundSourceControlShot2_vfn_5(gptr<void> self)
{
    if (((field<int32_t>(self, 0x14u) >> 1) & 1) != 0)
        return 1u;
    const float x = field<float>(self, 0x18u);
    if (0.0f <= x) // c.le.s f0, f1
        return 0u;
    if (Common_CheckOptionalTypeFive_C00827(gptr<void>(self.addr + 0x24u)) == 0u)
        return 0u;
    return Common_CheckOptionalTypeFive_C00827(gptr<void>(self.addr + 0x28u)) != 0u ? 1u : 0u;
}
GA2_END_DISC_NS
