// t36: constructors of the CReferManager singletons (common/repalloc.h allocations).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/w_t36_regs.h"
#include "ga2/w_t36_readable.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    using namespace ::ga2::t36;

    // Both constructors have the same body: set the vtable, allocate a 0x5c byte repalloc node from the default heap
    // under the name RA_ReferManager, make it a self-linked empty ring, then run the (empty) base constructor.
    void constructReferManager(uint32_t entry, uint32_t vtbl, uint32_t baseCtor, gptr<void> self)
    {
        // Plain C++: CReferManager<T> constructor - vtable, a 0x5c byte repalloc node named RA_ReferManager (common/repalloc.h) linked to itself.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        using namespace ::ga2::t36::rd;
        st32(self.addr, vtbl);
        st32(self.addr + 8u, 0u);
        const gptr<void> node = C00022(gptr<void>(kData_Heap_Default), 0x5cu, 0x10u,
                                       gptr<const char>(ld32(kData_Label_ReferManager)),
                                       gptr<const char>(kData_File_Repalloc_2d9ed0), 0x7bu);
        st32(self.addr + 8u, node.addr);
        ::ga2::store<uint8_t>(self.addr + 0x10u, 0u);
        st32(node.addr + 4u, 0u);
        st32(node.addr, 0u);
        st32(self.addr + 0xcu, 0u);
        // the node is made a self-linked empty ring (list sentinel: previous and next point at itself)
        const uint32_t ring = ld32(self.addr + 8u);
        st32(ring + 8u, ring);
        st32(ld32(self.addr + 8u) + 0xcu, ld32(self.addr + 8u));
        // the base constructor (C06156/C06158) is an empty function
        (void)baseCtor;
        return;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
        r.arg(a0, sx(self.addr));
        const uint32_t frame = r.enter(0x40u);
        r.save(frame, s1, 0x28u);
        r.put(s1, r.get(a0));
        r.save(frame, s0, 0x20u);
        r.put(s0, sx(r.w(s1) + 4u));
        r.put(v0, sx(vtbl));
        r.put(v1, lui(((kData_Label_ReferManager + 0x8000u) >> 16)));
        r.save(frame, s2, 0x30u);
        r.put(s2, sx(frame + 0x10u));
        r.save(frame, ra, 0x38u);
        r.put(a3, lw(kData_Label_ReferManager));
        st(r.w(s1), r.get(v0));
        r.put(t0, sx(kData_File_Repalloc_2d9ed0));
        st(r.w(s0) + 4u, 0u);
        r.put(a1, 0x5cu);
        r.put(a2, 0x10u);
        r.put(t1, 0x7bu);
        r.put(a0, sx(kData_Heap_Default));
        if (r.guest())
            ::ga2::store<uint8_t>(frame + 0x10u, 0u);
        r.jal(0x54u, kAddr_C00022);
        const auto node = C00022(gptr<void>(kData_Heap_Default), 0x5cu, 0x10u,
                                 gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), 0x7bu);
        r.back();
        r.put(v0, sx(node.addr));
        r.put(v1, r.guest() ? ::ga2::load<uint8_t>(frame + 0x10u) : 0u);
        st(r.w(s0) + 4u, r.get(v0));
        r.put(a0, r.get(s1));
        ::ga2::store<uint8_t>(r.w(s0) + 0xcu, static_cast<uint8_t>(r.get(v1)));
        st(r.w(v0) + 4u, 0u);
        st(r.w(v0), 0u);
        r.put(v1, lw(r.w(s0) + 4u));
        st(r.w(s0) + 8u, 0u);
        st(r.w(v1) + 8u, r.get(v1));
        r.put(v0, lw(r.w(s0) + 4u));
        st(r.w(v0) + 0xcu, r.get(v0));
        r.jal(0x84u, baseCtor);
        r.leafReturn(baseCtor);
        r.restore(frame, s0, 0x20u);
        r.restore(frame, s1, 0x28u);
        r.restore(frame, s2, 0x30u);
        r.restore(frame, ra, 0x38u);
        r.putw(sp, frame + 0x40u);
        if (r.guest())
            r.ret(0x9cu);
    }
}

// orig zettai 0x00281230, mugen-1 0x0029cd90, mugen-2 0x00282cf0, eigou-1 0x002a9b10, eigou-2 0x0029de10; cluster C06143
// Constructs the CReferManager<CAxo> singleton (vtbl_CReferManager_CAxo_, name string RA_ReferManager, common/repalloc.h).
void Common_ReferManagerCAxo_Construct_C06143(gptr<void> self)
{
    constructReferManager(kAddr_Common_ReferManagerCAxo_Construct_C06143, kData_Vtbl_ReferManager_CAxo,
                          kAddr_ReturnImmediately_C06156, self);
}

// orig zettai 0x00281388, mugen-1 0x0029cee8, mugen-2 0x00282e48, eigou-1 0x002a9c68, eigou-2 0x0029df68; cluster C06145
// Constructs the CReferManager<CAmt> singleton (vtbl_CReferManager_CAmt_, name string RA_ReferManager, common/repalloc.h).
void Common_ReferManagerCAmt_Construct_C06145(gptr<void> self)
{
    constructReferManager(kAddr_Common_ReferManagerCAmt_Construct_C06145, kData_Vtbl_ReferManager_CAmt,
                          kAddr_ReturnImmediately_C06158, self);
}

GA2_END_DISC_NS
