// Target assignment and emitter updates for the later discs.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gameSlot=0x2f7070, vectorOffset=0x3d8, targetOffset=0x360;
constexpr uint32_t modeOffset=0x3a8, rangeMin=0x3d4, rangeMax=0x3d0;
constexpr uint32_t candidateAlive=0x3ec, candidateRadius=0x968, excludedState=0xd74;
constexpr uint32_t listBase=0x7d8, listStride=0x64, gameSide=0x5fc, configTable=0xea4;
#else
constexpr uint32_t gameSlot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
constexpr uint32_t vectorOffset=0x3a8, targetOffset=0x340;
constexpr uint32_t modeOffset=0x388, rangeMin=0x3a4, rangeMax=0x3a0;
constexpr uint32_t candidateAlive=0x3bc, candidateRadius=0x860, excludedState=0xc74;
constexpr uint32_t listBase=0x714, listStride=0x50, gameSide=0x554, configTable=0xcb8;
#endif
float distanceTo(uint32_t self,uint32_t target)
{
    const float scale=Game_GetFloatByState16C(gptr<void>(target));
    auto vf4=vu::lqc2(self+0x190);
    auto vf5=vu::lqc2(target+0x190);
    vf5=vu::sub<vu::XYZ>(vf5,vf4,vf5);
    vf5=vu::mul<vu::XYZ>(vf5,vf5,vf5);
    vf5=vu::add<vu::X>(vf5,vf5,vu::bc<vu::y>(vf5));
    vf5=vu::add<vu::X>(vf5,vf5,vu::bc<vu::z>(vf5));
    vu::set(4,vf4); vu::set(5,vf5);
    const float distance=vu::sqrt(vu::lane<vu::x>(vf5));
    vu::setQ(distance);
    return distance-scale*load<float>(target+candidateRadius);
}
void prepareDirection(uint32_t target,uint32_t transform,uint32_t scratch)
{
    auto vf4=vu::lqc2(target+0x190);
    auto vf5=vu::lqc2(transform+0x30);
    vf4=vu::sub<vu::XYZW>(vf4,vf4,vf5);
    vu::sqc2(scratch,vf4);
    vf4=vu::lqc2(scratch);
    vf5=vu::mul<vu::XYZ>(vf5,vf4,vf4);
    vf5=vu::add<vu::X>(vf5,vf5,vu::bc<vu::y>(vf5));
    vf5=vu::add<vu::X>(vf5,vf5,vu::bc<vu::z>(vf5));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
    vf5=vu::addq<vu::X>(vf5,vu::reg(0),vu::q());
    vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0)),vu::lane<vu::x>(vf5)));
    auto vf6=vu::sub<vu::XYZW>(vu::reg(6),vu::reg(0),vu::reg(0));
    vf6=vu::mulq<vu::XYZ>(vf6,vf4,vu::q());
    vu::sqc2(scratch,vf6);
    vu::set(4,vf4); vu::set(5,vf5); vu::set(6,vf6);
}
float facingDot(uint32_t transform,uint32_t scratch)
{
    auto vf4=vu::lqc2(transform+0x20);
    auto vf5=vu::lqc2(scratch);
    vf4=vu::mul<vu::XYZ>(vf4,vf4,vf5);
    vf4=vu::add<vu::X>(vf4,vf4,vu::bc<vu::y>(vf4));
    vf4=vu::add<vu::X>(vf4,vf4,vu::bc<vu::z>(vf4));
    vu::set(4,vf4); vu::set(5,vf5);
    return vu::lane<vu::x>(vf4);
}
}
// orig mugen-1 0x18bf10, eigou-1 0x1915a8, eigou-2 0x18ca30; cluster C02164
void C02164(float dt,gptr<void> self)
{
    ::ga2::GuestFrame frame(0xb0);
    for (unsigned i=0;i<8;++i) w114::save(frame,0x40+8*i,16+i);
    w114::save(frame,0x80,30); w114::save(frame,0x88,31);
    for (unsigned i=0;i<4;++i) store<float>(frame.addr()+0x90+8*i,::ga2::g_env.ctx->f[20+i]);
    struct Restore { uint32_t p; ~Restore() { for(unsigned i=0;i<4;++i) ::ga2::g_env.ctx->f[20+i]=load<float>(p+0x90+8*i); } } restore{frame.addr()};
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[22]=dt;
    const uint32_t p=self.addr, vector=p+vectorOffset;
    store<uint32_t>(frame.addr()+0x30,vector);
    const uint32_t first=load<uint32_t>(vector+4), end=load<uint32_t>(vector+8);
    if ((static_cast<int32_t>(end-first)>>3)==0) return;
    uint32_t target=load<uint32_t>(p+targetOffset);
    store<uint32_t>(frame.addr()+0x34,target);
    if (load<uint32_t>(p+modeOffset)==1) {
        uint32_t game=load<uint32_t>(gameSlot);
        uint32_t list=game+load<uint32_t>(p+0x174)*listStride+listBase;
        int32_t count=0;
        while (load<int8_t>(list+static_cast<uint32_t>(count))>=0) ++count;
        game=load<uint32_t>(gameSlot);
        list=game+load<uint32_t>(p+0x174)*listStride+listBase;
        uint32_t next=0;
        for (uint32_t entry=load<uint32_t>(vector+4);entry!=load<uint32_t>(vector+8);entry+=0x18) {
            store<uint32_t>(entry+0x14,0);
            for (int32_t n=0;n<count;++n) {
                game=load<uint32_t>(gameSlot);
                const int32_t index=load<int8_t>(list+next);
#if GA2_DISC_IS(EIGOU_1)
                const uint32_t candidate=Game_GetTableWord174(gptr<void>(game),index);
#else
                const uint32_t candidate=Game_GetTableWord178(gptr<void>(game),index);
#endif
                if (candidate && load<uint32_t>(candidate+candidateAlive)) {
                    const float distance=distanceTo(p,candidate);
                    if (load<float>(p+rangeMin)<=distance && distance<=load<float>(p+rangeMax) &&
                        (load<uint32_t>(candidate+0x168)!=load<uint32_t>(load<uint32_t>(gameSlot)+gameSide) ||
                         !load<uint32_t>(candidate+excludedState))) {
                        target=candidate;
                        store<uint32_t>(frame.addr()+0x34,target);
                        store<uint32_t>(entry+0x14,candidate);
                    }
                }
                next=(next+1u)%static_cast<uint32_t>(count);
                if (load<uint32_t>(entry+0x14)) break;
            }
        }
    }
    const float distance=distanceTo(p,target);
    ctx->f[21]=distance;
    if (!(load<float>(p+rangeMin)<=distance) || !(distance<=load<float>(p+rangeMax))) return;
    uint32_t entry=load<uint32_t>(vector+4);
    if (entry==load<uint32_t>(vector+8)) return;
    ctx->f[23]=0.f;
    do {
        const uint32_t game=load<uint32_t>(gameSlot);
        const uint32_t config=load<uint32_t>(game+configTable)+load<uint32_t>(entry+8)*0x80u;
        uint32_t chosen=load<uint32_t>(entry+0x14);
        if (!chosen) chosen=load<uint32_t>(frame.addr()+0x34);
        const int32_t kind=load<int32_t>(config+4);
        if (kind<4) {
            const float timer=load<float>(entry+0x10);
            if (!(timer<=0.f) || !load<uint32_t>(entry+4)) {
                store<float>(entry+0x10,timer-dt);
            } else if (kind==1) {
                C02160(self,gptr<void>(load<uint32_t>(p+targetOffset)),gptr<void>(entry),gptr<void>(config));
            } else if (kind==2) {
                C02161(self,gptr<void>(load<uint32_t>(p+targetOffset)),gptr<void>(entry),gptr<void>(config));
            } else if (kind==3) {
                const uint32_t transform=load<uint32_t>(entry+4);
                for (uint32_t i=0;i<3;++i)
                    store<float>(frame.addr()+4*i,load<float>(chosen+0x190+4*i)-load<float>(transform+0x30+4*i));
                Game_EmitTransformedShot_C02155(self,gptr<void>(entry),gptr<void>(config),gptr<void>(chosen));
                const float random=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
                const float delay=load<float>(config+0xc)+::ga2::fdivS(load<float>(config+0x10)*random,::ga2::floatFromBits(0x4effffff));
                store<float>(entry+0x10,load<float>(entry+0x10)+delay);
            }
        } else if (kind==4 || kind==5) {
            const uint32_t transform=load<uint32_t>(entry+4);
            const uint32_t scratch=frame.addr()+(kind==4?0x10:0x20);
            prepareDirection(chosen,transform,scratch);
            // The original checks both range limits before computing the facing dot product.
            if (distance<=load<float>(config+0x10) && load<float>(config+0x14)<=distance) {
                const float dot=facingDot(transform,scratch);
                ctx->f[20]=dot;
                if (Libc_cosf(load<float>(config+8))<=dot) {
                    const float timer=load<float>(entry+0x10);
                    if (!(timer<=0.f) || !load<uint32_t>(entry+4)) {
                        store<float>(entry+0x10,timer-dt);
                    } else {
                        if (kind==4) Game_EmitDirectedShot_C02156(self,gptr<void>(entry),gptr<void>(config),gptr<void>(chosen));
                        else Game_EmitDirectedObject_C02157(self,gptr<void>(entry),gptr<void>(config),gptr<void>(chosen));
                        store<float>(entry+0x10,load<float>(entry+0x10)+load<float>(config+0xc));
                    }
                }
            }
        } else if (kind==6) {
            C02162(distance,dt,self,gptr<void>(load<uint32_t>(p+targetOffset)),gptr<void>(entry),gptr<void>(config));
        } else if (kind==7) {
            C02163(self,gptr<void>(load<uint32_t>(p+targetOffset)),gptr<void>(entry),gptr<void>(config),distance,dt);
        }
        entry+=0x18;
    } while (entry!=load<uint32_t>(vector+8));
}
#endif
GA2_END_DISC_NS
