#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t settingsOffsets[]{0x8b3cu,0x9d85u,0x8b44u,0xae98u,0x9d89u};
}

// orig zettai 0x13c980, mugen-1 0x13db90, mugen-2 0x13d530, eigou-1 0x13d7a0, eigou-2 0x13e9c0; cluster C01027
// Dispatch the config window's completion mode and initialize the shared scene settings for the final choice.
void CConfigWin0_vfn_8(gptr<void> self, gptr<void> other, int64_t mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kRa);

    const uint32_t p=self.addr;
    if (load<uint32_t>(p+0x08u)==0u)
        return;

    const uint32_t first=GA2_FAMILY_IS(A) ? Game_GetWord1F0(other)
                                           : static_cast<uint32_t>(Game_GetWord_C01540(other));
    if (mode==1) {
        store<uint32_t>(p+0x08u,0u);
        return;
    }
    if (mode!=0)
        return;

    if (GA2_FAMILY_IS(A) ? Game_GetWord_C01540(other)!=0 : Game_GetWord1F0(other)!=0u) {
        store<uint32_t>(p+0x08u,0u);
        return;
    }
    if (first==0x1eu) {
        store<uint32_t>(p+0x0cu,2u);
        store<uint32_t>(p+0x08u,0u);
        return;
    }
    if (first!=0x1fu) {
        store<uint32_t>(p+0x08u,0u);
        return;
    }

    const uint32_t slot=sceneSlots[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    uint32_t data;
    if (scene!=0u) {
        // The original's likely-branch delay slot reloads the scene's data pointer.
        data=load<uint32_t>(scene+0x1cu);
    } else {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
        data=load<uint32_t>(scene+0x1cu);
    }
    const gptr<const uint8_t> settings(data+settingsOffsets[GA2_DISC]);
#if GA2_FAMILY_IS(A)
    Game_InitializeSceneSaveBytes_C06786(gptr<void>(settings.addr));
    Game_ApplyDirectSoundSettings_C06783(settings);
#else
    (void)Game_InitByteFields_C01566(gptr<void>(settings.addr));
    Game_ApplySoundSettings_C01559(settings);
#endif
    Game_CopyOmakeSceneSettings_C01057(self);
    Game_UpdateGroupReferences_C01030(self);
    store<uint32_t>(p+0x08u,0u);
}
#endif
GA2_END_DISC_NS
