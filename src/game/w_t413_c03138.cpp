// Advance a homing model effect through its movement and collision phases.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t activeWord=0x3ec, healthWord=0x208, gameMode=0x4f0, selectedWord=0x5fc;
constexpr uint32_t ownerTime=0xb84, hitKind=0x14;
#else
constexpr uint32_t activeWord=0x3bc, healthWord=0x204, gameMode=0x450, selectedWord=0x554;
constexpr uint32_t ownerTime=0xa84, hitKind=0x0a;
#endif
uint32_t game413() { return load<uint32_t>(kData_Ptr_Game_t200); }
uint32_t active413(uint32_t unit)
{
    return unit && load<uint32_t>(unit+activeWord) && load<int32_t>(unit+healthWord)>0;
}
uint32_t selected413(uint32_t owner)
{
    const uint32_t game=game413();
    return load<uint32_t>(owner+0x168)==load<uint32_t>(game+selectedWord) && load<uint32_t>(game+gameMode)==2;
}
void finishHit413(uint32_t self)
{
    const uint32_t owner=load<uint32_t>(self+0xd8);
    if(!selected413(owner)) {
        if(active413(owner)) C01941(gptr<void>(owner),0x11);
        const uint32_t target=load<uint32_t>(self+0xdc);
        if(active413(target)) {
            const int32_t hp=load<int32_t>(target+healthWord);
            const int32_t full=load<int32_t>(target+0x200);
            const int32_t threshold=static_cast<int32_t>((static_cast<uint32_t>(full)*30u))/100;
            C01941(gptr<void>(target),hp<threshold?0x0d:0x0c);
            Game_CopyGlobalFloat_C01947(gptr<void>(target));
        }
    }
    Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}
void finishTimed413(uint32_t self)
{
    const uint32_t owner=load<uint32_t>(self+0xd8), target=load<uint32_t>(self+0xdc);
    if(!selected413(owner) && active413(target) && active413(owner)) {
        C01941(gptr<void>(owner),0x12);
        Game_ClaimScenePostEffect_C01946(gptr<void>(target),0x0e);
    }
    Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}
float length413(uint32_t address)
{
    auto vector=vu::lqc2(address), squared=t35vu::squaredLength(vector,vector);
    vu::set(4,squared); const float length=vu::sqrt(vu::lane<vu::x>(squared));
    vu::setQ(length); return length;
}
void render413(uint32_t self)
{
    const uint32_t game=game413();
    const uint32_t mode=load<uint32_t>(game+gameMode);
    store<uint32_t>(self+0x108,mode);
    const uint32_t model=load<uint32_t>(self+0x64);
    if(!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t off : {0x10u,0x24u,0x38u}) store<float>(model+off,load<float>(model+off)*scale);
        t35vu::multiplyRows(model+0x10,self+0x80,model+0x10,4);
        const float x=load<float>(self+0x70)*scale, z=load<float>(self+0x78)*scale;
        store<uint32_t>(model+0x44,0); store<float>(model+0x40,x); store<float>(model+0x48,z);
    } else {
        t35vu::multiplyRows(model+0x10,self+0x80,model+0x10,4);
        for(unsigned i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(self+0x70+4*i));
    }
}
void turn413(uint32_t self,uint32_t sp,float dt)
{
    const uint32_t info=load<uint32_t>(self+0xd4);
    const bool alternate=load<uint32_t>(self+0xfc)!=0;
    const int32_t degrees=load<int32_t>(info+(alternate?0xc8:0x98));
    const float limit=static_cast<float>(degrees)*::ga2::floatFromBits(0x3c8efa34);
    float turn=load<float>(self+0x104)+limit*dt;
    store<float>(self+0x104,turn);
    if(limit<turn) turn=limit;
    store<float>(self+0x104,turn);
    auto direction=vu::lqc2(sp+0x70), squared=t35vu::squaredLength(vu::reg(5),direction), normal=vu::reg(6);
    normal=t35vu::normalise(direction,squared,normal);
    vu::set(4,direction); vu::set(5,squared); vu::set(6,normal); vu::sqc2(sp+0x70,normal);
    t35vu::makeIdentity(sp+0x80);
    (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0x80),gptr<float>(self+0xc0),gptr<float>(sp+0x70),turn*dt);
    t35vu::multiplyRows(self+0x80,sp+0x80,self+0x80,4);
    t35vu::multiplyRows(self+0xc0,sp+0x80,self+0xc0,1);
    render413(self);
    auto a=vu::lqc2(self+0xc0), b=vu::lqc2(sp+0x70);
    a=vu::mul<vu::XYZ>(a,a,b); a=vu::add<vu::X>(a,a,vu::bc<1>(a)); a=vu::add<vu::X>(a,a,vu::bc<2>(a));
    vu::set(4,a); vu::set(5,b);
    ::ga2::setGpr128(25,_mm_castps_si128(a));
    float cosine=vu::lane<vu::x>(a);
    if(!(cosine<1.f)) cosine=1.f; else if(cosine< -1.f) cosine=-1.f;
    const float angle=Libc_acosf_C05483(cosine);
    const uint32_t currentInfo=load<uint32_t>(self+0xd4);
    const uint32_t base=load<uint32_t>(self+0xfc)?0xcc:0x9c;
    float change=0.f;
    if(angle<=load<float>(currentInfo+base+0x0c)) change=load<float>(currentInfo+base+8);
    else if(load<float>(currentInfo+base+0x10)<=angle) change=-load<float>(currentInfo+base+8);
    float speed=load<float>(self+0xd0)+change*dt;
    store<float>(self+0xd0,speed);
    const float upper=load<float>(currentInfo+base), lower=load<float>(currentInfo+base+4);
    if(speed<upper) { if(speed<lower) speed=lower; }
    else if(upper<lower) speed=lower; else speed=upper;
    store<float>(self+0xd0,speed);
}
}

// orig mugen-1 0x1d97b8, eigou-1 0x1e10e8, eigou-2 0x1da350; cluster C03138
// UNVERIFIED: collision, scene notification and turn paths need integrated original comparison.
void C03138(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x130);
    w114::save(frame,0xe0,16); w114::save(frame,0xe8,17);
    w114::save(frame,0xf0,18); w114::save(frame,0xf8,19);
    w114::save(frame,0x100,20); w114::save(frame,0x108,21);
    w114::save(frame,0x110,22); w114::save(frame,0x118,31);
    const uint32_t s=self.addr, sp=frame.addr();
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x120,ctx->f[20]);
    struct Restore { uint32_t sp; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(sp+0x120); } } restore{sp};
    ctx->f[20]=dt;
    store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x38,1);
#if GA2_DISC_IS(EIGOU_1)
    for(uint32_t off : {0x20u,0x24u,0x28u,0x2cu,0x34u,0x3cu,0x40u,0x44u}) store<uint32_t>(sp+off,0);
#else
    for(uint32_t off : {0x20u,0x24u,0x28u,0x2cu,0x34u,0x3cu,0x40u}) store<uint32_t>(sp+off,0);
#endif
    const float delay=load<float>(s+0xf4);
    if(0.f<delay) { store<float>(s+0xf4,delay-dt); return; }
    const float speed=load<float>(s+0xd0);
    float movement[3];
    for(unsigned i=0;i<3;++i) movement[i]=(load<float>(s+0xc0+4*i)*speed)*dt;
    store<uint32_t>(s+0xf4,0); store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    for(unsigned i=0;i<3;++i) {
        const float position=load<float>(s+0x70+4*i);
        float next=position+movement[i];
#if GA2_DISC_IS(MUGEN_1)
        // The reference adds x and y to the position registers, but z to the step register.
        // Preserve the first operand's quieted payload when both inputs are NaNs.
        if(position!=position && movement[i]!=movement[i])
            next=::ga2::floatFromBits(::ga2::bitsOfFloat(i==2?movement[i]:position)|0x00400000u);
#endif
        store<float>(sp+0x10+4*i,next); store<float>(sp+4*i,next-movement[i]);
        store<float>(s+0x70+4*i,next);
    }
    const uint32_t info=load<uint32_t>(s+0xd4), owner=load<uint32_t>(s+0xd8);
    const bool alternate=load<uint32_t>(s+0xfc)!=0;
    store<uint32_t>(sp+0x20,load<uint32_t>(info+(alternate?0xb4:0x20)));
    store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168));
    store<uint32_t>(sp+0x28,load<uint32_t>(info+(alternate?0xc0:0x30)));
    t35vu::makeIdentity(load<uint32_t>(s+0x64)+0x10);
    (void)Libc_memset(gptr<void>(sp+0x70),0,0x10);
    const uint32_t index=load<uint32_t>(s+0xe8), target=load<uint32_t>(s+0xdc);
    const uint32_t entry=load<uint32_t>(s+0xe0)+(index<<4);
    auto aim=vu::lqc2(entry);
    if(!alternate) { const auto base=vu::lqc2(target+0x190); aim=vu::add<vu::XYZW>(base,base,aim); vu::set(5,vu::lqc2(entry)); }
    const auto position=vu::lqc2(s+0x70);
    aim=vu::sub<vu::XYZW>(aim,aim,position); vu::set(4,aim); vu::set(5,position); vu::sqc2(sp+0x70,aim);
    const uint32_t marker=load<uint32_t>(load<uint32_t>(s+0xe4)+(index<<2));
    if(marker && load<uint32_t>(marker+0x94)) store<uint32_t>(s+0xec,1);
    if(!active413(target)) store<uint32_t>(s+0xec,1);
    const float remaining=length413(sp+0x70);
    auto start=vu::lqc2(sp), end=vu::lqc2(sp+0x10);
    auto difference=vu::sub<vu::XYZ>(end,start,end);
    auto squared=t35vu::squaredLength(difference,difference);
    vu::set(4,start); vu::set(5,squared);
    const float moved=vu::sqrt(vu::lane<vu::x>(squared)); vu::setQ(moved);
    if(remaining<moved) store<uint32_t>(s+0xec,1);
    const float third=::ga2::fdivS(load<float>(info+0x34),3.f);
    if(third+third<load<float>(s+0xf0)) store<uint32_t>(s+0xec,1);
    const float timerLimit=load<float>(owner+ownerTime+(alternate?4u:0u));
    if(load<float>(s+0x100)<timerLimit || load<uint32_t>(s+0xec)) render413(s);
    else turn413(s,sp,dt);
    Game_ProbeThenIntersect_C01693(gptr<void>(game413()),gptr<void>(sp));
    const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[2]));
    if(hit) {
        if(load<uint32_t>(hit+0x16c)!=hitKind) {
#if GA2_DISC_IS(EIGOU_1)
            for(uint32_t off=0;off<0x14;off+=4) store<uint32_t>(sp+0xc0+off,0);
#endif
            store<uint32_t>(sp+0xc0,load<uint32_t>(hit+0x168));
            for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0xc4+4*i,load<uint32_t>(sp+0x20+4*i));
            store<uint32_t>(sp+0xd0,0);
            Game_TransferSlotAmount_C01654(gptr<void>(game413()),gptr<void>(sp+0xc0));
        }
        (void)Game_CreateMappedModelEffect_C02462(gptr<void>(s+0x70),load<uint32_t>(load<uint32_t>(s+0xd8)+0x170),gptr<void>(0),1,0.5f,1.5f);
        const int32_t next=static_cast<int32_t>(load<uint32_t>(s+0xe8)+1u); store<int32_t>(s+0xe8,next);
        auto heading=vu::lqc2(s+0xc0), factor=t35vu::mfc1Qmtc2(25,-1.f);
        heading=vu::mul<vu::XYZW>(heading,heading,vu::bc<0>(factor)); vu::set(4,heading); vu::set(5,factor); vu::sqc2(s+0xc0,heading);
        for(unsigned i=0;i<3;++i) store<float>(s+0x70+4*i,load<float>(s+0x70+4*i)+(load<float>(s+0xc0+4*i)*load<float>(s+0xd0))*dt);
        if(next>=load<int32_t>(s+0xf8)) finishHit413(s);
        return;
    }
    const float turnTime=load<float>(s+0x100);
    if(0.5f<=turnTime) store<float>(s+0xf0,load<float>(s+0xf0)+dt);
    else store<float>(s+0x100,turnTime+dt);
    const float duration=load<float>(info+(alternate?0xc4:0x34));
    if(duration<=load<float>(s+0xf0)) finishTimed413(s);
}
#endif
GA2_END_DISC_NS
