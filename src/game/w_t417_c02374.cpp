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
void subtract417(uint32_t target,uint32_t origin,uint32_t out)
{
    auto a=vu::lqc2(target), b=vu::lqc2(origin);
    a=vu::sub<vu::XYZ>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(out,a);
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
void aim417(uint32_t s,uint32_t sp,uint32_t settings,bool camera)
{
    uint32_t point;
    if(!camera) {
        point=sp+0x10;
        const uint32_t target=load<uint32_t>(s+0xf4);
        ::ga2::store128(point,::ga2::load128(target+0x190));
        for(unsigned i=0;i<3;++i) store<float>(point+4*i,load<float>(point+4*i)+load<float>(s+0x104+4*i));
    } else {
        point=sp+0x20;
        store<uint32_t>(point,0); store<uint32_t>(point+4,0); store<uint32_t>(point+8,0); store<float>(point+12,1.f);
        const uint32_t root=load<uint32_t>(kData_Ptr_ModelSystem_t197);
        const uint32_t scene=load<uint32_t>(load<uint32_t>(root+0xc)+4*load<uint32_t>(game417()+mode417));
        t213vu::transform(scene+0x60,point,point,1);
    }
    subtract417(point,s+0x70,point);
    normalise417(point);
    float speed=load<float>(settings+0x10);
    if(camera && load<float>(s+0xec)-load<float>(s+0xe8)<load<float>(settings+0x18))
        speed*=::ga2::floatFromBits(0x3dcccccc);
    t213vu::scale(point,speed,point);
    for(unsigned i=0;i<3;++i) store<uint32_t>(s+0xd0+4*i,load<uint32_t>(point+4*i));
}
void ownerReaction417(uint32_t owner,uint64_t code)
{
    if(owner && load<uint32_t>(owner+alive417) && load<int32_t>(owner+health417)>0) C01941(ptr417(owner),code);
}
void beginFade417(uint32_t s)
{
    store<uint32_t>(s+0xfc,2); store<float>(s+0xec,0.5f); store<float>(s+0xe8,0.5f);
}
bool moveAndHit417(uint32_t s,uint32_t sp,bool camera,float dt)
{
    const float remaining=load<float>(s+0xe8), duration=load<float>(s+0xec);
    const float span=::ga2::floatFromBits(0x3e999999), start=duration-span;
    if(start<remaining) store<float>(s+0xc0,1.f-::ga2::fdivS(remaining-start,span));
    else if(remaining<span) store<float>(s+0xc0,::ga2::fdivS(remaining,span));
    else store<float>(s+0xc0,load<float>(s+0xc0)==1.f?::ga2::floatFromBits(0x3f4ccccc):1.f);
    store<float>(s+0xf8,load<float>(s+0xf8)+::ga2::floatFromBits(0x3f860a91));
    const uint32_t owner=load<uint32_t>(s+0xf0);
    const bool special=Game_GetSlotResult(ptr417(owner))!=0;
    const uint32_t settings=load<uint32_t>(s+0x64)+(special?specialSettings417:0xc);
    for(unsigned i=0;i<3;++i) {
        const float old=load<float>(s+0x70+4*i);
        store<float>(s+0xc4+4*i,old);
        store<float>(s+0x70+4*i,old+load<float>(s+0xd0+4*i)*dt);
    }
    ::ga2::store128(s+0xb0,::ga2::load128(s+0x70));
    if(load<uint32_t>(s+0x110)) updateMatrix417(s,sp);
    aim417(s,sp,settings,camera);
    for(unsigned i=0;i<3;++i) {
        store<uint32_t>(sp+0x30+4*i,load<uint32_t>(s+0xc4+4*i));
        store<uint32_t>(sp+0x40+4*i,load<uint32_t>(s+0x70+4*i));
        store<float>(s+0xd0+4*i,load<float>(s+0xd0+4*i)+load<float>(s+0xdc+4*i)*dt);
    }
    store<float>(sp+0x3c,1.f); store<float>(sp+0x4c,1.f);
    for(uint32_t o=0x50;o<=0x70;o+=4) store<uint32_t>(sp+o,0);
    store<uint32_t>(sp+0x50,load<uint32_t>(settings));
    store<uint32_t>(sp+0x54,load<uint32_t>(load<uint32_t>(s+0xf0)+0x168));
    store<uint32_t>(sp+0x5c,0x418d6b84); store<uint32_t>(sp+0x60,2); store<uint32_t>(sp+0x68,1);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x74,0);
#endif
    const uint32_t hit=Game_FindSlotHitByProbe_C01652(ptr417(game417()),ptr417(sp+0x30));
    if(!hit) { store<float>(s+0xe8,load<float>(s+0xe8)-dt); return false; }
    store<uint32_t>(sp+0xa0,load<uint32_t>(hit+0x168));
    store<uint32_t>(sp+0xa4,load<uint32_t>(sp+0x50)); store<uint32_t>(sp+0xa8,load<uint32_t>(sp+0x54));
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0xac,0);
#endif
    store<uint32_t>(sp+0xb0,1);
    Game_TransferSlotAmount_C01654(ptr417(game417()),ptr417(sp+0xa0));
    if(special) Game_UpdateVoiceReference_C01873(ptr417(0x46),sign417(s+0x70));
    else {
        const float scale=load<float>(settings+0x20);
        (void)Game_CreateMappedModelEffect_C02462(ptr417(s+0x70),load<uint32_t>(load<uint32_t>(s+0xf0)+0x170),ptr417(0),1,scale*0.5f,scale*1.5f);
    }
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
// orig mugen-1 0x1a09b8, eigou-1 0x1a5ea8, eigou-2 0x1a1540; cluster C02374
// Advance a homing projectile, process a hit, and retire its fading effect.
// UNVERIFIED: collision, camera and model paths await integrated original comparison.
void C02374(gptr<void> self,uint64_t camera,float dt)
{
    ::ga2::GuestFrame frame(0x130);
    for(unsigned i=0;i<8;++i) w114::save(frame,0xd0+8*i,16+i);
    w114::save(frame,0x110,30); w114::save(frame,0x118,31);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx; store<float>(sp+0x120,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{sp+0x120};
    ctx->f[20]=dt;
    const int32_t state=load<int32_t>(s+0xfc);
    if(state==0) {
        if(moveAndHit417(s,sp,camera!=0,dt)) return;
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
        for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0xc0+4*i,load<uint32_t>(s+0x70+4*i));
        store<float>(sp+0xcc,1.f);
        if(!Common_TestSixPlanes(gptr<float>(game417()+planes417),gptr<float>(sp+0xc0),load<float>(s+0xc0)*25.f)) {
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
