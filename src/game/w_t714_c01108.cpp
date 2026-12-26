#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig eigou-1 0x142b60; cluster C01108
// COmakeChapterSelectPage vtable slot 7 starts or releases the chapter scene.
void C01108(gptr<void> self)
{
    const uint32_t s=self.addr;
    auto ptr=[](uint32_t slot){return gptr<void>(load<uint32_t>(slot));};
    {
        ::ga2::GuestFrame f(0x20u);
        w114::save(f,0u,w114::kS0);
        w114::save(f,8u,w114::kS1);
        w114::save(f,16u,w114::kRa);
        store<float>(f.addr()+24u,::ga2::g_env.ctx->f[20]);
        if(load<uint32_t>(s+12u)){
            C01105(self);
            Cg_Start(0.0f,ptr(s+4u),ptr(s+0x14u),1);
            int32_t index=load<int32_t>(s+0xd4u);
            if(index>=0){
                Game_SwitchBgmAtFullVolume_C00695(ptr(0x2e0e70u),index,1u,0.5f,0.0f);
                Common_SetTailVolumeBoth_C00701(ptr(0x2e0e70u),load<int32_t>(s+0xd8u),0.0f);
            }
        }else{
            Cg_Start(0.0f,ptr(s+4u),ptr(s+0x14u),2);
            Cg_Start(0.0f,ptr(s+4u),ptr(s+0x18u),2);
            if(load<int32_t>(s+0xd4u)>=0)
                Common_BgmMgrStop_C00705(ptr(0x2e0e70u),0.5f);
            Game_UpdateReferencesAndColors_C01109(self);
            Game_ReleaseOmakeSceneNodes_C01106(self);
            return;
        }
    }
    Game_UpdateReferencesAndColors_C01109(self);
}
GA2_END_DISC_NS
#endif
