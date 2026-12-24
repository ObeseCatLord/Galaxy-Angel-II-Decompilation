// t239: deleting destructors of the config windows, the omake pages and the angel select scene: the class vtable word, the
// class's own release, the base class vtable word, and the free when bit 0 of flags is set. Without the free v0 is the base
// vtable address the last store used. Frame 0x20: s0 +0, s1 +8, ra +0x10.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/data_addr_wave_t239.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    template <class Release>
    uint64_t destroy239(gptr<void> self, uint64_t flags, uint32_t offset, uint32_t own, uint32_t base, Release release)
    {
        {
            ::ga2::GuestFrame frame(0x20u);
            w114::save(frame, 0x00u, w114::kS0);
            w114::save(frame, 0x08u, w114::kS1);
            w114::save(frame, 0x10u, w114::kRa);
            at<uint32_t>(self.addr + offset) = own;
            release(self);
            at<uint32_t>(self.addr + offset) = base;
        }
        if ((flags & 1u) != 0u)
            return C00060(self);
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(base)));
    }
}

// orig zettai 0x0013e5e0, mugen-1 0x001405c8, mugen-2 0x0013f190, eigou-1 0x001401d8, eigou-2 0x001413f8; cluster C01050
// CConfigWin0::vfn_1 (deleting destructor), vtable word +0x18, release C01052.
uint64_t CConfigWin0_vfn_1(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 0x18u, kData_Vtbl_ConfigWin0_t239, kData_Vtbl_ConfigWinBase_t239,
                      [](gptr<void> o) { Game_ReleaseSlotObject_C01052(o); });
}

// orig zettai 0x0013e978, mugen-1 0x001408b0, mugen-2 0x0013f528, eigou-1 0x001404c0, eigou-2 0x001416e0; cluster C01060
// CConfigWin1::vfn_1 (deleting destructor), vtable word +0x18, release C01062.
uint64_t CConfigWin1_vfn_1(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 0x18u, kData_Vtbl_ConfigWin1_t239, kData_Vtbl_ConfigWinBase_t239,
                      [](gptr<void> o) { Game_ReleaseSceneNodes_C01062(o); });
}

// orig zettai 0x0013ecb8, mugen-1 0x00140bf8, mugen-2 0x0013f868, eigou-1 0x00140808, eigou-2 0x00141a28; cluster C01072
// CConfigWin2::vfn_1 (deleting destructor), vtable word +0x18, release C06732 (zettai, mugen-2) or C01074.
uint64_t CConfigWin2_vfn_1(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 0x18u, kData_Vtbl_ConfigWin2_t239, kData_Vtbl_ConfigWinBase_t239, [](gptr<void> o) {
#if GA2_FAMILY_IS(A)
        Game_ReleaseNode24_C06732(o);
#else
        Game_ReleaseSlotObject_C01074(o);
#endif
    });
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x00140f88, eigou-1 0x00140b98, eigou-2 0x00141db8; cluster C01082
// CConfigWin3::vfn_1 (deleting destructor), vtable word +0x18, release C01084.
uint64_t CConfigWin3_vfn_1(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 0x18u, kData_Vtbl_ConfigWin3_t239, kData_Vtbl_ConfigWinBase_t239,
                      [](gptr<void> o) { Game_ReleaseSlotObject_C01084(o); });
}
#endif

// orig zettai 0x001466d0, mugen-1 0x00149448, mugen-2 0x00146f38, eigou-1 0x0014a4e0, eigou-2 0x00149fb8; cluster C01162
// COmakeTopPage::vfn_1 (deleting destructor), vtable word +0x10, release C01163.
uint64_t COmakeTopPage_vfn_1(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 0x10u, kData_Vtbl_OmakeTopPage_t239, kData_Vtbl_OmakePageBase_t239,
                      [](gptr<void> o) { Game_ReleaseOmakePage_C01163(o); });
}

// orig zettai 0x00147200, mugen-1 0x0014a038, mugen-2 0x00147aa8, eigou-1 0x0014a9d0, eigou-2 0x0014ac00; cluster C01179
// COmakeBgmPlayer::vfn_1 (deleting destructor), vtable word +0x10, release C06740 (eigou-1 C01180).
uint64_t COmakeBgmPlayer_vfn_1(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 0x10u, kData_Vtbl_OmakeBgmPlayer_t239, kData_Vtbl_OmakePageBase_t239, [](gptr<void> o) {
#if GA2_DISC_IS(EIGOU_1)
        Game_ReleaseBgmPlayer_C01180(o);
#else
        Game_ReleaseSceneNodes_C06740(o);
#endif
    });
}

// orig zettai 0x00147758, mugen-1 0x0014a4d0, mugen-2 0x00148000, eigou-1 0x0014b800, eigou-2 0x0014b098; cluster C01214
// COmakeScoreAttackPage::vfn_1 (deleting destructor), vtable word +0x10, release C01141.
uint64_t COmakeScoreAttackPage_vfn_1(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 0x10u, kData_Vtbl_OmakeScorePage_t239, kData_Vtbl_OmakePageBase_t239,
                      [](gptr<void> o) { Game_ReleaseScorePage_C01141(o); });
}

// orig zettai 0x0014d980, mugen-1 0x00150ea8, mugen-2 0x0014e1e8, eigou-1 0x001527c0, eigou-2 0x00151ac0; cluster C01304
// CScene_AngelSelect::vfn_7 (deleting destructor), vtable word +4, release C01286, then the CScene table.
uint64_t CScene_AngelSelect_vfn_7(gptr<void> self, uint64_t flags)
{
    return destroy239(self, flags, 4u, kData_Vtbl_AngelSelect_t239, kData_Vt_Scene_t232,
                      [](gptr<void> o) { (void)Game_ReleaseHandleObjects_C01286(o); });
}
GA2_END_DISC_NS
