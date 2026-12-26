// orig zettai 0x1547b0, mugen-1 0x1586c8, mugen-2 0x1550a8, eigou-1 0x15a690, eigou-2 0x159538; cluster C01401
// Process scene-controller input for selection, visibility, playback and one-frame timeline changes.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sxWord01401(uint32_t x){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));}
constexpr uint32_t kFrameworkSlot01401[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kListPath01401[5]={0x2de958u,0x2fb4b8u,0x2e0508u,0x3098a8u,0x2fc8d8u};
void update01401(gptr<void> controller,gptr<void> state,float dt)
{
    const uint32_t p=state.addr;
    bool resetList=false;
    bool skipToggle=false;
    const bool firstInput=Common_AnyChildSlot8_C00346(controller,0x100u)!=0u;
    if(firstInput){
        if(Common_AnyChildVfn10_C00347(controller,0x800u)!=0){
            // This taken branch goes directly to the common list/selection path.
            skipToggle=true;
        } else {
            resetList=Common_AnyChildVfn10_C00347(controller,0x800u)!=0;
        }
    } else {
        resetList=Common_AnyChildVfn10_C00347(controller,0x800u)!=0;
    }
    if(resetList){
        const uint32_t oldObject=load<uint32_t>(p+4u);
        if(oldObject) Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p)),gptr<void>(oldObject));
        store<uint32_t>(p+4u,0u);store<uint32_t>(p+0x18u,0u);
        store<uint32_t>(p+0x14u,0xffffffffu);store<uint32_t>(p+0x1cu,0u);
        Common_StrReadRelease_C00273(gptr<void>(p+8u));
        (void)C00270(gptr<void>(p+8u),gptr<const char>(kListPath01401[GA2_DISC]));
    } else if(!skipToggle){
        if(Common_AnyChildVfn10_C00347(controller,0x100u)!=0)
            store<uint32_t>(p+0x24u,load<uint32_t>(p+0x24u)==0u?1u:0u);
    }
    const uint32_t active=load<uint32_t>(p+0x10u);
    const int32_t selection=load<int32_t>(p+0x14u);
    if(active==0u) return;

    if(selection<0 || Cg_TestVisible(gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)))==0u){
        if(Common_AnyChildSlot30_C00351(controller,0x1000u)!=0u){
            const int32_t last=static_cast<int32_t>(active)-1;
            int32_t next=load<int32_t>(p+0x18u);
            if(next<1) next=last; else --next;
            store<int32_t>(p+0x18u,next);
            ShortB3_C01411(state);
        } else if(Common_AnyChildSlot30_C00351(controller,0x4000u)!=0u){
            int32_t next=load<int32_t>(p+0x18u)+1;
            if(next<static_cast<int32_t>(active)) store<int32_t>(p+0x18u,next);
            else {store<uint32_t>(p+0x18u,0u);ShortB3_C01411(state);}
        }
        if(Common_AnyChildVfn10_C00347(controller,0x20u)!=0){
            store<uint32_t>(p+0x20u,0u);C01409(state);
        } else if(Common_AnyChildVfn10_C00347(controller,0x10u)!=0 ||
                  Common_AnyChildVfn10_C00347(controller,0x08u)!=0 ||
                  Common_AnyChildVfn10_C00347(controller,0x04u)!=0){
            store<uint32_t>(p+0x20u,1u);C01409(state);(void)Unknown_C00595(sxWord01401(load<uint32_t>(p)),sxWord01401(load<uint32_t>(p+4u)));
        }
        Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(p)));
        return;
    }

    const uint32_t mode=load<uint32_t>(p+0x20u);
    int32_t shouldSetTime=static_cast<int32_t>(mode);
    if(Common_AnyChildVfn10_C00347(controller,0x20u)!=0){
        const uint32_t liveMode=load<uint32_t>(p+0x20u);
        if(liveMode==1u){Game_SetCgBitsByTime_C01410(state);store<uint32_t>(p+0x20u,0u);}
        else {if(Cg_TestFlag4(gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)))!=0u)(void)Cg_Start(0.0f,gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)),2);store<uint32_t>(p+0x20u,0u);}
        shouldSetTime=0;
    } else {
        const int32_t pressed=(Common_AnyChildVfn10_C00347(controller,0x10u)!=0 ||
            Common_AnyChildVfn10_C00347(controller,0x08u)!=0 || Common_AnyChildVfn10_C00347(controller,0x04u)!=0)?1:0;
        const uint32_t liveMode=load<uint32_t>(p+0x20u);
        if(pressed && liveMode==0u){(void)Unknown_C00595(sxWord01401(load<uint32_t>(p)),sxWord01401(load<uint32_t>(p+4u)));store<uint32_t>(p+0x20u,1u);shouldSetTime=1;}
        else if(!pressed){if(Common_AnyChildVfn10_C00347(controller,0x40u)!=0)(void)Cg_SetVisible(gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)),0);shouldSetTime=static_cast<int32_t>(load<uint32_t>(p+0x20u));}
    }

    if(shouldSetTime==1){
        const float now=Cg_GetTime(gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)));
        const float end=Cg_GetEndTime(gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)));
        const float step=::ga2::floatFromBits(0x3c888888u);
        const int32_t frame=::ga2::cvtWS(::ga2::fdivS(now,step)+0.5f);
        if(Common_AnyChildSlot28_C00350(controller,8u)!=0u){
            float next=static_cast<float>(frame+1)*step;
            if(end<next) next=end;
            (void)Cg_SetTime(next,gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)));
        } else if(Common_AnyChildSlot28_C00350(controller,4u)!=0u){
            float next=static_cast<float>(frame-1)*step;
            if(next<0.0f) next=0.0f;
            (void)Cg_SetTime(next,gptr<void>(load<uint32_t>(p)),gptr<void>(load<uint32_t>(p+4u)));
        }
    }
    Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(p)));
}
}
void C01401(gptr<void> state,float dt)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,16u);w114::save(frame,0x08u,17u);w114::save(frame,0x10u,18u);w114::save(frame,0x18u,31u);
    auto *ctx=::ga2::g_env.ctx;
    const float f20=ctx->f[20],f21=ctx->f[21],f22=ctx->f[22],f23=ctx->f[23];
    store<float>(frame.addr()+0x20u,f20);store<float>(frame.addr()+0x28u,f21);store<float>(frame.addr()+0x30u,f22);store<float>(frame.addr()+0x38u,f23);
    ctx->f[23]=dt;
    uint32_t framework=load<uint32_t>(kFrameworkSlot01401[GA2_DISC]);
    if(!framework){framework=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(framework));store<uint32_t>(kFrameworkSlot01401[GA2_DISC],framework);}
    const auto input=Common_ElementAddr50(gptr<void>(framework),1);
    update01401(input,state,dt);
    ctx->f[20]=f20;ctx->f[21]=f21;ctx->f[22]=f22;ctx->f[23]=f23;
}
GA2_END_DISC_NS
