// t230: the destructors (vtable slot 1) of three adventure task classes; the class names are the programs' RTTI names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline void vtables230(uint32_t s, uint32_t a, uint32_t b, uint32_t c)
    {
        at<uint32_t>(s + 8u) = a;
        at<uint32_t>(s + 0x24u) = b;
        at<uint32_t>(s + 0x2cu) = c;
    }
}

// orig zettai 0x001cef90, mugen-1 0x001e6a98, mugen-2 0x001d0a30, eigou-1 0x001f09e8, eigou-2 0x001e7678; cluster C03286
// AdvMode::CBalloonWin destructor. The CG nodes at self+0x4c and the four (six on Eigou 1) at self+0x50 are released to the
// manager self+0x48, then the 26 (30) pool nodes at self+0x60 (0x68). v0: 0, or C00060's result when flags bit 0 is set
// (a tail call). Frame 0x30: s0..s3 +0, ra +0x20.
uint64_t AdvMode_CBalloonWin_vfn_1(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNodes = 6u, kPoolAt = 0x68u, kPoolNodes = 30u;
#else
    constexpr uint32_t kNodes = 4u, kPoolAt = 0x60u, kPoolNodes = 26u;
#endif
    const uint32_t s = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
        vtables230(s, kData_Vt_BalloonA_t230, kData_Vt_BalloonB_t230, kData_Vt_BalloonC_t230);
        Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(s + 0x48u)), gptr<void>(at<uint32_t>(s + 0x4cu)));
        at<uint32_t>(s + 0x4cu) = 0u;
        for (uint32_t i = 0; i < kNodes; ++i)
        {
            const uint32_t slot = s + 0x50u + 4u * i;
            const uint32_t node = at<uint32_t>(slot);
            Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(s + 0x48u)), gptr<void>(node));
            at<uint32_t>(slot) = 0u;
        }
        for (uint32_t i = 0; i < kPoolNodes; ++i)
        {
            const uint32_t slot = s + kPoolAt + 4u * i;
            const uint32_t node = at<uint32_t>(slot);
            Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node))));
            at<uint32_t>(slot) = 0u;
        }
        (void)CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) == 0u)
        return 0u;
    return C00060(self);
}

// orig zettai 0x001d8c50, mugen-1 0x001f12f0, mugen-2 0x001da6f8, eigou-1 0x001fb628, eigou-2 0x001f1ed0; cluster C03483
// AdvMode::CAdvEffectMgr destructor. The effects are cleared (C03485), the two arrays self+0x1a0 and self+0x190 released.
// The original walks the first array in 0x100 byte steps up to self+0x1a4 and does nothing there; the walk is left out.
// Frame 0x30: the two array pointers +0 and +4, s0 +0x10, s1 +0x18, ra +0x20. v0 as C03286.
uint64_t AdvMode_CAdvEffectMgr_vfn_1(gptr<void> self, uint32_t flags)
{
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    vtables230(s, kData_Vt_EffectMgrA_t230, kData_Vt_EffectMgrB_t230, kData_Vt_EffectMgrC_t230);
    Game_ClearAdvEffects_C03485(self);
    const uint32_t first = at<uint32_t>(s + 0x1a0u);
    at<uint32_t>(sp) = first;
    if (first != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default_t230), gptr<void>(first), kData_Str_EffectMgrFile_t230, 0x86u);
    const uint32_t second = at<uint32_t>(s + 0x190u);
    at<uint32_t>(sp + 4u) = second;
    if (second != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default_t230), gptr<void>(second), kData_Str_EffectMgrFile_t230, 0x86u);
    (void)CTaskBase_vfn_1(self, 0u);
    if ((flags & 1u) == 0u)
        return 0u;
    return C00060(self);
}

// orig zettai 0x001ff610, mugen-1 0x00218cb0, mugen-2 0x002010b8, eigou-1 0x002258b0, eigou-2 0x00219d20; cluster C04085
// AdvMode::CVarMenu destructor. The records are released (C04087), then the array self+0x58 (walked in 0x20 byte steps to
// self+0x5c without effect, left out), the base class words put back and the task destroyed. Frame 0x30: the array
// pointer +0, s0 +0x10, s1 +0x18, ra +0x20. v0 as C03286.
uint64_t AdvMode_CVarMenu_vfn_1(gptr<void> self, uint32_t flags)
{
    const uint32_t s = self.addr;
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    vtables230(s, kData_Vt_VarMenuA_t230, kData_Vt_VarMenuB_t230, kData_Vt_VarMenuC_t230);
    Game_ReleaseRecordList_C04087(self);
    const uint32_t array = at<uint32_t>(s + 0x58u);
    at<uint32_t>(sp) = array;
    if (array != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default_t230), gptr<void>(array), kData_Str_VarMenuFile_t230, 0x86u);
    vtables230(s, kData_Vt_VarMenuBaseA_t230, kData_Vt_VarMenuBaseB_t230, kData_Vt_VarMenuBaseC_t230);
    (void)CTaskBase_vfn_1(self, 0u);
    if ((flags & 1u) == 0u)
        return 0u;
    return C00060(self);
}
GA2_END_DISC_NS
