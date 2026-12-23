// t212: deleting destructors (vtable slot 1): CAxo, CSlgObj, two delegate tasks and four adventure mode tasks. Each takes
// the flags in a1; bit 0 frees the object with C00060 (a tail call).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t212.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void storeVtables212(uint32_t object, uint32_t a, uint32_t b, uint32_t c)
    {
        store<uint32_t>(object + 8u, a);
        store<uint32_t>(object + 0x24u, b);
        store<uint32_t>(object + 0x2cu, c);
    }

    // The shape of the two delegate tasks: the task base's destructor, then the object itself with flags bit 0.
    uint64_t deleteTask212(gptr<void> self, uint64_t flags)
    {
        uint64_t result;
        {
            ::ga2::GuestFrame frame(0x20u);
            w114::save(frame, 0x00u, w114::kS0);
            w114::save(frame, 0x08u, w114::kS1);
            w114::save(frame, 0x10u, w114::kRa);
            result = CTaskBase_vfn_1(self, 0u);
        }
        if ((flags & 1u) != 0u)
            return C00060(self);
        return result;
    }
}

// orig zettai 0x0011b110, mugen-1 0x0011b328, mugen-2 0x0011b190, eigou-1 0x0011b328, eigou-2 0x0011b328; cluster C00513
// CAxo::vfn_1: restores the vtable (+8), destroys the clump (+4) and frees the block (+0). Without flags bit 0 the result
// is 0.
uint64_t CAxo_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        store<uint32_t>(object + 8u, kData_Vtbl_Axo_t212);
        const uint32_t clump = load<uint32_t>(object + 4u);
        if (clump != 0u)
            (void)AxlClumpDestroy(gptr<void>(clump));
        const uint32_t block = load<uint32_t>(object);
        if (block != 0u)
            (void)C00060(gptr<void>(block));
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x0028b2e0, mugen-1 0x002a7570, mugen-2 0x0028cdf0, eigou-1 0x002b5420, eigou-2 0x002a85f0; cluster C06381
// CSlgObj::vfn_1: counts the object out, restores its vtables and runs CObjBase's destructor.
uint64_t CSlgObj_vfn_1(gptr<void> self, uint64_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t count = load<uint32_t>(kData_Word_ObjectCount_t212);
        storeVtables212(self.addr, kData_Vtbl_SlgObjA_t212, kData_Vtbl_SlgObjB_t212, kData_Vtbl_SlgObjC_t212);
        store<uint32_t>(kData_Word_ObjectCount_t212, count - 1u);
        result = CObjBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return result;
}

// orig zettai 0x00286558, mugen-1 0x002a23b8, mugen-2 0x00288018, eigou-1 0x002af308, eigou-2 0x002a3438; cluster C06280
// CDelegateTask<CScene_Adv>::vfn_1.
uint64_t Game_DeleteSceneAdvTask_C06280(gptr<void> self, uint64_t flags)
{
    return deleteTask212(self, flags);
}

// orig zettai 0x00295840, mugen-1 0x002b1cf8, mugen-2 0x00297350, eigou-1 0x002bfd40, eigou-2 0x002b2d78; cluster C06610
// CDelegateTask<AdvMode::CRamblingMode>::vfn_1.
uint64_t Game_DeleteRamblingModeTask_C06610(gptr<void> self, uint64_t flags)
{
    return deleteTask212(self, flags);
}

// orig zettai 0x00207818, mugen-1 0x00221010, mugen-2 0x002092c8, eigou-1 0x0022dd10, eigou-2 0x00222080; cluster C04213
// AdvMode::CEndingMgr::vfn_1: destroys the members, releases the CG node (+0x4c, +0x50), the block at +0x58 and the nested
// vector at +0x54, then the task base. Without flags bit 0 the result is 0. Frame 0x30.
uint64_t AdvMode_CEndingMgr_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
        storeVtables212(object, kData_Vtbl_EndingA_t212, kData_Vtbl_EndingB_t212, kData_Vtbl_EndingC_t212);
        Game_DestroyMembers_C04214(self);
        {
            const uint32_t manager = load<uint32_t>(object + 0x4cu);
            const uint32_t node = load<uint32_t>(object + 0x50u);
            Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(node));
        }
        const uint32_t block = load<uint32_t>(object + 0x58u);
        if (block != 0u)
        {
            (void)C00062(gptr<void>(block));
            store<uint32_t>(object + 0x58u, 0u);
        }
        const uint32_t vector = load<uint32_t>(object + 0x54u);
        if (vector != 0u)
        {
            Game_DestroyNestedVector_C04191(gptr<void>(vector), 3u);
            store<uint32_t>(object + 0x54u, 0u);
        }
        (void)CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001dd2e8, mugen-1 0x001f5970, mugen-2 0x001ded90, eigou-1 0x001ffdc0, eigou-2 0x001f6550; cluster C03561
// AdvMode::CAdvTextDispMgr::vfn_1: releases the CG node (+0x48, +0x4c) and the four resource entries (+0x50, 0xa0 apart),
// then the task base. Without flags bit 0 the result is 0. Frame 0x30.
uint64_t AdvMode_CAdvTextDispMgr_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
        storeVtables212(object, kData_Vtbl_TextDispA_t212, kData_Vtbl_TextDispB_t212, kData_Vtbl_TextDispC_t212);
        const uint32_t manager = load<uint32_t>(object + 0x48u);
        const uint32_t node = load<uint32_t>(object + 0x4cu);
        Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(node));
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t entry = load<uint32_t>(object + 0x50u + 0xa0u * i);
            if (entry != 0u)
                Game_ReleaseResCacheIfSelected_C03269(gptr<void>(entry), 3u);
        }
        (void)CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x002040f0, mugen-1 0x0021d820, mugen-2 0x00205b98, eigou-1 0x0022a4d8, eigou-2 0x0021e890; cluster C04171
// AdvMode::CThumbnailMaker::vfn_1 (game/adv/thumbnail.cpp): releases the CG node (+0x4c, +0x50), returns the block at
// +0x54 to the program's heap (line 0xb2), then the task base. The function at +0xa8 that follows in the program (it
// returns 0x4f30) is not part of this native.
uint64_t AdvMode_CThumbnailMaker_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t object = self.addr;
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        storeVtables212(object, kData_Vtbl_ThumbnailA_t212, kData_Vtbl_ThumbnailB_t212, kData_Vtbl_ThumbnailC_t212);
        const uint32_t manager = load<uint32_t>(object + 0x4cu);
        const uint32_t node = load<uint32_t>(object + 0x50u);
        Common_ReleaseCgNode_C00549(gptr<void>(manager), gptr<void>(node));
        const uint32_t block = load<uint32_t>(object + 0x54u);
        (void)C00024(gptr<void>(kData_Heap_Thumbnail_t212), gptr<void>(block),
                     static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kData_Str_ThumbnailFile_t212))),
                     0xb2u);
        result = CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return result;
}

// orig zettai 0x001fead8, mugen-1 0x00218120, mugen-2 0x00200580, eigou-1 0x00224e00, eigou-2 0x002190f8; cluster C04055
// AdvMode::CAdvCtrl::vfn_1: runs its own vfn_3, clears the controller's global word and destroys the task base.
uint64_t AdvMode_CAdvCtrl_vfn_1(gptr<void> self, uint64_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        storeVtables212(self.addr, kData_Vtbl_AdvCtrlA_t212, kData_Vtbl_AdvCtrlB_t212, kData_Vtbl_AdvCtrlC_t212);
        (void)AdvMode_CAdvCtrl_vfn_3(self);
        store<uint32_t>(kData_Word_AdvCtrl_t212, 0u);
        result = CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return result;
}
GA2_END_DISC_NS
