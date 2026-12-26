#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneSlot=0x002f01e8u;
constexpr uint32_t sceneBias=0x9d85u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneSlot=0x002fe2e8u;
constexpr uint32_t sceneBias=0xae98u;
#else
constexpr uint32_t sceneSlot=0x002f12a8u;
constexpr uint32_t sceneBias=0x9d89u;
#endif
}
#endif

// orig zettai 0x13ef50, mugen-1 0x13e8b8, mugen-2 0x13fb00, eigou-1 0x13e4c8, eigou-2 0x13f6e8; cluster C01034
// Handle the ConfigWin2 mode result and, on the B-family success code, initialize its scene-backed references.
void CConfigWin2_vfn_8(gptr<void> self, gptr<void> arg, int64_t mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,31u);

    const uint32_t p=self.addr;
    if(load<uint32_t>(p+8u)==0u)
        return;

#if GA2_FAMILY_IS(A)
    const uint32_t first=Game_GetWord1F0(arg);
    if(mode==0) {
        if(Game_GetWord_C01540(arg)==0 && first==0x1eu)
            store<uint32_t>(p+0x0cu,2u);
        store<uint32_t>(p+8u,0u);
        return;
    }
    if(mode==1)
        store<uint32_t>(p+8u,0u);
#else
    const uint32_t first=static_cast<uint32_t>(Game_GetWord_C01540(arg));
    if(mode==0) {
        if(Game_GetWord1F0(arg)!=0u) {
            store<uint32_t>(p+8u,0u);
            return;
        }
        if(first==0x1eu) {
            store<uint32_t>(p+0x0cu,2u);
            store<uint32_t>(p+8u,0u);
            return;
        }
        if(first!=0x1fu) {
            store<uint32_t>(p+8u,0u);
            return;
        }

        // UNVERIFIED: code 0x1f reaches the integrated scene/sound/reference initialization chain.
        uint32_t scene=load<uint32_t>(sceneSlot);
        uint32_t settings=0u;
        if(scene!=0u) {
            settings=load<uint32_t>(scene+0x1cu);
        } else {
            scene=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(sceneSlot,scene);
            settings=load<uint32_t>(scene+0x1cu);
        }
        settings+=sceneBias;
        Game_InitializeSceneBytes_C01567(gptr<void>(settings));
        Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
        Game_ReadSceneDataWords_C01079(self);
        Game_UpdateGroupReferences6_C01037(self);
        store<uint32_t>(p+8u,0u);
        return;
    }
    if(mode==1)
        store<uint32_t>(p+8u,0u);
#endif
}

GA2_END_DISC_NS
#endif
