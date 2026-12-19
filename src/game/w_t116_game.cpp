// Wave t116, game: CLODModel::vfn_3 (C01779), the Cg start of C01486 and the slot-table entry release C01814.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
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
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00167660, mugen-1 0x00172020, mugen-2 0x00169100, eigou-1 0x00175cf0, eigou-2 0x00172b40; cluster C01779
// CLODModel::vfn_3 (name hint of the cluster: vtable slot 3). When the word at +4 of the object is not zero it is released with
// Common_RemoveWordAndRelease_C00426(*(*kData_Ptr_C01779 + 4), the word sign-extended) and the word is cleared; otherwise nothing
// happens. v0 is not meaningful (the callee is a void native). The original's 0x10-byte frame holds s0 at +0 and ra at +8.
void CLODModel_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31));
    const uint32_t word = field<uint32_t>(self, 4);
    if (word == 0u)
        return;
    const uint32_t owner = field<uint32_t>(gptr<void>(kData_Ptr_C01779), 0);
    Common_RemoveWordAndRelease_C00426(gptr<void>(field<uint32_t>(gptr<void>(owner), 4)), widen(word));
    field<uint32_t>(self, 4) = 0u;
}

// orig zettai 0x001577e0, mugen-1 0x0015d888, mugen-2 0x00159278, eigou-1 0x0015f8e8, eigou-2 0x0015e2b8; cluster C01486
// Descriptive name. When Game_GetFlagBit0_C01487(self) is nonzero: Cg_Start(0.0f, the manager at +0x48, the object at +0xb8
// (+0x1a8 on mugen-1, eigou-1 and eigou-2), 2) (the original also loads a3 = t0 = 0, which Cg_Start does not use), clears bit 0 of
// the flag word at +0xa8 (+0x198) and calls Game_CallCallbackWithWordArg_C01502(self, 5); the result is that call's v0 (0 when
// the flag is clear). `self` is the whole register that goes to C01502 (the listing keeps a0 in s0). Frame 0x10: s0 +0, ra +8.
uint64_t Game_StartCgAndClearFlag_C01486(uint64_t self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kObject = 0xb8u, kFlags = 0xa8u;
#else
    constexpr uint32_t kObject = 0x1a8u, kFlags = 0x198u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31));
    const gptr<void> object(static_cast<uint32_t>(self));
    if (Game_GetFlagBit0(object) == 0u)
        return 0u;
    const uint32_t manager = field<uint32_t>(object, 0x48u);
    const uint32_t cg = field<uint32_t>(object, kObject);
    (void)Cg_Start(0.0f, gptr<void>(manager), gptr<void>(cg), 2);
    field<uint32_t>(object, kFlags) = field<uint32_t>(object, kFlags) & 0xfffffffeu;
    return Game_CallCallbackWithWordArg_C01502(self, 5u);
}

// orig zettai 0x00169708, mugen-1 0x00174138, mugen-2 0x0016b1a8, eigou-1 0x00177dd0, eigou-2 0x00174c58; cluster C01814
// Descriptive name: entry `index` of the table of 0x38-byte entries at self + 0x10 (index arithmetic in 32 bits). With e = self +
// 0x38 * index: when the word e + 0x14 is nonzero and the record pointer at e + 0x10 is nonzero: the id word at e + 0x2c (when
// nonzero) is activated with Common_ActivateSlot(*kData_Ptr_C01814, id); Game_CallCallbackAt144_C01824(self) is called (the
// original loads a1 = 3, a2 = word e + 0x1c, a3 = word e + 0x30 and t0..t3 (record words +8, +0xc byte, +0x18, +0x1c; eigou-1: +0x14,
// +0x1e byte, +0x18) from the record before the call - C01824 passes
// all eight registers to the callback; a2 = word e + 0x1c, a3 = word e + 0x30, t0 = record +8, t1 = byte record + kT1Byte, t2/t3 = record words); then the
// words e + 0x10, e + 0x18, e + 0x2c and e + 0x14 are cleared and the generation counter in the upper 24 bits of the word e + 0x1c
// is incremented (wrapping to 1 from 0xffffff, the low byte kept). The result is the listing's v0: 0 when the first word is
// zero, self + 0xc when the record pointer is zero, otherwise the incremented generation before the shift back. Frame 0x50:
// s0..s7 at +0..+0x38 and ra at +0x40.
uint64_t Game_ReleaseTableEntry_C01814(uint64_t self, int32_t index)
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned n = 0; n < 8u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 8u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, gpr(31));
    const uint32_t entry = static_cast<uint32_t>(index) * 0x38u;                 // a0 (sll / subu / sll)
    const uint32_t base = static_cast<uint32_t>(self);                           // s1
    const uint32_t offset = entry + 0x10u;                                       // s2
    if (field<uint32_t>(gptr<void>(base + 4u + offset), 0) == 0u)               // s7
        return 0u;
    const uint32_t record = field<uint32_t>(gptr<void>(base + offset), 0);       // s0, the word at s6
    if (record == 0u)
        return widen(base + 0xcu);
    const uint32_t idAddress = base + 0xcu + entry + 0x20u;                       // s5
    const uint32_t counterAddress = base + 0xcu + offset;                         // s4
    const uint32_t id = field<uint32_t>(gptr<void>(idAddress), 0);
    if (id != 0u)
        Common_ActivateSlot(gptr<void>(field<uint32_t>(gptr<void>(kData_Ptr_C01814), 0)), static_cast<int32_t>(id));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kT1Byte = 0x1eu, kT2 = 0x14u, kT3 = 0x18u;
#else
    constexpr uint32_t kT1Byte = 0xcu, kT2 = 0x18u, kT3 = 0x1cu;
#endif
    {
        const gptr<void> rec(record);
        const uint64_t a2 = widen(static_cast<int32_t>(field<uint32_t>(gptr<void>(counterAddress), 0)));
        const uint64_t a3 = widen(static_cast<int32_t>(field<uint32_t>(gptr<void>(base + entry + 0x20u), 0)));
        const uint64_t t0 = widen(static_cast<int32_t>(field<uint32_t>(rec, 8)));
        const uint64_t t1 = field<uint8_t>(rec, kT1Byte);
        const uint64_t t2 = widen(static_cast<int32_t>(field<uint32_t>(rec, kT2)));
        const uint64_t t3 = widen(static_cast<int32_t>(field<uint32_t>(rec, kT3)));
        (void)Game_CallCallbackAt144_C01824(self, 3u, a2, a3, t0, t1, t2, t3);
    }
    field<uint32_t>(gptr<void>(base + offset), 0) = 0u;
    field<uint32_t>(gptr<void>(base + offset + 8u), 0) = 0u;
    field<uint32_t>(gptr<void>(idAddress), 0) = 0u;
    field<uint32_t>(gptr<void>(base + 4u + offset), 0) = 0u;
    const uint32_t counter = field<uint32_t>(gptr<void>(counterAddress), 0);
    const uint32_t generation = counter >> 8;
    const uint32_t next = generation + 1u;
    field<uint32_t>(gptr<void>(counterAddress), 0) = ((generation != 0xffffffu ? next : 1u) << 8) | (counter & 0xffu);
    return widen(next);
}

GA2_END_DISC_NS
