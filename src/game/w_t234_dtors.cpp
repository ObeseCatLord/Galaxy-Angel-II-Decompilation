// t234: deleting destructors of the scene, window and object classes: the three vtable words, the class's own release,
// the base destructor, and the free when bit 0 of flags is set.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t234.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx234d(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // Frame 0x20: s0 +0, s1 +8, ra +0x10.
    void saveFrame234d(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
    }

    void storeVtables234(uint32_t self, uint32_t first, uint32_t second, uint32_t third)
    {
        store<uint32_t>(self + 8u, first);
        store<uint32_t>(self + 0x24u, second);
        store<uint32_t>(self + 0x2cu, third);
    }

    // The free is a tail call, so it comes after the frame. Without it v0 is what the base destructor left.
    uint64_t finish234(gptr<void> self, uint32_t flags, uint64_t base)
    {
        if ((flags & 1u) != 0u)
            return C00060(self);
        return base;
    }
}

// orig zettai 0x0014d6a0, mugen-1 0x00150bc8, mugen-2 0x0014df08, eigou-1 0x00152438, eigou-2 0x001517e0; cluster C01296
// CAngelSelector::vfn_1 (deleting destructor): the class vtables, the scene holdings released, then the task base.
uint64_t CAngelSelector_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_AngelSelectorA_t234, kData_Vtbl_AngelSelectorB_t234, kData_Vtbl_AngelSelectorC_t234);
        Game_ReleaseSceneHoldings_C01277(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x00156538, mugen-1 0x0015c1c8, mugen-2 0x00157fd0, eigou-1 0x0015e230, eigou-2 0x0015cbf8; cluster C01468
// CObj3dBase::vfn_1 (deleting destructor): the class vtables, the word +0x160 released, then CObjBase.
uint64_t CObj3dBase_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_Obj3dBaseA_t234, kData_Vtbl_Obj3dBaseB_t234, kData_Vtbl_Obj3dBaseC_t234);
        Game_ReleaseWord160_C01470(self);
        base = CObjBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x00158470, mugen-1 0x0015e8c0, mugen-2 0x00159f08, eigou-1 0x00160920, eigou-2 0x0015f2f0; cluster C01514
// CSysMenu::vfn_1 (deleting destructor): the class vtables, the scene resources released, then the task base.
uint64_t CSysMenu_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_SysMenuA_t234, kData_Vtbl_SysMenuB_t234, kData_Vtbl_SysMenuC_t234);
        Game_ReleaseSceneResources_C01509(sx234d(self.addr));
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x00159170, mugen-1 0x0015f5f8, mugen-2 0x0015ac08, eigou-1 0x00161678, eigou-2 0x00160028; cluster C01534
// CSysDialog::vfn_1 (deleting destructor): the class vtables, the scene nodes released, then the task base.
uint64_t CSysDialog_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_SysDialogA_t234, kData_Vtbl_SysDialogB_t234, kData_Vtbl_SysDialogC_t234);
        Game_ReleaseSceneNodes_C01526(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x00169e68, mugen-1 0x00174898, mugen-2 0x0016b908, eigou-1 0x00178558, eigou-2 0x001753b8; cluster C01831
// CSLGEffectFlip::vfn_1 (deleting destructor): the class vtables; when the word +0x160 is set the slot header is
// cleared; then CObjBase, and self is freed when bit 0 of flags is set. Without the free v0 is 0.
uint64_t CSLGEffectFlip_vfn_1(gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x20u);
    saveFrame234d(frame);
    const uint32_t held = load<uint32_t>(self.addr + 0x160u);
    storeVtables234(self.addr, kData_Vtbl_SlgEffectFlipA_t234, kData_Vtbl_SlgEffectFlipB_t234,
                    kData_Vtbl_SlgEffectFlipC_t234);
    if (held != 0u)
        Axl_SetSlotHeader(0u, 0u);
    (void)CObjBase_vfn_1(self, 0u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
// orig mugen-1 0x001e1d78, eigou-1 0x001ebcb8, eigou-2 0x001e2958; cluster C03196
// CSlgAdvanced::vfn_1 (deleting destructor): the class vtables, the CG nodes released, then the task base.
uint64_t CSlgAdvanced_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_SlgAdvancedA_t234, kData_Vtbl_SlgAdvancedB_t234, kData_Vtbl_SlgAdvancedC_t234);
        Game_ReleaseAllCgNodes_C03188(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}
#endif

// orig zettai 0x001d2c80, mugen-1 0x001eaeb0, mugen-2 0x001d4720, eigou-1 0x001f4ea0, eigou-2 0x001eba90; cluster C03342
// AdvMode::CPlaceBoard::vfn_1 (deleting destructor): the class vtables, the resource slots released, then the task base.
uint64_t AdvMode_CPlaceBoard_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_PlaceBoardA_t234, kData_Vtbl_PlaceBoardB_t234, kData_Vtbl_PlaceBoardC_t234);
        Game_ReleaseResourceSlots_C03337(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x001ddc58, mugen-1 0x001f6130, mugen-2 0x001df700, eigou-1 0x00200580, eigou-2 0x001f6d10; cluster C03576
// AdvMode::CFaceWin::vfn_1 (deleting destructor): the class vtables, the texture and node (mugen-1 and eigou: the node pair) released, then the task base.
uint64_t AdvMode_CFaceWin_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_FaceWinA_t234, kData_Vtbl_FaceWinB_t234, kData_Vtbl_FaceWinC_t234);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_ReleaseTextureAndNode_C07212(self);
#else
        Game_ReleaseNodePair_C03582(self);
#endif
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x001e0b60, mugen-1 0x001f91c8, mugen-2 0x001e2608, eigou-1 0x00203930, eigou-2 0x001f9da8; cluster C03602
// AdvMode::CMsgWin::vfn_1 (deleting destructor): the class vtables, the scene objects released, then the task base.
uint64_t AdvMode_CMsgWin_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_MsgWinA_t234, kData_Vtbl_MsgWinB_t234, kData_Vtbl_MsgWinC_t234);
        Game_ReleaseSceneObjects_C03605(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x001e3d90, mugen-1 0x001fc3b0, mugen-2 0x001e5838, eigou-1 0x00206be8, eigou-2 0x001fcf90; cluster C03653
// AdvMode::CLogWin::vfn_1 (deleting destructor): the class vtables, the event slots released, then the task base.
uint64_t AdvMode_CLogWin_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_LogWinA_t234, kData_Vtbl_LogWinB_t234, kData_Vtbl_LogWinC_t234);
        Game_ReleaseEventSlots_C03640(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x001e4678, mugen-1 0x001fcc98, mugen-2 0x001e6120, eigou-1 0x002074d0, eigou-2 0x001fd878; cluster C03668
// AdvMode::CRmbInfoWin::vfn_1 (deleting destructor): the class vtables, the info window node released, then the task base.
uint64_t AdvMode_CRmbInfoWin_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_RmbInfoWinA_t234, kData_Vtbl_RmbInfoWinB_t234, kData_Vtbl_RmbInfoWinC_t234);
        Game_ReleaseInfoWinNode_C03669(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x001ff0c0, mugen-1 0x00218760, mugen-2 0x00200b68, eigou-1 0x00225360, eigou-2 0x002197d0; cluster C04072
// AdvMode::CSimViewer::vfn_1 (deleting destructor): the class vtables, the node +0x4c released, then the task base.
uint64_t AdvMode_CSimViewer_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_SimViewerA_t234, kData_Vtbl_SimViewerB_t234, kData_Vtbl_SimViewerC_t234);
        Game_ReleaseNode4C_C04073(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}

// orig zettai 0x00203698, mugen-1 0x0021cdc8, mugen-2 0x00205140, eigou-1 0x00229a80, eigou-2 0x0021de38; cluster C04156
// AdvMode::CRmbPhase::vfn_1 (deleting destructor): the class vtables, the phase released, then the task base.
uint64_t AdvMode_CRmbPhase_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveFrame234d(frame);
        storeVtables234(self.addr, kData_Vtbl_RmbPhaseA_t234, kData_Vtbl_RmbPhaseB_t234, kData_Vtbl_RmbPhaseC_t234);
        Game_ReleaseRmbPhase_C04157(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finish234(self, flags, base);
}
GA2_END_DISC_NS
