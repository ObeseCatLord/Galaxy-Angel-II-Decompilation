#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t415_c07073_motion.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

uint32_t game415() { return load<uint32_t>(kData_Ptr_Game_t200); }

void render415(uint32_t self)
{
    const uint32_t model=load<uint32_t>(self+0x64u);
    const uint32_t mode=Game_GetWord448(gptr<void>(game415()));
    store<uint32_t>(self+0x158u,mode);
    if (!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        for (uint32_t off : {0x10u,0x24u,0x38u}) store<float>(model+off,load<float>(model+off)*scale);
        t35vu::multiplyRows(model+0x10u,self+0x80u,model+0x10u,4);
        store<float>(model+0x40u,load<float>(self+0x70u)*scale);
        store<uint32_t>(model+0x44u,0);
        store<float>(model+0x48u,load<float>(self+0x78u)*scale);
    } else {
        t35vu::multiplyRows(model+0x10u,self+0x80u,model+0x10u,4);
        for (unsigned i=0;i<3;++i) store<uint32_t>(model+0x40u+4u*i,load<uint32_t>(self+0x70u+4u*i));
    }
}

void steer415(uint32_t self,uint32_t sp,float dt)
{
    const uint32_t alternate=load<uint32_t>(self+0x150u);
    const uint32_t point=self+0xe0u+(load<uint32_t>(self+0x140u)<<4);
    const uint32_t direction=sp+0x60u;
    (void)Libc_memset(gptr<void>(direction),0,0x10);
    auto target=vu::lqc2(point);
    if (!alternate) {
        auto position=vu::lqc2(load<uint32_t>(self+0xdcu)+0x180u);
        target=vu::add<vu::XYZW>(position,position,target);
        vu::set(4,target); vu::set(5,vu::lqc2(point)); vu::sqc2(direction,target);
        target=vu::lqc2(direction);
    }
    auto position=vu::lqc2(self+0x70u);
    target=vu::sub<vu::XYZW>(target,target,position);
    vu::set(4,target); vu::set(5,position); vu::sqc2(direction,target);
    auto len=t35vu::squaredLength(vu::reg(5),target);
    auto normal=vu::reg(6);
    normal=t35vu::normalise(target,len,normal);
    vu::set(4,target); vu::set(5,len); vu::set(6,normal); vu::sqc2(direction,normal);
    const uint32_t rotation=sp+0x70u;
    t35vu::makeIdentity(rotation);
    const uint32_t config=load<uint32_t>(self+0xd4u);
    const int32_t turn=load<int32_t>(config+(alternate?0x98u:0x68u));
    const float angle=static_cast<float>(turn)*::ga2::floatFromBits(0x3c8efa34)*dt;
    (void)Common_BuildAlignRotation_C00067(gptr<float>(rotation),gptr<float>(self+0xc0u),gptr<float>(direction),angle);
    t35vu::multiplyRows(self+0x80u,rotation,self+0x80u,4);
    t35vu::multiplyRows(self+0xc0u,rotation,self+0xc0u,1);
    render415(self);
    auto heading=vu::lqc2(self+0xc0u), desired=vu::lqc2(direction);
    auto dot=vu::mul<vu::XYZ>(heading,heading,desired);
    dot=vu::add<vu::X>(dot,dot,vu::bc<1>(dot));
    dot=vu::add<vu::X>(dot,dot,vu::bc<2>(dot));
    vu::set(4,dot); vu::set(5,desired);
    float cosine=vu::lane<vu::x>(dot);
    if (1.f<cosine) cosine=1.f; else if (cosine< -1.f) cosine=-1.f;
    const float difference=Libc_acosf_C05483(cosine);
    const uint32_t base=alternate?0x9cu:0x6cu;
    float change=0.f;
    if (difference<=load<float>(config+base+0xcu)) change=load<float>(config+base+8u);
    else if (load<float>(config+base+0x10u)<=difference) change=-load<float>(config+base+8u);
    float speed=load<float>(self+0xd0u)+change*dt;
    store<float>(self+0xd0u,speed);
    const float maximum=load<float>(config+base);
    if (maximum<=speed) { speed=maximum; store<float>(self+0xd0u,speed); }
    const float minimum=load<float>(config+base+4u);
    if (speed<=minimum) store<float>(self+0xd0u,minimum);
}

void makeProbe415(uint32_t self,uint32_t sp,float dt)
{
    const float speed=load<float>(self+0xd0u);
    for (unsigned i=0;i<3;++i) {
        const float end=load<float>(self+0x70u+4u*i);
        const float step=load<float>(self+0xc0u+4u*i)*speed*dt;
        store<float>(sp+4u*i,end-step); store<float>(sp+0x10u+4u*i,end);
    }
    store<float>(sp+0xcu,1.f); store<float>(sp+0x1cu,1.f);
    const uint32_t config=load<uint32_t>(self+0xd4u);
    const bool alternate=load<uint32_t>(self+0x150u)!=0;
    store<uint32_t>(sp+0x20u,load<uint32_t>(config+(alternate?0x84u:0x1cu)));
    store<uint32_t>(sp+0x24u,load<uint32_t>(load<uint32_t>(self+0xd8u)+0x168u));
    store<uint32_t>(sp+0x28u,load<uint32_t>(config+(alternate?0x90u:0x2cu)));
}

bool allowsScene415(uint32_t owner)
{
    const uint32_t game=game415();
    return load<uint32_t>(owner+0x168u)!=load<uint32_t>(game+0x544u) || Game_GetWord448(gptr<void>(game))!=2u;
}
bool alive415(uint32_t unit)
{
    return unit && load<uint32_t>(unit+0x364u) && load<int32_t>(unit+0x1d0u)>0;
}
}

// orig zettai 0x1b2868, mugen-2 0x1b4308; cluster C07073
// Update the delayed projectile, its steering, impacts and lifetime.
// UNVERIFIED: steering, successful impacts and scene notifications need original comparison.
void C07073(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x110u);
    for (unsigned i=0;i<6;++i) w114::save(frame,0xd0u+8u*i,16u+i);
    w114::save(frame,0x100u,w114::kRa);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x108u,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{sp+0x108u};
    ctx->f[20]=dt;
    for (uint32_t o=0x20u;o<=0x3cu;o+=4u) store<uint32_t>(sp+o,o==0x30u?2u:0u);
    if (t415::advanceInitialMotion(s,dt)) return;
    t35vu::makeIdentity(load<uint32_t>(s+0x64u)+0x10u);
    const uint32_t owner=load<uint32_t>(s+0xd8u), config=load<uint32_t>(s+0xd4u);
    const bool alternate=load<uint32_t>(s+0x150u)!=0;
    const float steeringDelay=load<float>(owner+(alternate?0x9a4u:0x9a0u));
    const float elapsed=load<float>(s+0x144u);
    const float third=::ga2::fdivS(load<float>(config+0x30u),3.f);
    if (steeringDelay<=load<float>(s+0x154u) && elapsed<third+third) steer415(s,sp,dt);
    else render415(s);
    makeProbe415(s,sp,dt);
    const uint32_t game=game415();
    const uint32_t hit=load<uint32_t>(game+0x54cu)
        ? Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp))
        : Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
    if (hit) {
        const uint32_t current=game415();
        if (load<uint32_t>(current+0x54cu)) {
            store<uint32_t>(sp+0xb0u,load<uint32_t>(hit+0x168u));
            for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0xb4u+4u*i,load<uint32_t>(sp+0x20u+4u*i));
            store<uint32_t>(sp+0xc0u,0);
            Game_StepUnitEntry_C06808(gptr<void>(current),gptr<int32_t>(sp+0xb0u));
        }
        (void)Game_CreateModelTask_C07010(gptr<void>(s+0x70u),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(load<uint32_t>(s+0xd8u)+0x168u))),gptr<void>(0));
        const uint32_t index=load<uint32_t>(s+0x140u)+(load<uint32_t>(s+0x150u)?2u:1u);
        store<uint32_t>(s+0x140u,index);
        auto heading=vu::lqc2(s+0xc0u);
        auto factor=t35vu::mfc1Qmtc2(25,-1.f);
        heading=vu::mul<vu::XYZW>(heading,heading,vu::bc<0>(factor));
        vu::set(4,heading); vu::set(5,factor); vu::sqc2(s+0xc0u,heading);
        const float speed=load<float>(s+0xd0u);
        for(unsigned i=0;i<3;++i)
            store<float>(s+0x70u+4u*i,load<float>(s+0x70u+4u*i)+load<float>(s+0xc0u+4u*i)*speed*dt);
        if (static_cast<int32_t>(index)>=load<int32_t>(s+0x14cu)) {
            const uint32_t currentOwner=load<uint32_t>(s+0xd8u);
            if (allowsScene415(currentOwner) && alive415(currentOwner))
                Game_ClaimCurrentSceneRecord_C06848(gptr<void>(currentOwner),0x11u);
            Common_QueueTreeOfWord30_C00090(self);
        }
        // Both impact paths skip the lifetime update, even when the projectile continues.
        return;
    }
    if (0.5f<=load<float>(s+0x154u)) store<float>(s+0x144u,load<float>(s+0x144u)+dt);
    else store<float>(s+0x154u,load<float>(s+0x154u)+dt);
    const uint32_t currentConfig=load<uint32_t>(s+0xd4u);
    const float duration=load<float>(currentConfig+(load<uint32_t>(s+0x150u)?0x94u:0x30u));
    if (duration<=load<float>(s+0x144u)) {
        const uint32_t currentOwner=load<uint32_t>(s+0xd8u);
        if (allowsScene415(currentOwner) && alive415(load<uint32_t>(s+0xdcu)) && alive415(currentOwner))
            Game_ClaimCurrentSceneRecord_C06848(gptr<void>(currentOwner),0x12u);
        Common_QueueTreeOfWord30_C00090(self);
    }
}
#endif
GA2_END_DISC_NS
