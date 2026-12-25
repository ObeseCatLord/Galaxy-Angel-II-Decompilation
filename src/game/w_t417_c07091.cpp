#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
uint32_t game417() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
void copyQuad417(uint32_t d,uint32_t s) { ::ga2::store128(d,::ga2::load128(s)); }
void vectorSub417(uint32_t d,uint32_t a,uint32_t b)
{
    auto x=vu::lqc2(a), y=vu::lqc2(b);
    x=vu::sub<vu::XYZW>(x,x,y); vu::set(4,x); vu::set(5,y); vu::sqc2(d,x);
}
void normalise417(uint32_t address)
{
    auto x=vu::lqc2(address), len=t35vu::squaredLength(vu::reg(5),x), out=vu::reg(6);
    out=t35vu::normalise(x,len,out); vu::set(4,x); vu::set(5,len); vu::set(6,out); vu::sqc2(address,out);
}
float dot417(uint32_t a,uint32_t b)
{
    auto x=vu::lqc2(a), y=vu::lqc2(b);
    x=vu::mul<vu::XYZ>(x,x,y); x=vu::add<vu::X>(x,x,vu::bc<1>(x)); x=vu::add<vu::X>(x,x,vu::bc<2>(x));
    vu::set(4,x); vu::set(5,y); return vu::lane<vu::x>(x);
}
void damageProbe417(uint32_t self,uint32_t sp)
{
    const uint32_t config=load<uint32_t>(self+0xe0), owner=load<uint32_t>(self+0xd8);
    const bool alt=load<uint32_t>(self+0x10c)!=0;
    for(unsigned i=0;i<3;++i) { store<uint32_t>(sp+4*i,load<uint32_t>(self+0xc0+4*i)); store<uint32_t>(sp+0x10+4*i,load<uint32_t>(self+0xb0+4*i)); }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    for(uint32_t o=0x20;o<=0x3c;o+=4) store<uint32_t>(sp+o,o==0x30?2u:0u);
    store<uint32_t>(sp+0x20,load<uint32_t>(config+(alt?0x84:0x1c)));
    store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168)); store<uint32_t>(sp+0x28,load<uint32_t>(config+(alt?0x90:0x2c)));
    uint32_t game=game417();
    (void)Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    game=game417();
    const uint32_t hit=load<uint32_t>(game+0x54c) ? Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp)) : Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    if(!hit) return;
    game=game417();
    if(load<uint32_t>(game+0x54c)) {
        store<uint32_t>(sp+0x60,load<uint32_t>(hit+0x168));
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x64+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x70,0);
        Game_StepUnitEntry_C06808(gptr<void>(game),gptr<int32_t>(sp+0x60));
    }
    const uint32_t ownerNow=load<uint32_t>(self+0xd8);
    (void)Game_CreateModelTask_C07010(gptr<void>(self+0xb0),static_cast<int64_t>(load<int32_t>(ownerNow+0x168)),gptr<void>(0));
    store<uint32_t>(self+0x100,1);
}
bool claimAllowed417(uint32_t owner)
{
    const uint32_t game=game417();
    return load<uint32_t>(owner+0x168)!=load<uint32_t>(game+0x544) || Game_GetWord448(gptr<void>(game))!=2u;
}
void steer417(uint32_t self,uint32_t sp,float dt)
{
    const uint32_t config=load<uint32_t>(self+0xe0);
    const float third=::ga2::fdivS(load<float>(config+0x30),3.f);
    if (!(load<float>(self+0xd4)<third+third)) return;
    const uint32_t game=game417();
    const uint32_t mode=Game_GetWord448(gptr<void>(game));
    const float delay=load<float>(self+0x104);
    bool wait=false;
    if (mode!=2 && delay< ::ga2::floatFromBits(0x3dcccccc)) wait=true;
    else if (Game_GetWord448(gptr<void>(game417()))==2 && delay<0.01f) wait=true;
    if(wait) { store<float>(self+0x104,delay+dt); return; }
    store<uint32_t>(self+0x104,0);
    t35vu::makeIdentity(sp+0x90);
    (void)Libc_memset(gptr<void>(sp+0xd0),0,0x10);
    const bool alt=load<uint32_t>(self+0x10c)!=0;
    if(!alt) {
        auto target=vu::lqc2(load<uint32_t>(self+0xdc)+0x180), offset=vu::lqc2(self+0xf0);
        target=vu::add<vu::XYZW>(target,target,offset); vu::set(4,target); vu::set(5,offset); vu::sqc2(sp+0xd0,target);
        vectorSub417(sp+0xd0,sp+0xd0,self+0xb0);
    } else vectorSub417(sp+0xd0,self+0xf0,self+0xb0);
    normalise417(sp+0xd0);
    float cosine=dot417(sp+0x80,sp+0xd0);
    if(1.f<cosine) cosine=1.f; else if(cosine< -1.f) cosine=-1.f;
    const float angle=Libc_acosf_C05483(cosine);
    const uint32_t base=alt?0x9c:0x6c;
    float change=0.f;
    if(angle<=load<float>(config+base+12)) change=load<float>(config+base+8);
    else if(load<float>(config+base+16)<=angle) change=-load<float>(config+base+8);
    float speed=load<float>(self+0xd0)+change*dt;
    store<float>(self+0xd0,speed);
    if(load<float>(config+base)<=speed) { speed=load<float>(config+base); store<float>(self+0xd0,speed); }
    if(speed<=load<float>(config+base+4)) store<float>(self+0xd0,load<float>(config+base+4));
    const float limit=static_cast<float>(load<int32_t>(config+(alt?0x98:0x68)))*::ga2::floatFromBits(0x3c8efa34)*dt;
    uint32_t target=sp+0xd0;
    if (!(cosine<=Libc_cosf(::ga2::floatFromBits(0x3f490fda)))) {
        uint32_t direction;
        do { direction=Common_RandomNext31()%4u+1u; } while(direction==load<uint32_t>(self+0x108));
        store<uint32_t>(self+0x108,direction);
        target=sp+0xe0;
        (void)Libc_memset(gptr<void>(target),0,0x10);
        const uint32_t basis=self+((direction<=2)?0x80:0x70);
        const bool negate=direction==1 || direction==3;
        for(unsigned i=0;i<3;++i) {
            const float value=load<float>(basis+4*i);
            store<float>(target+4*i,negate?-value:value);
        }
    }
    (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0x90),gptr<float>(sp+0x80),gptr<float>(target),limit);
    t35vu::multiplyRows(self+0x70,sp+0x90,self+0x70,4);
}
void move417(uint32_t self,uint32_t sp,float dt)
{
    copyQuad417(self+0xc0,self+0xb0);
    store<uint32_t>(self+0xa0,0); store<uint32_t>(self+0xa4,0); store<uint32_t>(self+0xa8,0);
    (void)Libc_memset(gptr<void>(sp+0x80),0,0x10);
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x80+4*i,load<uint32_t>(self+0x90+4*i));
    const float speed=load<float>(self+0xd0);
    for(unsigned i : {0u,2u,1u}) store<float>(self+0xb0+4*i,load<float>(self+0xb0+4*i)+load<float>(sp+0x80+4*i)*speed*dt);
    steer417(self,sp,dt);
    for(unsigned i=0;i<3;++i) store<uint32_t>(self+0xa0+4*i,load<uint32_t>(self+0xb0+4*i));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(self+0xe4)),gptr<void>(self+0x70),0.f);
}
}
// orig zettai 0x1b5d08, mugen-2 0x1b77a8; cluster C07091
// Update a moving shot, its steering, collision, and owner cleanup.
// UNVERIFIED: hit and steering paths await integrated original comparison.
void C07091(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x150);
    for (unsigned i=0;i<8;++i) w114::save(frame,0xf0+8*i,16+i);
    w114::save(frame,0x130,31);
    auto *ctx=::ga2::g_env.ctx; const uint32_t sp=frame.addr(), s=self.addr;
    for(unsigned i=0;i<3;++i) store<float>(sp+0x138+8*i,ctx->f[20+i]);
    struct Restore { uint32_t p; ~Restore(){ for(unsigned i=0;i<3;++i) ::ga2::g_env.ctx->f[20+i]=load<float>(p+8*i); } } restore{sp+0x138};
    ctx->f[22]=dt;
    uint32_t owner=load<uint32_t>(s+0xd8);
    if(!load<uint32_t>(owner+0x160)) return;
    if(!load<uint32_t>(s+0x100)) {
        damageProbe417(s,sp);
        if(!load<uint32_t>(s+0x100)) move417(s,sp,dt);
        else {
            owner=load<uint32_t>(s+0xd8);
            if(claimAllowed417(owner) && owner && load<uint32_t>(owner+0x364) && load<int32_t>(owner+0x1d0)>0)
                Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x11);
        }
    } else {
        if(claimAllowed417(owner) && owner && load<uint32_t>(owner+0x364) && load<int32_t>(owner+0x1d0)>0)
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x11);
    }
    const uint32_t config=load<uint32_t>(s+0xe0);
    const float duration=load<float>(config+(load<uint32_t>(s+0x10c)?0x94:0x30));
    const float elapsed=load<float>(s+0xd4);
    if(duration<=elapsed) {
        store<uint32_t>(s+0x100,1);
        owner=load<uint32_t>(s+0xd8);
        if(claimAllowed417(owner)) {
            const uint32_t target=load<uint32_t>(s+0xdc);
            if(target && load<uint32_t>(target+0x364) && load<int32_t>(target+0x1d0)>0 && owner && load<uint32_t>(owner+0x364) && load<int32_t>(owner+0x1d0)>0)
                Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x12);
        }
    }
    store<float>(s+0xd4,load<float>(s+0xd4)+dt);
    if(load<uint32_t>(s+0x100)) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
