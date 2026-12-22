// Wave t177, common (asn/asn_vm.c, link order): reset and destroy of the script machine object that owns the node list at
// +0x34 and the chained table at +0x68. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00220600, mugen-2 0x002220b0; cluster C07246
// descriptive name: destroys the object: frees the block +4 when bit 0 of the flags +0 is set, runs the callback (C07248)
// over every entry of the table +0x68 and destroys the table, releases the node list, clears the members and sets +0x20 to
// -1. Returns -1 (the value left in v0).
int32_t Asn_DestroyObject_C07246(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kEntryCallback = 0x00220d98u;
#else
    constexpr uint32_t kEntryCallback = 0x00222848u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    if ((field<uint32_t>(self, 0x0u) & 1u) != 0u)
        (void)Asn_FreeBlock_C04487(gptr<void>(field<uint32_t>(self, 0x4u)));
    const uint32_t table = field<uint32_t>(self, 0x68u);
    if (table != 0u)
    {
        Asn_ForEachEntry_C07240(gptr<void>(table), kEntryCallback, 0u);
        (void)Asn_DestroyChainTable_C07242(gptr<void>(field<uint32_t>(self, 0x68u)));
    }
    Asn_ReleaseAllNodes_C07249(self);
    field<uint32_t>(self, 0x4u) = 0u;
    field<uint32_t>(self, 0x70u) = 0u;
    field<int32_t>(self, 0x20u) = -1;
    field<uint32_t>(self, 0x68u) = 0u;
    field<uint32_t>(self, 0x74u) = 0u;
    field<uint32_t>(self, 0x78u) = 0u;
    field<uint32_t>(self, 0x0u) = 0u;
    field<uint32_t>(self, 0x8u) = 0u;
    field<uint32_t>(self, 0x1cu) = 0u;
    field<uint32_t>(self, 0x28u) = 0u;
    field<uint32_t>(self, 0x84u) = 0u;
    field<uint32_t>(self, 0x88u) = 0u;
    field<uint32_t>(self, 0x6cu) = 0u;
    return -1;
}
#endif

// orig zettai 0x002206a0, mugen-1 0x0023a0c0, mugen-2 0x00222150, eigou-1 0x00246dc0, eigou-2 0x0023b130; cluster C04502
// descriptive name: resets the object: +0x10 = +4 plus +8 (32-bit), +0xc and +0x14 = +4, +0x20 and +0x5c = -1, the other
// counters zero, then tail-jumps to the release of the node list (C07249 on zettai / mugen-2, C04520 elsewhere).
void Asn_ResetObject_C04502(gptr<void> self)
{
    field<int32_t>(self, 0x5cu) = -1;
    const uint32_t base = field<uint32_t>(self, 0x4u);
    const uint32_t size = field<uint32_t>(self, 0x8u);
    field<uint32_t>(self, 0x64u) = 0u;
    field<uint32_t>(self, 0x10u) = base + size;
    field<uint32_t>(self, 0x1cu) = 0u;
    field<uint32_t>(self, 0xcu) = base;
    field<uint32_t>(self, 0x14u) = base;
    field<int32_t>(self, 0x20u) = -1;
    field<uint32_t>(self, 0x2cu) = 0u;
    field<uint32_t>(self, 0x30u) = 0u;
    field<uint32_t>(self, 0x60u) = 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Asn_ReleaseAllNodes_C07249(self);
#else
    Asn_ReleaseAllNodes_C04520(self);
#endif
}
GA2_END_DISC_NS
