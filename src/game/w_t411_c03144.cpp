#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t unitKind=0x14, unitList=0x764, ownerBusy=0x398;
constexpr uint32_t previousPosition=0x380, hitPoints=0x208, gameMode=0x4f0, modelTable=0x728, modelPools=0x734;
#else
constexpr uint32_t unitKind=0x0a, unitList=0x684, ownerBusy=0x378;
constexpr uint32_t previousPosition=0x360, hitPoints=0x204, gameMode=0x450, modelTable=0x664, modelPools=0x670;
#endif
uint64_t signedAddress411(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
void copyQuad411(uint32_t dst,uint32_t src) { ::ga2::store128(dst,::ga2::load128(src)); }
void copyMatrix411(uint32_t dst,uint32_t src)
{
    const auto a=::ga2::load128(src), b=::ga2::load128(src+0x10);
    const auto c=::ga2::load128(src+0x20), d=::ga2::load128(src+0x30);
    ::ga2::store128(dst,a); ::ga2::store128(dst+0x10,b);
    ::ga2::store128(dst+0x20,c); ::ga2::store128(dst+0x30,d);
}
uint32_t game411() { return load<uint32_t>(kData_Ptr_Game_t200); }
void updateAnimation411(uint32_t model,float dt)
{
    EffectModelAnimUpdate(gptr<void>(model),dt);
    Common_UpdateObjectFrames(gptr<void>(model));
}
void queue411(uint32_t self,bool clearOwner)
{
    if(clearOwner) store<uint32_t>(load<uint32_t>(self+0x78)+ownerBusy,0);
    Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}
uint32_t handleTable411()
{
    uint32_t table=load<uint32_t>(kData_Ptr_HandleTable_t104);
    if (!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kData_Ptr_HandleTable_t104,table);
    }
    return table;
}
void sound411(uint32_t id,uint32_t position)
{
    Game_UpdateVoiceReference_C01873(gptr<void>(id),signedAddress411(position));
}
uint32_t probe411(uint32_t frame)
{
    Game_ProbeThenIntersect_C01693(gptr<void>(game411()),gptr<void>(frame));
    return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
}
void initialiseProbe411(uint32_t sp)
{
    for(uint32_t o=0x20;o<=0x40;o+=4) store<uint32_t>(sp+o,0);
    store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x38,1);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
}
void probeFlags411(uint32_t sp)
{
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x34,1); store<uint32_t>(sp+0x3c,1);
#else
    (void)sp;
#endif
}
void targetPoint411(uint32_t self)
{
    const uint32_t target=load<uint32_t>(self+0x7c);
    copyQuad411(self+0xf0,target+0x190);
    if (load<uint32_t>(target+0x16c)!=unitKind) return;
    const uint32_t list=load<uint32_t>(target+unitList);
    const int32_t count=Game_CountWordsBetweenOffsets_C02351(gptr<void>(list));
    int32_t index=load<int32_t>(self+0x100);
    if (!(index<count)) {
#if GA2_DISC_IS(EIGOU_1)
        if (count<2) index=static_cast<int32_t>(Game_TransformByEntryMatrix_C02352(gptr<void>(list),gptr<void>(self+0xf0),0));
        else {
            const int32_t value=static_cast<int32_t>(Common_RandomNext31());
            index=static_cast<int32_t>(Game_TransformByEntryMatrix_C02352(gptr<void>(list),gptr<void>(self+0xf0),value%(count-1)));
        }
#else
        const int32_t value=static_cast<int32_t>(Common_RandomNext31());
        const int32_t divisor=Game_CountWordsBetweenOffsets_C02351(gptr<void>(list))-1;
        if (!divisor) trap::breakAt(kAddr_C03144+0x28c,kAddr_C03144+0x288);
        const int32_t remainder=divisor ? value%divisor : value;
        index=static_cast<int32_t>(Game_TransformByEntryMatrix_C02352(gptr<void>(list),gptr<void>(self+0xf0),remainder));
#endif
        store<int32_t>(self+0x100,index);
    }
    (void)Game_TransformByEntryMatrix_C02352(gptr<void>(list),gptr<void>(self+0xf0),index);
}
void launchDelay411(uint32_t self)
{
    const uint32_t info=load<uint32_t>(self+0x6c);
    if (load<uint32_t>(self+0x130)==load<uint32_t>(kData_ExtraWord_t199)) {
        const uint32_t sprite=Game_NewIndexedCloneSprite_C02404(0x5d,signedAddress411(load<uint32_t>(info+8)),1,0,0.f,0.f,0.f).addr;
        store<uint32_t>(self+0x130,load<uint32_t>(sprite+0x30));
        if (load<uint32_t>(info+4)==0x23f0) C01941(gptr<void>(load<uint32_t>(self+0x78)),0x33);
    }
}
void completeDelay411(uint32_t self)
{
    ::ga2::g_env.ctx->f[20]=0.f;
    const uint32_t info=load<uint32_t>(self+0x6c);
    uint32_t model=load<uint32_t>(self+0x64);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.f);
    model=load<uint32_t>(self+0x64);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(model+4)),1);
    store<float>(self+0x70,0.f);
    const uint32_t matrix=load<uint32_t>(info+8);
    (void)Game_NewIndexedCloneSprite_C02404(0x43,signedAddress411(matrix),1,0,0.f,0.f,0.f);
    sound411(0x27,matrix+0x30);
    if (load<uint32_t>(info+4)==0x23f0) C01941(gptr<void>(load<uint32_t>(self+0x78)),0x34);
}
void accelerate411(uint32_t self,float dt)
{
    float amount=load<float>(self+0x120);
    const float limit=load<float>(self+0x124);
    if(amount<limit) { amount=amount+limit*dt; store<float>(self+0x120,amount); }
    if(limit<=amount) store<float>(self+0x120,limit);
}
void impactProbe411(uint32_t self,uint32_t sp)
{
    const float scale=load<float>(self+0x124)*10.f;
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x70+4*i,load<uint32_t>(self+0xd0+4*i));
    auto v=vu::lqc2(sp+0x70), factor=t35vu::mfc1Qmtc2(25,scale);
    v=vu::mul<vu::XYZW>(v,v,vu::bc<0>(factor)); vu::set(4,v); vu::set(5,factor); vu::sqc2(sp+0x70,v);
    for(unsigned i=0;i<3;++i) {
        const float p=load<float>(self+0x80+4*i), d=load<float>(sp+0x70+4*i);
        store<float>(sp+4*i,p+(-d)); store<float>(sp+0x10+4*i,p+d*(-6.f));
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    store<uint32_t>(sp+0x20,0); store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(self+0x78)+0x168));
    store<uint32_t>(sp+0x28,0); probeFlags411(sp);
    const uint32_t hit=probe411(sp);
    if(hit) {
        store<uint32_t>(self+0x7c,hit); store<uint32_t>(self+0x104,3);
        (void)Game_NewSlotSprite_C02970(4,0,load<float>(self+0x80),load<float>(self+0x84),load<float>(self+0x88));
        sound411(0x28,self+0x80);
    }
}
void steer411(uint32_t self,uint32_t sp,float dt)
{
    if(load<uint32_t>(kData_ClearC_t199)) return;
    (void)Libc_memset(gptr<void>(sp+0x80),0,0x10);
    auto a=vu::lqc2(self+0xf0), b=vu::lqc2(self+0x80);
    a=vu::sub<vu::XYZW>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(sp+0x80,a);
    auto length=t35vu::squaredLength(vu::reg(5),a), normal=vu::reg(6);
    normal=t35vu::normalise(a,length,normal); vu::set(4,a); vu::set(5,length); vu::set(6,normal); vu::sqc2(sp+0x80,normal);
    auto direction=vu::lqc2(self+0x90);
    auto dot=vu::mul<vu::XYZ>(direction,direction,normal);
    dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot)); dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
    vu::set(4,dot); vu::set(5,normal);
    float cosine=vu::lane<vu::x>(dot);
    if (1.f<=cosine) cosine=1.f; else if(cosine< -1.f) cosine=-1.f;
    const float angle=Libc_acosf_C05483(cosine);
    const uint32_t info=load<uint32_t>(self+0x6c);
    float rate=0.f;
    if(angle<=load<float>(info+0xa8)) rate=load<float>(info+0xa4);
    else if(load<float>(info+0xac)<=angle) rate=-load<float>(info+0xa4);
    const float factor=::ga2::fdivS(load<float>(self+0x120),5.f);
    float speed=load<float>(self+0xa0)+rate*factor*dt;
    store<float>(self+0xa0,speed);
    float lower=load<float>(info+0xa0), upper=load<float>(info+0x9c);
    if(lower<lower*factor) lower=lower*factor;
    if(upper<upper*factor) upper=upper*factor;
    if(upper<=speed) speed=upper;
    if(speed<lower) store<float>(self+0xa0,lower);
    else if(load<float>(self+0xa0)<upper) store<float>(self+0xa0,load<float>(self+0xa0));
    else store<float>(self+0xa0,upper);
    t35vu::makeIdentity(sp+0x90);
    const float turn=static_cast<float>(load<int32_t>(info+0x98))*::ga2::floatFromBits(0x3c8efa34)*dt;
    (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0x90),gptr<float>(self+0x90),gptr<float>(sp+0x80),turn);
    t35vu::multiplyRows(self+0xb0,sp+0x90,self+0xb0,4);
    copyQuad411(self+0x90,self+0xd0);
}
void move411(uint32_t self,float dt)
{
    const float speed=load<float>(self+0xa0);
    for(unsigned i=0;i<3;++i)
        store<float>(self+0x80+4*i,load<float>(self+0x80+4*i)+load<float>(self+0x90+4*i)*speed*dt);
}
void scalePosition411(uint32_t model)
{
    const float scale=::ga2::floatFromBits(0x3a83126e);
    const float x=load<float>(model+0x40)*scale, z=load<float>(model+0x48)*scale;
    store<uint32_t>(model+0x44,0); store<float>(model+0x40,x); store<float>(model+0x48,z);
}
void finalEffect411(uint32_t self,uint32_t sp,float dt)
{
    const uint32_t target=load<uint32_t>(self+0x7c), owner=load<uint32_t>(self+0x78);
    if (!load<uint32_t>(self+0x10c)) {
        ::ga2::g_env.ctx->f[20]=100.f;
        ::ga2::g_env.ctx->f[21]=1.f;
        for(unsigned i=0;i<3;++i) {
            const float p=load<float>(target+0x190+4*i);
            store<float>(sp+4*i,p-100.f); store<float>(sp+0x10+4*i,p);
        }
        store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
        if(load<uint32_t>(target+0x16c)==unitKind) {
            (void)Game_TransformByEntryMatrix_C02352(gptr<void>(load<uint32_t>(target+unitList)),gptr<void>(sp+0xe0),0);
            for(unsigned i=0;i<3;++i) { const float p=load<float>(sp+0xe0+4*i); store<float>(sp+4*i,p-100.f); store<float>(sp+0x10+4*i,p); }
        }
        store<uint32_t>(sp+0x20,load<uint32_t>(load<uint32_t>(self+0x6c)+0x20));
        store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168)); store<uint32_t>(sp+0x28,0); probeFlags411(sp);
        const uint32_t hit=probe411(sp);
        if(hit && load<uint32_t>(hit+0x16c)!=unitKind) {
            store<uint32_t>(sp+0xf0,load<uint32_t>(hit+0x168));
            for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0xf4+4*i,load<uint32_t>(sp+0x20+4*i));
            store<uint32_t>(sp+0x100,0);
            Game_TransferSlotAmount_C01654(gptr<void>(game411()),gptr<void>(sp+0xf0));
        }
        const uint32_t game=game411(), table=load<uint32_t>(game+modelTable);
        const uint32_t effect=Common_CloneModel_C00641(gptr<void>(game+modelPools),gptr<void>(load<uint32_t>(table+0x4c))).addr;
        store<uint32_t>(self+0x68,effect);
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(effect+4)),0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x68)+4)),1);
        store<uint32_t>(self+0x10c,1);
        sound411(0x29,self+0x80);
    }
    const uint32_t effect=load<uint32_t>(self+0x68);
    t35vu::makeIdentity(effect+0x10);
    copyQuad411(sp+0x110,self+0xd0);
    auto direction=vu::lqc2(sp+0x110), factor=t35vu::mfc1Qmtc2(25,load<float>(self+0x124)*25.f);
    direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<0>(factor));
    vu::set(4,direction); vu::set(5,factor); vu::sqc2(sp+0x110,direction);
    const auto position=vu::lqc2(self+0x80);
    direction=vu::add<vu::XYZ>(direction,direction,position); vu::set(4,direction); vu::set(5,position); vu::sqc2(sp+0x110,direction);
    sceVu0TransMatrix(gptr<float>(effect+0x10),gptr<float>(effect+0x10),gptr<float>(sp+0x110));
    if(!load<uint32_t>(self+0x12c)) scalePosition411(effect);
    updateAnimation411(effect,dt);
    const uint32_t info=load<uint32_t>(load<uint32_t>(self+0x68)+4);
    if(!load<uint32_t>(self+0x128) && !Axl_GetBit0OfWord0(gptr<void>(info))) { queue411(self,false); return; }
    if(!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(self+0x68)+4)))) queue411(self,true);
}
}

// orig mugen-1 0x1dab08, eigou-1 0x1e2448, eigou-2 0x1db6a0; cluster C03144
// Advance the shot's delay, flight, impact and final model effect.
// UNVERIFIED: the full motion, allocation and collision paths require integrated original comparison.
void C03144(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x180);
    for (unsigned i=0;i<7;++i) w114::save(frame,0x120+8*i,16+i);
    w114::save(frame,0x158,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x160,ctx->f[20]); store<float>(sp+0x168,ctx->f[21]); store<float>(sp+0x170,ctx->f[22]);
    struct Restore { uint32_t sp; ~Restore() { auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x160); c->f[21]=load<float>(sp+0x168); c->f[22]=load<float>(sp+0x170); } } restore{sp};
    ctx->f[22]=dt;
    initialiseProbe411(sp);
    if(load<int32_t>(s+0x100)==-1) { queue411(s,load<uint32_t>(s+0x128)!=0); return; }
    if(!load<uint32_t>(load<uint32_t>(s+0x78)+0x160)) return;
    const float delay=load<float>(s+0x70);
    if(0.f<delay) { store<float>(s+0x70,delay-dt); return; }
    if(delay<0.f) {
        launchDelay411(s);
        if(HandleTable_GetValue(gptr<void>(handleTable411()),load<uint32_t>(s+0x130))) return;
        completeDelay411(s);
    }
    uint32_t model=load<uint32_t>(s+0x64);
    t35vu::makeIdentity(model+0x10);
    targetPoint411(s);
    int32_t state=load<int32_t>(s+0x104);
    if(state==0) { state=1; store<int32_t>(s+0x104,state); store<float>(s+0x120,1.f); }
    if(state>=0 && state<3) accelerate411(s,dt);
    const uint32_t mode=load<uint32_t>(game411()+gameMode);
    store<uint32_t>(s+0x12c,mode);
    model=load<uint32_t>(s+0x64);
    if(!mode) for(uint32_t o : {0x38u,0x10u,0x24u}) store<float>(model+o,::ga2::floatFromBits(0x3a83126e));
    store<float>(model+0x38,load<float>(model+0x38)*load<float>(s+0x120));
    if(state==2) { impactProbe411(s,sp); state=load<int32_t>(s+0x104); }
    if(state==0 || state==1) {
        const uint32_t matrix=load<uint32_t>(load<uint32_t>(s+0x6c)+8);
        copyMatrix411(s+0xb0,matrix);
        store<uint32_t>(s+0xe8,0); store<uint32_t>(s+0xe4,0); store<uint32_t>(s+0xe0,0);
        if(state==0) copyQuad411(s+0x80,matrix+0x30);
        else {
            const float speed=load<float>(s+0xa0);
            store<float>(s+0x74,load<float>(s+0x74)+speed*dt);
            move411(s,dt);
            const float random=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),::ga2::floatFromBits(0x4effffff));
            float delta=(random-0.5f)*500.f;
            ctx->f[20]=delta;
            if(!(Common_RandomNext31()&1)) delta=-delta;
            if(delta+3500.f<load<float>(s+0x74)) store<uint32_t>(s+0x104,2);
        }
    } else if(state==2) {
        steer411(s,sp,dt);
        move411(s,dt);
    } else if(state==3) {
        const uint32_t target=load<uint32_t>(s+0x7c);
        if(load<float>(target+0x1b8)!=0.f) {
            auto a=vu::lqc2(target+0x190), b=vu::lqc2(target+previousPosition);
            a=vu::sub<vu::XYZ>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(sp+0xd0,a);
            auto pos=vu::lqc2(s+0x80); a=vu::add<vu::XYZW>(pos,pos,a); vu::set(4,a); vu::set(5,vu::lqc2(sp+0xd0)); vu::sqc2(s+0x80,a);
        }
        if(load<uint32_t>(s+0x128)) store<uint32_t>(kData_ClearC_t199,1);
    }
    model=load<uint32_t>(s+0x64);
    t35vu::multiplyRows(model+0x10,s+0xb0,model+0x10,4);
    sceVu0TransMatrix(gptr<float>(model+0x10),gptr<float>(model+0x10),gptr<float>(s+0x80));
    if(!load<uint32_t>(s+0x12c)) scalePosition411(model);
    updateAnimation411(model,dt);
    if(load<uint32_t>(s+0x128)) {
        if(load<int32_t>(load<uint32_t>(s+0x7c)+hitPoints)<1 && !load<uint32_t>(kData_ClearC_t199) && load<int32_t>(s+0x104)!=3)
            store<uint32_t>(kData_ClearC_t199,1);
        if(load<uint32_t>(kData_ClearC_t199)) store<float>(kData_ClearD_t199,load<float>(kData_ClearD_t199)+dt);
    }
    if(!(1.5f<=load<float>(kData_ClearD_t199))) return;
    if(load<int32_t>(s+0x104)!=3) { queue411(s,load<uint32_t>(s+0x128)!=0); return; }
    finalEffect411(s,sp,dt);
}
#endif
GA2_END_DISC_NS
