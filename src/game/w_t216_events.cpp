// t216: the set-up of two event-mode full-screen rectangles, and the step that stops the music of an adventure event.
// Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001e8180, mugen-1 0x00200860, mugen-2 0x001e9c28, eigou-1 0x0020b250, eigou-2 0x00201460; cluster C03734
// Sets self up on the manager: a hidden 640 x 480 white rectangle (priority 0x708), +8 = 0 and +0xc = 100.0. Frame 0x20:
// s0 at +0, s1 at +8, ra at +0x10.
void Game_InitEventFlashRect_C03734(gptr<void> self, gptr<void> manager)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr;
    store<uint32_t>(object, manager.addr);
    const gptr<void> rect = Common_AddDisplayRect_C00582(manager, 0x80ffffffu, 0x708u, 0.0f, 0.0f, 640.0f, 480.0f);
    store<uint32_t>(object + 4u, rect.addr);
    (void)Cg_SetVisible(manager, rect, 0);
    store<uint32_t>(object + 8u, 0u);
    store<float>(object + 0xcu, 100.0f);
}

// orig zettai 0x001e83d0, mugen-1 0x00200ab0, mugen-2 0x001e9e78, eigou-1 0x0020b4f0, eigou-2 0x002016b0; cluster C03741
// As above with more state words and priority 0x76c. Frame 0x20.
void Game_InitEventFadeRect_C03741(gptr<void> self, gptr<void> manager)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr;
    store<uint32_t>(object + 8u, 0xff000000u);
    store<float>(object + 0x18u, 100.0f);
    store<float>(object + 0x14u, 100.0f);
    store<uint32_t>(object, manager.addr);
    store<uint32_t>(object + 0x10u, 0x76cu);
    store<uint32_t>(object + 0xcu, 0u);
    const gptr<void> rect = Common_AddDisplayRect_C00582(manager, 0x80ffffffu, 0x76cu, 0.0f, 0.0f, 640.0f, 480.0f);
    store<uint32_t>(object + 4u, rect.addr);
    (void)Cg_SetVisible(manager, rect, 0);
}

// orig zettai 0x001f7ee8, mugen-1 0x00211498, mugen-2 0x001f9990, eigou-1 0x0021db30, eigou-2 0x002121f8; cluster C03945
// With bit 6 of +4 set: once the scene's node accepts, the record at +0x18 and the music are faded over 0.5 and the bit
// cleared. Otherwise, when the music is idle and the record at +0x18 is finished, the material named at +0x80 / +0x84
// is set. Frame 0x20: s0 at +0, ra at +8, f20 at +0x10.
void Game_StopEventBgm_C03945(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kName = 0x80u;
#else
    constexpr uint32_t kName = 0x84u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
    const uint32_t object = self.addr;
    if ((load<uint32_t>(object + 4u) & 0x40u) != 0u)
    {
        const uint32_t scene = load<uint32_t>(kData_Ptr_SceneRoot_t216);
        const uint32_t node = load<uint32_t>(load<uint32_t>(scene + 0xcu));
        if (Game_RaHandleNodeNearFloat_C03867(gptr<void>(node)) == 0u)
            return;
        Game_InitFourWordFloatRecord_C04182(gptr<void>(load<uint32_t>(object + 0x18u)), 0u, 0.5f);
        const gptr<void> manager(load<uint32_t>(kData_Ptr_BgmMgr_t216));
#if GA2_DISC_IS(ZETTAI)
        Game_FadeOutBgm_C06709(manager, 0.5f);
#else
        Common_BgmMgrStop_C00705(manager, 0.5f);
#endif
        store<uint32_t>(object + 4u, load<uint32_t>(object + 4u) & 0xffffffbfu);
        return;
    }
    const gptr<void> manager(load<uint32_t>(kData_Ptr_BgmMgr_t216));
#if GA2_DISC_IS(ZETTAI)
    if (Common_GetNotSignBit7840_C06707(manager) != 0u)
#else
    if (Common_WordTailNonNegative(manager) != 0u)
#endif
        return;
    if (Game_GetFlagBit0UnlessWordNegative_C04184(gptr<void>(load<uint32_t>(object + 0x18u))) == 0u)
        return;
    const uint64_t name = static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(object + kName)));
    (void)Game_SetMaterialName_C04057(gptr<void>(load<uint32_t>(kData_Ptr_StateOwner_t216)), 1u, 0u, name);
}
GA2_END_DISC_NS
