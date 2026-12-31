#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t104_singletons.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace vu=::ga2::vu0;
constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t nulls[]{0,0x5093e0,0,0x517c68,0x50a860};
constexpr uint32_t attachmentOff=GA2_DISC_IS(EIGOU_1)?0x764:0x684;
constexpr uint32_t aliveOff=GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc;
constexpr uint32_t hpOff=GA2_DISC_IS(EIGOU_1)?0x208:0x204;
constexpr uint32_t busyOff=GA2_DISC_IS(EIGOU_1)?0x398:0x378;
constexpr uint32_t doneOff=GA2_DISC_IS(EIGOU_1)?0x39c:0x37c;
constexpr uint32_t movingOff=GA2_DISC_IS(EIGOU_1)?0x3a0:0x380;
constexpr uint32_t oldPos=GA2_DISC_IS(EIGOU_1)?0x380:0x360;
constexpr uint32_t baseSpeed=GA2_DISC_IS(EIGOU_1)?0x24c:0x240;
constexpr uint32_t speedA=GA2_DISC_IS(EIGOU_1)?0x250:0x244;
constexpr uint32_t speedB=GA2_DISC_IS(EIGOU_1)?0x254:0x248;
constexpr uint32_t amountA=GA2_DISC_IS(EIGOU_1)?0x25c:0x250;
constexpr uint32_t amountB=GA2_DISC_IS(EIGOU_1)?0x264:0x258;
uint32_t game168() { return load<uint32_t>(games[GA2_DISC]); }
uint64_t sx168(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
bool live168(uint32_t p) { return p && load<uint32_t>(p+aliveOff) && load<int32_t>(p+hpOff)>0; }
// CLODModel slots 7 and 5 have different signatures. The original uses a1
// and a2 respectively for the unadjusted object while looking up the slot.
uint32_t check168(uint32_t owner)
{
    const uint32_t object=load<uint32_t>(owner+attachmentOff);
    const uint32_t slot=load<uint32_t>(object)+0x38;
    t35vu::setGprLow(5,object);
    const auto self=gptr<void>(object+static_cast<uint32_t>(load<int16_t>(slot)));
    return ::ga2::call<uint32_t(gptr<void>)>(load<uint32_t>(slot+4),self);
}
void setState168(uint32_t owner,int32_t value)
{
    const uint32_t object=load<uint32_t>(owner+attachmentOff);
    const uint32_t slot=load<uint32_t>(object)+0x28;
    t35vu::setGprLow(6,object);
    const auto self=gptr<void>(object+static_cast<uint32_t>(load<int16_t>(slot)));
    (void)::ga2::call<uint32_t(gptr<void>,int32_t)>(load<uint32_t>(slot+4),self,value);
}
void begin168(uint32_t self)
{
    uint32_t owner=load<uint32_t>(self+0x68);
    if(load<uint32_t>(self+0x8c)) {
        C01941(gptr<void>(owner),0x33); store<uint32_t>(self+0x8c,0); owner=load<uint32_t>(self+0x68);
    }
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::g_env.ctx->f[20]=0.f;
    for(uint32_t off:{0x250u,0x254u,0x25cu,0x264u}) store<float>(owner+off,0.f);
#endif
    if(check168(owner)) return;
    ::ga2::g_env.ctx->f[20]=0.f;
    setState168(load<uint32_t>(self+0x68),5);
    uint32_t info=load<uint32_t>(self+0x74);
    (void)Game_NewIndexedCloneSprite_C02403(0x52,gptr<const void>(load<uint32_t>(info+8)),0,1,0,0.f,0.f,0.f);
    info=load<uint32_t>(self+0x74);
    const auto effect=Game_NewIndexedCloneSprite_C02404(0x53,sx168(load<uint32_t>(info+8)),2,0,0.f,0.f,0.f);
    store<uint32_t>(self+0x88,load<uint32_t>(effect.addr+0x30));
    owner=load<uint32_t>(self+0x68);
    (void)Game_CreateVoiceObject_C01866(gptr<void>(0x70),sx168(owner+0x190),effect);
    C01941(gptr<void>(load<uint32_t>(self+0x68)),0x34);
    owner=load<uint32_t>(self+0x68);
    const float speed=load<float>(owner+baseSpeed)*::ga2::floatFromBits(0x459c4000);
    store<uint32_t>(owner+doneOff,0); store<uint32_t>(owner+movingOff,1);
    store<float>(owner+speedB,speed); store<float>(owner+speedA,speed);
    const float ratio=Game_ClampedRatioOfSlot_C01951(gptr<void>(owner));
    owner=load<uint32_t>(self+0x68); info=load<uint32_t>(self+0x74);
    store<uint32_t>(self+0x78,1);
    const float value=load<float>(info+0x24)*ratio;
    store<float>(owner+amountB,value); store<float>(owner+amountA,value);
}
void hit168(uint32_t self,uint32_t sp,uint32_t hit)
{
    constexpr uint32_t protectedKind=GA2_DISC_IS(EIGOU_1)?0x14:0x0a;
    store<uint32_t>(self+0x70,hit);
    if(load<uint32_t>(hit+0x16c)!=protectedKind) {
        store<uint32_t>(sp+0x70,load<uint32_t>(hit+0x168));
        for(uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x74+4*i,load<uint32_t>(sp+0x20+4*i));
        store<uint32_t>(sp+0x80,0);
        Game_TransferSlotAmount_C01654(gptr<void>(game168()),gptr<void>(sp+0x70));
    }
    const uint32_t info=load<uint32_t>(self+0x74);
    (void)Game_NewIndexedCloneSprite_C02403(0x55,gptr<const void>(load<uint32_t>(info+8)),0,1,1,0.f,0.f,0.f);
    const uint32_t owner=load<uint32_t>(self+0x68);
    Game_UpdateVoiceReference_C01873(gptr<void>(0x5c),sx168(owner+0x190));
}
void finish168(uint32_t self)
{
    uint32_t owner=load<uint32_t>(self+0x68);
    setState168(owner,6);
    const uint32_t handle=load<uint32_t>(self+0x88),empty=load<uint32_t>(nulls[GA2_DISC]);
    if(handle!=empty) {
        const auto table=t104::handleTable();
        Common_QueueTreeOfHandle_C00102(sx168(table.addr),handle);
        store<uint32_t>(self+0x88,load<uint32_t>(nulls[GA2_DISC]));
    }
    const uint32_t info=load<uint32_t>(self+0x74);
    (void)Game_NewIndexedCloneSprite_C02404(0x54,sx168(load<uint32_t>(info+8)),1,0,0.f,0.f,0.f);
    owner=load<uint32_t>(self+0x68);
    const float speed=load<float>(owner+baseSpeed);
    store<uint32_t>(owner+doneOff,1); store<uint32_t>(owner+movingOff,0);
    store<float>(owner+speedB,speed); store<float>(owner+amountA,load<float>(owner+(GA2_DISC_IS(EIGOU_1)?0x270:0x264)));
    store<float>(owner+amountB,load<float>(owner+(GA2_DISC_IS(EIGOU_1)?0x274:0x268)));
    store<uint32_t>(self+0x78,2); store<float>(owner+speedA,speed);
}
void advance168(uint32_t self,uint32_t sp,float dt)
{
    ::ga2::g_env.ctx->f[20]=0.f;
    uint32_t owner=load<uint32_t>(self+0x68),target=load<uint32_t>(self+0x6c);
    for(uint32_t off=0x20;off<=0x40;off+=4) store<uint32_t>(sp+off,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x44,0);
#endif
    store<uint32_t>(sp+0x30,2); store<uint32_t>(sp+0x38,1); store<uint32_t>(sp+0x34,1);
    ::ga2::store128(sp,::ga2::load128(owner+oldPos));
    ::ga2::store128(sp+0x10,::ga2::load128(owner+0x190));
    const float amount=static_cast<float>(load<int32_t>(target+0x200))*load<float>(target+(GA2_DISC_IS(EIGOU_1)?0x3e8:0x3b8));
    store<int32_t>(sp+0x20,::ga2::cvtWS(amount)); store<uint32_t>(sp+0x24,load<uint32_t>(owner+0x168));
    if(load<uint32_t>(self+0x70)!=target) {
        Game_ProbeThenIntersect_C01693(gptr<void>(game168()),gptr<void>(sp));
        const uint32_t hit=static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
        if(hit) hit168(self,sp,hit);
    }
    owner=load<uint32_t>(self+0x68); target=load<uint32_t>(self+0x6c);
    if(load<uint32_t>(self+0x70)==target || !live168(target)) store<uint32_t>(owner+movingOff,0);
    const float elapsed=load<float>(self+0x7c)+dt; store<float>(self+0x7c,elapsed);
    bool stop=false;
    if(!load<uint32_t>(owner+movingOff)) {
        auto previous=vu::lqc2(sp),current=vu::lqc2(sp+0x10);
        current=vu::sub<vu::XYZ>(current,previous,current);
        current=t35vu::squaredLength(current,current);
        vu::set(4,previous); vu::set(5,current); vu::setQ(vu::sqrt(vu::lane<0>(current)));
        t35vu::setGprLow(2,vu::bits(vu::q()));
        const float distance=load<float>(self+0x80)+vu::q();
        store<float>(self+0x80,distance); if(load<float>(self+0x84)<distance) stop=true;
    }
    const float factor=::ga2::floatFromBits(0x3a83126e);
    const int32_t crossed=Game_FindCrossingMapSegmentOfWord510(load<float>(sp)*factor,load<float>(sp+8)*factor,
        load<float>(sp+0x10)*factor,load<float>(sp+0x18)*factor,gptr<void>(game168()),gptr<float>(sp+0x90));
    if(crossed==1 || 2.5f<elapsed) stop=true;
    if(stop) finish168(self);
}
}
// orig mugen-1 0x1dee30, eigou-1 0x1e6910, eigou-2 0x1df9c8; cluster C03168
// Advance the three-stage indexed model collection task.
// UNVERIFIED: model allocation, collision and transition paths require integrated original comparison.
void C03168(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0xe0);
    for(unsigned i=0;i<5;++i) w114::save(frame,0xa0+8*i,16+i);
    w114::save(frame,0xc8,31);
    const uint32_t s=self.addr,sp=frame.addr(); auto *ctx=::ga2::g_env.ctx;
    store<float>(sp+0xd0,ctx->f[20]); store<float>(sp+0xd8,ctx->f[21]);
    struct Restore {uint32_t sp; ~Restore(){auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0xd0); c->f[21]=load<float>(sp+0xd8);}} restore{sp};
    ctx->f[21]=dt;
    switch(load<int32_t>(s+0x78)) {
    case 0: begin168(s); break;
    case 1: advance168(s,sp,dt); break;
    case 2: {
        const uint32_t owner=load<uint32_t>(s+0x68);
        if(!check168(owner)) {
            store<uint32_t>(owner+doneOff,1); store<uint32_t>(owner+movingOff,0); store<uint32_t>(owner+busyOff,0);
            Common_QueueTreeOfWord30_C00090(self);
        }
        break;
    }
    default: break;
    }
}
GA2_END_DISC_NS
#endif
