#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
uint32_t game422() { return load<uint32_t>(kData_Ptr_Game_t200); }
uint64_t signed422(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
void copy422(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void normalize422(uint32_t address)
{
    auto v=vu::lqc2(address), length=t35vu::squaredLength(vu::reg(5),v), result=vu::reg(6);
    result=t35vu::normalise(v,length,result);
    vu::set(4,v); vu::set(5,length); vu::set(6,result); vu::sqc2(address,result);
}
void begin422(uint32_t self,uint32_t sp)
{
    store<uint32_t>(self+0x98u,1);
    const uint32_t created=Game_CreateModelObject_C07051(load<uint32_t>(self+0x94u)).addr;
    (void)Common_MoveHandleNodeToList_C00092(gptr<void>(self),load<uint32_t>(created+0x30u));
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+4*i,load<uint32_t>(self+0x6cu+4*i));
    store<float>(sp+0xcu,1.f);
    Game_UpdateModelVoice_C06833(gptr<void>(0x23u),signed422(sp));
}
uint32_t probe422(uint32_t self,uint32_t sp)
{
    uint32_t config=load<uint32_t>(self+0x94u), matrix=load<uint32_t>(config+8u);
    copy422(sp+0x10u,matrix+0x20u);
    config=load<uint32_t>(self+0x94u); matrix=load<uint32_t>(config+8u);
    for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x6cu+4*i,load<uint32_t>(matrix+0x30u+4*i));
    store<float>(sp+0x20u,0.f); store<float>(sp+0x24u,0.f); store<float>(sp+0x28u,1.f); store<float>(sp+0x2cu,0.f);
    t35vu::multiplyRows(sp+0x20u,matrix,sp+0x20u,1);
    const float distance=load<float>(load<uint32_t>(self+0x94u)+0x14u);
    auto v=vu::lqc2(sp+0x20u), factor=t35vu::mfc1Qmtc2(25,distance);
    v=vu::mul<vu::XYZ>(v,v,vu::bc<0>(factor)); vu::set(4,v); vu::set(5,factor); vu::sqc2(sp+0x20u,v);
    for(unsigned i=0;i<3;++i) {
        const float start=load<float>(self+0x6cu+4*i), end=start+load<float>(sp+0x20u+4*i);
        store<float>(sp+0x30u+4*i,start); store<float>(sp+0x40u+4*i,end); store<float>(self+0x78u+4*i,end);
    }
    store<float>(sp+0x3cu,1.f); store<float>(sp+0x4cu,1.f);
    for(uint32_t o=0x50u;o<=0x6cu;o+=4) store<uint32_t>(sp+o,0);
    store<uint32_t>(sp+0x60u,2); store<uint32_t>(sp+0x64u,1);
    if(load<uint32_t>(self+0x88u)) store<uint32_t>(sp+0x50u,load<uint32_t>(load<uint32_t>(self+0x94u)+0x1cu));
    store<uint32_t>(sp+0x54u,load<uint32_t>(load<uint32_t>(self+0x8cu)+0x168u));
    const uint32_t game=game422();
    return load<uint32_t>(game+0x54cu) ? Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp+0x30u))
                                      : Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp+0x30u));
}
void hit422(uint32_t self,uint32_t sp,uint32_t hit)
{
    if(load<uint32_t>(self+0x88u) && load<uint32_t>(game422()+0x54cu)) {
        store<uint32_t>(sp+0x90u,load<uint32_t>(hit+0x168u));
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x94u+4*i,load<uint32_t>(sp+0x50u+4*i));
        store<uint32_t>(sp+0xa0u,0);
        Game_StepUnitEntry_C06808(gptr<void>(game422()),gptr<int32_t>(sp+0x90u));
    }
    store<uint32_t>(self+0x88u,0);
    const uint32_t owner=load<uint32_t>(self+0x8cu), game=game422();
    if(load<uint32_t>(owner+0x168u)!=load<uint32_t>(game+0x544u) || Game_GetWord448(gptr<void>(game))!=5u) {
        const float radius=Game_GetFloatByRange168(gptr<void>(hit))*load<float>(hit+0x7ecu);
        auto end=vu::lqc2(sp+0x40u), start=vu::lqc2(sp+0x30u);
        auto direction=vu::sub<vu::XYZW>(end,end,start);
        vu::set(4,direction); vu::set(5,start); vu::sqc2(sp+0xc0u,direction); normalize422(sp+0xc0u);
        if(Common_RaySphereNearIntersection_C00070(radius,gptr<void>(sp+0xb0u),gptr<const void>(hit+0x180u),gptr<const void>(sp+0x30u),gptr<void>(sp+0xc0u)))
            for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x78u+4*i,load<uint32_t>(sp+0xb0u+4*i));
    } else {
        const uint32_t matrix=load<uint32_t>(load<uint32_t>(self+0x94u)+8u);
        store<float>(sp+0xd0u,0.f); store<float>(sp+0xd4u,0.f); store<float>(sp+0xd8u,1.f); store<float>(sp+0xdcu,0.f);
        t35vu::multiplyRows(sp+0xd0u,matrix,sp+0xd0u,1);
        auto direction=vu::lqc2(sp+0xd0u), factor=t35vu::mfc1Qmtc2(25,load<float>(sp+0x80u));
        direction=vu::mul<vu::XYZ>(direction,direction,vu::bc<0>(factor));
        vu::set(4,direction); vu::set(5,factor); vu::sqc2(sp+0xd0u,direction);
        for(unsigned i=0;i<3;++i) store<float>(self+0x78u+4*i,load<float>(self+0x6cu+4*i)+load<float>(sp+0xd0u+4*i));
    }
    store<uint32_t>(self+0xa0u,0);
}
}

// orig zettai 0x1ae170, mugen-2 0x1afc10; cluster C07043
// Update paired effect models and their timed collision probe.
// UNVERIFIED: allocation and successful probe paths need original comparison.
void C07043(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x120u);
    for(unsigned i=0;i<5;++i) w114::save(frame,0xe0u+8u*i,16u+i);
    w114::save(frame,0x108u,w114::kRa);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x110u,ctx->f[20]);
    struct Restore {uint32_t p; ~Restore(){::ga2::g_env.ctx->f[20]=load<float>(p);}} restore{sp+0x110u};
    ctx->f[20]=dt;
    const uint32_t owner=load<uint32_t>(s+0x8cu);
    if(!load<uint32_t>(owner+0x160u)) return;
    if(!load<uint32_t>(owner+0x338u)) Common_QueueTreeOfWord30_C00090(self);
    if(!load<uint32_t>(s+0x98u)) begin422(s,sp);
    const float remaining=load<float>(s+0x84u)-dt;
    store<float>(s+0x84u,remaining);
    if(remaining<5.f-dt*12.f) {
        store<uint32_t>(s+0x9cu,1);
        if(0.f<=remaining) {
            const uint32_t hit=probe422(s,sp);
            if(hit) hit422(s,sp,hit);
            else if(!load<uint32_t>(s+0xa0u)) store<uint32_t>(s+0xa0u,1);
        }
    }
    uint32_t index=load<uint32_t>(s+0xa0u);
    if(index!=2u) {
        uint32_t model=load<uint32_t>(s+0x64u+4u*index);
        for(unsigned i=0;i<3;++i) store<uint32_t>(model+0x40u+4*i,load<uint32_t>(s+0x78u+4*i));
        EffectModelAnimUpdate(gptr<void>(model),dt);
        index=load<uint32_t>(s+0xa0u); model=load<uint32_t>(s+0x64u+4u*index);
        Common_UpdateObjectFrames(gptr<void>(model));
        index=load<uint32_t>(s+0xa0u);
        if(!index) {
            const float time=load<float>(s+0xa4u)+dt; store<float>(s+0xa4u,time);
            Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x68u)+4u)),time);
        }
        index=load<uint32_t>(s+0xa0u);
        if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u+4u*index)+4u)))) {
            index=load<uint32_t>(s+0xa0u);
            if(!index) {
                ctx->f[20]=0.f;
                Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u)+4u)),0.f);
                index=load<uint32_t>(s+0xa0u);
                Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u+4u*index)+4u)),1);
                store<float>(s+0xa4u,0.f);
            } else if(0.f<=load<float>(s+0x84u)) {
                Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u+4u*index)+4u)),0.f);
                index=load<uint32_t>(s+0xa0u);
                Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64u+4u*index)+4u)),1);
                store<uint32_t>(s+0xa0u,2);
            }
        }
    }
    if(load<float>(s+0x84u)<=0.f) {
        index=load<uint32_t>(s+0xa0u);
        if(!index) { index=1; store<uint32_t>(s+0xa0u,index); }
        if(index==2u || !Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x68u)+4u)))) {
            store<uint32_t>(load<uint32_t>(s+0x8cu)+0x338u,0);
            Common_QueueTreeOfWord30_C00090(self);
        }
    }
}
#endif
GA2_END_DISC_NS
