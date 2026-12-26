#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_FAMILY_IS(A)
constexpr uint32_t alive421=0x364,health421=0x1d0,position421=0x180;
constexpr uint32_t scratch421=0,rate421=0x58;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t alive421=0x3ec,health421=0x208,position421=0x190;
constexpr uint32_t scratch421=0x10,rate421=0x5c;
#else
constexpr uint32_t alive421=0x3bc,health421=0x204,position421=0x190;
constexpr uint32_t scratch421=0x10,rate421=0x5c;
#endif
uint64_t signed421(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
void liveReg421(unsigned reg,uint32_t n) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg],signed421(n)); }
uint32_t game421() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
bool live421(uint32_t unit) { return unit && load<uint32_t>(unit+alive421) && load<int32_t>(unit+health421)>0; }
void probe421(uint32_t data,uint32_t config,uint32_t sp) {
    for(unsigned off=0x20;off<=0x3c;off+=4) store<uint32_t>(sp+off,0);
#if !GA2_FAMILY_IS(A)
    store<uint32_t>(sp+0x38,1); store<uint32_t>(sp+0x40,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
#endif
    for(unsigned i=0;i<3;++i) { store<uint32_t>(sp+4*i,load<uint32_t>(data+0x60+4*i)); store<uint32_t>(sp+0x10+4*i,load<uint32_t>(data+0x50+4*i)); }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f); store<uint32_t>(sp+0x30,2);
    store<uint32_t>(sp+0x20,load<uint32_t>(config+0x10)); store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(data+0x78)+0x168));
    store<uint32_t>(sp+0x28,load<uint32_t>(config+0x1c));
    const uint32_t game=game421(); uint32_t hit;
#if GA2_FAMILY_IS(A)
    hit=load<uint32_t>(game+0x54c)?Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp)):
        Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    if(!hit) return;
    if(load<uint32_t>(game421()+0x54c)) {
        store<uint32_t>(sp+0x60,load<uint32_t>(hit+0x168));
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x64+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x70,0);
        Game_StepUnitEntry_C06808(gptr<void>(game421()),gptr<int32_t>(sp+0x60));
    }
    (void)Game_CreateModelTask_C07010(gptr<void>(data+0x50),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(load<uint32_t>(data+0x78)+0x168))),gptr<void>(0));
#else
    Game_ProbeThenIntersect_C01693(gptr<void>(game),gptr<void>(sp));
    hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    if(!hit) return;
    constexpr uint32_t special=GA2_DISC_IS(EIGOU_1)?0x14:0x0a;
    if(load<uint32_t>(hit+0x16c)!=special) {
        store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168));
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x74+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x80,0);
        Game_TransferSlotAmount_C01654(gptr<void>(game421()),gptr<void>(sp+0x70));
    }
    (void)Game_CreateMappedModelEffect_C02462(gptr<void>(data+0x50),load<uint32_t>(load<uint32_t>(data+0x78)+0x170),gptr<void>(0),1,0.5f,1.5f);
#endif
    store<uint32_t>(data+0xa0,1);
}
void steer421(uint32_t data,uint32_t config,uint32_t sp,float dt) {
    const uint32_t direction=sp+0x80+scratch421,desired=sp+0x90+scratch421,rotation=sp+0xa0+scratch421;
    (void)Libc_memset(gptr<void>(desired),0,0x10);
    auto target=vu::lqc2(load<uint32_t>(data+0x7c)+position421),offset=vu::lqc2(data+0x90);
    target=vu::add<vu::XYZW>(target,target,offset); vu::set(4,target); vu::set(5,offset); vu::sqc2(desired,target);
    target=vu::lqc2(desired); auto current=vu::lqc2(data+0x50);
    target=vu::sub<vu::XYZW>(target,target,current); vu::set(4,target); vu::set(5,current); vu::sqc2(desired,target);
    t213vu::normalize(desired); t35vu::makeIdentity(rotation);
    auto from=vu::lqc2(direction),to=vu::lqc2(desired);
    auto dot=vu::mul<vu::XYZ>(from,from,to); dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot)); dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
    vu::set(4,dot); vu::set(5,to); ::ga2::setGpr128(25,vu::qmfc2(dot));
    float value=vu::lane<vu::x>(dot); if(1.f<value)value=1.f; else if(value< -1.f)value=-1.f;
    const float angle=Libc_acosf_C05483(value);
    float step=0.f; if(angle<=load<float>(config+rate421+0x10)) step=load<float>(config+rate421+0x0c);
    else if(load<float>(config+rate421+0x14)<=angle) step=-load<float>(config+rate421+0x0c);
    float speed=load<float>(data+0x70)+step*dt; store<float>(data+0x70,speed);
    if(load<float>(config+rate421+4)<=speed) {speed=load<float>(config+rate421+4); store<float>(data+0x70,speed);}
    if(speed<=load<float>(config+rate421+8)) store<float>(data+0x70,load<float>(config+rate421+8));
    const float turn=static_cast<float>(load<int32_t>(config+rate421))*::ga2::floatFromBits(0x3c8efa34)*dt;
    (void)Common_BuildAlignRotation_C00067(gptr<float>(rotation),gptr<float>(direction),gptr<float>(desired),turn);
    t35vu::multiplyRows(data+0x10,rotation,data+0x10,4);
}
}
// orig zettai 0x1c2dd0, mugen-1 0x1c73b8, mugen-2 0x1c4870, eigou-1 0x1ce9d0, eigou-2 0x1c7f50; cluster C03013
// Update the projectile probe, steering and scene notifications.
// UNVERIFIED: hit, steering and nested guest register state require integrated comparison.
void C03013(gptr<void> self,float dt) {
    constexpr uint32_t frameSize=0x120+scratch421,saveBase=0xe0+scratch421;
    ::ga2::GuestFrame frame(frameSize); for(unsigned i=0;i<6;++i) w114::save(frame,saveBase+8*i,16+i); w114::save(frame,saveBase+0x30,31);
    const uint32_t sp=frame.addr(),data=self.addr+0x60; auto *ctx=::ga2::g_env.ctx; store<float>(sp+saveBase+0x38,ctx->f[20]);
    struct Restore { uint32_t sp,base; ~Restore(){auto *c=::ga2::g_env.ctx; for(unsigned i=0;i<6;++i) ::ga2::abi::setScalarReg(c->r[16+i],load<uint64_t>(sp+base+8*i)); ::ga2::abi::setScalarReg(c->r[31],load<uint64_t>(sp+base+0x30)); c->f[20]=load<float>(sp+base+0x38);} } restore{sp,saveBase};
    ctx->f[20]=dt; liveReg421(16,data); liveReg421(21,self.addr);
    uint32_t owner=load<uint32_t>(data+0x78); if(!load<uint32_t>(owner+0x160)) return;
    const uint32_t config=load<uint32_t>(data+0x80)+8; liveReg421(19,config);
    if(!load<uint32_t>(data+0xa0)) probe421(data,config,sp);
    if(!load<uint32_t>(data+0xa0)) {
        ::ga2::store128(data+0x60,::ga2::load128(data+0x50));
        for(unsigned i=0;i<3;++i) store<uint32_t>(data+0x40+4*i,0);
        const uint32_t direction=sp+0x80+scratch421; (void)Libc_memset(gptr<void>(direction),0,0x10);
        const float speed=load<float>(data+0x70);
        for(unsigned i=0;i<3;++i) {
            const float axis=load<float>(data+0x30+4*i); store<float>(direction+4*i,axis);
            store<float>(data+0x50+4*i,load<float>(data+0x50+4*i)+(axis*speed)*dt);
        }
        if(load<uint32_t>(config+rate421)) {
            const float third=::ga2::fdivS(load<float>(config+0x20),3.f);
            if(load<float>(data+0x74)<third+third) steer421(data,config,sp,dt);
        }
        for(unsigned i=0;i<3;++i) store<uint32_t>(data+0x40+4*i,load<uint32_t>(data+0x50+4*i));
        Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(data+0x84)),gptr<void>(data+0x10),0.f);
    } else {
        owner=load<uint32_t>(data+0x78);
        if(live421(owner)) {
#if GA2_FAMILY_IS(A)
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x11);
#else
        C01941(gptr<void>(owner),0x11);
        const uint32_t target=load<uint32_t>(data+0x7c);
        if(live421(target)) {
            const int32_t threshold=static_cast<int32_t>(load<uint32_t>(target+0x200)*30u)/100;
            C01941(gptr<void>(target),load<int32_t>(target+health421)<threshold?0xd:0xc);
            Game_CopyGlobalFloat_C01947(gptr<void>(target));
        }
#endif
        }
    }
    float age=load<float>(data+0x74);
    if(load<float>(config+0x20)<=age) {
        store<uint32_t>(data+0xa0,1); owner=load<uint32_t>(data+0x78);
        const uint32_t target=load<uint32_t>(data+0x7c);
        if(live421(owner) && live421(target)) {
#if GA2_FAMILY_IS(A)
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x12);
#else
            C01941(gptr<void>(owner),0x12); Game_ClaimScenePostEffect_C01946(gptr<void>(target),0xe);
#endif
            age=load<float>(data+0x74);
        }
    }
    store<float>(data+0x74,age+dt);
    if(load<uint32_t>(data+0xa0)) Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS
