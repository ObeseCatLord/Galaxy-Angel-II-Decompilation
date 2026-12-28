// Scene target tracking and its timed release.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include <bit>
#include <cmath>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t systems[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t flags[]{0x2cd36c,0x2e98a4,0x2cee8c,0x2f7954,0x2ea954};
constexpr uint32_t roots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr float pi=std::bit_cast<float>(0x40490fdau), tau=std::bit_cast<float>(0x40c90fdau);
constexpr bool a=GA2_FAMILY_IS(A), c=GA2_DISC_IS(EIGOU_1);
constexpr uint32_t position=a?0x180:0x190, childOffset=a?0x2fc:c?0x360:0x340;
constexpr uint32_t alive=a?0x364:c?0x3ec:0x3bc, parentBusy=a?0x68:0x6c;
uint32_t word(uint32_t p) { return load<uint32_t>(p); }
float real(uint32_t p) { return load<float>(p); }
void put(uint32_t p,uint32_t x) { store<uint32_t>(p,x); }
void putReal(uint32_t p,float x) { store<float>(p,x); }
gptr<void> ptr(uint32_t p) { return gptr<void>(p); }

struct AimFrame {
    ::ga2::GuestFrame frame{0xe0};
    AimFrame() {
        for(unsigned i=0;i<3;++i) w114::save(frame,0x90+8*i,16+i);
        w114::save(frame,0xa8,31);
        for(unsigned i=0;i<5;++i)
            put(frame.addr()+0xb0+8*i,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20+i]));
    }
    ~AimFrame() {
        auto *ctx=::ga2::g_env.ctx;
        for(unsigned i=0;i<3;++i)
            ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(frame.addr()+0x90+8*i));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(frame.addr()+0xa8));
        for(unsigned i=0;i<5;++i)
            ctx->f[20+i]=std::bit_cast<float>(word(frame.addr()+0xb0+8*i));
    }
};

float wrapAngle(uint32_t scratch,float angle)
{
    const float turns=::ga2::fdivS(angle,tau);
    float result=Libc_modff(turns,gptr<float>(scratch))*tau;
    if(pi<result) result-=tau;
    else if(result<=-pi) result+=tau;
    return result;
}

void transform(uint32_t out,uint32_t matrix,uint32_t input)
{
    const auto x=vu::lqc2(matrix), y=vu::lqc2(matrix+16);
    const auto z=vu::lqc2(matrix+32), w=vu::lqc2(matrix+48), v=vu::lqc2(input);
    auto acc=vu::mula<vu::XYZW>(vu::acc(),x,vu::bc<0>(v));
    acc=vu::madda<vu::XYZW>(acc,y,vu::bc<1>(v));
    acc=vu::madda<vu::XYZW>(acc,z,vu::bc<2>(v));
    const auto result=vu::madd<vu::XYZW>(vu::reg(9),acc,w,vu::bc<3>(v));
    vu::set(4,x); vu::set(5,y); vu::set(6,z); vu::set(7,w);
    vu::set(8,v); vu::setAcc(acc); vu::set(9,result);
    vu::sqc2(out,result);
}

// Express the target in the coordinate system of the supplied rigid matrix.
void localTarget(uint32_t sp,uint32_t matrix,uint32_t target)
{
    const uint32_t inverse=sp+0x20;
    for(unsigned col=0;col<3;++col) {
        for(unsigned row=0;row<3;++row)
            put(inverse+16*col+4*row,word(matrix+16*row+4*col));
        put(inverse+16*col+12,0);
    }
    for(unsigned i=0;i<3;++i) {
        putReal(sp+0x50+4*i,real(matrix+0x30+4*i));
        putReal(sp+0x10+4*i,real(target+position+4*i));
    }
    put(sp+0x5c,0); putReal(sp+0x1c,1.f);
    transform(inverse+0x30,inverse,sp+0x50);
    // The guest subtracts the rotated translation from zero, including for +0.
    const auto zero=vu::reg(0);
    vu::sqc2(inverse+0x30,vu::sub<vu::XYZ>(zero,zero,vu::lqc2(inverse+0x30)));
    putReal(inverse+0x3c,1.f);
    transform(sp,inverse,sp+0x10);
}

float limitedStep(float angle,float rate,float dt)
{
    const float step=rate*dt;
    // Below one frame of travel the guest selects zero on either axis.
    if(angle>=0.f) return angle<step?0.f:step;
    if(angle<0.f) return -step<angle?0.f:-step;
    return 0.f;
}

void track(uint32_t sp,uint32_t self,uint32_t target,float dt)
{
    const uint32_t config=self+(word(flags[GA2_DISC])?0x114:0xec);
    const uint32_t matrix=word(self+0xe0);
    localTarget(sp,matrix,target);
    const float x=real(sp), y=real(sp+4), z=real(sp+8);
    const float horizontal=std::sqrt(std::fabs(x*x+z*z));
    const float pitch=wrapAngle(sp+0x60,Libc_Atan2fWrapper_C05484(y,horizontal));
    const float yaw=wrapAngle(sp+0x60,Libc_Atan2fWrapper_C05484(x,z));
    if(std::fabs(pitch)<real(config+0x10) && std::fabs(yaw)<real(config+0x14) && !word(self+0x94))
        put(self+(a?0xc0:0xbc),1);
    const float dp=limitedStep(pitch,real(config),dt);
    const float dy=limitedStep(yaw,real(config+4),dt);
    if(dp!=0.f) {
        const uint32_t record=word(self+8);
        float next=wrapAngle(sp+0x60,(real(record+0x80)-dp)/1.f);
        // The guest expresses the remaining pitch as angle minus the applied step.
        const float upper=real(self+(a?0xb8:0xb4)), lower=real(self+(a?0xb4:0xb0));
        if(upper<next) next=upper;
        else if(next < -lower) next=-lower;
        putReal(record+0x80,next);
    }
    if(dy!=0.f) {
        const uint32_t record=word(self+8);
        float next=wrapAngle(sp+0x60,real(record+0x84)+dy);
        const float bound=real(self+(a?0xbc:0xb8));
        if(bound<next) next=bound;
        else if(next < -bound) next=-bound;
        putReal(record+0x84,next);
    }
}

void queue(uint32_t self,unsigned group)
{
    const uint32_t system=word(systems[GA2_DISC]);
#if GA2_FAMILY_IS(A)
    const uint32_t index=Game_GetWord448(ptr(system));
#else
    const uint32_t index=word(system+(c?0x4f0:0x450));
#endif
    const uint32_t list=word(word(roots[GA2_DISC])+0xc);
    const uint32_t item=word(list+4*index);
    const uint32_t pos=word(word(self)+0x58)+position;
    Game_QueueModelPair_C01837(ptr(item),static_cast<int32_t>(group),
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(pos))));
}

void finishLink(uint32_t self,uint32_t linked)
{
    const uint32_t parent=word(self);
    const uint32_t record=word(self+8);
    if(!linked) {
        put(word(parent+0x58)+(a?0x7dc:c?0x93c:0x84c),word(self+(a?0xb0:0xac)));
        return;
    }
    const uint32_t node=word(word(parent+0x14)+8);
    if(!word(node+0xd0)) put(record+0xd0,0);
    else {
        put(record+0xd4,word(node+0xd4));
        put(record+0xd0,word(self+(a?0xb0:0xac)));
    }
}

void releaseTimer(uint32_t self,float dt)
{
    float remaining=real(self+0xe4);
    put(word(self+8)+0xe8,1);
    if(remaining>0.f) {
        const uint32_t system=word(systems[GA2_DISC]);
#if GA2_FAMILY_IS(A)
        const uint32_t mode=Game_GetWord448(ptr(system));
#else
        const uint32_t mode=word(system+(c?0x4f0:0x450));
#endif
        if(mode==2) {
            remaining-=dt;
            if(remaining<0.f) remaining=0.f;
            putReal(self+0xe4,remaining);
            constexpr uint32_t limit=a?0x824:c?0xec8:0xcdc;
            constexpr uint32_t color=a?0x818:c?0xebc:0xcd0;
            const float duration=real(system+limit);
            if(remaining<duration)
                putReal(word(self+8)+0xf4,::ga2::fdivS(remaining,duration));
            Common_SetWordECAndPackedF0(ptr(word(self+8)),1,load<uint8_t>(system+color),
                load<uint8_t>(system+color+1),load<uint8_t>(system+color+2));
            return;
        }
    }
    Common_SetWordECAndPackedF0(ptr(word(self+8)),0,0,0,0);
    put(self+0xe4,0);
}
}

// orig zettai 0x18c008, mugen-1 0x199560, mugen-2 0x18daa8, eigou-1 0x19ecc0, eigou-2 0x19a0e8; cluster C02326
// Track the linked scene target in the owner's frame, then release the model and color state.
void C02326(float dt,gptr<void> object)
{
    AimFrame frame;
    const uint32_t sp=frame.frame.addr(), self=object.addr, parent=word(self);
    constexpr uint32_t visible=a?0xc0:0xbc, enabled=a?0xb0:0xac;
    put(self+visible,0);
    if(static_cast<int32_t>(word(self+0x8c))<=0 && !word(self+0x94)) {
        put(self+0x98,1); put(self+0x94,1);
    }
    const uint32_t linked=word(self+0x24);
    if(linked) {
        uint32_t state=word(linked+0x94);
        if(linked!=word(parent+0x14)) state=state>1?3:0;
        if(state==3 && (linked!=word(parent+0x14) || word(parent+parentBusy))) {
            put(self+0x94,4); put(self+0x98,1);
        }
    }
    const auto common=[&] { finishLink(self,linked); };
    switch(word(self+0x94)) {
    case 0: case 1: {
        if(word(self+0x98)) { put(self+0x9c,0); put(self+0x98,0); }
        put(self+enabled,1);
        if(word(self+(a?0xac:0xa8))) {
            const uint32_t target=word(parent+0x58);
            const uint32_t child=word(target+childOffset);
            bool valid=child!=0;
#if !GA2_FAMILY_IS(A)
            if(valid) valid=Game_IsSlotFlagA(ptr(target),static_cast<int32_t>(word(child+0x168)))!=0;
#endif
            if(valid) track(sp,self,child,dt);
            putReal(self+(a?0xc4:0xc0),real(self+(a?0xc4:0xc0))+dt);
        }
        common();
        break;
    }
    case 2: {
        if(word(self+0x98)) {
            if(!word(self+0x88)) {
                for(uint32_t node=linked;node;node=word(node+0x24)) {
                    const int32_t remaining=static_cast<int32_t>(word(node+0x8c)-word(self+0x90));
                    put(node+0x8c,remaining<0?0:static_cast<uint32_t>(remaining));
                }
            }
            if(linked) {
                const uint32_t matrix=word(self+8)+0x90;
                transform(sp+0x80,matrix,self+0xd0);
#if GA2_FAMILY_IS(A)
                (void)Game_NewModelBurstTask_C06996(real(sp+0x80),real(sp+0x84),real(sp+0x88),1);
#else
                (void)Game_CreateModelGroupTask_C02421(1,real(sp+0x80),real(sp+0x84),real(sp+0x88));
#endif
            } else {
                if(word(parent+parentBusy)) {
#if GA2_FAMILY_IS(A)
                    (void)Game_CreateModelTask_C06990(ptr(word(parent+0x58)));
#else
                    (void)Game_SelectModelForObject_C02228(ptr(word(parent+0x58)));
#endif
                    queue(self,a?21:22);
                }
                const int32_t index=static_cast<int32_t>(word(parent+0x64));
                if(index!=-1) {
                    const uint32_t system=word(systems[GA2_DISC]);
#if GA2_FAMILY_IS(A)
                    const uint32_t selected=Game_GetTableWord174(ptr(system),index);
                    if(selected && word(selected+alive)) {
                        Game_ClaimCurrentSceneRecord_C06848(ptr(selected),11);
                        put(selected+0x61c,word(selected+0x61c)+word(self+0xe8));
                    }
#else
#if GA2_DISC_IS(EIGOU_1)
                    const uint32_t selected=Game_GetTableWord174(ptr(system),index);
#else
                    const uint32_t selected=Game_GetTableWord178(ptr(system),index);
#endif
                    if(selected && word(selected+alive) && static_cast<int32_t>(word(selected+0x204))>0)
                        put(selected+(c?0x67c:0x67c),word(selected+(c?0x67c:0x67c))+word(self+0xe8));
#endif
                }
            }
            (void)CLODModel_vfn_5(ptr(self+4),1);
            put(self+0x9c,0); put(self+0x98,0);
        }
        put(self+enabled,1);
        if(linked && real(self+0x9c)>=std::bit_cast<float>(0x3e4cccccu)) {
            put(self+0x98,1); put(self+0x94,3); put(parent+0x5c,1);
        }
        common();
        break;
    }
    case 3:
        if(word(self+0x98) && !linked && !word(parent+parentBusy) && word(parent+0x64)!=0xffffffffu) {
            const uint32_t task=Game_CreateOwnerTask_C02425(word(parent+0x58)).addr;
            (void)Common_MoveHandleNodeToList_C00092(ptr(word(parent+0x58)),word(task+0x30));
        }
        if(word(self+0x98)) { put(self+0x9c,0); put(self+0x98,0); }
        if(linked) put(self+enabled,1);
        else if(word(parent+parentBusy)) { put(self+enabled,1); put(word(parent+0x58)+alive,0); }
        else put(self+enabled,0);
        common();
        break;
    case 4:
        if(word(self+0x98)) { put(self+0x9c,0); put(self+0x98,0); }
        put(self+enabled,0);
        common();
        break;
    default:
        common();
        break;
    }
    releaseTimer(self,dt);
    putReal(self+0x9c,real(self+0x9c)+dt);
}
GA2_END_DISC_NS
