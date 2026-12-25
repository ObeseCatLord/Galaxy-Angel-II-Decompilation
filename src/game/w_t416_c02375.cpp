#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "common/w_t114_frame.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t gameSlots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t rootSlots[]{0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
constexpr uint32_t gameMode=GA2_DISC_IS(EIGOU_1)?0x4f0:0x450;
constexpr uint32_t aliveOff=GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc;
constexpr uint32_t healthOff=GA2_DISC_IS(EIGOU_1)?0x208:0x204;
constexpr uint32_t otherHp=GA2_DISC_IS(EIGOU_1)?0x21c:0x210;
uint32_t game375() { return load<uint32_t>(gameSlots[GA2_DISC]); }
uint64_t signed375(uint32_t p) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(p))); }
void aim375(uint32_t vector,uint32_t origin,float speed)
{
    auto a=vu::lqc2(vector),b=vu::lqc2(origin);
    a=vu::sub<vu::XYZ>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(vector,a);
    t213vu::normalize(vector); t213vu::scale(vector,speed,vector);
}
void orient375(uint32_t self,uint32_t sp)
{
    (void)Libc_memset(gptr<void>(sp),0,0x10); store<float>(sp+4,-1.f);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(self+0xa0+4*i,load<uint32_t>(self+0xd0+4*i));
    t213vu::cross(self+0xa0,sp,self+0x80);
    t213vu::cross(self+0x80,self+0xa0,self+0x90);
    t213vu::normalize(self+0x80); t213vu::normalize(self+0x90); t213vu::normalize(self+0xa0);
    const uint32_t shot=load<uint32_t>(self+0x110);
    Game_ResetMatrixBuffers(gptr<void>(shot));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(self+0x110)),gptr<void>(self+0x80),0.f);
}
void steer375(uint32_t self,uint32_t sp,uint64_t camera,uint32_t settings)
{
    if(!camera) {
        const uint32_t target=load<uint32_t>(self+0xf4);
        ::ga2::store128(sp+0x10,::ga2::load128(target+0x190));
        for(uint32_t i=0;i<3;++i) store<float>(sp+0x10+4*i,load<float>(sp+0x10+4*i)+load<float>(self+0x104+4*i));
        aim375(sp+0x10,self+0x70,load<float>(settings+0x10));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(self+0xd0+4*i,load<uint32_t>(sp+0x10+4*i));
        return;
    }
    const uint32_t game=game375(),root=load<uint32_t>(rootSlots[GA2_DISC]);
    const uint32_t manager=load<uint32_t>(load<uint32_t>(root+0xc)+4*load<uint32_t>(game+gameMode));
    const float elapsed=load<float>(self+0xec)-load<float>(self+0xe8);
    float y=0.f;
    if(elapsed<load<float>(settings+0x18)) {
        const uint32_t target=load<uint32_t>(self+0xf4);
        const float sign=load<float>(self+0x74)<=load<float>(target+0x194)?-1.f:1.f;
        y=(sign*load<float>(settings+0x1c))*(1.f-::ga2::fdivS(elapsed,load<float>(settings+0x18)));
    }
    store<float>(sp+0x20,0.f); store<float>(sp+0x24,y); store<float>(sp+0x28,0.f); store<float>(sp+0x2c,1.f);
    t35vu::multiplyRows(sp+0x20,manager+0x60,sp+0x20,1);
    aim375(sp+0x20,self+0x70,load<float>(settings+0x10));
    for(uint32_t i=0;i<3;++i) store<uint32_t>(self+0xd0+4*i,load<uint32_t>(sp+0x20+4*i));
}
bool live375(uint32_t p)
{ return p && load<uint32_t>(p+aliveOff) && load<int32_t>(p+healthOff)>0; }
bool updateFlying375(uint32_t self,uint32_t sp,float dt,uint64_t camera)
{
    const float timer=load<float>(self+0xe8),duration=load<float>(self+0xec);
    const float fade=::ga2::floatFromBits(0x3e999999),tail=duration-fade;
    if(tail<timer) store<float>(self+0xc0,1.f-::ga2::fdivS(timer-tail,fade));
    else if(timer<fade) store<float>(self+0xc0,::ga2::fdivS(timer,fade));
    else store<float>(self+0xc0,load<float>(self+0xc0)==1.f?::ga2::floatFromBits(0x3f4ccccc):1.f);
    store<float>(self+0xf8,load<float>(self+0xf8)+::ga2::floatFromBits(0x3f860a91));
    const uint32_t owner=load<uint32_t>(self+0xf0);
    const bool selected=Game_GetSlotResult(gptr<void>(owner))!=0;
    const uint32_t settings=load<uint32_t>(self+0x64)+(selected?(GA2_DISC_IS(EIGOU_1)?0x34:0x30):0xc);
    for(uint32_t i=0;i<3;++i) {
        const float p=load<float>(self+0x70+4*i),v=load<float>(self+0xd0+4*i);
        store<float>(self+0xc4+4*i,p); store<float>(self+0x70+4*i,p+v*dt);
    }
    ::ga2::store128(self+0xb0,::ga2::load128(self+0x70));
    if(load<uint32_t>(self+0x110)) orient375(self,sp);
    steer375(self,sp,camera,settings);
    for(uint32_t i=0;i<3;++i)
        store<float>(self+0xd0+4*i,load<float>(self+0xd0+4*i)+load<float>(self+0xdc+4*i)*dt);
    for(uint32_t off=0x50;off<=0x70;off+=4) store<uint32_t>(sp+off,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x74,0);
#endif
    store<uint32_t>(sp+0x60,2); store<uint32_t>(sp+0x68,1);
    for(uint32_t i=0;i<3;++i) {
        store<uint32_t>(sp+0x30+4*i,load<uint32_t>(self+0xc4+4*i));
        store<uint32_t>(sp+0x40+4*i,load<uint32_t>(self+0x70+4*i));
    }
    store<float>(sp+0x3c,1.f); store<float>(sp+0x4c,1.f);
    store<uint32_t>(sp+0x50,load<uint32_t>(settings)); store<uint32_t>(sp+0x54,load<uint32_t>(owner+0x168));
    store<uint32_t>(sp+0x5c,0x418d6b84);
    const uint32_t hit=Game_FindSlotHitByProbe_C01652(gptr<void>(game375()),gptr<void>(sp+0x30));
    if(!hit) { store<float>(self+0xe8,load<float>(self+0xe8)-dt); return false; }
#if GA2_DISC_IS(EIGOU_1)
    for(uint32_t i=0;i<5;++i) store<uint32_t>(sp+0xa0+4*i,0);
#endif
    store<uint32_t>(sp+0xa0,load<uint32_t>(hit+0x168)); store<uint32_t>(sp+0xa4,load<uint32_t>(sp+0x50));
    store<uint32_t>(sp+0xa8,load<uint32_t>(sp+0x54)); store<uint32_t>(sp+0xb0,1);
    Game_TransferSlotAmount_C01654(gptr<void>(game375()),gptr<void>(sp+0xa0));
    if(!selected) {
        const float magnitude=load<float>(settings+0x20);
        (void)Game_CreateMappedModelEffect_C02462(gptr<void>(self+0x70),load<uint32_t>(owner+0x170),gptr<void>(0),1,magnitude*0.5f,magnitude*1.5f);
    }
    Game_UpdateVoiceReference_C01873(gptr<void>(0x46),signed375(self+0x70));
    if(live375(hit)) {
        const uint32_t hp=load<uint32_t>(hit+0x200);
        const int32_t threshold=static_cast<int32_t>(hp*30u)/100;
        C01941(gptr<void>(hit),load<int32_t>(hit+healthOff)<threshold?0xd:0xc);
        Game_CopyGlobalFloat_C01947(gptr<void>(hit));
    }
    if(live375(owner)) C01941(gptr<void>(owner),0x11);
    store<uint32_t>(self+0xfc,2); store<float>(self+0xec,0.5f); store<float>(self+0xe8,0.5f);
    return true;
}
}
// orig mugen-1 0x1a1200, eigou-1 0x1a6708, eigou-2 0x1a1d88; cluster C02375
// Update the moving model, collision probe, and expiration states.
// UNVERIFIED: hit, homing and model-allocation paths require integrated original comparison.
void C02375(float dt,gptr<void> task,uint64_t camera)
{
    ::ga2::GuestFrame frame(0x130);
    for(unsigned i=0;i<8;++i) w114::save(frame,0xd0+8*i,16+i);
    w114::save(frame,0x110,30); w114::save(frame,0x118,31);
    const uint32_t self=task.addr,sp=frame.addr(); auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x120,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){::ga2::g_env.ctx->f[20]=load<float>(p);} } restore{sp+0x120};
    ctx->f[20]=dt;
    const int32_t state=load<int32_t>(self+0xfc);
    if(state==0) {
        if(updateFlying375(self,sp,dt,camera)) return;
    } else if(state==1) {
        const uint32_t shot=load<uint32_t>(self+0x110);
        if(shot) Game_ResetMatrixListAndQueue_C01909(gptr<void>(shot));
        const float old=load<float>(self+0xe8), difference=load<float>(self+0xec)-old;
        store<uint32_t>(self+0xf8,0); store<float>(self+0xe8,old-dt);
        const float doubled=difference+difference; store<float>(self+0xc0,doubled+doubled+1.f);
    } else if(state==2) {
        store<float>(self+0xe8,load<float>(self+0xe8)-dt);
        const uint32_t shot=load<uint32_t>(self+0x110);
        if(shot) Game_SetMatrixWithParent(gptr<void>(shot),gptr<void>(self+0x80),-1.f);
    }
    if(camera) {
        for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0xc0+4*i,load<uint32_t>(self+0x70+4*i));
        store<float>(sp+0xcc,1.f);
        const uint32_t planes=GA2_DISC_IS(EIGOU_1)?0x510:0x470;
        if(!Common_TestSixPlanes(gptr<float>(game375()+planes),gptr<float>(sp+0xc0),load<float>(self+0xc0)*25.f)) {
            Common_QueueTreeOfWord30_C00090(task); return;
        }
    }
    if(0.f<load<float>(self+0xe8)) return;
    if(load<uint32_t>(self+0xfc)) { Common_QueueTreeOfWord30_C00090(task); return; }
    const uint32_t target=load<uint32_t>(self+0xf4);
    if(load<int32_t>(target+healthOff)>0 && load<int32_t>(target+otherHp)>0)
        Game_ClaimScenePostEffect_C01946(gptr<void>(target),0xe);
    const uint32_t owner=load<uint32_t>(self+0xf0);
    if(live375(owner)) C01941(gptr<void>(owner),0x12);
    store<uint32_t>(self+0xfc,2); store<float>(self+0xec,0.5f); store<float>(self+0xe8,0.5f);
}
GA2_END_DISC_NS
#endif
