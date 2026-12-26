#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t122.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
uint32_t game419() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
uint64_t sign419(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
void live419(unsigned reg,uint32_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg],sign419(value)); }
void reaction419(uint32_t object,uint64_t value)
{
    if (object && load<uint32_t>(object+0x364) && load<int32_t>(object+0x1d0)>0)
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(object),value);
}
void steer419(uint32_t data,uint32_t settings,uint32_t sp,uint64_t camera)
{
    uint32_t target;
    if (camera) {
        store<uint32_t>(sp,0); store<uint32_t>(sp+4,0); store<float>(sp+8,30.f); store<float>(sp+12,1.f);
        const uint32_t root=load<uint32_t>(kData_Ptr_2b6640_t122);
        const uint32_t table=load<uint32_t>(root+0xc);
        const uint32_t index=Game_GetWord448(gptr<void>(game419()));
        const uint32_t view=load<uint32_t>(table+4*index);
        t35vu::multiplyRows(sp,view+0x60,sp,1);
        target=sp;
    } else target=load<uint32_t>(data+0x54)+0x180;
    for (uint32_t i=0;i<3;++i) {
        float goal=load<float>(target+4*i);
        if (!camera) goal+=load<float>(data+0x64+4*i);
        const float difference=load<float>(data+0x10+4*i)-goal;
        const float velocity=load<float>(data+0x30+4*i);
        const bool past=0.f<=difference,forward=0.f<=velocity;
        const float acceleration=load<float>(settings+(past==forward?0x18u:0x1cu));
        store<float>(data+0x3c+4*i,past?-acceleration:acceleration);
    }
}
void advance419(uint32_t self,uint32_t settings,uint32_t sp,uint64_t camera,float dt)
{
    const uint32_t data=self+0x60;
    const float remaining=load<float>(data+0x48),duration=load<float>(data+0x4c);
    const float span=::ga2::floatFromBits(0x3e999999),start=duration-span;
    if (start<remaining) store<float>(data+0x20,1.f-::ga2::fdivS(remaining-start,span));
    else if (remaining<span) store<float>(data+0x20,::ga2::fdivS(remaining,span));
    else store<float>(data+0x20,load<float>(data+0x20)==1.f?::ga2::floatFromBits(0x3f4ccccc):1.f);
    for (uint32_t i=0;i<3;++i) {
        const float old=load<float>(data+0x10+4*i);
        store<float>(data+0x24+4*i,old);
        store<float>(data+0x10+4*i,old+load<float>(data+0x30+4*i)*dt);
    }
    store<float>(data+0x58,load<float>(data+0x58)+::ga2::floatFromBits(0x3f860a91));
    steer419(data,settings,sp,camera);
    for (uint32_t i=0;i<3;++i)
        store<float>(data+0x30+4*i,load<float>(data+0x30+4*i)+load<float>(data+0x3c+4*i)*dt);
    for (uint32_t i=0;i<3;++i) {
        store<uint32_t>(sp+0x10+4*i,load<uint32_t>(data+0x24+4*i));
        store<uint32_t>(sp+0x20+4*i,load<uint32_t>(data+0x10+4*i));
    }
    store<float>(sp+0x1c,1.f); store<float>(sp+0x2c,1.f);
    store<uint32_t>(sp+0x30,load<uint32_t>(settings));
    store<uint32_t>(sp+0x34,load<uint32_t>(load<uint32_t>(data+0x50)+0x168));
    store<uint32_t>(sp+0x38,0); store<uint32_t>(sp+0x3c,0x418d6b84);
    store<uint32_t>(sp+0x40,2); store<uint32_t>(sp+0x44,0);
    store<uint32_t>(sp+0x48,0); store<uint32_t>(sp+0x4c,0);
    live419(16,kData_Ptr_GameSystem_t196); live419(22,0x2d0000);
    const uint32_t hit=Game_FindSlotHitByProbe_C06806(gptr<void>(game419()),gptr<void>(sp+0x10));
    live419(18,hit);
    if (!hit) { store<float>(data+0x48,load<float>(data+0x48)-dt); return; }
    store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168));
    store<uint32_t>(sp+0x74,load<uint32_t>(sp+0x30));
    store<uint32_t>(sp+0x78,load<uint32_t>(sp+0x34));
    store<uint32_t>(sp+0x80,1);
    Game_StepUnitEntry_C06808(gptr<void>(game419()),gptr<int32_t>(sp+0x70));
    live419(16,data+0x10);
    if (!camera) {
        const int64_t index=static_cast<int32_t>(load<uint32_t>(load<uint32_t>(data+0x50)+0x168));
        (void)Game_CreateModelTask_C07010(gptr<void>(data+0x10),index,gptr<void>(0));
    }
    Game_UpdateModelVoice_C06833(gptr<void>(0x46),sign419(data+0x10));
    if (load<uint32_t>(hit+0x364) && load<int32_t>(hit+0x1d0)>0) {
        const int32_t threshold=static_cast<int32_t>(load<uint32_t>(hit+0x1cc)*30u)/100;
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(hit),load<int32_t>(hit+0x1d0)<threshold?0xdu:0xcu);
    }
    reaction419(load<uint32_t>(data+0x50),0x11);
}
}

// orig zettai 0x193dc8, mugen-2 0x195868; cluster C06965
// Advance a projectile, process its probe and retire it on expiry or camera culling.
// UNVERIFIED: successful hits and associated scene claims need original comparisons.
void C06965(gptr<void> self,uint64_t camera,float dt)
{
    ::ga2::GuestFrame frame(0xf0); const uint32_t sp=frame.addr(),data=self.addr+0x60;
    for (unsigned i=0;i<7;++i) w114::save(frame,0xa0+8*i,16+i);
    w114::save(frame,0xd8,31);
    store<float>(sp+0xe0,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t sp; ~Restore(){
        auto *ctx=::ga2::g_env.ctx;
        for (unsigned i=0;i<7;++i) ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(sp+0xa0+8*i));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+0xd8));
        ctx->f[20]=load<float>(sp+0xe0);
    } } restore{sp};
    auto *ctx=::ga2::g_env.ctx; ctx->f[20]=dt;
    ::ga2::abi::setScalarReg(ctx->r[19],camera);
    live419(20,self.addr); live419(17,data);
    const uint32_t settings=load<uint32_t>(data+4)+(camera?0x28u:8u);
    live419(18,settings); live419(21,camera?1u:0u);
    const uint32_t state=load<uint32_t>(data+0x5c);
    if (!state) advance419(self.addr,settings,sp,camera,dt);
    else if (state==1) {
        const float old=load<float>(data+0x48),difference=load<float>(data+0x4c)-old;
        store<uint32_t>(data+0x58,0); store<float>(data+0x48,old-dt);
        const float twice=difference+difference;
        store<float>(data+0x20,twice+twice+1.f);
    }
    if (camera) {
        for (uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x90+4*i,load<uint32_t>(data+0x10+4*i));
        store<float>(sp+0x9c,1.f);
        if (!Common_TestSixPlanes(gptr<float>(game419()+0x460),gptr<float>(sp+0x90),load<float>(data+0x20)*25.f)) {
            Common_QueueTreeOfWord30_C00090(self); return;
        }
    }
    if (!(load<float>(data+0x48)<=0.f)) return;
    if (!load<uint32_t>(data+0x5c)) {
        const uint32_t target=load<uint32_t>(data+0x54);
        if (load<int32_t>(target+0x1d0)>0 && load<int32_t>(target+0x1dc)>0)
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(target),0xe);
        reaction419(load<uint32_t>(data+0x50),0x12);
    }
    Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS
#endif
