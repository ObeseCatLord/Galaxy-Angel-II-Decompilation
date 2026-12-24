// Update the texture view's loading state and scroll position.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <algorithm>
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace { uint64_t signedWord383(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); } }

// orig zettai 0x140ad8, mugen-1 0x142df8, mugen-2 0x141518, eigou-1 0x143e50, eigou-2 0x143a58; cluster C01119
void C01119(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,31);
    auto *ctx=::ga2::g_env.ctx;
    struct Saved {
        decltype(ctx) context;
        uint32_t sp;
        ~Saved() { for(unsigned i=0;i<4;++i) context->f[20+i]=std::bit_cast<float>(load<uint32_t>(sp+0x30+8*i)); }
    } saved{ctx,frame.addr()};
    for(unsigned i=0;i<4;++i) store<uint32_t>(frame.addr()+0x30+8*i,std::bit_cast<uint32_t>(ctx->f[20+i]));
    const uint32_t p=self.addr;
    const float duration=load<float>(p+0x4c);
    float elapsed=load<float>(p+0x50);
    if(elapsed<duration) {
        elapsed+=dt;
        store<float>(p+0x50,elapsed);
        if(duration<=elapsed) store<float>(p+0x50,duration);
    }
    const int32_t state=load<int32_t>(p);
    if(state==1) {
        if(Game_LoadCachedSceneTexture_C01118(self,gptr<const char>(p+0x24),signedWord383(p+4),frame.ptr<gptr<void>>(0))) {
            store<uint32_t>(p,2); store<uint32_t>(p+0x44,load<uint32_t>(frame.addr()));
            store<uint32_t>(p+0x50,0); store<uint32_t>(p+0x54,0); store<uint32_t>(p+0x58,0);
        }
        return;
    }
    if(state==3) {
        if(load<float>(p+0x50)==duration) {
            store<uint32_t>(p,0);
            Common_ReleasePoolNode_C00195(signedWord383(load<uint32_t>(p+0x48)));
            store<uint32_t>(p+0x48,0);
        }
        return;
    }
    if(state!=2) return;
    if(load<float>(p+0x50)==duration && load<uint32_t>(p+0x48)) {
        Common_ReleasePoolNode_C00195(signedWord383(load<uint32_t>(p+0x48)));
        store<uint32_t>(p+0x48,0);
    }
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    const uint32_t slot=frameworks[GA2_DISC];
    uint32_t framework=load<uint32_t>(slot);
    if(!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(slot,framework);
    }
    const auto controls=Common_ElementAddr50(gptr<void>(framework),0);
    const auto texture=gptr<void>(load<uint32_t>(p+0x44));
    ctx->f[23]=640.f-static_cast<float>(Axl_GetU16_54(texture));
    ctx->f[22]=480.f-static_cast<float>(Axl_GetU16_56(gptr<void>(load<uint32_t>(p+0x44))));
    if(Common_AnyChildSlot8_C00346(controls,0x1000))
        store<float>(p+0x58,load<float>(p+0x58)+4.f);
    else if(Common_AnyChildSlot8_C00346(controls,0x4000))
        store<float>(p+0x58,load<float>(p+0x58)-4.f);
    if(Common_AnyChildSlot8_C00346(controls,0x8000))
        store<float>(p+0x54,load<float>(p+0x54)+4.f);
    else if(Common_AnyChildSlot8_C00346(controls,0x2000))
        store<float>(p+0x54,load<float>(p+0x54)-4.f);
    ctx->f[20]=std::bit_cast<float>(0x3e4cccccu); ctx->f[21]=8.f;
    const auto x=Common_BroadcastSlot40_C00353(controls,6);
    const float dx=Common_RampAroundCentre(static_cast<int32_t>(x),40,16,ctx->f[20],ctx->f[21]);
    store<float>(p+0x54,load<float>(p+0x54)-dx);
    const auto y=Common_BroadcastSlot40_C00353(controls,7);
    const float dy=Common_RampAroundCentre(static_cast<int32_t>(y),40,16,ctx->f[20],ctx->f[21]);
    const float py=load<float>(p+0x58)-dy;
    store<float>(p+0x58,py);
    store<float>(p+0x54,std::max(std::min(load<float>(p+0x54),0.f),ctx->f[23]));
    store<float>(p+0x58,std::max(std::min(py,0.f),ctx->f[22]));
}
GA2_END_DISC_NS
