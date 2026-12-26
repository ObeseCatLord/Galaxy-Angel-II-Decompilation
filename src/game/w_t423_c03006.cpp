#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t shift006=GA2_FAMILY_IS(A)?0:0x10;
constexpr uint32_t alive006=GA2_FAMILY_IS(A)?0x364:(GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc);
constexpr uint32_t hp006=GA2_FAMILY_IS(A)?0x1d0:(GA2_DISC_IS(EIGOU_1)?0x208:0x204);
constexpr uint32_t pos006=GA2_FAMILY_IS(A)?0x180:0x190;
uint32_t game006() { return load<uint32_t>(games[GA2_DISC]); }
bool live006(uint32_t p) { return p && load<uint32_t>(p+alive006) && load<int32_t>(p+hp006)>0; }
void steer006(uint32_t self,uint32_t sp,uint32_t config,float dt)
{
    const uint32_t target=load<uint32_t>(self+0x98);
    if(!load<uint32_t>(self+0xa4) || !(load<float>(config+0x18)<=load<float>(self+0x90)) || !live006(target)) return;
    ::ga2::store128(sp,::ga2::load128(target+pos006));
#if GA2_FAMILY_IS(A)
    const float radius=Game_GetFloatByRange168(gptr<void>(target));
#else
    const float radius=Game_GetFloatByState16C(gptr<void>(target));
#endif
    const bool centered=load<uint32_t>(self+0xa0)!=0;
    if(!centered) store<float>(sp+4,load<float>(sp+4)-(radius+radius));
    for(uint32_t i=0;i<3;++i) store<float>(sp+0x10+4*i,load<float>(sp+4*i)-load<float>(self+0x6c+4*i));
    auto vector=vu::lqc2(sp+0x10); vector=t35vu::squaredLength(vector,vector);
    vu::set(4,vector); vu::setQ(vu::sqrt(vu::lane<0>(vector))); t35vu::setGprLow(25,vu::bits(vu::q()));
    const float distance=vu::q();
    if(!centered && distance<radius+radius) store<uint32_t>(self+0xa4,0);
    if(distance!=0.f) {
        for(uint32_t i=0;i<3;++i) {
            const float delta=load<float>(sp+0x10+4*i)*::ga2::fdivS(load<float>(config+0x10),distance);
            store<float>(sp+0x10+4*i,delta);
            store<float>(self+0x84+4*i,load<float>(self+0x84+4*i)+delta*dt);
        }
        const float x=load<float>(self+0x84),y=load<float>(self+0x88),z=load<float>(self+0x8c);
        const float length=vu::sqrt((x*x+y*y)+z*z);
        if(length!=0.f) for(uint32_t i=0;i<3;++i)
            store<float>(self+0x84+4*i,load<float>(self+0x84+4*i)*::ga2::fdivS(load<float>(config+0xc),length));
    }
}
uint32_t segment006(uint32_t self,uint32_t sp,uint32_t config,float dt)
{
    const uint32_t base=sp+0x30;
    for(uint32_t off=0x20;off<=0x40;off+=4) store<uint32_t>(base+off,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(base+0x44,0);
#endif
    store<uint32_t>(base+0x30,2);
#if !GA2_FAMILY_IS(A)
    store<uint32_t>(base+0x38,1);
    ::ga2::g_env.ctx->f[21]=0.f; ::ga2::g_env.ctx->f[22]=1.f;
#endif
    for(uint32_t i=0;i<3;++i) {
        const float old=load<float>(self+0x78+4*i),delta=load<float>(self+0x84+4*i)*dt;
        const float current=old+delta;
        store<float>(sp+0x20+4*i,delta); store<float>(self+0x6c+4*i,old);
        store<float>(self+0x78+4*i,current); store<float>(base+4*i,old);
#if GA2_FAMILY_IS(A)
        store<float>(base+0x10+4*i,i==0?current:load<float>(self+0x78));
#else
        store<float>(base+0x10+4*i,current);
#endif
    }
    store<float>(base+0xc,1.f); store<float>(base+0x1c,1.f);
    store<uint32_t>(base+0x20,load<uint32_t>(config));
    store<uint32_t>(base+0x24,load<uint32_t>(load<uint32_t>(self+0x94)+0x168));
#if GA2_FAMILY_IS(A)
    const uint32_t game=game006();
    return load<uint32_t>(game+0x54c)?Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(base)):
        Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(base));
#else
    Game_ProbeThenIntersect_C01693(gptr<void>(game006()),gptr<void>(base));
    return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
#endif
}
void hit006(uint32_t self,uint32_t sp,uint32_t hit)
{
    const uint32_t owner=load<uint32_t>(self+0x94),base=sp+0x30,request=sp+0x90+shift006;
#if GA2_FAMILY_IS(A)
    if(load<uint32_t>(game006()+0x54c)) {
        store<uint32_t>(request,load<uint32_t>(hit+0x168));
        store<uint32_t>(request+4,load<uint32_t>(base+0x20)); store<uint32_t>(request+8,load<uint32_t>(base+0x24));
        store<uint32_t>(request+0x10,0);
        Game_StepUnitEntry_C06808(gptr<void>(game006()),gptr<int32_t>(request));
    }
#else
    constexpr uint32_t protectedKind=GA2_DISC_IS(EIGOU_1)?0x14:0xa;
    if(load<uint32_t>(hit+0x16c)!=protectedKind) {
#if GA2_DISC_IS(EIGOU_1)
        for(uint32_t i=0;i<5;++i) store<uint32_t>(request+4*i,0);
#endif
        store<uint32_t>(request,load<uint32_t>(hit+0x168));
        store<uint32_t>(request+4,load<uint32_t>(base+0x20)); store<uint32_t>(request+8,load<uint32_t>(base+0x24));
        store<uint32_t>(request+0x10,0);
        Game_TransferSlotAmount_C01654(gptr<void>(game006()),gptr<void>(request));
    }
#endif
    const uint32_t point=sp+0xb0+shift006;
    for(uint32_t i=0;i<3;++i) store<uint32_t>(point+4*i,load<uint32_t>(self+0x6c+4*i));
    store<float>(point+0xc,1.f);
#if GA2_FAMILY_IS(A)
    (void)Game_CreateModelTask_C07010(gptr<void>(point),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(owner+0x168))),gptr<void>(0));
#else
    (void)Game_CreateMappedModelEffect_C02462(gptr<void>(point),load<uint32_t>(owner+0x170),gptr<void>(0),1,0.5f,1.5f);
#endif
}
void render006(uint32_t self,uint32_t sp)
{
    const uint32_t model=load<uint32_t>(self+0x64);
    t35vu::makeIdentity(model+0x10);
    const float x=load<float>(self+0x84),y=load<float>(self+0x88),z=load<float>(self+0x8c);
    const float horizontal=vu::sqrt(x*x+z*z);
    const float pitch=(horizontal==0.f && y==0.f)?0.f:Libc_Atan2fWrapper_C05484(-y,horizontal);
    const float yaw=(x==0.f && z==0.f)?0.f:Libc_Atan2fWrapper_C05484(x,z);
    store<float>(sp+0xc0+shift006,pitch); store<float>(sp+0xc4+shift006,yaw); store<uint32_t>(sp+0xc8+shift006,0);
    ::ga2::g_env.ctx->f[20]=0.f;
    sceVu0RotMatrixX(gptr<float>(model+0x10),gptr<float>(model+0x10),pitch);
    sceVu0RotMatrixY(gptr<float>(model+0x10),gptr<float>(model+0x10),yaw);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(self+0x78+4*i));
    EffectModelAnimUpdate(gptr<void>(model),0.f);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(self+0x64)));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(self+0x9c)),gptr<void>(load<uint32_t>(self+0x64)+0x10),0.f);
}
}
// orig zettai 0x1c23d0, mugen-1 0x1c69a8, mugen-2 0x1c3e70, eigou-1 0x1cdf98, eigou-2 0x1c7540; cluster C03006
// Move a guided shot, apply its segment probe and update its model.
// UNVERIFIED: homing, hit and expiry branches require integrated original comparison.
void C03006(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x100+2*shift006);
    for(unsigned i=0;i<4;++i) w114::save(frame,0xd0+shift006+8*i,16+i);
    w114::save(frame,0xf0+shift006,31);
    const uint32_t sp=frame.addr(),s=self.addr; auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0xf8+shift006,ctx->f[20]);
#if !GA2_FAMILY_IS(A)
    store<float>(sp+0x110,ctx->f[21]); store<float>(sp+0x118,ctx->f[22]);
#endif
    struct Restore {uint32_t sp; ~Restore(){auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0xf8+shift006);
#if !GA2_FAMILY_IS(A)
        c->f[21]=load<float>(sp+0x110); c->f[22]=load<float>(sp+0x118);
#endif
    }} restore{sp};
    ctx->f[20]=dt;
    const uint32_t config=load<uint32_t>(s+0x68)+8;
    steer006(s,sp,config,dt);
    const uint32_t hit=segment006(s,sp,config,dt);
    if(hit) hit006(s,sp,hit);
    else {
        const float elapsed=load<float>(s+0x90)+load<float>(config+0xc)*dt;
        store<float>(s+0x90,elapsed);
        const uint32_t game=game006();
        if(load<float>(config+0x14)<=elapsed || load<uint32_t>(game+(GA2_FAMILY_IS(A)?0x160:0x164))) {
            Common_QueueTreeOfWord30_C00090(self); return;
        }
    }
    render006(s,sp);
}
GA2_END_DISC_NS
