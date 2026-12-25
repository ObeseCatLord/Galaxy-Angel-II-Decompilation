#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t slots3019[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t alive3019=GA2_FAMILY_IS(A)?0x364:(GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc);
constexpr uint32_t health3019=GA2_FAMILY_IS(A)?0x1d0:(GA2_DISC_IS(EIGOU_1)?0x208:0x204);
constexpr uint32_t pos3019=GA2_FAMILY_IS(A)?0x180:0x190;
constexpr uint32_t shift3019=GA2_FAMILY_IS(A)?0:0x10;
uint32_t game3019() { return load<uint32_t>(slots3019[GA2_DISC]); }
bool live3019(uint32_t p) { return p && load<uint32_t>(p+alive3019) && load<int32_t>(p+health3019)>0; }
void matrix3019(uint32_t out,uint32_t in)
{
    const auto a=::ga2::load128(in),b=::ga2::load128(in+0x10);
    const auto c=::ga2::load128(in+0x20),d=::ga2::load128(in+0x30);
    ::ga2::store128(out,a); ::ga2::store128(out+0x10,b);
    ::ga2::store128(out+0x20,c); ::ga2::store128(out+0x30,d);
}
void probe3019(uint32_t self,uint32_t sp,uint32_t config)
{
    for(uint32_t off=0x20;off<=0x3c;off+=4) store<uint32_t>(sp+off,0);
#if !GA2_FAMILY_IS(A)
    store<uint32_t>(sp+0x38,1); store<uint32_t>(sp+0x40,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
#endif
    store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x20,load<uint32_t>(config+0x10));
    store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(self+0xdc)+0x168));
    store<uint32_t>(sp+0x28,load<uint32_t>(config+0x1c));
    for(uint32_t i=0;i<3;++i) {
        store<uint32_t>(sp+4*i,load<uint32_t>(self+0xc0+4*i));
        store<uint32_t>(sp+0x10+4*i,load<uint32_t>(self+0xb0+4*i));
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    uint32_t hit;
#if GA2_FAMILY_IS(A)
    const uint32_t game=game3019();
    hit=load<uint32_t>(game+0x54c)?Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp)):
        Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    if(!hit) return;
    if(load<uint32_t>(game3019()+0x54c)) {
        store<uint32_t>(sp+0x60,load<uint32_t>(hit+0x168));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x64+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x70,0);
        Game_StepUnitEntry_C06808(gptr<void>(game3019()),gptr<int32_t>(sp+0x60));
    }
    (void)Game_CreateModelTask_C07010(gptr<void>(self+0xb0),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(load<uint32_t>(self+0xdc)+0x168))),gptr<void>(0));
#else
    Game_ProbeThenIntersect_C01693(gptr<void>(game3019()),gptr<void>(sp));
    hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(!hit) return;
    constexpr uint32_t protectedKind=GA2_DISC_IS(EIGOU_1)?0x14:0xa;
    if(load<uint32_t>(hit+0x16c)!=protectedKind) {
        store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x74+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x80,0);
        Game_TransferSlotAmount_C01654(gptr<void>(game3019()),gptr<void>(sp+0x70));
    }
    (void)Game_CreateMappedModelEffect_C02462(gptr<void>(self+0xb0),load<uint32_t>(load<uint32_t>(self+0xdc)+0x170),gptr<void>(0),1,0.5f,1.5f);
#endif
    store<uint32_t>(self+0x100,1);
}
void steer3019(uint32_t self,uint32_t sp,uint32_t config,float dt)
{
    const uint32_t direction=sp+0x80+shift3019, wobble=sp+0x90+shift3019;
    const uint32_t aim=sp+0x160+shift3019,rotation=sp+0x170+shift3019;
    t35vu::makeIdentity(wobble);
    float amplitude=1.f;
    ::ga2::g_env.ctx->f[22]=1.f;
    const float age=load<float>(self+0xd4);
    if(load<uint32_t>(config+0x3c) && load<float>(config+0x40)<=age) {
        const float start=load<float>(config+0x40),end=load<float>(config+0x44);
        const float phase=1.f-::ga2::fdivS((age-start)+(age-start),end-start);
        amplitude=::ga2::floatFromBits(::ga2::bitsOfFloat(phase)&0x7fffffffu);
        if(!(amplitude<1.f)) amplitude=1.f;
        ::ga2::g_env.ctx->f[22]=amplitude;
        if(amplitude<1.f) {
            const float step=dt*::ga2::floatFromBits(0x40490fda);
            ::ga2::g_env.ctx->f[21]=step;
            float angle=load<float>(self+0x108)+(step*load<float>(config+0x48))*load<float>(self+0x104);
            const float tau=::ga2::floatFromBits(0x40c90fda);
            if(tau<=angle) angle-=tau;
            store<float>(self+0x108,angle);
            const uint32_t axis=sp+0x110+shift3019,side=sp+0x120+shift3019;
            const uint32_t quat=sp+0x130+shift3019,quatMatrix=sp+0xd0+shift3019;
            for(uint32_t i=0;i<3;++i) {
                store<uint32_t>(axis+4*i,load<uint32_t>(self+0x90+4*i));
                store<uint32_t>(side+4*i,load<uint32_t>(self+0x70+4*i));
            }
            Axl_QuatIdentity(gptr<float>(quat));
            Axl_AxisAngleToQuat(gptr<float>(quat),gptr<float>(axis),angle);
            Axl_QuatToMatrix(gptr<float>(quatMatrix),gptr<float>(quat));
            const uint32_t offset=sp+0x140+shift3019,combined=sp+0x150+shift3019;
            auto sideVec=vu::lqc2(side),factor=t35vu::mfc1Qmtc2(25,load<float>(config+0x4c)*amplitude);
            sideVec=vu::mul<vu::XYZW>(sideVec,sideVec,vu::bc<0>(factor));
            vu::set(4,sideVec); vu::set(5,factor); vu::sqc2(offset,sideVec);
            t35vu::multiplyRows(offset,quatMatrix,offset,1);
            auto axisVec=vu::lqc2(axis); factor=t35vu::mfc1Qmtc2(25,load<float>(self+0xd0)*dt);
            axisVec=vu::mul<vu::XYZW>(axisVec,axisVec,vu::bc<0>(factor));
            vu::set(4,axisVec); vu::set(5,factor); vu::sqc2(combined,axisVec);
            auto delta=vu::lqc2(offset); axisVec=vu::add<vu::XYZW>(axisVec,axisVec,delta);
            vu::set(4,axisVec); vu::set(5,delta); vu::sqc2(combined,axisVec);
            t213vu::normalize(combined);
            (void)Common_BuildAlignRotation_C00067(gptr<float>(wobble),gptr<float>(axis),gptr<float>(combined),step);
        }
    }
    (void)Libc_memset(gptr<void>(aim),0,0x10);
    const uint32_t target=load<uint32_t>(self+0xe0);
    auto v=vu::lqc2(target+pos3019),offset=vu::lqc2(self+0xf0);
    v=vu::add<vu::XYZW>(v,v,offset); vu::set(4,v); vu::set(5,offset); vu::sqc2(aim,v);
    auto position=vu::lqc2(self+0xb0); v=vu::sub<vu::XYZW>(v,v,position);
    vu::set(4,v); vu::set(5,position); vu::sqc2(aim,v); t213vu::normalize(aim);
    t35vu::makeIdentity(rotation);
    auto heading=vu::lqc2(direction),desired=vu::lqc2(aim);
    heading=vu::mul<vu::XYZ>(heading,heading,desired);
    heading=vu::add<vu::X>(heading,heading,vu::bc<1>(heading));
    heading=vu::add<vu::X>(heading,heading,vu::bc<2>(heading));
    vu::set(4,heading); vu::set(5,desired); ::ga2::setGpr128(25,vu::qmfc2(heading));
    float dot=vu::lane<0>(heading); if(1.f<dot) dot=1.f; else if(dot< -1.f) dot=-1.f;
    const float angle=Libc_acosf_C05483(dot);
    float change=0.f;
    if(angle<=load<float>(config+0x34)) change=load<float>(config+0x30);
    else if(load<float>(config+0x38)<=angle) change=-load<float>(config+0x30);
    float speed=load<float>(self+0xd0)+change*dt;
    store<float>(self+0xd0,speed);
    if(load<float>(config+0x28)<=speed) { speed=load<float>(config+0x28); store<float>(self+0xd0,speed); }
    if(speed<=load<float>(config+0x2c)) store<float>(self+0xd0,load<float>(config+0x2c));
    const float maxAngle=static_cast<float>(load<int32_t>(config+0x24))*::ga2::floatFromBits(0x3c8efa34)*dt;
    (void)Common_BuildAlignRotation_C00067(gptr<float>(rotation),gptr<float>(direction),gptr<float>(aim),maxAngle);
    if(amplitude<1.f) t35vu::multiplyRows(self+0x70,wobble,self+0x70,4);
    t35vu::multiplyRows(self+0x70,rotation,self+0x70,4);
}
}
// orig zettai 0x1c3a70, mugen-1 0x1c80d8, mugen-2 0x1c5510, eigou-1 0x1cf700, eigou-2 0x1c8c70; cluster C03019
// Update the projectile, its probe, motion and completion.
// UNVERIFIED: hit, steering and wobble paths require integrated original comparison.
void C03019(float dt,gptr<void> task)
{
    constexpr uint32_t frameSize=0x220+shift3019,saveBase=0x1b0+shift3019;
    ::ga2::GuestFrame frame(frameSize);
    for(unsigned i=0;i<8;++i) w114::save(frame,saveBase+8*i,16+i);
    w114::save(frame,saveBase+0x40,30); w114::save(frame,saveBase+0x48,31);
    const uint32_t self=task.addr,sp=frame.addr(); auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<3;++i) store<float>(sp+0x200+shift3019+8*i,ctx->f[20+i]);
    struct Restore { uint32_t p; ~Restore(){for(unsigned i=0;i<3;++i) ::ga2::g_env.ctx->f[20+i]=load<float>(p+8*i);} } restore{sp+0x200+shift3019};
    ctx->f[20]=dt;
    const uint32_t owner=load<uint32_t>(self+0xdc);
    if(!load<uint32_t>(owner+0x160)) return;
    const uint32_t config=load<uint32_t>(self+0xe4)+8;
    if(!load<uint32_t>(self+0x100)) probe3019(self,sp,config);
    if(!load<uint32_t>(self+0x100)) {
        ::ga2::store128(self+0xc0,::ga2::load128(self+0xb0));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(self+0xa0+4*i,0);
        const uint32_t direction=sp+0x80+shift3019;
        (void)Libc_memset(gptr<void>(direction),0,0x10);
        const float speed=load<float>(self+0xd0);
        for(uint32_t i=0;i<3;++i) {
            const float value=load<float>(self+0x90+4*i);
            store<float>(direction+4*i,value);
            store<float>(self+0xb0+4*i,load<float>(self+0xb0+4*i)+(value*speed)*dt);
        }
        const float third=::ga2::fdivS(load<float>(config+0x20),3.f);
        if(load<float>(self+0xd4)<third+third) steer3019(self,sp,config,dt);
        for(uint32_t i=0;i<3;++i) store<uint32_t>(self+0xa0+4*i,load<uint32_t>(self+0xb0+4*i));
        matrix3019(load<uint32_t>(self+0x64)+0x10,self+0x70);
        Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(self+0xe8)),gptr<void>(self+0x70),0.f);
    } else if(live3019(owner)) {
#if GA2_FAMILY_IS(A)
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x11);
#else
        C01941(gptr<void>(owner),0x11);
        const uint32_t target=load<uint32_t>(self+0xe0);
        if(live3019(target)) {
            const int32_t threshold=static_cast<int32_t>(load<uint32_t>(target+0x200)*30u)/100;
            C01941(gptr<void>(target),load<int32_t>(target+health3019)<threshold?0xd:0xc);
            Game_CopyGlobalFloat_C01947(gptr<void>(target));
        }
#endif
    }
    EffectModelAnimUpdate(gptr<void>(load<uint32_t>(self+0x64)),0.f);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(self+0x64)));
    float elapsed=load<float>(self+0xd4);
    if(load<float>(config+0x20)<=elapsed) {
        store<uint32_t>(self+0x100,1);
        const uint32_t target=load<uint32_t>(self+0xe0);
        if(live3019(owner) && live3019(target)) {
#if GA2_FAMILY_IS(A)
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x12);
#else
            C01941(gptr<void>(owner),0x12);
            Game_ClaimScenePostEffect_C01946(gptr<void>(target),0xe);
#endif
            elapsed=load<float>(self+0xd4);
        }
    }
    store<float>(self+0xd4,elapsed+dt);
    if(load<uint32_t>(self+0x100)) Common_QueueTreeOfWord30_C00090(task);
}
GA2_END_DISC_NS
