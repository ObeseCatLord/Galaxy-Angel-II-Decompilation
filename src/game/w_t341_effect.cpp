// orig zettai 0x170a50, mugen-2 0x1724f0; cluster C06844
// Advance a collision effect using the owner's state and the effect's elapsed time.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t root341=0x2cca6c, manager341=0x2b6640;
constexpr uint32_t counters341=0x2ccfc4, vectors341=0x7eb460;
#else
constexpr uint32_t root341=0x2ce58c, manager341=0x2b8140;
constexpr uint32_t counters341=0x2ceae4, vectors341=0x7ed0f0;
#endif
gptr<void> ptr341(uint32_t a) { return gptr<void>(a); }
uint32_t word341(uint32_t a) { return load<uint32_t>(a); }
float float341(uint32_t a) { return load<float>(a); }
void f341(unsigned reg,float value) { ::ga2::g_env.ctx->f[reg]=value; }
struct Restore341 {
    uint32_t frame;
    ~Restore341() {
        for(unsigned i=0;i<3;++i)
            f341(20+i,float341(frame+0xb0+8*i));
    }
};
void claim341(uint32_t self,int64_t category) {
    const uint32_t index=Game_GetWord448(ptr341(word341(root341)));
    const uint32_t table=word341(word341(manager341)+0xc);
    const uint32_t record=word341(table+4*index);
    Game_QueueModelPair_C01837(ptr341(record),static_cast<int32_t>(category),
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self+0x180))));
}
// Return the dot product, leaving the same vector registers, Q and scratch as the VU sequence.
float directionDot341(uint32_t self,uint32_t scratch) {
    vu::Vec direction=vu::lqc2(word341(self+0x2fc)+0x180);
    vu::Vec facing=vu::lqc2(self+0x180);
    direction=vu::sub<vu::XYZW>(direction,direction,facing);
    vu::sqc2(scratch,direction);
    direction=vu::lqc2(scratch);
    vu::Vec length=t35vu::squaredLength(facing,direction), unit=vu::reg(6);
    unit=t35vu::normalise(direction,length,unit);
    vu::sqc2(scratch,unit);
    direction=vu::lqc2(scratch);
    facing=vu::lqc2(self+0x190);
    direction=vu::mul<vu::XYZ>(direction,direction,facing);
    direction=vu::add<vu::X>(direction,direction,vu::bc<1>(direction));
    direction=vu::add<vu::X>(direction,direction,vu::bc<2>(direction));
    ::ga2::setGpr128(25,vu::qmfc2(direction));
    vu::set(4,direction); vu::set(5,facing); vu::set(6,unit);
    return vu::lane<vu::x>(direction);
}
void transform341(uint32_t self,uint32_t info,uint32_t scratch) {
    store<uint32_t>(scratch,0); store<uint32_t>(scratch+4,0);
    store<float>(scratch+8,float341(info+0x20)); // The fourth lane is the existing stack word.
    const vu::Vec a=vu::lqc2(self+0x710), b=vu::lqc2(self+0x720);
    const vu::Vec c=vu::lqc2(self+0x730), d=vu::lqc2(self+0x740), p=vu::lqc2(scratch);
    vu::Vec acc=vu::mula<vu::XYZW>(vu::acc(),a,vu::bc<0>(p));
    acc=vu::madda<vu::XYZW>(acc,b,vu::bc<1>(p));
    acc=vu::madda<vu::XYZW>(acc,c,vu::bc<2>(p));
    const vu::Vec result=vu::madd<vu::XYZW>(vu::reg(9),acc,d,vu::bc<3>(p));
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d);
    vu::set(8,p); vu::set(9,result); vu::setAcc(acc);
    vu::sqc2(scratch,result);
}
void finish341(uint32_t self) {
    if(word341(self+0x1e8)!=word341(self+0x1e4)) {
        const int32_t index=load<int32_t>(self+0x620);
        if(index>=0) Game_ClaimSceneRecord_C06812(ptr341(word341(root341)),index,27);
    }
}
}

void Game_AdvanceCollisionEffect_C06844(float delta,float value,gptr<void> infoPtr,gptr<void> selfPtr)
{
    ::ga2::GuestFrame frame(0xd0);
    w114::save(frame,0x70,16); w114::save(frame,0x78,17);
    w114::save(frame,0x80,18); w114::save(frame,0x88,19);
    w114::save(frame,0x90,20); w114::save(frame,0x98,21);
    w114::save(frame,0xa0,22);
    w114::save(frame,0xa8,31);
    store<float>(frame.addr()+0xb0,::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr()+0xb8,::ga2::g_env.ctx->f[21]);
    store<float>(frame.addr()+0xc0,::ga2::g_env.ctx->f[22]);
    Restore341 restore{frame.addr()};
    f341(22,delta); f341(21,value);
    const uint32_t self=selfPtr.addr, info=infoPtr.addr, sp=frame.addr();
    if(word341(self+0x1e0) && load<int32_t>(self+0x1dc)<=0) return;
    const int32_t kind=load<int32_t>(info);
    if(kind<1 || kind>3) return;
    const float duration=float341(info+0xc);
    if(kind==1) {
        const float dot=directionDot341(self,sp);
        f341(20,dot);
        const float angle=float341(info+0x10);
        f341(12,angle);
        const float cosine=Libc_cosf(angle);
        f341(0,cosine);
        if(!(cosine<=dot && value<=float341(info+0x14) && float341(info+0x18)<=value)) return;
        const float timer=float341(info+0x80);
        f341(1,timer); f341(0,duration);
        if(word341(self+0x16c)==2) {
            if(duration<=timer) {
                Game_CreateTransformedBudgetEffect_C06938(infoPtr,selfPtr);
                store<uint32_t>(info+0x80,0);
            } else { f341(0,timer+delta); store<float>(info+0x80,timer+delta); }
            return;
        }
        if(!(duration<=timer)) {
            f341(0,timer+delta); store<float>(info+0x80,timer+delta);
            return;
        }
        transform341(self,info,sp+0x10);
        (void)Game_CreateKindModelTask_C02453(info,static_cast<int32_t>(word341(self+0x16c)));
        const uint32_t source=word341(info+8);
        f341(12,float341(source+0x30)); f341(13,float341(source+0x34));
        f341(14,float341(source+0x38)); f341(15,float341(sp+0x10));
        f341(16,float341(sp+0x14)); f341(17,float341(sp+0x18));
        (void)Game_CreateBudgetEffect_C06930(selfPtr,info,
            float341(source+0x30),float341(source+0x34),float341(source+0x38),
            float341(sp+0x10),float341(sp+0x14),float341(sp+0x18));
        store<uint32_t>(info+0x80,0);
        claim341(self,1);
        return;
    }
    if(!(value<=float341(info+0x14) && float341(info+0x18)<=value)) {
        if(kind==2 && word341(self+0x16c)==3) {
            store<uint32_t>(counters341,0); store<uint32_t>(counters341+4,0);
        }
        return;
    }
    if(kind==3) {
        const uint32_t gate=word341(self+0x5ec);
        if(gate && gate!=3) return;
        switch(word341(self+0x168)) {
        case 1: {
            const float dot=directionDot341(self,sp+0x60);
            f341(20,dot);
            const float angle=float341(info+0x10);
            f341(12,angle);
            const float cosine=Libc_cosf(angle);
            f341(0,cosine);
            if(cosine<=dot) {
                (void)Game_CreatePairModelEffect_C07046(self,info);
                claim341(self,3);
            }
            break;
        }
        case 2:
            (void)Game_CreateCounterEffect_C07100(self,word341(self+0x2fc),info);
            claim341(self,3);
            break;
        case 3:
            (void)Game_CreateShotEffect_C07082(self,word341(self+0x2fc),info);
            claim341(self,3);
            break;
        case 4:
            if(float341(self+0x1a8)==0.0f)
                (void)Game_NewModelSetEffect_C07064(selfPtr,infoPtr,1);
            else {
                // The unequal branch jumps straight to the final scene check.
                finish341(self);
                return;
            }
            claim341(self,3);
            break;
        case 5:
            (void)Game_NewModelCostTask_C07130(selfPtr,word341(self+0x2fc),infoPtr);
            claim341(self,3);
            break;
        default: break;
        }
        finish341(self);
        return;
    }
    const uint32_t state=word341(self+0x16c);
    if(state<1 || state>5) return;
    const float timer=float341(info+0x80);
    f341(1,timer);
    if(!(timer<=0.0f)) {
        f341(0,timer-delta);
        store<float>(info+0x80,timer-delta);
        return;
    }
    const uint32_t link=word341(self+0x2fc);
    if(state==1 || state==2) {
        const uint32_t direction=sp+(state==1?0x20:0x30);
        Game_RandomDirection_C06811(word341(root341),ptr341(direction),selfPtr,load<int32_t>(info+0x24));
        if(state==1) {
            (void)Game_NewCostedShotTask_C07033(selfPtr,link,infoPtr,ptr341(direction),0);
            store<float>(info+0x80,duration);
            if(word341(info+4)==0x238c) (void)Game_CreateModelObject_C07039(self);
        } else {
            (void)Game_NewVectorShotTask_C07093(selfPtr,link,infoPtr,ptr341(direction),0);
            store<float>(info+0x80,duration);
        }
    } else if(state==3) {
        const unsigned which=word341(info+4)==0x238c?0:1;
        const uint32_t counter=counters341+4*which, vectors=vectors341+0x30*which;
        if(word341(counter)==0) {
            for(unsigned i=0;i<3;++i)
                Game_RandomDirection_C06811(word341(root341),ptr341(vectors+16*i),selfPtr,load<int32_t>(info+0x24));
        }
        const int32_t count=load<int32_t>(counter);
        if(count<10) {
            store<uint32_t>(counter,static_cast<uint32_t>(count)+1);
            store<float>(info+0x80,delta);
        } else {
            store<uint32_t>(counter,0);
            store<float>(info+0x80,duration);
        }
        f341(12,0.0f);
        (void)Game_CreateTrailModelTask_C07076(selfPtr,link,infoPtr,ptr341(vectors),0,2,0.0f);
    } else {
        const uint32_t direction=sp+0x50;
        if(state==5 && word341(info+4)==0x238c) (void)Game_CreateModelObject_C07111(self);
        Game_RandomDirection_C06811(word341(root341),ptr341(direction),selfPtr,load<int32_t>(info+0x24));
        if(state==4) (void)Game_CreateShotModelTask_C07058(selfPtr,link,infoPtr,ptr341(direction),0);
        else (void)Game_CreateRotatedModelTask_C07106(selfPtr,link,infoPtr,ptr341(direction),0);
        store<float>(info+0x80,duration);
    }
    claim341(self,2);
}
#endif
GA2_END_DISC_NS
