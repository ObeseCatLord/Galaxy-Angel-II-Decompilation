#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;

bool validTarget401(uint32_t target)
{
    return target && load<uint32_t>(target+0x184) && load<uint32_t>(target+0x3ec) &&
           load<int32_t>(target+0x208)>0;
}
void resetUnit401(uint32_t self)
{
    store<uint32_t>(self+0x398,0);
    store<uint32_t>(self+0xc80,0); store<uint32_t>(self+0xc84,0); store<uint32_t>(self+0xc88,0);
    store<uint32_t>(self+0x354,0); store<uint32_t>(self+0x35c,0); store<uint32_t>(self+0x720,0);
    store<uint32_t>(self+0x360,self);
    if (load<uint32_t>(self+0x238)) Game_RandomizeFloatPair(gptr<void>(self));
}
void dispatchUnit401(uint32_t self,float dt)
{
    const uint32_t entry=load<uint32_t>(self+8)+0x28;
    const int16_t adjustment=load<int16_t>(entry);
    const uint32_t function=load<uint32_t>(entry+4);
    ::ga2::call<void(float,gptr<void>)>(function,dt,gptr<void>(self+static_cast<uint32_t>(static_cast<int32_t>(adjustment))));
}
void normalize401(uint32_t self,uint32_t frame)
{
    auto vf4=vu::lqc2(load<uint32_t>(self+0x360)+0x190);
    auto vf5=vu::lqc2(self+0x190);
    vf4=vu::sub<vu::XYZW>(vf4,vf4,vf5);
    vu::sqc2(frame,vf4);
    vf4=vu::lqc2(frame);
    vf5=t35vu::squaredLength(vf5,vf4);
    auto vf6=vu::reg(6);
    vf6=t35vu::normalise(vf4,vf5,vf6);
    vu::set(4,vf4); vu::set(5,vf5); vu::set(6,vf6);
    vu::sqc2(frame,vf6);
}
void endEffects401(uint32_t self)
{
    for(uint32_t offset : {0xc8cu,0xc90u}) {
        const uint32_t handle=load<uint32_t>(self+offset);
        if (handle==load<uint32_t>(0x517900u)) continue;
        const auto table=t104::handleTable();
        Common_QueueTreeOfHandle_C00102(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(table.addr))),
                                         load<uint32_t>(self+offset));
        store<uint32_t>(self+offset,load<uint32_t>(0x517900u));
    }
}
}

// orig eigou-1 0x18c6e0; cluster C02127
// Advance the linked unit's timed effect and dispatch its update callback.
void C02127(float dt, ::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x50,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x60,ctx->f[21]); store<float>(frame.addr()+0x58,ctx->f[20]);
    struct Restore { uint32_t p; ~Restore() { auto *c=::ga2::g_env.ctx; c->f[21]=load<float>(p+0x60); c->f[20]=load<float>(p+0x58); } } restore{frame.addr()};
    const uint32_t p=self.addr;
    ctx->f[21]=dt;
    if (load<int32_t>(p+0x170)==0x3d) {
        if (load<int32_t>(p+0x228)<load<int32_t>(p+0x224)) {
            const uint32_t randomize=load<uint32_t>(p+0x238);
            store<uint32_t>(p+0x354,0); store<uint32_t>(p+0x35c,0); store<uint32_t>(p+0x720,0);
            store<uint32_t>(p+0x360,p);
            if(randomize) Game_RandomizeFloatPair(self);
        } else {
            C02164(dt,self);
            dispatchUnit401(p,dt);
        }
        return;
    }
    if (!validTarget401(load<uint32_t>(p+0x360)) && !load<uint32_t>(p+0x398)) {
        resetUnit401(p);
        return;
    }
    constexpr uint32_t gameSlot=0x2f7070;
    const auto player=[] { return Game_GetTableWord174(gptr<void>(load<uint32_t>(gameSlot)),0); };
    if (player() && load<uint32_t>(player()+0x184) && load<uint32_t>(player()+0x3ec) &&
        load<int32_t>(player()+0x208)>0)
        store<uint32_t>(p+0x360,player());
    const uint32_t holder=load<uint32_t>(p+0x7a4);
    const uint32_t game=load<uint32_t>(gameSlot);
    const uint32_t configuration=load<uint32_t>(game+0xea4);
    const uint32_t clump=Common_CurrentRecordWord4(gptr<void>(load<uint32_t>(holder+8)));
    const uint64_t wideClump=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clump)));
    const uint32_t model=AxlClumpGetFrameByUserId(wideClump,0x12c).addr;
    const uint32_t active=load<uint32_t>(p+0x398);
    if (active && load<uint32_t>(p+0xc84) && load<float>(p+0xc80)>=load<float>(configuration+0x1c18)) {
        const uint32_t target=load<uint32_t>(p+0x360);
        store<uint32_t>(p+0x398,0);
        store<uint32_t>(p+0xc80,0); store<uint32_t>(p+0xc84,0); store<uint32_t>(p+0xc88,0);
        if(validTarget401(target)) { store<uint32_t>(p+0x35c,0); store<uint32_t>(p+0x354,2); }
        return;
    }
    if (!active) {
        if (load<int32_t>(p+0x228)<load<int32_t>(p+0x224)) {
            const uint32_t target=load<uint32_t>(p+0x360);
            store<uint32_t>(p+0x398,0);
            store<uint32_t>(p+0xc80,0); store<uint32_t>(p+0xc84,0); store<uint32_t>(p+0xc88,0);
            if(validTarget401(target)) { store<uint32_t>(p+0x35c,0); store<uint32_t>(p+0x354,2); }
            return;
        }
        if (load<int32_t>(p+0x21c)<load<int32_t>(configuration+0x1c1c)) return;
        store<float>(p+0xc80,load<float>(p+0xc80)+dt);
        normalize401(p,frame.addr());
        if (load<float>(p+0xc80)>=10.f) {
            store<uint32_t>(p+0xc80,0);
            ctx->f[20]=load<float>(p+0xc80);
            store<uint32_t>(p+0x398,1); store<uint32_t>(p+0xc84,0); store<uint32_t>(p+0xc88,0);
            const uint64_t matrix=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(model+0x70)));
            const auto first=Game_NewIndexedCloneSprite_C02404(0x67,matrix,2,1,ctx->f[20],ctx->f[20],3.f);
            store<uint32_t>(p+0xc8c,load<uint32_t>(first.addr+0x30));
            const auto second=Game_NewIndexedCloneSprite_C02404(0x68,matrix,2,1,ctx->f[20],ctx->f[20],8.f);
            store<uint32_t>(p+0xc90,load<uint32_t>(second.addr+0x30));
            const uint64_t voiceParams=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(model+0xa0)));
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x9c),voiceParams,gptr<void>(second.addr));
        }
        dispatchUnit401(p,dt);
        return;
    }
    const float elapsed=load<float>(p+0xc80)+dt;
    store<float>(p+0xc80,elapsed);
    if (!load<uint32_t>(p+0xc88) && elapsed>=0.75f) {
        store<uint32_t>(p+0xc88,1);
        C01941(self,0x1b);
    }
    if (!load<uint32_t>(p+0xc84) && load<float>(p+0xc80)>=5.f) {
        endEffects401(p);
        store<uint32_t>(p+0xc80,0); store<uint32_t>(p+0xc84,1); store<uint32_t>(p+0x228,0);
        const float zero=load<float>(p+0xc80);
        const uint64_t matrix=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(model+0x70)));
        (void)Game_NewIndexedCloneSprite_C02404(0x69,matrix,1,1,zero,zero,zero);
        (void)Game_CreateTransformedTask_C03066(gptr<void>(configuration+0x1c00),p,gptr<void>(model+0x70),0x2a,0x2b);
    }
}
#endif
GA2_END_DISC_NS
