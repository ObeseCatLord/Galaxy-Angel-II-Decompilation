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
uint32_t game420() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
void direction420(uint32_t vector,uint32_t position,float speed)
{
    auto a=vu::lqc2(vector), b=vu::lqc2(position);
    a=vu::sub<vu::XYZ>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(vector,a);
    a=vu::lqc2(vector);
    auto squared=t35vu::squaredLength(vu::reg(5),a), normal=vu::reg(6);
    normal=t35vu::normalise(a,squared,normal);
    vu::set(4,a); vu::set(5,squared); vu::set(6,normal); vu::sqc2(vector,normal);
    auto scale=t35vu::mfc1Qmtc2(25,speed);
    normal=vu::mul<vu::XYZ>(normal,normal,vu::bc<0>(scale));
    vu::set(4,normal); vu::set(5,scale); vu::sqc2(vector,normal);
}
void updateVelocity420(uint32_t self,uint32_t sp,uint32_t config,uint64_t alternate,uint32_t curved)
{
    if(!alternate) {
        ::ga2::store128(sp,::ga2::load128(load<uint32_t>(self+0xb4)+0x180));
        for(unsigned i=0;i<3;++i) store<float>(sp+4*i,load<float>(sp+4*i)+load<float>(self+0xc4+4*i));
        direction420(sp,self+0x70,load<float>(config+0x10));
        for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x90+4*i,load<uint32_t>(sp+4*i));
        return;
    }
    const uint32_t root=load<uint32_t>(kData_Ptr_DrawRoot_t196);
    const uint32_t list=load<uint32_t>(root+0x0c);
    const uint32_t index=Game_GetWord448(gptr<void>(game420()));
    const uint32_t view=load<uint32_t>(list+4*index);
    const float left=load<float>(self+0xac)-load<float>(self+0xa8);
    store<uint32_t>(sp+0x10,0);
    if(curved && left<load<float>(config+0x18)) {
        const float sign=load<float>(self+0x74)<=load<float>(load<uint32_t>(self+0xb4)+0x184)?-1.f:1.f;
        const float ratio=::ga2::fdivS(left,load<float>(config+0x18));
        store<float>(sp+0x1c,1.f); store<uint32_t>(sp+0x18,0);
        store<float>(sp+0x14,(sign*load<float>(config+0x1c))*(1.f-ratio));
    } else {
        store<float>(sp+0x1c,1.f); store<uint32_t>(sp+0x14,0); store<uint32_t>(sp+0x18,0);
    }
    t35vu::multiplyRows(sp+0x10,view+0x60,sp+0x10,1);
    float speed=load<float>(config+0x10);
    if(!curved && !(load<float>(config+0x18)<=left)) speed*=::ga2::floatFromBits(0x3dcccccc);
    direction420(sp+0x10,self+0x70,speed);
    for(unsigned i=0;i<3;++i) store<uint32_t>(self+0x90+4*i,load<uint32_t>(sp+0x10+4*i));
}
void finishHit420(uint32_t self,uint32_t hit,uint32_t selected,uint32_t curved)
{
    if(!selected) {
        const uint32_t owner=load<uint32_t>(self+0xb0);
        (void)Game_CreateModelTask_C07010(gptr<void>(self+0x70),static_cast<int64_t>(load<int32_t>(owner+0x168)),gptr<void>(0));
    }
    if(curved || selected)
        Game_UpdateModelVoice_C06833(gptr<void>(0x46),static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self+0x70))));
    if(load<uint32_t>(hit+0x364) && load<int32_t>(hit+0x1d0)>0) {
        const int32_t threshold=static_cast<int32_t>(load<uint32_t>(hit+0x1cc)*30u)/100;
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(hit),load<int32_t>(hit+0x1d0)<threshold?0x0d:0x0c);
    }
    const uint32_t owner=load<uint32_t>(self+0xb0);
    if(owner && load<uint32_t>(owner+0x364) && load<int32_t>(owner+0x1d0)>0)
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x11);
    Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}
}

namespace {
// Both projectile updates share the same lifetime, motion, and collision paths.
void updateProjectile420(gptr<void> self,uint64_t alternate,float dt,uint32_t curved)
{
    ::ga2::GuestFrame frame(0x100);
    for (unsigned i=0;i<8;++i) w114::save(frame,0xb0+8*i,16+i);
    w114::save(frame,0xf0,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0xf8,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=::ga2::load<float>(p); } } restore{sp+0xf8};
    ctx->f[20]=dt;
    const uint32_t state=load<uint32_t>(s+0xbc);
    if(state==0) {
        const float step=::ga2::floatFromBits(0x3e999999);
        const float timer=load<float>(s+0xa8), remaining=load<float>(s+0xac)-step;
        if(remaining<timer) store<float>(s+0x80,1.f-::ga2::fdivS(timer-remaining,step));
        else if(timer<step) store<float>(s+0x80,::ga2::fdivS(timer,step));
        else store<float>(s+0x80,load<float>(s+0x80)==1.f?::ga2::floatFromBits(0x3f4ccccc):1.f);
        store<float>(s+0xb8,load<float>(s+0xb8)+::ga2::floatFromBits(0x3f860a91));
        const uint32_t selected=Game_GetSlotResult(gptr<void>(load<uint32_t>(s+0xb0)))!=0;
        const uint32_t config=load<uint32_t>(s+0x64)+(selected?0x28u:0x08u);
        float old[3],next[3];
        for(unsigned i=0;i<3;++i) { old[i]=load<float>(s+0x70+4*i); next[i]=old[i]+load<float>(s+0x90+4*i)*dt; }
        for(unsigned i=0;i<3;++i) store<float>(s+0x84+4*i,old[i]);
        for(unsigned i=0;i<3;++i) store<float>(s+0x70+4*i,next[i]);
        updateVelocity420(s,sp,config,alternate,curved);
        for(unsigned i=0;i<3;++i) store<float>(s+0x90+4*i,load<float>(s+0x90+4*i)+load<float>(s+0x9c+4*i)*dt);
        for(uint32_t o : {0x40u,0x44u,0x48u,0x54u,0x58u,0x5cu}) store<uint32_t>(sp+o,0);
        store<uint32_t>(sp+0x50,2); store<uint32_t>(sp+0x40,load<uint32_t>(config));
        for(unsigned i=0;i<3;++i) { store<uint32_t>(sp+0x20+4*i,load<uint32_t>(s+0x84+4*i)); store<uint32_t>(sp+0x30+4*i,load<uint32_t>(s+0x70+4*i)); }
        store<float>(sp+0x2c,1.f); store<float>(sp+0x3c,1.f);
        store<uint32_t>(sp+0x44,load<uint32_t>(load<uint32_t>(s+0xb0)+0x168));
        store<float>(sp+0x4c,::ga2::floatFromBits(0x418d6b84));
        const uint32_t hit=Game_FindSlotHitByProbe_C06806(gptr<void>(game420()),gptr<void>(sp+0x20));
        if(hit) {
            store<uint32_t>(sp+0x80,load<uint32_t>(hit+0x168));
            store<uint32_t>(sp+0x84,load<uint32_t>(sp+0x40)); store<uint32_t>(sp+0x88,load<uint32_t>(sp+0x44));
            store<uint32_t>(sp+0x90,1);
            Game_StepUnitEntry_C06808(gptr<void>(game420()),gptr<int32_t>(sp+0x80));
            finishHit420(s,hit,selected,curved); return;
        }
        store<float>(s+0xa8,load<float>(s+0xa8)-dt);
    } else if(state==1) {
        const float timer=load<float>(s+0xa8), difference=load<float>(s+0xac)-timer;
        store<uint32_t>(s+0xb8,0); store<float>(s+0xa8,timer-dt);
        const float doubled=difference+difference;
        store<float>(s+0x80,(doubled+doubled)+1.f);
    }
    if(alternate) {
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0xa0+4*i,load<uint32_t>(s+0x70+4*i));
        store<float>(sp+0xac,1.f);
        if(!Common_TestSixPlanes(gptr<float>(game420()+0x460),gptr<float>(sp+0xa0),load<float>(s+0x80)*50.f)) {
            Common_QueueTreeOfWord30_C00090(self); return;
        }
    }
    if(load<float>(s+0xa8)<=0.f) {
        if(load<uint32_t>(s+0xbc)==0) {
            const uint32_t target=load<uint32_t>(s+0xb4);
            if(load<int32_t>(target+0x1d0)>0 && load<int32_t>(target+0x1dc)>0)
                Game_ClaimCurrentSceneRecord_C06848(gptr<void>(target),0x0e);
            const uint32_t owner=load<uint32_t>(s+0xb0);
            if(owner && load<uint32_t>(owner+0x364) && load<int32_t>(owner+0x1d0)>0)
                Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x12);
        }
        Common_QueueTreeOfWord30_C00090(self);
    }
}
}

// orig zettai 0x193720, mugen-2 0x1951c0; cluster C06964
// Update the curved projectile's motion, collision, and lifetime.
// UNVERIFIED: collision, alternate targeting and scene effects need integrated comparisons.
void C06964(gptr<void> self,uint64_t alternate,float dt)
{
    updateProjectile420(self,alternate,dt,1);
}

// orig zettai 0x1930c0, mugen-2 0x194b60; cluster C06963
// Update the second projectile's motion, collision, and lifetime.
// UNVERIFIED: collision, alternate targeting and scene effects need integrated comparisons.
void C06963(gptr<void> self,uint64_t alternate,float dt)
{
    updateProjectile420(self,alternate,dt,0);
}
#endif
GA2_END_DISC_NS
