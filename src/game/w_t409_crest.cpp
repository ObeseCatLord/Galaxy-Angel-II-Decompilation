#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t117.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gameSlot=0x2f7070, gameMode=0x4f0, targetOff=0x360, targetActive=0x3ec, health=0x208;
constexpr uint32_t life=0x21c, fallback=0xb7c, status=0x354, aux=0x720, pending=0x238, reset=0x240;
constexpr uint32_t animation=0xb50, animator=0x764, range=0x3d0, radius=0x968, effects=0x3c4;
constexpr uint32_t finished=0xd74, reached=0xda0, ended=0xd9c, timer=0xc7c;
constexpr uint32_t breakPc=0x18325c, branchPc=0x183258;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t gameSlot=0x2e8fbc, gameMode=0x450, targetOff=0x340, targetActive=0x3bc, health=0x204;
constexpr uint32_t life=0x210, fallback=0xa7c, status=0x334, aux=0x648, pending=0x22c, reset=0x234;
constexpr uint32_t animation=0xa50, animator=0x684, range=0x3a0, radius=0x860, effects=0x394;
constexpr uint32_t finished=0xc74, reached=0xca0, ended=0xc9c, timer=0xb7c;
constexpr uint32_t breakPc=0x17f3b8, branchPc=0x17f3b4;
#else
constexpr uint32_t gameSlot=0x2ea06c, gameMode=0x450, targetOff=0x340, targetActive=0x3bc, health=0x204;
constexpr uint32_t life=0x210, fallback=0xa7c, status=0x334, aux=0x648, pending=0x22c, reset=0x234;
constexpr uint32_t animation=0xa50, animator=0x684, range=0x3a0, radius=0x860, effects=0x394;
constexpr uint32_t finished=0xc74, reached=0xca0, ended=0xc9c, timer=0xb7c;
constexpr uint32_t breakPc=0x17fed8, branchPc=0x17fed4;
#endif
uint64_t signed409(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t mode409() { return load<uint32_t>(load<uint32_t>(gameSlot)+gameMode); }
void animationSet409(uint32_t self,uint32_t state,bool first)
{
    const uint32_t object=load<uint32_t>(self+animator), entry=load<uint32_t>(object)+0x28;
    const uint32_t function=load<uint32_t>(entry+4);
    const uint32_t adjusted=object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    ::ga2::call<void(gptr<void>,uint32_t,uint32_t)>(function,gptr<void>(adjusted),state,first?function:object);
}
uint64_t animationQuery409(uint32_t self,uint32_t slot)
{
    const uint32_t object=load<uint32_t>(self+animator), entry=load<uint32_t>(object)+slot;
    const uint32_t adjusted=object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    return ::ga2::call<uint64_t(gptr<void>,gptr<void>)>(load<uint32_t>(entry+4),gptr<void>(adjusted),gptr<void>(object));
}
void sound409(uint32_t self)
{
    (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),signed409(self+0x190),gptr<void>(self));
}
void invalidTarget409(uint32_t self,float dt)
{
    const uint32_t reachedFlag=load<uint32_t>(self+reached);
    uint32_t game=load<uint32_t>(gameSlot);
    if(!reachedFlag && load<uint32_t>(game+gameMode)!=5) {
        if(!load<uint32_t>(self+fallback)) {
            const uint32_t randomize=load<uint32_t>(self+pending);
            store<uint32_t>(self+status,0); store<uint32_t>(self+status+8,0); store<uint32_t>(self+targetOff,self);
            if(randomize) Game_RandomizeFloatPair(gptr<void>(self));
        } else {
            const uint32_t next=load<uint32_t>(self+targetOff+4);
            store<uint32_t>(self+status,4); store<uint32_t>(self+targetOff,next);
            store<uint32_t>(self+targetOff+8,0); store<uint32_t>(self+aux,0);
        }
        if(load<uint32_t>(self+aux)!=9 || load<int32_t>(self+life)<=0) store<uint32_t>(self+aux,0);
        store<uint32_t>(self+reset,0);
        return;
    }
    game=load<uint32_t>(gameSlot);
    const uint32_t mode=load<uint32_t>(game+gameMode);
    if(mode==2) { Game_SetWordMember_C01697(gptr<void>(game),1); return; }
    if(mode!=5 && reachedFlag) {
        const uint32_t root=load<uint32_t>(kData_Object_C01021);
        Game_StepTimedRamp_C02633(dt,gptr<void>(load<uint32_t>(load<uint32_t>(root+0xc)+4)),0);
        const uint32_t result=static_cast<uint32_t>(animationQuery409(self,0x68));
        if(load<float>(result)==1.f) { store<uint32_t>(self+finished,0); store<uint32_t>(self+reached,0); }
    }
}
}
// orig mugen-1 0x17f240, eigou-1 0x1830d0, eigou-2 0x17fd60; cluster C01975
// Update the player crest's target, animation and movement state.
void C01975(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x20,ctx->f[20]); store<float>(frame.addr()+0x28,ctx->f[21]);
    struct Restore { uint32_t sp; ~Restore(){ auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x20); c->f[21]=load<float>(sp+0x28); } } restore{frame.addr()};
    ctx->f[21]=dt;
    const uint32_t p=self.addr;
    uint32_t target=load<uint32_t>(p+targetOff);
    bool active=target!=0;
#if GA2_DISC_IS(EIGOU_1)
    if(active) active=load<uint32_t>(target+0x184)!=0;
#endif
    if(active) active=load<uint32_t>(target+targetActive)!=0;
    if(active && !load<uint32_t>(p+finished)) active=load<int32_t>(target+health)>0;
    if(active) active=load<int32_t>(p+life)>0 && target!=p;
    if(!active) { invalidTarget409(p,dt); return; }
    const float scale=Game_GetFloatByState16C(gptr<void>(target));
    target=load<uint32_t>(p+targetOff);
    vu::set(4,vu::lqc2(p+0x190)); vu::set(5,vu::lqc2(target+0x190));
    vu::set(5,vu::sub<vu::XYZ>(vu::reg(5),vu::reg(4),vu::reg(5)));
    vu::set(5,vu::mul<vu::XYZ>(vu::reg(5),vu::reg(5),vu::reg(5)));
    vu::set(5,vu::add<vu::X>(vu::reg(5),vu::reg(5),vu::bc<vu::y>(vu::reg(5))));
    vu::set(5,vu::add<vu::X>(vu::reg(5),vu::reg(5),vu::bc<vu::z>(vu::reg(5))));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5))));
    const float distance=vu::q()-scale*load<float>(target+radius);
    ctx->f[20]=distance;
    constexpr uint32_t limit=GA2_DISC_IS(EIGOU_1)?0x224:0x218;
    constexpr uint32_t current=GA2_DISC_IS(EIGOU_1)?0x228:0x21c;
    constexpr uint32_t gate=GA2_DISC_IS(EIGOU_1)?0x230:0x224;
    if(!load<uint32_t>(p+fallback) && load<int32_t>(p+aux)<6 && load<uint32_t>(p+gate) &&
       load<int32_t>(p+current)>=load<int32_t>(p+limit)) {
        const uint32_t mode=mode409();
        if(mode==0 || mode==3) store<uint32_t>(p+status,3);
    }
    if(load<uint32_t>(p+animation)==0 && distance<=load<float>(p+range)) {
        store<uint32_t>(p+animation,1); animationSet409(p,1,true);
        const int32_t divisor=load<int32_t>(p+0x200);
        const int32_t numerator=static_cast<int32_t>(load<uint32_t>(p+health)*100u);
        if(!divisor) trap::breakAt(breakPc,branchPc);
        C01941(self,trap::divLo(numerator,divisor)<31?0x10:0xf);
        sound409(p);
    }
    if(load<uint32_t>(p+animation)==1 && animationQuery409(p,0x38)==0) {
        store<uint32_t>(p+animation,2); animationSet409(p,2,false);
        Game_QueueTreesOfKind9D_C01878(signed409(p));
    }
    if(load<uint32_t>(p+animation)==2 && load<float>(p+range)*2.5f<distance) {
        store<uint32_t>(p+animation,3); animationSet409(p,3,false); sound409(p);
    }
    if(load<uint32_t>(p+life) && load<uint32_t>(p+animation)==2) {
        const uint32_t mode=mode409();
        if(mode==0 || mode==3) {
            for(uint32_t cursor=load<uint32_t>(p+effects);;cursor+=4) {
                const uint32_t descriptor=load<uint32_t>(cursor);
                if(load<uint32_t>(descriptor)==3) break;
                C01926(dt,distance,gptr<void>(descriptor),self);
            }
        }
    }
    uint32_t state=load<uint32_t>(p+aux);
    if(state==9) {
        const uint32_t mode=mode409();
        if(mode==2 || mode==5) { Game_UpdateOrbitAroundTarget_C01978(self,dt); return; }
    }
    if(state!=8) {
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t record=Game_FindRecordByWord170(gptr<void>(load<uint32_t>(gameSlot)),0x3d);
        state=load<uint32_t>(p+aux);
#endif
        bool engage=false;
        if(load<uint32_t>(p+animation)==2) {
            const int32_t mode=static_cast<int32_t>(mode409());
            if(mode>0 && mode<3) engage=(state==0 && distance>1000.f) || static_cast<int32_t>(state)>=6;
        }
#if GA2_DISC_IS(EIGOU_1)
        if(engage && record && !load<uint32_t>(record+0x2cc)) {
            const uint32_t selected=load<uint32_t>(p+targetOff);
            if(load<uint32_t>(record+0x168)==load<uint32_t>(selected+0x168)) engage=false;
        }
#endif
        if(engage) {
            if(!load<uint32_t>(p+ended)) {
                store<uint32_t>(p+aux,6); store<uint32_t>(p+timer,0); store<uint32_t>(p+timer-4,0);
            }
            store<uint32_t>(p+ended,1);
        } else {
            if(static_cast<int32_t>(state)>=6) store<uint32_t>(p+aux,0);
            store<uint32_t>(p+timer,0); store<uint32_t>(p+timer-4,0); store<uint32_t>(p+ended,0);
        }
        store<uint32_t>(p+finished,0); store<uint32_t>(p+reached,0);
    }
    Game_UnitPathUpdate_C01977(self,dt,distance);
}
#endif
GA2_END_DISC_NS
