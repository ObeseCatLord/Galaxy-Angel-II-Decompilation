// Timed scene fade and release.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x13c1d0, mugen-1 0x13d2b8, mugen-2 0x13cd68, eigou-2 0x13e140; cluster C06724
// Advance the exit timer and finish the fade once the sound and blend are idle.
void C06724(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    store<float>(frame.addr()+0x20,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t address; ~Restore() { ::ga2::g_env.ctx->f[20]=load<float>(address); } } restore{frame.addr()+0x20};
    ::ga2::g_env.ctx->f[20]=dt;
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
    constexpr uint32_t bgms[]{0x2b68f0,0x2d2df0,0x2b83f0,0,0x2d3e70};
    constexpr uint32_t fades[]{0x2b68f4,0x2d2df4,0x2b83f4,0,0x2d3e74};
    const uint32_t frameworkSlot=frameworks[GA2_DISC];
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if(!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot,framework);
    }
    const auto element=Common_ElementAddr50(gptr<void>(framework),0);
    constexpr uint32_t timer=GA2_DISC_IS(ZETTAI)?0x4c:GA2_DISC_IS(MUGEN_2)?0x50:0x88;
    constexpr uint32_t state=GA2_FAMILY_IS(A)?0x6c:0xa4;
    constexpr uint32_t object=GA2_FAMILY_IS(A)?0x1a0:0x1dc;
    const float elapsed=load<float>(self.addr+timer)+dt;
    store<float>(self.addr+timer,elapsed);
    const uint32_t mode=load<uint32_t>(self.addr+state);
    if(!mode) {
        if(!(10.f<=elapsed) && !Common_AnyChildVfn10_C00347(element,0x800) && !Common_AnyChildVfn10_C00347(element,0x20)) return;
        Common_SetBlendDefault(gptr<void>(load<uint32_t>(fades[GA2_DISC])),2,0);
        const auto bgm=gptr<void>(load<uint32_t>(bgms[GA2_DISC]));
#if GA2_DISC_IS(ZETTAI)
        if(Common_GetNotSignBit7840_C06707(bgm)) Game_FadeOutBgm_C06709(bgm,0.5f);
#else
        if(Common_WordTailNonNegative(bgm)) Common_BgmMgrStop_C00705(bgm,0.5f);
#endif
        store<uint32_t>(self.addr+state,load<uint32_t>(self.addr+state)+1);
    } else if(mode==1) {
        if(Common_HasWord4(gptr<void>(load<uint32_t>(fades[GA2_DISC])))) return;
        const auto bgm=gptr<void>(load<uint32_t>(bgms[GA2_DISC]));
#if GA2_DISC_IS(ZETTAI)
        if(Common_GetNotSignBit7840_C06707(bgm)) return;
#else
        if(Common_WordTailNonNegative(bgm)) return;
#endif
        Common_InitFade(gptr<void>(load<uint32_t>(fades[GA2_DISC])));
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0xc)),gptr<void>(load<uint32_t>(self.addr+object)),0);
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(self.addr+0xc)),gptr<void>(load<uint32_t>(self.addr+object)));
        store<uint32_t>(self.addr+object,0);
        C01012(self);
    }
}
#endif
GA2_END_DISC_NS
