#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;

uint32_t game7079() { return load<uint32_t>(kData_GamePtr_t199); }
void copyVector7079(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void copyMatrix7079(uint32_t dst,uint32_t src)
{
    const auto a=::ga2::load128(src), b=::ga2::load128(src+0x10);
    const auto c=::ga2::load128(src+0x20), d=::ga2::load128(src+0x30);
    ::ga2::store128(dst,a); ::ga2::store128(dst+0x10,b);
    ::ga2::store128(dst+0x20,c); ::ga2::store128(dst+0x30,d);
}
void queue7079(uint32_t self,bool clearOwner)
{
    if(clearOwner) store<uint32_t>(load<uint32_t>(self+0x78)+0x338,0);
    Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}
void sound7079(uint32_t id,uint32_t position)
{
    Game_UpdateModelVoice_C06833(gptr<void>(id),static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(position))));
}
uint32_t probe7079(uint32_t frame)
{
    const uint32_t game=game7079();
    return load<uint32_t>(game+0x54c) ? Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(frame))
                                      : Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(frame));
}
void target7079(uint32_t self)
{
    const uint32_t target=load<uint32_t>(self+0x7c);
    if(load<uint32_t>(game7079()+0x54c)) { copyVector7079(self+0xf0,target+0x180); return; }
    const gptr<void> list(load<uint32_t>(target+0x624));
    int32_t index=load<int32_t>(self+0x100);
    if(index>=Game_CountWordsBetweenOffsets_C02351(list)) {
        const int32_t random=static_cast<int32_t>(Common_RandomNext31());
        const int32_t divisor=Game_CountWordsBetweenOffsets_C02351(list)-1;
        if(!divisor) {
            constexpr uint32_t at=GA2_DISC_IS(ZETTAI)?0x1b3b90u:0x1b5630u;
            trap::breakAt(at,at-4);
        }
        const int32_t remainder=divisor?random%divisor:random;
        index=static_cast<int32_t>(Game_TransformByEntryMatrix_C02352(list,gptr<void>(self+0xf0),remainder));
        store<int32_t>(self+0x100,index);
    }
    (void)Game_TransformByEntryMatrix_C02352(list,gptr<void>(self+0xf0),index);
}
void updateScale7079(uint32_t self,float dt)
{
    const int32_t state=load<int32_t>(self+0x104);
    float scale=load<float>(self+0x120);
    if(state==0) {
        if(scale<1.f) { scale+=load<float>(load<uint32_t>(self+0x78)+0x9a8)*dt; store<float>(self+0x120,scale); }
        if(1.f<=scale) { store<float>(self+0x120,1.f); store<uint32_t>(self+0x104,1); }
    } else if(state>0 && state<3) {
        const float limit=load<float>(self+0x124);
        if(scale<limit) { scale+=limit*dt; store<float>(self+0x120,scale); }
        if(limit<=scale) store<float>(self+0x120,limit);
    }
}
void impactProbe7079(uint32_t self,uint32_t sp)
{
    const float scale=load<float>(self+0x124)*10.f;
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x60+4*i,load<uint32_t>(self+0xd0+4*i));
    auto direction=vu::lqc2(sp+0x60), factor=t35vu::mfc1Qmtc2(25,scale);
    direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(factor));
    vu::set(4,direction); vu::set(5,factor); vu::sqc2(sp+0x60,direction);
    for(unsigned i=0;i<3;++i) {
        const float p=load<float>(self+0x80+4*i), d=load<float>(sp+0x60+4*i);
        store<float>(sp+4*i,p+(d+d)); store<float>(sp+0x10+4*i,p+d*3.f);
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    store<uint32_t>(sp+0x20,0); store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(self+0x78)+0x168));
    store<uint32_t>(sp+0x28,0);
    const uint32_t hit=probe7079(sp);
    if(hit) {
        store<uint32_t>(self+0x7c,hit); store<uint32_t>(self+0x104,3);
        sound7079(0x28,self+0x80);
    }
}
void steer7079(uint32_t self,uint32_t sp,float dt)
{
    if(load<uint32_t>(kData_ClearA_t199)) return;
    (void)Libc_memset(gptr<void>(sp+0x70),0,0x10);
    auto from=vu::lqc2(self+0xf0), position=vu::lqc2(self+0x80);
    auto direction=vu::sub<vu::XYZW>(from,from,position);
    vu::set(4,direction); vu::set(5,position); vu::sqc2(sp+0x70,direction);
    auto length=t35vu::squaredLength(vu::reg(5),direction), normal=vu::reg(6);
    normal=t35vu::normalise(direction,length,normal);
    vu::set(4,direction); vu::set(5,length); vu::set(6,normal); vu::sqc2(sp+0x70,normal);
    auto heading=vu::lqc2(self+0x90);
    auto dot=vu::mul<vu::XYZ>(heading,heading,normal);
    dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot)); dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
    vu::set(4,dot); vu::set(5,normal);
    float cosine=vu::lane<vu::x>(dot);
    if(1.f<cosine) cosine=1.f; else if(cosine< -1.f) cosine=-1.f;
    const float angle=Libc_acosf_C05483(cosine);
    const uint32_t info=load<uint32_t>(self+0x6c);
    float change=0.f;
    if(angle<=load<float>(info+0x78)) change=load<float>(info+0x74);
    else if(load<float>(info+0x7c)<=angle) change=-load<float>(info+0x74);
    float speed=load<float>(self+0xa0)+change*dt;
    store<float>(self+0xa0,speed);
    if(load<float>(info+0x6c)<=speed) { speed=load<float>(info+0x6c); store<float>(self+0xa0,speed); }
    if(speed<=load<float>(info+0x70)) store<float>(self+0xa0,load<float>(info+0x70));
    t35vu::makeIdentity(sp+0x80);
    const float turn=static_cast<float>(load<int32_t>(info+0x68))*::ga2::floatFromBits(0x3c8efa34)*dt;
    (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0x80),gptr<float>(self+0x90),gptr<float>(sp+0x70),turn);
    t35vu::multiplyRows(self+0xb0,sp+0x80,self+0xb0,4);
    copyVector7079(self+0x90,self+0xd0);
}
void move7079(uint32_t self,float dt)
{
    const float speed=load<float>(self+0xa0);
    for(unsigned i=0;i<3;++i)
        store<float>(self+0x80+4*i,load<float>(self+0x80+4*i)+(load<float>(self+0x90+4*i)*speed)*dt);
}
void scaleTranslation7079(uint32_t model)
{
    const float scale=::ga2::floatFromBits(0x3a83126e);
    const float x=load<float>(model+0x40)*scale,z=load<float>(model+0x48)*scale;
    store<uint32_t>(model+0x44,0); store<float>(model+0x40,x); store<float>(model+0x48,z);
}
void animate7079(uint32_t model,float dt)
{
    EffectModelAnimUpdate(gptr<void>(model),dt);
    Common_UpdateObjectFrames(gptr<void>(model));
}
void finalEffect7079(uint32_t self,uint32_t sp,float dt)
{
    const uint32_t target=load<uint32_t>(self+0x7c), owner=load<uint32_t>(self+0x78);
    if(!load<uint32_t>(self+0x10c)) {
        uint32_t point=target+0x180;
        if(!load<uint32_t>(game7079()+0x54c)) {
            (void)Game_TransformByEntryMatrix_C02352(gptr<void>(load<uint32_t>(target+0x624)),gptr<void>(sp+0xd0),0);
            point=sp+0xd0;
        }
        for(unsigned i=0;i<3;++i) {
            const float v=load<float>(point+4*i);
            store<float>(sp+4*i,v-100.f); store<float>(sp+0x10+4*i,v);
        }
        store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
        store<uint32_t>(sp+0x20,load<uint32_t>(load<uint32_t>(self+0x6c)+0x1c));
        store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168)); store<uint32_t>(sp+0x28,0);
        const uint32_t hit=probe7079(sp);
        const uint32_t game=game7079();
        if(hit && load<uint32_t>(game+0x54c)) {
            store<uint32_t>(sp+0xe0,load<uint32_t>(hit+0x168));
            store<uint32_t>(sp+0xe4,load<uint32_t>(sp+0x20)); store<uint32_t>(sp+0xe8,load<uint32_t>(sp+0x24));
            store<uint32_t>(sp+0xec,load<uint32_t>(sp+0x28)); store<uint32_t>(sp+0xf0,0);
            Game_StepUnitEntry_C06808(gptr<void>(game),gptr<int32_t>(sp+0xe0));
        }
        const uint32_t currentGame=game7079();
        const uint32_t descriptor=load<uint32_t>(load<uint32_t>(currentGame+0x5b4)+0x5c);
        const uint32_t effect=Common_CloneModel_C00641(gptr<void>(currentGame+0x5c0),gptr<void>(descriptor)).addr;
        store<uint32_t>(self+0x68,effect);
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(effect+4)),0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x68)+4)),1);
        store<uint32_t>(self+0x10c,1);
        sound7079(0x29,self+0x80);
    }
    const uint32_t effect=load<uint32_t>(self+0x68);
    t35vu::makeIdentity(effect+0x10);
    copyVector7079(sp+0x100,self+0xd0);
    auto direction=vu::lqc2(sp+0x100), factor=t35vu::mfc1Qmtc2(25,load<float>(self+0x124)*25.f);
    direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(factor));
    vu::set(4,direction); vu::set(5,factor); vu::sqc2(sp+0x100,direction);
    const auto position=vu::lqc2(self+0x80);
    direction=vu::add<vu::XYZ>(direction,direction,position);
    vu::set(4,direction); vu::set(5,position); vu::sqc2(sp+0x100,direction);
    sceVu0TransMatrix(gptr<float>(effect+0x10),gptr<float>(effect+0x10),gptr<float>(sp+0x100));
    if(!load<uint32_t>(self+0x12c)) scaleTranslation7079(effect);
    animate7079(effect,dt);
    if(!load<uint32_t>(self+0x128) && !Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x68)+4)))) {
        queue7079(self,false); return;
    }
    if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x68)+4)))) queue7079(self,true);
}
}

// orig zettai 0x1b39f8, mugen-2 0x1b5498; cluster C07079
// Advance the shot effect through launch, steering, collision and cleanup.
// UNVERIFIED: allocation, collision and full motion paths await integrated comparison.
void C07079(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x160);
    for(unsigned i=0;i<7;++i) w114::save(frame,0x110+8*i,16+i);
    w114::save(frame,0x148,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x150,ctx->f[20]); store<float>(sp+0x158,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore(){ auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x150); c->f[21]=load<float>(sp+0x158); } } restore{sp};
    ctx->f[20]=0.f; ctx->f[21]=dt;
    store<uint32_t>(sp+0x2c,0); store<uint32_t>(sp+0x30,2);
    for(uint32_t o : {0x20u,0x24u,0x28u,0x38u,0x3cu,0x34u}) store<uint32_t>(sp+o,0);
    if(load<int32_t>(s+0x100)==-1) { queue7079(s,load<uint32_t>(s+0x128)!=0); return; }
    if(!load<uint32_t>(load<uint32_t>(s+0x78)+0x160)) return;
    const float delay=load<float>(s+0x70);
    if(0.f<delay) { store<float>(s+0x70,delay-dt); return; }
    if(delay<0.f) {
        uint32_t model=load<uint32_t>(s+0x64);
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(s+0x64)+4)),1);
        store<uint32_t>(s+0x70,0);
        const uint32_t info=load<uint32_t>(s+0x6c), matrix=load<uint32_t>(info+8);
        (void)Game_NewSlotSprite_C02970(3,info,load<float>(matrix+0x30),load<float>(matrix+0x34),load<float>(matrix+0x38));
        sound7079(0x27,load<uint32_t>(load<uint32_t>(s+0x6c)+8)+0x30);
    }
    uint32_t model=load<uint32_t>(s+0x64);
    t35vu::makeIdentity(model+0x10);
    target7079(s); updateScale7079(s,dt);
    store<uint32_t>(s+0x12c,Game_GetWord448(gptr<void>(game7079())));
    model=load<uint32_t>(s+0x64);
    if(!load<uint32_t>(s+0x12c)) for(uint32_t o : {0x38u,0x10u,0x24u}) store<uint32_t>(model+o,0x3a83126e);
    for(uint32_t o : {0x10u,0x24u,0x38u}) store<float>(model+o,load<float>(model+o)*load<float>(s+0x120));
    int32_t state=load<int32_t>(s+0x104);
    if(state==2) { impactProbe7079(s,sp); state=load<int32_t>(s+0x104); }
    if(state==0 || state==1) {
        const uint32_t matrix=load<uint32_t>(load<uint32_t>(s+0x6c)+8);
        copyMatrix7079(s+0xb0,matrix);
        store<uint32_t>(s+0xe8,0); store<uint32_t>(s+0xe4,0); store<uint32_t>(s+0xe0,0);
        if(state==0) copyVector7079(s+0x80,matrix+0x30);
        else {
            store<float>(s+0x74,load<float>(s+0x74)+load<float>(s+0xa0)*dt);
            move7079(s,dt);
            const float random=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),::ga2::floatFromBits(0x4effffff));
            float offset=(random-0.5f)*500.f; ctx->f[20]=offset;
            if(!(Common_RandomNext31()&1u)) offset=-offset;
            if(offset+3500.f<load<float>(s+0x74)) store<uint32_t>(s+0x104,2);
        }
    } else if(state==2) {
        steer7079(s,sp,dt); move7079(s,dt);
    } else if(state==3) {
        const uint32_t target=load<uint32_t>(s+0x7c);
        if(load<float>(target+0x1a8)!=0.f) {
            auto a=vu::lqc2(target+0x180), b=vu::lqc2(target+0x320);
            a=vu::sub<vu::XYZ>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(sp+0xc0,a);
            const auto position=vu::lqc2(s+0x80), displacement=vu::lqc2(sp+0xc0);
            a=vu::add<vu::XYZW>(position,position,displacement);
            vu::set(4,a); vu::set(5,displacement); vu::sqc2(s+0x80,a);
        }
        if(load<uint32_t>(s+0x128)) store<uint32_t>(kData_ClearA_t199,1);
    }
    model=load<uint32_t>(s+0x64);
    t35vu::multiplyRows(model+0x10,s+0xb0,model+0x10,4);
    sceVu0TransMatrix(gptr<float>(model+0x10),gptr<float>(model+0x10),gptr<float>(s+0x80));
    if(!load<uint32_t>(s+0x12c)) scaleTranslation7079(model);
    animate7079(model,dt);
    if(load<uint32_t>(s+0x128)) {
        if(load<int32_t>(load<uint32_t>(s+0x7c)+0x1d0)<1 && !load<uint32_t>(kData_ClearA_t199) && load<int32_t>(s+0x104)!=3)
            store<uint32_t>(kData_ClearA_t199,1);
        if(load<uint32_t>(kData_ClearA_t199)) store<float>(kData_ClearB_t199,load<float>(kData_ClearB_t199)+dt);
    }
    if(!(1.5f<=load<float>(kData_ClearB_t199))) return;
    if(load<int32_t>(s+0x104)!=3) { queue7079(s,load<uint32_t>(s+0x128)!=0); return; }
    finalEffect7079(s,sp,dt);
}
#endif
GA2_END_DISC_NS
