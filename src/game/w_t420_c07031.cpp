#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
uint32_t game7031() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
uint32_t live7031(uint32_t unit) { return unit && load<uint32_t>(unit+0x364) && load<int32_t>(unit+0x1d0)>0; }
uint32_t allowed7031(uint32_t owner)
{
    const uint32_t game=game7031();
    return load<uint32_t>(owner+0x168)!=load<uint32_t>(game+0x544) || Game_GetWord448(gptr<void>(game))!=2;
}
void probe7031(uint32_t s,uint32_t sp)
{
    for(unsigned i=0;i<3;++i) {
        store<uint32_t>(sp+4*i,load<uint32_t>(s+0xc0+4*i));
        store<uint32_t>(sp+0x10+4*i,load<uint32_t>(s+0xb0+4*i));
    }
    store<float>(sp+0x0c,1.f); store<float>(sp+0x1c,1.f);
    for(uint32_t o : {0x20u,0x24u,0x28u,0x2cu,0x34u,0x38u,0x3cu}) store<uint32_t>(sp+o,0);
    store<uint32_t>(sp+0x30,2);
    const uint32_t config=load<uint32_t>(s+0xe0), alternate=load<uint32_t>(s+0x104);
    store<uint32_t>(sp+0x20,load<uint32_t>(config+(alternate?0x84u:0x1cu)));
    store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(s+0xd8)+0x168));
    store<uint32_t>(sp+0x28,load<uint32_t>(config+(alternate?0x90u:0x2cu)));
    uint32_t game=game7031();
    const uint32_t hit=load<uint32_t>(game+0x54c)?Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp)):
        Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    if(!hit) return;
    game=game7031();
    if(load<uint32_t>(game+0x54c)) {
        store<uint32_t>(sp+0x60,load<uint32_t>(hit+0x168));
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x64+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x70,0);
        Game_StepUnitEntry_C06808(gptr<void>(game),gptr<int32_t>(sp+0x60));
    }
    (void)Game_CreateModelTask_C07010(gptr<void>(s+0xb0),static_cast<int64_t>(load<int32_t>(load<uint32_t>(s+0xd8)+0x168)),gptr<void>(0));
    store<uint32_t>(s+0x100,1);
}
void steer7031(uint32_t s,uint32_t sp,float dt)
{
    const uint32_t config=load<uint32_t>(s+0xe0), alternate=load<uint32_t>(s+0x104);
    const float third=::ga2::fdivS(load<float>(config+0x30),3.f);
    if(!(load<float>(s+0xd4)<third+third)) return;
    (void)Libc_memset(gptr<void>(sp+0x90),0,0x10);
    auto aim=vu::lqc2(alternate?s+0xf0:load<uint32_t>(s+0xdc)+0x180);
    if(!alternate) {
        const auto offset=vu::lqc2(s+0xf0);
        aim=vu::add<vu::XYZW>(aim,aim,offset); vu::set(4,aim); vu::set(5,offset); vu::sqc2(sp+0x90,aim);
        aim=vu::lqc2(sp+0x90);
    }
    const auto position=vu::lqc2(s+0xb0);
    aim=vu::sub<vu::XYZW>(aim,aim,position); vu::set(4,aim); vu::set(5,position); vu::sqc2(sp+0x90,aim);
    aim=vu::lqc2(sp+0x90);
    auto squared=t35vu::squaredLength(vu::reg(5),aim), normal=vu::reg(6);
    normal=t35vu::normalise(aim,squared,normal); vu::set(4,aim); vu::set(5,squared); vu::set(6,normal); vu::sqc2(sp+0x90,normal);
    t35vu::makeIdentity(sp+0xa0);
    auto facing=vu::lqc2(sp+0x80), desired=vu::lqc2(sp+0x90);
    facing=vu::mul<vu::XYZ>(facing,facing,desired); facing=vu::add<vu::X>(facing,facing,vu::bc<1>(facing)); facing=vu::add<vu::X>(facing,facing,vu::bc<2>(facing));
    vu::set(4,facing); vu::set(5,desired);
    float cosine=vu::lane<vu::x>(facing);
    if(1.f<cosine) cosine=1.f; else if(cosine< -1.f) cosine=-1.f;
    const float angle=Libc_acosf_C05483(cosine);
    const uint32_t current=load<uint32_t>(s+0xe0), base=alternate?0x9cu:0x6cu;
    float change=0.f;
    if(angle<=load<float>(current+base+12)) change=load<float>(current+base+8);
    else if(load<float>(current+base+16)<=angle) change=-load<float>(current+base+8);
    float speed=load<float>(s+0xd0)+change*dt;
    store<float>(s+0xd0,speed);
    if(load<float>(current+base)<=speed) { speed=load<float>(current+base); store<float>(s+0xd0,speed); }
    if(speed<=load<float>(current+base+4)) store<float>(s+0xd0,load<float>(current+base+4));
    const float radians=static_cast<float>(load<int32_t>(current+(alternate?0x98u:0x68u)))*::ga2::floatFromBits(0x3c8efa34);
    (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0xa0),gptr<float>(sp+0x80),gptr<float>(sp+0x90),radians*dt);
    t35vu::multiplyRows(s+0x70,sp+0xa0,s+0x70,4);
}
void move7031(uint32_t s,uint32_t sp,float dt)
{
    ::ga2::store128(s+0xc0,::ga2::load128(s+0xb0));
    for(uint32_t o : {0xa0u,0xa4u,0xa8u}) store<uint32_t>(s+o,0);
    (void)Libc_memset(gptr<void>(sp+0x80),0,0x10);
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x80+4*i,load<uint32_t>(s+0x90+4*i));
    const float speed=load<float>(s+0xd0);
    for(unsigned i : {0u,2u,1u}) store<float>(s+0xb0+4*i,load<float>(s+0xb0+4*i)+(load<float>(sp+0x80+4*i)*speed)*dt);
    steer7031(s,sp,dt);
    for(unsigned i=0;i<3;++i) store<uint32_t>(s+0xa0+4*i,load<uint32_t>(s+0xb0+4*i));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(s+0xe4)),gptr<void>(s+0x70),0.f);
}
}

// orig zettai 0x1ad050, mugen-2 0x1aeaf0; cluster C07031
// Update a projectile's collision, steering, duration and scene notifications.
// UNVERIFIED: collision, steering and notification paths need integrated comparisons.
void C07031(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x120);
    for (unsigned i=0;i<6;++i) w114::save(frame,0xe0+8*i,16+i);
    w114::save(frame,0x110,31);
    const uint32_t s=self.addr, sp=frame.addr(); auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x118,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=::ga2::load<float>(p); } } restore{sp+0x118};
    ctx->f[20]=dt;
    const uint32_t owner=load<uint32_t>(s+0xd8);
    if(!load<uint32_t>(owner+0x160)) return;
    if(!load<uint32_t>(s+0x100)) probe7031(s,sp);
    if(!load<uint32_t>(s+0x100)) move7031(s,sp,dt);
    else {
        const uint32_t current=load<uint32_t>(s+0xd8);
        if(allowed7031(current) && live7031(current)) Game_ClaimCurrentSceneRecord_C06848(gptr<void>(current),0x11);
    }
    const uint32_t config=load<uint32_t>(s+0xe0);
    const float duration=load<float>(config+(load<uint32_t>(s+0x104)?0x94u:0x30u));
    if(duration<=load<float>(s+0xd4)) {
        store<uint32_t>(s+0x100,1);
        const uint32_t current=load<uint32_t>(s+0xd8);
        if(allowed7031(current) && live7031(load<uint32_t>(s+0xdc)) && live7031(current))
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(current),0x12);
    }
    store<float>(s+0xd4,load<float>(s+0xd4)+dt);
    if(load<uint32_t>(s+0x100)) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
