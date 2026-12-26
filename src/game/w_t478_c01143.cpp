#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t bgmSlots[]{0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t valueOff=0x60u;
#else
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t valueOff=0x104u;
#else
constexpr uint32_t valueOff=0xe4u;
#endif
#endif
struct RestoreF20 {
    uint32_t sp;
    ~RestoreF20() { ::ga2::g_env.ctx->f[20]=load<float>(sp+
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        0x10u
#else
        0x18u
#endif
    ); }
};
}

// orig zettai 0x1449d8, mugen-1 0x1474a8, mugen-2 0x1452f8, eigou-1 0x148300, eigou-2 0x147fe0; cluster C01143
// Start or stop the score page animation, update its rows and route the corresponding music and selection state.
void COmakeScoreAttackPage_vfn_7(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kRa);
    store<float>(frame.addr()+0x10u,::ga2::g_env.ctx->f[20]);
#else
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kRa);
    store<float>(frame.addr()+0x18u,::ga2::g_env.ctx->f[20]);
#endif
    RestoreF20 restore{frame.addr()};
    const uint32_t s=self.addr;
    const uint32_t state=load<uint32_t>(s+0x0cu);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t cgObjectOff=0x1cu;
#else
    constexpr uint32_t cgObjectOff=0x18u;
#endif
    ::ga2::g_env.ctx->f[20]=0.0f;
    (void)Cg_Start(0.0f,gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+cgObjectOff)),state==0u?2:1);
    Game_FillScaleRows_C01146(self);
    const float value=state==0u?0.0f:-load<float>(s+valueOff);
    (void)Game_SetEntryFloatAndUpdate_C01219(self,value);
    const int32_t index=load<int32_t>(s+0x14u);
    if(state==0u) {
        if(index>=0) {
#if GA2_DISC_IS(ZETTAI)
            Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(bgmSlots[GA2_DISC])),0.5f);
#else
            Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(bgmSlots[GA2_DISC])),0.5f);
#endif
        }
    } else if(index>=0) {
        (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(bgmSlots[GA2_DISC])),
            static_cast<int64_t>(index),1u,0.5f,0.0f);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // The original reloads the BGM manager slot after C00695.
        Common_SetTailVolumeBoth_C00701(gptr<void>(load<uint32_t>(bgmSlots[GA2_DISC])),
            static_cast<int32_t>(load<uint32_t>(s+0x18u)),0.0f);
#endif
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    C06757(self);
#else
    Game_RefreshSceneSelection_C01144(self);
#endif
}
#endif
GA2_END_DISC_NS
