// Scene configuration setters and their draw and music commands.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx258(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x13e740, mugen-1 0x140728, mugen-2 0x13f2f0, eigou-1 0x140338, eigou-2 0x141558; cluster C01053
// CConfigWin0::vfn_3 (vtable): change the selection, clear +0x14 and call the scene switch.
void CConfigWin0_vfn_3(gptr<void> self, uint64_t selection)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (sx258(load<uint32_t>(self.addr + 0x1cu)) == selection)
        return;
    store<uint32_t>(self.addr + 0x1cu, static_cast<uint32_t>(selection));
    store<uint32_t>(self.addr + 0x14u, 0u);
#if GA2_FAMILY_IS(A)
    Game_SwitchSceneBgm_C06729(self);
#else
    ReturnImmediately_C01058();
#endif
}

// orig zettai 0x13efe8, mugen-1 0x140d58, mugen-2 0x13fb98, eigou-1 0x140968, eigou-2 0x141b88; cluster C01075
// CConfigWin2::vfn_3 (vtable): the switch call occurs only on the three later discs.
void CConfigWin2_vfn_3(gptr<void> self, uint64_t selection)
{
#if !GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
#endif
    if (sx258(load<uint32_t>(self.addr + 0x1cu)) == selection)
        return;
    store<uint32_t>(self.addr + 0x1cu, static_cast<uint32_t>(selection));
    store<uint32_t>(self.addr + 0x14u, 0u);
#if !GA2_FAMILY_IS(A)
    Game_SwitchSceneBgm_C01080(self);
#endif
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1410e8, eigou-1 0x140cf8, eigou-2 0x141f18; cluster C01085
// CConfigWin3::vfn_3 (vtable): change the selection and switch the scene music.
void CConfigWin3_vfn_3(gptr<void> self, uint64_t selection)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (sx258(load<uint32_t>(self.addr + 0x1cu)) == selection)
        return;
    store<uint32_t>(self.addr + 0x1cu, static_cast<uint32_t>(selection));
    store<uint32_t>(self.addr + 0x14u, 0u);
    Game_SwitchSceneBgm_C01090(self);
}
#endif

// orig zettai 0x13f0a0, mugen-1 0x1412e0, mugen-2 0x13fc50, eigou-1 0x140ef0, eigou-2 0x142110; cluster C01093
// CScene_Config::vfn_3 (vtable): draw the list at the first word of the configuration singleton.
void CScene_Config_vfn_3()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t object = load<uint32_t>(kData_Ptr_Array_2bceac);
    if (object != 0u)
        Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(object)));
}
GA2_END_DISC_NS
