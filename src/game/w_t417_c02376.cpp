#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t alive417=0x3ec, health417=0x208, reserve417=0x21c, mode417=0x4f0, planes417=0x510, specialSettings417=0x34;
#else
constexpr uint32_t alive417=0x3bc, health417=0x204, reserve417=0x210, mode417=0x450, planes417=0x470, specialSettings417=0x30;
#endif
uint32_t game417() { return load<uint32_t>(kData_Ptr_ModelOwner_t197); }
gptr<void> ptr417(uint32_t p) { return gptr<void>(p); }
uint64_t sign417(uint32_t p) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(p))); }
void normalise417(uint32_t address)
{
    auto v=vu::lqc2(address), length=t35vu::squaredLength(vu::reg(5),v), result=vu::reg(6);
    result=t35vu::normalise(v,length,result);
    vu::set(4,v); vu::set(5,length); vu::set(6,result); vu::sqc2(address,result);
}
void updateMatrix417(uint32_t s,uint32_t sp)
{
    (void)Libc_memset(ptr417(sp),0,0x10);
    store<float>(sp+4,-1.f);
    for(unsigned i=0;i<3;++i) store<uint32_t>(s+0xa0+4*i,load<uint32_t>(s+0xd0+4*i));
    t213vu::cross(s+0xa0,sp,s+0x80);
    t213vu::cross(s+0x80,s+0xa0,s+0x90);
    normalise417(s+0x80); normalise417(s+0x90); normalise417(s+0xa0);
    const uint32_t model=load<uint32_t>(s+0x110);
    Game_ResetMatrixBuffers(ptr417(model));
    Game_SetMatrixWithParent(ptr417(model),ptr417(s+0x80),0.f);
}
// Select acceleration independently for each axis, braking when velocity points away from the target.
void steer417(uint32_t self,uint32_t sp,uint32_t settings,bool camera)
{
    uint32_t target;
    if(camera) {
        target=sp+0x10;
        store<uint32_t>(target,0); store<uint32_t>(target+4,0);
        store<float>(target+8,30.f); store<float>(target+12,1.f);
        const uint32_t root=load<uint32_t>(kData_Ptr_ModelSystem_t197);
        const uint32_t scene=load<uint32_t>(load<uint32_t>(root+0xc)+4*load<uint32_t>(game417()+mode417));
        t213vu::transform(scene+0x60,target,target,1);
    } else target=load<uint32_t>(self+0xf4)+0x190;
    for(unsigned i=0;i<3;++i) {
        float destination=load<float>(target+4*i);
        if(!camera) destination+=load<float>(self+0x104+4*i);
        const float difference=load<float>(self+0x70+4*i)-destination;
        const float velocity=load<float>(self+0xd0+4*i);
        const bool past=0.f<=difference, positive=0.f<=velocity;
        const float acceleration=load<float>(settings+(past==positive?0x18:0x1c));
        store<float>(self+0xdc+4*i,past?-acceleration:acceleration);
    }
}
void ownerReaction417(uint32_t owner,uint64_t code)
{
    if(owner && load<uint32_t>(owner+alive417) && load<int32_t>(owner+health417)>0) C01941(ptr417(owner),code);
}
void beginFade417(uint32_t s)
{
    store<uint32_t>(s+0xfc,2); store<float>(s+0xec,0.5f); store<float>(s+0xe8,0.5f);
}
bool moveAndHit417(uint32_t s,uint32_t sp,uint32_t settings,bool camera,float dt)
{
    const float remaining=load<float>(s+0xe8), duration=load<float>(s+0xec);
    const float span=::ga2::floatFromBits(0x3e999999), start=duration-span;
    if(start<remaining) store<float>(s+0xc0,1.f-::ga2::fdivS(remaining-start,span));
    else if(remaining<span) store<float>(s+0xc0,::ga2::fdivS(remaining,span));
    else store<float>(s+0xc0,load<float>(s+0xc0)==1.f?::ga2::floatFromBits(0x3f4ccccc):1.f);
    for(unsigned i=0;i<3;++i) {
        const float old=load<float>(s+0x70+4*i);
        store<float>(s+0xc4+4*i,old);
        store<float>(s+0x70+4*i,old+load<float>(s+0xd0+4*i)*dt);
    }
    store<float>(s+0xf8,load<float>(s+0xf8)+::ga2::floatFromBits(0x3f860a91));
    ::ga2::store128(s+0xb0,::ga2::load128(s+0x70));
    if(load<uint32_t>(s+0x110)) updateMatrix417(s,sp);
    steer417(s,sp,settings,camera);
    for(unsigned i=0;i<3;++i) {
        store<uint32_t>(sp+0x20+4*i,load<uint32_t>(s+0xc4+4*i));
        store<uint32_t>(sp+0x30+4*i,load<uint32_t>(s+0x70+4*i));
        store<float>(s+0xd0+4*i,load<float>(s+0xd0+4*i)+load<float>(s+0xdc+4*i)*dt);
    }
    store<float>(sp+0x2c,1.f); store<float>(sp+0x3c,1.f);
    for(uint32_t o=0x40;o<=0x60;o+=4) store<uint32_t>(sp+o,0);
    store<uint32_t>(sp+0x40,load<uint32_t>(settings));
    store<uint32_t>(sp+0x44,load<uint32_t>(load<uint32_t>(s+0xf0)+0x168));
    store<uint32_t>(sp+0x4c,0x418d6b84); store<uint32_t>(sp+0x50,2); store<uint32_t>(sp+0x58,1);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x48,load<uint32_t>(settings+0x24));
    store<uint32_t>(sp+0x64,0);
#endif
    const uint32_t hit=Game_FindSlotHitByProbe_C01652(ptr417(game417()),ptr417(sp+0x20));
    if(!hit) { store<float>(s+0xe8,load<float>(s+0xe8)-dt); return false; }
    store<uint32_t>(sp+0x90,load<uint32_t>(hit+0x168));
    store<uint32_t>(sp+0x94,load<uint32_t>(sp+0x40)); store<uint32_t>(sp+0x98,load<uint32_t>(sp+0x44));
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x9c,load<uint32_t>(sp+0x48));
#endif
    store<uint32_t>(sp+0xa0,1);
    Game_TransferSlotAmount_C01654(ptr417(game417()),ptr417(sp+0x90));
    if(!camera) {
        const float scale=load<float>(settings+0x20);
        (void)Game_CreateMappedModelEffect_C02462(ptr417(s+0x70),load<uint32_t>(load<uint32_t>(s+0xf0)+0x170),ptr417(0),1,scale*0.5f,scale*1.5f);
    }
    Game_UpdateVoiceReference_C01873(ptr417(0x46),sign417(s+0x70));
    if(load<uint32_t>(hit+alive417) && load<int32_t>(hit+health417)>0) {
        const int32_t health=load<int32_t>(hit+health417);
        const int32_t threshold=static_cast<int32_t>(load<uint32_t>(hit+0x200)*30u)/100;
        C01941(ptr417(hit),health<threshold?0xd:0xc);
        Game_CopyGlobalFloat_C01947(ptr417(hit));
    }
    ownerReaction417(load<uint32_t>(s+0xf0),0x11);
    beginFade417(s);
    return true;
}
}
// orig mugen-1 0x1a1a88, eigou-1 0x1a6fb0, eigou-2 0x1a2610; cluster C02376
// Advance a homing projectile, process a hit, and retire its fading effect.
// UNVERIFIED: collision, camera and model paths await integrated original comparison.
void C02376(gptr<void> self,uint64_t camera,float dt)
{
    ::ga2::GuestFrame frame(0x120);
    for(unsigned i=0;i<8;++i) w114::save(frame,0xc0+8*i,16+i);
    w114::save(frame,0x100,30); w114::save(frame,0x108,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx; store<float>(sp+0x110,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{sp+0x110};
    ctx->f[20]=dt;
    const uint32_t settings=load<uint32_t>(s+0x64)+(camera?specialSettings417:0xc);
    const int32_t state=load<int32_t>(s+0xfc);
    if(state==0) {
        if(moveAndHit417(s,sp,settings,camera!=0,dt)) return;
    } else if(state==1) {
        const uint32_t model=load<uint32_t>(s+0x110);
        if(model) Game_ResetMatrixListAndQueue_C01909(ptr417(model));
        const float remaining=load<float>(s+0xe8), difference=load<float>(s+0xec)-remaining;
        store<uint32_t>(s+0xf8,0); store<float>(s+0xe8,remaining-dt);
        const float twice=difference+difference; store<float>(s+0xc0,twice+twice+1.f);
    } else if(state==2) {
        store<float>(s+0xe8,load<float>(s+0xe8)-dt);
        const uint32_t model=load<uint32_t>(s+0x110);
        if(model) Game_SetMatrixWithParent(ptr417(model),ptr417(s+0x80),-1.f);
    }
    if(camera) {
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0xb0+4*i,load<uint32_t>(s+0x70+4*i));
        store<float>(sp+0xbc,1.f);
        if(!Common_TestSixPlanes(gptr<float>(game417()+planes417),gptr<float>(sp+0xb0),load<float>(s+0xc0)*25.f)) {
            Common_QueueTreeOfWord30_C00090(self); return;
        }
    }
    if(0.f<load<float>(s+0xe8)) return;
    if(load<uint32_t>(s+0xfc)) { Common_QueueTreeOfWord30_C00090(self); return; }
    const uint32_t target=load<uint32_t>(s+0xf4);
    if(load<int32_t>(target+health417)>0 && load<int32_t>(target+reserve417)>0) Game_ClaimScenePostEffect_C01946(ptr417(target),0xe);
    ownerReaction417(load<uint32_t>(s+0xf0),0x12);
    beginFade417(s);
}
GA2_END_DISC_NS
#endif
