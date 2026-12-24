// Scene record selection and boundary steering.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t376_budget.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_FAMILY_IS(A)
// orig zettai 0x1717e0, mugen-2 0x173280; cluster C06849
// Update the scene slot when the signed index is nonnegative.
void C06849(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
    constexpr uint32_t sceneSlot=GA2_DISC_IS(ZETTAI)?0x2cca6cu:0x2ce58cu;
    const int32_t index=load<int32_t>(self.addr+0x620u);
    if(index>=0)
        C06814(gptr<void>(load<uint32_t>(sceneSlot)),index);
}
#else
// orig mugen-1 0x17c1d8, eigou-1 0x17ffe8, eigou-2 0x17ccf8; cluster C01945
// Update the scene slot when the signed index is nonnegative.
void C01945(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
    constexpr uint32_t sceneSlots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t indexOffset=GA2_DISC_IS(EIGOU_1)?0x760u:0x680u;
    const int32_t index=load<int32_t>(self.addr+indexOffset);
    if(index>=0)
        C01678(gptr<void>(load<uint32_t>(sceneSlots[GA2_DISC])),index);
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x18ca18, eigou-1 0x1920c8, eigou-2 0x18d538; cluster C02170
// Steer toward the resolved point, or claim the current scene slot.
void C02170(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,31);
    const uint32_t saved=frame.addr()+0x30;
    store<uint32_t>(saved,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    ::ga2::g_env.ctx->f[20]=dt;
    constexpr uint32_t sceneSlots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t target=GA2_DISC_IS(EIGOU_1)?0x370u:0x350u;
    const auto position=gptr<const void>(self.addr+0x190u);
    if(Common_PointNearSegment_C00065(500.f,gptr<const void>(self.addr+target),        gptr<const void>(self.addr+target+0x10u),position))
    {
        C01941(self,30u);
        const uint32_t pending=load<uint32_t>(self.addr+0x22cu+(GA2_DISC_IS(EIGOU_1)?0xcu:0u));
        store<uint32_t>(self.addr+0x334u+(GA2_DISC_IS(EIGOU_1)?0x20u:0u),0);
        store<uint32_t>(self.addr+0x33cu+(GA2_DISC_IS(EIGOU_1)?0x20u:0u),0);
        if(pending) Game_RandomizeFloatPair(self);
    }
    else
    {
        const auto output=gptr<float>(frame.addr());
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(
            gptr<void>(load<uint32_t>(sceneSlots[GA2_DISC])),output,
            gptr<float>(self.addr+0x190u),gptr<float>(self.addr+target));
        Game_TrackTargetDirection_C02148(self,output,dt);
    }
    ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(saved));
}
#endif

namespace {
namespace vu = ::ga2::vu0;
struct RestoreFloat376 {
    uint32_t address;
    explicit RestoreFloat376(uint32_t p):address(p) {
        store<uint32_t>(p,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    }
    ~RestoreFloat376() {
        ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(address));
    }
};
float distanceSquared376(uint32_t a,uint32_t b)
{
    const vu::Vec first=vu::lqc2(a);
    vu::Vec delta=vu::sub<vu::XYZ>(vu::lqc2(b),first,vu::lqc2(b));
    delta=vu::mul<vu::XYZ>(delta,delta,delta);
    delta=vu::add<vu::X>(delta,delta,vu::bc<vu::y>(delta));
    delta=vu::add<vu::X>(delta,delta,vu::bc<vu::z>(delta));
    vu::set(4,first);
    vu::set(5,delta);
    return vu::lane<vu::x>(delta);
}
}

 // orig zettai 0x1738a8, mugen-1 0x17e468, mugen-2 0x175348, eigou-1 0x1822d8, eigou-2 0x17ef88; cluster C01961
// Advance the target's remaining ticks within range, or reset the scene claim.
void C01961(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,19);
    w114::save(frame,0x30,20);
    w114::save(frame,0x38,31);
    RestoreFloat376 saved(frame.addr()+0x40);
    ::ga2::g_env.ctx->f[20]=dt;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t slot=GA2_DISC_IS(ZETTAI)?0x2cca6cu:0x2ce58cu;
    constexpr uint32_t target=0x2fc,state=0x2f8,status=0x2f4,flags=0x5ec;
    constexpr uint32_t pending=0x1f4, remaining=0x1dc,lower=0x1e4,progress=0x1e8;
    constexpr uint32_t active=0x364,duration=0x1cc,left=0x1d0,claim=0x994;
    constexpr uint32_t claimTick=0x9b4,radius=0x554,rate=0x55c,step=0x560;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot=0x2f7070;
    constexpr uint32_t target=0x360,state=0x35c,status=0x354,flags=0x720;
    constexpr uint32_t pending=0x238,remaining=0x21c,lower=0x224,progress=0x228;
    constexpr uint32_t active=0x3ec,duration=0x200,left=0x208,claim=0xb74;
    constexpr uint32_t claimTick=0xba4,radius=0x60c,rate=0x614,step=0x618;
#else
    constexpr uint32_t slot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
    constexpr uint32_t target=0x340,state=0x33c,status=0x334,flags=0x648;
    constexpr uint32_t pending=0x22c,remaining=0x210,lower=0x218,progress=0x21c;
    constexpr uint32_t active=0x3bc,duration=0x200,left=0x204,claim=0xa74;
    constexpr uint32_t claimTick=0xaa4,radius=0x564,rate=0x56c,step=0x570;
#endif
    const uint32_t s=self.addr;
    auto word=[&](uint32_t off) { return load<uint32_t>(s+off); };
    auto put=[&](uint32_t off,uint32_t value) { store<uint32_t>(s+off,value); };
    auto reset=[&] {
        put(status,0); put(state,0); put(target,s);
        if(word(pending)) Game_RandomizeFloatPair(self);
    };
    uint32_t other=word(target);
    const uint32_t originalTarget=other;
#if GA2_DISC_IS(EIGOU_1)
    if(!other || !load<uint32_t>(other+0x184u)) { reset(); return; }
#endif
    if(!other || !load<uint32_t>(other+active) || load<int32_t>(other+left)<=0) {
        reset(); return;
    }
    if(word(state)!=3 && !load<uint32_t>(other+claim)) {
#if GA2_FAMILY_IS(A)
        const int32_t picked=Game_PickRepairSlot_C06859(self);
#else
        const int32_t picked=Game_PickRepairSlot_C01962(self);
#endif
        if(!picked) {
            put(state,0); put(status,0); put(flags,0); put(target,s);
            if(word(pending)) Game_RandomizeFloatPair(self);
            return;
        }
        other=word(target);
    }
    constexpr uint32_t position=GA2_FAMILY_IS(A)?0x180u:0x190u;
    const float distance=distanceSquared376(s+position,other+position);
    const uint32_t game=load<uint32_t>(slot);
    const float range=load<float>(game+radius);
    // The target remains live outside the repair radius. Steering runs in either case.
    if(distance<=range*range) {
        const float speed=load<float>(game+rate);
        const int32_t ticks=load<int32_t>(s+remaining);
        const int32_t total=load<int32_t>(other+duration);
        const auto result=t376::applyRepairBudget(ticks,total,load<int32_t>(other+left),speed);
        if(result.partial) {
            store<uint32_t>(other+left,result.left);
            put(remaining,result.remaining);
        } else {
            put(remaining,result.remaining);
            store<uint32_t>(other+left,result.left);
        }
        C01924(self,load<int32_t>(other+0x168u));
        (void)Game_CreateModelObject_C02468(s);
        (void)Game_CreateModelEffect_C02474(word(target),word(0x168u));
        const int32_t next=static_cast<int32_t>(word(progress)+load<uint32_t>(load<uint32_t>(slot)+step));
        const int32_t limit=load<int32_t>(s+lower);
        put(progress,static_cast<uint32_t>(next<limit?next:limit));
        constexpr uint32_t sceneIndex=GA2_DISC_IS(EIGOU_1)?0x5fcu:(GA2_FAMILY_IS(A)?0x544u:0x554u);
        if(load<uint32_t>(word(target)+0x168u)==load<uint32_t>(load<uint32_t>(slot)+sceneIndex))
            store<uint32_t>(word(target)+claimTick,0);
        store<uint32_t>(originalTarget+claim,0);
    #if GA2_FAMILY_IS(A)
        const int32_t picked=Game_PickRepairSlot_C06859(self);
    #else
        const int32_t picked=Game_PickRepairSlot_C01962(self);
    #endif
        if(!picked) {
            const uint32_t oldState=word(state);
            put(state,0);
            if(oldState==3) put(status,4);
            else { put(status,0); put(target,s); }
        }
    }
    const auto output=gptr<float>(frame.addr());
    (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(load<uint32_t>(slot)),
        output,gptr<float>(s+position),gptr<float>(word(target)+position));
#if GA2_FAMILY_IS(A)
    Game_TrackTargetDirection_C06891(self,output,dt);
#else
    Game_TrackTargetDirection_C02148(self,output,dt);
#endif
}

GA2_END_DISC_NS
