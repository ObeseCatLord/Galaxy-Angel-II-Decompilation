#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t sceneSlots[]{0u,0x2f01e8u,0u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t settingsOffsets[]{0u,0x9d85u,0u,0xae98u,0x9d89u};
}

// orig mugen-1 0x13f158, eigou-1 0x13ed68, eigou-2 0x13ff88; cluster C01039
// Dispatch the config window's completion mode and apply the second scene settings for choice 31.
void CConfigWin3_vfn_8(gptr<void> self, gptr<void> other, int64_t mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kRa);

    const uint32_t p=self.addr;
    if(load<uint32_t>(p+0x08u)==0u) return;
    const uint32_t first=static_cast<uint32_t>(Game_GetWord_C01540(other));
    if(mode==0) {
        if(Game_GetWord1F0(other)!=0u) {
            store<uint32_t>(p+0x08u,0u);
            return;
        }
        if(first==0x1eu) {
            store<uint32_t>(p+0x0cu,2u);
        } else if(first!=0x1fu) {
            store<uint32_t>(p+0x08u,0u);
            return;
        } else {
            const uint32_t slot=sceneSlots[GA2_DISC];
            uint32_t scene=load<uint32_t>(slot);
            uint32_t data;
            if(scene!=0u) {
                data=load<uint32_t>(scene+0x1cu);
            } else {
                scene=C00059(0x20u).addr;
                Game_InitGalaxyScene_C00986(gptr<void>(scene));
                store<uint32_t>(slot,scene);
                data=load<uint32_t>(scene+0x1cu);
            }
            const gptr<const uint8_t> settings(data+settingsOffsets[GA2_DISC]);
            Game_C01568(gptr<void>(settings.addr));
            Game_ApplySoundSettings_C01559(settings);
            Game_CopyOmakeSceneSettings2_C01089(self);
            Game_UpdateGroupReferences5_C01042(self);
        }
    } else if(mode!=1) {
        return;
    }
    store<uint32_t>(p+0x08u,0u);
}
#endif
GA2_END_DISC_NS
