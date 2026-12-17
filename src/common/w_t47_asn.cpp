// t47: initialiser of the Asn virtual machine state (asn/asn_vm.c).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The entry of cluster C04511 (the first of the state's five callbacks; the others are routines of its gap range at
    // +0x38, +0xf8 and +0x198): the lui / addiu pairs of the listing, per disc.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCallbackBase = 0x220b00u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCallbackBase = 0x23a528u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallbackBase = 0x2225b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallbackBase = 0x247228u;
#else
    constexpr uint32_t kCallbackBase = 0x23b598u;
#endif
}

// orig zettai 0x2204d0, mugen-1 0x239ee8, mugen-2 0x221f80, eigou-1 0x246be8, eigou-2 0x23af58; cluster C04500
// Initialises the Asn VM state (file asn/asn_vm.c by the link order): clears +0, +4 and +0x68, allocates the 16 byte prime
// table (C07237 on zettai and mugen-2, C04466 elsewhere; request 0x10) into +0x68 and returns 0 when that fails (+0 / +4 /
// +0x68 stay 0). Otherwise stores the arguments (a1 = +8, t0 = +4 / +0xc / +0x14 / +0x18 and +0x10 = t0 + a1, a2 = +0x6c,
// a3 = +0x70, t1 = +0x74, t2 = +0x78, t3 = +0x28), -1 at +0x20 and +0x5c, the empty ring at +0x34 / +0x38, zeros at +0x1c,
// +0x2c, +0x30, +0x3c (byte), +0x60, +0x64, +0x7c, +0x80 and the callbacks at +0x84 .. +0x90; returns 1.
uint32_t Asn_InitVm_C04500(gptr<void> self, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1, uint32_t t2,
                           uint32_t t3)
{
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0x68) = 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const gptr<void> table = Common_NewPrimeTable_C07237(0x10);
#else
    const gptr<void> table = Common_NewPrimeTable_C04466(0x10);
#endif
    field<uint32_t>(self, 0x68) = table.addr;
    if (table.addr == 0u)
        return 0u;
    const uint32_t limit = t0 + a1;
    field<uint32_t>(self, 0x74) = t1;
    field<uint32_t>(self, 0x78) = t2;
    field<uint32_t>(self, 0x10) = limit;
    field<uint32_t>(self, 0x18) = t0;
    field<uint32_t>(self, 0x28) = t3;
    field<uint32_t>(self, 4) = t0;
    field<uint32_t>(self, 0x7c) = 0u;
    field<uint32_t>(self, 0x80) = 0u;
    field<uint32_t>(self, 8) = a1;
    field<uint32_t>(self, 0xc) = t0;
    field<uint32_t>(self, 0x14) = t0;
    field<uint32_t>(self, 0x1c) = 0u;
    field<uint32_t>(self, 0x20) = 0xffffffffu;
    field<uint32_t>(self, 0x2c) = 0u;
    field<uint32_t>(self, 0x30) = 0u;
    const uint32_t ring = self.addr + 0x34u;
    field<uint32_t>(gptr<void>(ring), 0) = ring;
    field<uint32_t>(self, 0x38) = ring;
    field<uint32_t>(self, 0x5c) = 0xffffffffu;
    field<uint32_t>(self, 0x70) = a3;
    field<uint32_t>(self, 0x88) = kCallbackBase + 0x38u;
    field<uint32_t>(self, 0x8c) = kCallbackBase + 0xf8u;
    field<uint32_t>(self, 0x90) = kCallbackBase + 0x198u;
    field<uint32_t>(self, 0x6c) = a2;
    field<uint32_t>(self, 0x60) = 0u;
    field<uint32_t>(self, 0x64) = 0u;
    field<uint8_t>(self, 0x3c) = 0u;
    field<uint32_t>(self, 0x84) = kCallbackBase;
    return 1u;
}

GA2_END_DISC_NS
