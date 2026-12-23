// t213: deleting destructors of the menu, adventure and scene-delegate classes, and one static-init wrapper.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t213.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // The three vtable words of a task-derived class.
    void storeVtables213(uint32_t self, uint32_t first, uint32_t second, uint32_t third)
    {
        ::ga2::store<uint32_t>(self + 8u, first);
        ::ga2::store<uint32_t>(self + 0x24u, second);
        ::ga2::store<uint32_t>(self + 0x2cu, third);
    }

    void saveDtorFrame213(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
    }

    // The task base destructor without the release, and the release (a tail call, so after the frame) when bit 0 of
    // flags is set. Without it v0 is what the base destructor left.
    uint64_t finishDtor213(gptr<void> self, uint32_t flags, uint64_t base)
    {
        if ((flags & 1u) != 0u)
            return C00060(self);
        return base;
    }
}

// orig zettai 0x00157448, mugen-1 0x0015d508, mugen-2 0x00158ee0, eigou-1 0x0015f568, eigou-2 0x0015df38; cluster C01480
// CSnapMenu::vfn_1 (deleting destructor): the class vtables, the scene textures released, then the task base.
uint64_t CSnapMenu_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        storeVtables213(self.addr, kData_Vtbl_SnapMenuA_t213, kData_Vtbl_SnapMenuB_t213, kData_Vtbl_SnapMenuC_t213);
        Game_ReleaseSceneTextures_C01473(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

// orig zettai 0x001d58e8, mugen-1 0x001edb28, mugen-2 0x001d7390, eigou-1 0x001f7bd8, eigou-2 0x001ee708; cluster C03382
// AdvMode::CBgMgr::vfn_1 (deleting destructor): the class vtables, the background models released, then the task base.
uint64_t AdvMode_CBgMgr_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        storeVtables213(self.addr, kData_Vtbl_BgMgrA_t213, kData_Vtbl_BgMgrB_t213, kData_Vtbl_BgMgrC_t213);
        Game_ReleaseBgModels_C03370(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

// orig zettai 0x001e5098, mugen-1 0x001fd778, mugen-2 0x001e6b40, eigou-1 0x00207fb0, eigou-2 0x001fe358; cluster C03678
// AdvMode::CEyeCatch::vfn_1 (deleting destructor): the class vtables, then the task base.
uint64_t AdvMode_CEyeCatch_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        storeVtables213(self.addr, kData_Vtbl_EyeCatchA_t213, kData_Vtbl_EyeCatchB_t213, kData_Vtbl_EyeCatchC_t213);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

// orig zettai 0x00202a00, mugen-1 0x0021c0f0, mugen-2 0x002044a8, eigou-1 0x00228da8, eigou-2 0x0021d160; cluster C04135
// AdvMode::CMatPlayMgr::vfn_1 (deleting destructor): the class vtables, the thumbnails and their pool released, then
// the task base.
uint64_t AdvMode_CMatPlayMgr_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        storeVtables213(self.addr, kData_Vtbl_MatPlayMgrA_t213, kData_Vtbl_MatPlayMgrB_t213, kData_Vtbl_MatPlayMgrC_t213);
        Game_ReleaseThumbnailsAndPool_C04136(self);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

// orig zettai 0x002949e0, mugen-1 0x002b0e90, mugen-2 0x002964f0, eigou-1 0x002beed8, eigou-2 0x002b1f10; cluster C06595
// AdvMode::CRamblingPointer::vfn_1 (deleting destructor): the CRamblingObj vtables, then the task base.
uint64_t AdvMode_CRamblingPointer_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        storeVtables213(self.addr, kData_Vtbl_RamblingA_t213, kData_Vtbl_RamblingB_t213, kData_Vtbl_RamblingC_t213);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

// orig zettai 0x001d8100, mugen-1 0x001f0688, mugen-2 0x001d9ba8, eigou-1 0x001fa880, eigou-2 0x001f1268; cluster C03451
// AdvMode::CEventCharaMgr::vfn_1 (deleting destructor): the class vtables, the slot panels and the fixed pool
// released, then the task base.
uint64_t AdvMode_CEventCharaMgr_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        storeVtables213(self.addr, kData_Vtbl_EventCharaA_t213, kData_Vtbl_EventCharaB_t213,
                        kData_Vtbl_EventCharaC_t213);
        Game_ReleaseSlotPanels_C03416(self);
        Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_EventChara_t213));
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

// orig zettai 0x001e7c98, mugen-1 0x00200378, mugen-2 0x001e9740, eigou-1 0x0020ad20, eigou-2 0x00200f78; cluster C03717
// AdvMode::CEventMode::vfn_1 (deleting destructor): the vtable at +0, the event mode scene released; v0 is the
// release's result unless the object is freed.
uint64_t AdvMode_CEventMode_vfn_1(gptr<void> self, uint32_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        ::ga2::store<uint32_t>(self.addr, kData_Vtbl_EventMode_t213);
        result = Game_ReleaseEventModeScene_C03707(self);
    }
    return finishDtor213(self, flags, result);
}

// orig zettai 0x00286868, mugen-1 0x002a26c8, mugen-2 0x00288328, eigou-1 0x002af618, eigou-2 0x002a3748; cluster C06288
// CDelegateTask<CScene_AngelSelect>::vfn_1 (deleting destructor): the task base only.
uint64_t Game_DeleteDelegateTask_C06288(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

// orig zettai 0x00294840, mugen-1 0x002b0cf0, mugen-2 0x00296350, eigou-1 0x002bed38, eigou-2 0x002b1d70; cluster C06591
// CDelegateTask<AdvMode::CEventMode>::vfn_1 (deleting destructor): the task base only.
uint64_t Game_DeleteDelegateTask_C06591(gptr<void> self, uint32_t flags)
{
    uint64_t base;
    {
        ::ga2::GuestFrame frame(0x20u);
        saveDtorFrame213(frame);
        base = CTaskBase_vfn_1(self, 0u);
    }
    return finishDtor213(self, flags, base);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0018bfe8, mugen-2 0x0018da88; cluster C06943
// Global constructor: the static initialization of C02314 with initialize = 1, priority 0xffff.
void Game_GlobalCtor_C06943()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Game_StaticInit_C02314(1u, 0xffffu);
}
#endif
GA2_END_DISC_NS
