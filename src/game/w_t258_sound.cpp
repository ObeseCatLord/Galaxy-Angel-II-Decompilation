// Scene state and BGM stop commands.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x14fb30, mugen-1 0x153520, mugen-2 0x150398, eigou-1 0x155078, eigou-2 0x154138; cluster C01334
// Set the scene's first word to 7 and stop the music over 0.5 seconds.
void Game_SetScene7AndFadeBgm_C01334(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    store<uint32_t>(self.addr, 7u);
    const gptr<void> bgm(load<uint32_t>(kData_Ptr_Bgm_t238));
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(bgm, 0.5f);
#else
    Common_BgmMgrStop_C00705(bgm, 0.5f);
#endif
}

// orig zettai 0x14fac0, mugen-2 0x150328; cluster C06768
// Set the second object's bit 30, clear the other object's bit 12, clear +0x90 and start clip 11.
#if GA2_FAMILY_IS(A)
uint32_t Game_SetSceneObjects_C06768(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const gptr<void> mgr(load<uint32_t>(self.addr + 4u));
    const gptr<void> obj(load<uint32_t>(self.addr + 0x10cu));
    (void)Cg_SetBit30(mgr, obj, 1);
    const uint32_t nextMgr = load<uint32_t>(self.addr + 4u);
    const uint32_t state = load<uint32_t>(self.addr + 0xcu);
    (void)Unknown_C00592(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(nextMgr))),
                         static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(state))), 0u);
    store<uint32_t>(self.addr + 0x90u, 0u);
    return static_cast<uint32_t>(Common_C00842(11));
}

#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x1bd490, mugen-2 0x1bef30; cluster C07158
// Stop the BGM immediately and return zero.
uint64_t Game_StopBgmNow_C07158()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const gptr<void> bgm(load<uint32_t>(kData_Ptr_Bgm_t238));
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(bgm, 0.0f);
#else
    Common_BgmMgrStop_C00705(bgm, 0.0f);
#endif
    return 0u;
}
#endif
GA2_END_DISC_NS
