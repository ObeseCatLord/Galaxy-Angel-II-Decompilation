// t144, common: CModelManager::vfn_1 (C00417), the deleting destructor of the model manager (name hint of the cluster: vtable slot 1).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t144.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00117680, mugen-1 0x00117758, mugen-2 0x00117700, eigou-1 0x00117758, eigou-2 0x00117758; cluster C00417
// CModelManager::vfn_1 (vtable slot 1, name hint of the cluster). Stores the CModelManager vtable (kData_Vtbl_CModelManager_t144) at +0x44,
// releases the ring nodes of the sub-object at +0x28 (C06155), gives the block the word at +0x2c names back to the default repalloc heap
// (C00024(heap, block, the string "common/repalloc.h", 0x86)), runs the CReferManager<CAmt> destructor on +0x14 and the
// CReferManager<CAxo> destructor on the object itself (both with flags 2). When bit 0 of the flags (a1) is set the heap release
// C00060(self) is a tail call (sp is restored first) and its result is returned, otherwise v0 is the CAxo destructor's result.
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
uint64_t CModelManager_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kRa);
        const gptr<void> ring(self.addr + 0x28u); // s1
        at<uint32_t>(self.addr + 0x44u) = kData_Vtbl_CModelManager_t144;
        Common_ReleaseRingNodes_C06155(ring);
        const uint32_t releaseFlag = flags & 1u; // s2
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(at<uint32_t>(ring.addr + 4u)), kData_Str_repalloc_h_t144, 0x86u);
        (void)CReferManager_CAmt_vfn_1_C06146(gptr<void>(self.addr + 0x14u), 2u);
        result = CReferManager_CAxo_vfn_1_C06144(self, 2u);
        if (releaseFlag == 0u)
            return result;
    }
    return C00060(self);
}
GA2_END_DISC_NS
