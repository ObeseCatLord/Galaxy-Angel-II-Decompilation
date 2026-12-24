#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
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

void copyVector411(uint32_t out, uint32_t in) { ::ga2::store128(out, ::ga2::load128(in)); }
void copyMatrix411(uint32_t out, uint32_t in)
{
    for (uint32_t i=0; i<0x40; i+=0x10) copyVector411(out+i,in+i);
}
void vectorDifference411(uint32_t out, uint32_t left, uint32_t right)
{
    auto a=vu::lqc2(left), b=vu::lqc2(right);
    a=vu::sub<vu::XYZW>(a,a,b);
    vu::set(4,a); vu::set(5,b); vu::sqc2(out,a);
}
void normalise411(uint32_t address)
{
    auto a=vu::lqc2(address), b=t35vu::squaredLength(vu::reg(5),a), c=vu::reg(6);
    c=t35vu::normalise(a,b,c);
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::sqc2(address,c);
}
float dot411(uint32_t first,uint32_t second)
{
    auto a=vu::lqc2(first), b=vu::lqc2(second);
    a=vu::mul<vu::XYZ>(a,a,b);
    a=vu::add<vu::X>(a,a,vu::bc<1>(a));
    a=vu::add<vu::X>(a,a,vu::bc<2>(a));
    vu::set(4,a); vu::set(5,b);
    return vu::lane<vu::x>(a);
}
uint32_t game411() { return load<uint32_t>(kData_Ptr_Game_t200); }

// The probe's two positions and five-word payload are laid out on the guest stack.
void probeParameters411(uint32_t self,uint32_t sp,bool finalProbe)
{
    const uint32_t target=load<uint32_t>(self+0x11c), config=load<uint32_t>(self+0x114);
    const bool alternate=load<uint32_t>(self+0x120)!=0;
    const uint32_t source=finalProbe ? target+0x180 : self+0x80;
    for(unsigned i=0;i<3;++i) {
        const float start=load<float>(source+4*i);
        store<float>(sp+4*i,start);
        store<float>(sp+0x10+4*i,finalProbe ? start+load<float>(self+0x70+4*i) : load<float>(self+0x70+4*i));
    }
    store<float>(sp+0xc,1.f); store<float>(sp+0x1c,1.f);
    const int32_t attack=load<int32_t>(config+(alternate?0x84:0x1c));
    const int32_t secondary=load<int32_t>(config+(alternate?0x90:0x2c));
    const auto amount=[&](int32_t n) {
        if (!finalProbe) return n/5;
        return static_cast<int32_t>(static_cast<uint32_t>(n)<<3)/10;
    };
    store<int32_t>(sp+0x20,amount(attack));
    store<uint32_t>(sp+0x24,load<uint32_t>(load<uint32_t>(self+0x118)+0x168));
    store<int32_t>(sp+0x28,amount(secondary));
}
uint32_t probe411(uint32_t sp)
{
    const uint32_t game=game411();
    return load<uint32_t>(game+0x54c) ? Game_FindSlotHitByProbe_C06806(gptr<void>(game),gptr<void>(sp))
                                     : Game_ProbeSlotAndQueue_C06807(gptr<void>(game),gptr<void>(sp));
}
void transfer411(uint32_t hit,uint32_t sp,uint32_t output)
{
    const uint32_t game=game411();
    if (!load<uint32_t>(game+0x54c)) return;
    store<uint32_t>(output,load<uint32_t>(hit+0x168));
    for(unsigned i=0;i<3;++i) store<uint32_t>(output+4+4*i,load<uint32_t>(sp+0x20+4*i));
    store<uint32_t>(output+0x10,0);
    Game_StepUnitEntry_C06808(gptr<void>(game),gptr<int32_t>(output));
}
bool sceneAllows411(uint32_t owner)
{
    const uint32_t game=game411();
    return load<uint32_t>(owner+0x168)!=load<uint32_t>(game+0x544) || Game_GetWord448(gptr<void>(game))!=2u;
}
void startLinkedShot411(uint32_t self,uint32_t sp)
{
    if (load<uint32_t>(self+0x134)) return;
    const uint32_t args=sp+0x60, matrix=sp+0xa0;
    const uint32_t words[]={0x41200000,0xeb,0x7d,0x99,1,1,0x10,8,0x3d4ccccc,0,3,0x44960000,0x41000000};
    for(unsigned i=0;i<13;++i) store<uint32_t>(args+4*i,words[i]);
    t35vu::makeIdentity(matrix);
    copyMatrix411(matrix,self+0xb0);
    sceVu0TransMatrix(gptr<float>(matrix),gptr<float>(matrix),gptr<float>(self+0x70));
    const uint32_t child=C00059(0x240).addr;
    Game_ConstructShotObject_C01900(gptr<void>(child),gptr<const void>(args),matrix,0);
    store<uint32_t>(self+0x134,child);
    Game_ResetMatrixBuffers(gptr<void>(child));
    Game_SetMatrixWithParent(gptr<void>(child),gptr<void>(matrix),0.f);
}
void steer411(uint32_t self,uint32_t sp,float dt)
{
    const uint32_t config=load<uint32_t>(self+0x114);
    const float third=::ga2::fdivS(load<float>(config+0x30),3.f);
    if (!(load<float>(self+0xa4)<third+third)) return;
    const uint32_t direction=sp+0x200;
    (void)Libc_memset(gptr<void>(direction),0,0x10);
    if (!load<uint32_t>(self+0x120)) {
        auto a=vu::lqc2(load<uint32_t>(self+0x11c)+0x180), b=vu::lqc2(self+0x100);
        a=vu::add<vu::XYZW>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(direction,a);
        vectorDifference411(direction,direction,self+0x70);
    } else vectorDifference411(direction,self+0x100,self+0x70);
    normalise411(direction);
    float cosine=dot411(self+0x90,direction);
    if (1.f<cosine) cosine=1.f;
    else if (cosine< -1.f) cosine=-1.f;
    const float angle=Libc_acosf_C05483(cosine);
    const bool alternate=load<uint32_t>(self+0x120)!=0;
    const uint32_t base=alternate?0x9c:0x6c;
    const float rate=load<float>(config+base+8);
    float change=0.f;
    if (angle<=load<float>(config+base+12)) change=rate;
    else if (load<float>(config+base+16)<=angle) change=-rate;
    float speed=load<float>(self+0xa0)+change*dt;
    store<float>(self+0xa0,speed);
    if (load<float>(config+base)<=speed) { speed=load<float>(config+base); store<float>(self+0xa0,speed); }
    if (speed<=load<float>(config+base+4)) store<float>(self+0xa0,load<float>(config+base+4));
    const uint32_t rotation=sp+0x210;
    t35vu::makeIdentity(rotation);
    const int32_t turn=load<int32_t>(config+(alternate?0x98:0x68));
    const float radians=static_cast<float>(turn)*::ga2::floatFromBits(0x3c8efa34)*dt;
    (void)Common_BuildAlignRotation_C00067(gptr<float>(rotation),gptr<float>(self+0x90),gptr<float>(direction),radians);
    t35vu::multiplyRows(self+0x90,rotation,self+0x90,1);
}
void fly411(uint32_t self,uint32_t sp,float dt)
{
    copyVector411(self+0x80,self+0x70);
    for(unsigned i=0;i<3;++i) {
        const float value=load<float>(self+0x70+4*i)+load<float>(self+0x90+4*i)*load<float>(self+0xa0)*dt;
        store<float>(self+0x70+4*i,value);
    }
    constexpr float tau=6.28318500518798828125f, pi=3.141592502593994140625f;
    float angle=load<float>(self+0xf0)+dt*::ga2::floatFromBits(0x441d1461);
    store<float>(self+0xf0,angle);
    angle=Libc_modff(::ga2::fdivS(angle,tau),gptr<float>(sp+0x110))*tau;
    if(pi<angle) angle-=tau; else if(angle<=-pi) angle+=tau;
    store<float>(self+0xf0,angle);
    Axl_QuatIdentity(gptr<float>(sp+0x120));
    t35vu::makeIdentity(sp+0x130);
    uint32_t model=load<uint32_t>(self+0x64);
    for(unsigned i=0;i<3;++i) store<uint32_t>(sp+0x170+4*i,load<uint32_t>(model+0x20+4*i));
    Axl_AxisAngleToQuat(gptr<float>(sp+0x120),gptr<float>(sp+0x170),angle);
    Axl_QuatToMatrix(gptr<float>(sp+0x130),gptr<float>(sp+0x120));
    const uint32_t mode=Game_GetWord448(gptr<void>(game411()));
    store<uint32_t>(self+0x130,mode);
    if (!mode) {
        t35vu::makeIdentity(sp+0x180);
        const float scale=::ga2::floatFromBits(0x3a83126e);
        for(uint32_t o : {0x10u,0x24u,0x38u}) store<float>(model+o,load<float>(model+o)*scale);
        t35vu::multiplyRows(sp+0x130,self+0xb0,sp+0x180,4);
        t35vu::multiplyRows(sp+0x180,model+0x10,model+0x10,4);
        store<float>(model+0x40,load<float>(self+0x70)*scale);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x48,load<float>(self+0x78)*scale);
    } else {
        t35vu::multiplyRows(sp+0x130,self+0xb0,model+0x10,4);
        for(unsigned i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(self+0x70+4*i));
    }
    const uint32_t child=load<uint32_t>(self+0x134);
    if (child) {
        t35vu::makeIdentity(sp+0x1c0); copyMatrix411(sp+0x1c0,self+0xb0);
        sceVu0TransMatrix(gptr<float>(sp+0x1c0),gptr<float>(sp+0x1c0),gptr<float>(self+0x70));
        Game_SetMatrixWithParent(gptr<void>(child),gptr<void>(sp+0x1c0),0.f);
    }
    steer411(self,sp,dt);
}
}

// orig zettai 0x1b79c8, mugen-2 0x1b9468; cluster C07103
// Update the rotating effect through launch, flight, impact, and final probe.
// UNVERIFIED: collision, creation and steering paths await integrated original comparisons.
void C07103(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x2c0);
    for(unsigned r=16;r<=21;++r) w114::save(frame,0x270+8*(r-16),r);
    w114::save(frame,0x2a0,w114::kRa);
    const uint32_t sp=frame.addr(), s=self.addr;
    auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0x2a8,ctx->f[20]); store<float>(sp+0x2b0,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore() { auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x2a8); c->f[21]=load<float>(sp+0x2b0); } } restore{sp};
    ctx->f[20]=0.f; ctx->f[21]=dt;
    for(uint32_t o=0x20;o<=0x3c;o+=4) store<uint32_t>(sp+o,o==0x30?2u:0u);
    uint32_t model=load<uint32_t>(s+0x64);
    t35vu::makeIdentity(model+0x10);
    const int32_t state=load<int32_t>(s+0x110);
    if(state==0) {
        float elapsed=load<float>(s+0x68)+dt;
        store<float>(s+0x68,elapsed);
        const uint32_t owner=load<uint32_t>(s+0x118);
        if (1.f<=elapsed) {
            elapsed=1.f; store<float>(s+0x68,elapsed); store<uint32_t>(s+0x110,1);
            copyMatrix411(s+0xb0,owner+0x710);
        }
        store<float>(model+0x10,elapsed); store<float>(model+0x24,elapsed); store<float>(model+0x38,elapsed);
        t35vu::multiplyRows(owner+0x710,model+0x10,model+0x10,4);
        copyVector411(s+0x70,load<uint32_t>(load<uint32_t>(s+0x114)+8)+0x30);
        copyVector411(model+0x40,s+0x70);
    } else if(state==1) {
        startLinkedShot411(s,sp);
        probeParameters411(s,sp,false);
        const uint32_t hit=probe411(sp);
        if (hit) {
            transfer411(hit,sp,sp+0xe0);
            (void)Libc_memset(gptr<void>(sp+0x100),0,0x10);
            vectorDifference411(sp+0x100,s+0x70,hit+0x180);
            copyVector411(s+0x70,sp+0x100);
            store<uint32_t>(s+0x11c,hit); store<uint32_t>(s+0x110,2);
            const uint32_t child=load<uint32_t>(s+0x134);
            if (child) { (void)Game_SetTwoWordsOne_C01910(gptr<void>(child)); store<uint32_t>(s+0x134,0); }
        } else fly411(s,sp,dt);
    } else if(state==2) {
        const uint32_t hit=load<uint32_t>(s+0x11c);
        if (!load<uint32_t>(s+0x128)) { (void)Game_CreateModelObject_C07117(hit,gptr<void>(s+0x70)); store<uint32_t>(s+0x128,1); }
        const float elapsed=load<float>(s+0x124)+dt;
        store<float>(s+0x124,elapsed);
        if (2.f<=elapsed) store<uint32_t>(s+0x110,3);
        model=load<uint32_t>(s+0x64);
        for(unsigned i=0;i<3;++i) store<float>(model+0x40+4*i,load<float>(s+0x70+4*i)+load<float>(hit+0x180+4*i));
    } else if(state==3) {
        const uint32_t hit=load<uint32_t>(s+0x11c);
        probeParameters411(s,sp,true);
        if (!load<uint32_t>(s+0x12c)) {
            (void)Game_CreateModelTask_C07010(gptr<void>(s+0x70),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(sp+0x24))),gptr<void>(hit));
            (void)Game_CreateModelObject_C07123(hit,gptr<void>(s+0x70));
            store<uint32_t>(s+0x12c,1);
        }
        const uint32_t found=probe411(sp);
        if(found) {
            transfer411(found,sp,sp+0x250);
            const uint32_t owner=load<uint32_t>(s+0x118);
            if(sceneAllows411(owner)) Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x11);
            Common_QueueTreeOfWord30_C00090(self);
            return;
        }
    }
    model=load<uint32_t>(s+0x64);
    EffectModelAnimUpdate(gptr<void>(model),dt);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s+0x64)));
    uint32_t info=load<uint32_t>(load<uint32_t>(s+0x64)+4);
    if (!Axl_GetBit0OfWord0(gptr<void>(info))) {
        Axl_SetFloat_4(gptr<void>(info),0.f);
        info=load<uint32_t>(load<uint32_t>(s+0x64)+4);
        Axl_SetWord_0(gptr<void>(info),1);
    }
    const float elapsed=load<float>(s+0xa4)+dt;
    store<float>(s+0xa4,elapsed);
    const uint32_t config=load<uint32_t>(s+0x114);
    const float duration=load<float>(config+(load<uint32_t>(s+0x120)?0x94:0x30));
    if (duration<=elapsed && load<uint32_t>(s+0x110)==1) {
        const uint32_t owner=load<uint32_t>(s+0x118);
        if(sceneAllows411(owner)) {
            const uint32_t hit=load<uint32_t>(s+0x11c);
            if(hit && load<uint32_t>(hit+0x364) && load<int32_t>(hit+0x1d0)>0 && owner && load<uint32_t>(owner+0x364) && load<int32_t>(owner+0x1d0)>0)
                Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner),0x12);
        }
        Common_QueueTreeOfWord30_C00090(self);
    }
}
#endif
GA2_END_DISC_NS
