// t37: small initialisers and releasers that call other natives.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x001098e0, mugen-1 0x00109940, mugen-2 0x00109960, eigou-1 0x00109940, eigou-2 0x00109940; cluster C00158
// Clears the first byte and the word at +0x80 of sixteen 0x84-byte records, then runs C00215 and C00166 and tail-jumps
// to C00207.
void Common_InitRecords_C00158()
{
    T37Entry g(kAddr_Common_InitRecords_C00158, 0x10);
    uint32_t p = kData_Obj_C00158_records;
    for (uint32_t i = 0; i != 0x10u; ++i, p += 0x84u)
    {
        field<uint8_t>(gptr<void>(p), 0) = 0u;
        field<uint32_t>(gptr<void>(p), 0x80) = 0u;
    }
    g.w(A0, 0x10u);
    g.w(V0, 0u);
    g.w(V1, p);
    uint64_t ep = g.begin(0x34u, kAddr_Common_InitRecords28x8, 0x3cu);
    Common_InitRecords28x8();
    if (!g.resume(ep))
        return;
    ep = g.begin(0x3cu, kAddr_Common_InitFreeListPool32, 0x44u);
    Common_InitFreeListPool32();
    if (!g.resume(ep))
        return;
    ep = g.tail(0x48u, kAddr_Unknown_C00207);
    Unknown_C00207();
    (void)g.resume(ep);
}

// orig zettai 0x00127170, mugen-1 0x00127360, mugen-2 0x001271f0, eigou-1 0x001274a0, eigou-2 0x00127360; cluster C00671
// For the embedded object at +8: when its state word (C04451, +0x9c) is 2, tail-jumps to C04452 with that object;
// otherwise returns 0. The state is compared as the sign-extended register (BEQ/SLTI on v1).
uint32_t Common_GetEmbeddedWord8_C00671(gptr<void> self)
{
    T37Entry g(kAddr_Common_GetEmbeddedWord8_C00671, 0x10);
    const uint32_t inner = self.addr + 8u;
    g.w(A0, inner);
    uint64_t ep = g.begin(0x10u, kAddr_Common_GetWord9C, 0x18u);
    const int32_t state = static_cast<int32_t>(Common_GetWord9C(gptr<void>(inner)));
    if (!g.resume(ep))
        return 0;
    if (state == 2)
    {
        g.w(V1, 2u);
        g.w(A0, inner);
        ep = g.tail(0x60u, kAddr_Common_GetStateWord8_C04452);
        const uint32_t result = Common_GetStateWord8_C04452(gptr<void>(inner));
        (void)g.resume(ep);
        return result;
    }
    g.w(V1, 2u);
    g.w(V0, 0u);
    g.w(A0, state == 1 ? 1u : 0u);
    g.leave(0x70u);
    return 0;
}

// orig zettai 0x001275b0, mugen-1 0x001277b0, mugen-2 0x00127640, eigou-1 0x001278f8, eigou-2 0x001277b0; cluster C00680
// Releases the record the global pointer at the slot refers to: its payload at +4 through C00024 (default heap, file
// string, line 0x75) when it is set, then the record itself through C00060, and clears the slot.
void Common_ReleaseGlobalRecord_C00680()
{
    T37Entry g(kAddr_Common_ReleaseGlobalRecord_C00680, 0x20);
    constexpr uint32_t slot = kData_Word_C00680_slot;
    g.w(V0, (slot + 0x8000u) & 0xffff0000u); // lui v0
    const uint32_t record = field<uint32_t>(gptr<void>(slot), 0);
    if (record == 0u)
        return g.leave(0x64u);
    const uint32_t payload = field<uint32_t>(gptr<void>(record), 4);
    uint64_t ep;
    if (payload != 0u)
    {
        g.w(A0, kData_Obj_DefaultHeap);
        g.w(A1, payload);
        g.w(A2, kData_Str_C00680_file);
        g.w(A3, 0x75u);
        ep = g.begin(0x3cu, kAddr_C00024, 0x44u);
        (void)C00024(gptr<void>(kData_Obj_DefaultHeap), gptr<void>(payload), sext(kData_Str_C00680_file), 0x75u);
        if (!g.resume(ep))
            return;
        field<uint32_t>(gptr<void>(record), 4) = 0u;
        field<uint32_t>(gptr<void>(record), 0) = 0u;
    }
    else
    {
        g.w(A1, payload);
    }
    g.w(A0, record);
    ep = g.begin(0x4cu, kAddr_C00060, 0x54u);
    (void)C00060(gptr<void>(record));
    if (!g.resume(ep))
        return;
    field<uint32_t>(gptr<void>(slot), 0) = 0u;
    g.leave(0x64u);
}

// orig zettai 0x0010fc48, mugen-1 0x0010fcb0, mugen-2 0x0010fcc8, eigou-1 0x0010fcb0, eigou-2 0x0010fcb0; cluster C00251
// Deleting destructor in the CIdxRead vtable (db/vtables.tsv, slot 1): stores the CIdxRead vtable at +0x10, runs the
// reference release C00235, and tail-jumps to the heap release C00060 when bit 0 of flags is set.
void CIdxRead_Delete_C00251(gptr<void> self, uint32_t flags)
{
    T37Entry g(kAddr_CIdxRead_Delete_C00251, 0x20);
    field<uint32_t>(self, 0x10) = kData_Obj_CIdxRead_vtable;
    g.w(V0, kData_Obj_CIdxRead_vtable);
    g.w(A0, self.addr);
    uint64_t ep = g.begin(0x24u, kAddr_C00235, 0x2cu);
    C00235(self);
    if (!g.resume(ep))
        return;
    g.w(A0, self.addr);
    if ((flags & 1u) == 0u)
        return g.leave(0x54u);
    ep = g.tail(0x40u, kAddr_C00060);
    (void)C00060(self);
    (void)g.resume(ep);
}
GA2_END_DISC_NS
