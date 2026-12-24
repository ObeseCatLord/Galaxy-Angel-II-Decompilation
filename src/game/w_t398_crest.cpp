// Crest update dispatch and animation state handling.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"
#include "ga2/assert_trap.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t status398=GA2_DISC_IS(EIGOU_1)?0x354u:0x334u;
constexpr uint32_t animation398=GA2_DISC_IS(EIGOU_1)?0xb50u:0xa50u;
constexpr uint32_t animator398=GA2_DISC_IS(EIGOU_1)?0x764u:0x684u;
void unitVirtual398(uint32_t self,uint32_t slot,float dt)
{
    const uint32_t entry=load<uint32_t>(self+8)+slot;
    const uint32_t adjusted=self+static_cast<int32_t>(load<int16_t>(entry));
    ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),gptr<void>(adjusted),dt);
}
void setAnimation398(uint32_t self,uint64_t state)
{
    const uint32_t object=load<uint32_t>(self+animator398);
    const uint32_t entry=load<uint32_t>(object)+0x28;
    const uint32_t adjusted=object+static_cast<int32_t>(load<int16_t>(entry));
    ::ga2::call<void(gptr<void>,uint64_t)>(load<uint32_t>(entry+4),gptr<void>(adjusted),state);
}
uint64_t animationReady398(uint32_t self)
{
    const uint32_t object=load<uint32_t>(self+animator398);
    const uint32_t entry=load<uint32_t>(object)+0x38;
    const uint32_t adjusted=object+static_cast<int32_t>(load<int16_t>(entry));
    return ::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(entry+4),gptr<void>(adjusted));
}
}
// orig mugen-1 0x17cd38, eigou-1 0x180b48, eigou-2 0x17d858; cluster C01954
// Dispatch the active unit update and progress its animation state.
void CUnitCrest_vfn_4(::ga2::gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+(GA2_DISC_IS(EIGOU_1)?0x350u:0x330u))!=1) return;
    const uint32_t state=load<uint32_t>(s+status398);
    switch(state) {
    case 3: unitVirtual398(s,GA2_DISC_IS(EIGOU_1)?0x70u:0x60u,dt); break;
    case 4: unitVirtual398(s,GA2_DISC_IS(EIGOU_1)?0x50u:0x48u,dt); break;
    case 5: unitVirtual398(s,GA2_DISC_IS(EIGOU_1)?0x58u:0x50u,dt); break;
    case 6: C01960(self,dt); break;
    case 7: C01961(self,dt); break;
    default: CUnit_vfn_4(self,dt); break;
    }
    if(load<int32_t>(s+(GA2_DISC_IS(EIGOU_1)?0x21cu:0x210u))<=0) return;
    if(load<uint32_t>(s+(GA2_DISC_IS(EIGOU_1)?0x3a4u:0x384u)) &&
       load<int32_t>(s+(GA2_DISC_IS(EIGOU_1)?0x720u:0x648u))>=3) return;
    const uint32_t current=load<uint32_t>(s+status398);
    if(current!=2 && current!=3 && current!=5) {
        if(current==0 && load<uint32_t>(s+(GA2_DISC_IS(EIGOU_1)?0x238u:0x22cu)) &&
           load<float>(s+(GA2_DISC_IS(EIGOU_1)?0x3f8u:0x3c8u))!=0.f) return;
        if(load<uint32_t>(s+animation398)==2) {
            store<uint32_t>(s+animation398,3);
            setAnimation398(s,3);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),s+0x190,gptr<void>(s));
        }
        if(load<uint32_t>(s+animation398)==1 && animationReady398(s)==0) {
            store<uint32_t>(s+animation398,2);
            setAnimation398(s,2);
            Game_QueueTreesOfKind9D_C01878(s);
        }
    }
    if(load<uint32_t>(s+animation398)==3 && animationReady398(s)!=1) {
        store<uint32_t>(s+animation398,0);
        setAnimation398(s,0);
        Game_QueueTreesOfKind9D_C01878(s);
    }
}

// orig mugen-1 0x17d780, eigou-1 0x181590, eigou-2 0x17e2a0; cluster C01956
// Update the target distance, animation and linked effects.
void CUnitCrest_vfn_8(::ga2::gptr<void> self,float dt)
{
    namespace v=::ga2::vu0;
    constexpr bool special=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t targetOff=special?0x360:0x340, remaining=special?0x21c:0x210;
    constexpr uint32_t fallback=special?0xb7c:0xa7c, targetActive=special?0x3ec:0x3bc;
    constexpr uint32_t targetHealth=special?0x208:0x204, radius=special?0x968:0x860;
    constexpr uint32_t range=special?0x3d0:0x3a0, effects=special?0x3c4:0x394;
    constexpr uint32_t stateAux=special?0x35c:0x33c, auxiliary=special?0x720:0x648;
    constexpr uint32_t pending=special?0x238:0x22c, reset=special?0x240:0x234;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x20,ctx->f[20]); store<float>(frame.addr()+0x28,ctx->f[21]);
    struct Restore { uint32_t sp; R5900Context *ctx; ~Restore() { ctx->f[20]=load<float>(sp+0x20); ctx->f[21]=load<float>(sp+0x28); } } restore{frame.addr(),ctx};
    ctx->f[21]=dt;
    const uint32_t s=self.addr;
    uint32_t target=load<uint32_t>(s+targetOff);
    if(target && (!special || load<uint32_t>(target+0x184)) && load<uint32_t>(target+targetActive) &&
       load<int32_t>(target+targetHealth)>0 && load<int32_t>(s+remaining)>0 && target!=s) {
        const float scale=Game_GetFloatByState16C(gptr<void>(target));
        target=load<uint32_t>(s+targetOff);
        v::set(4,v::lqc2(s+0x190)); v::set(5,v::lqc2(target+0x190));
        v::set(5,v::sub<v::XYZ>(v::reg(5),v::reg(4),v::reg(5)));
        v::set(5,v::mul<v::XYZ>(v::reg(5),v::reg(5),v::reg(5)));
        v::set(5,v::add<v::X>(v::reg(5),v::reg(5),v::bc<v::y>(v::reg(5))));
        v::set(5,v::add<v::X>(v::reg(5),v::reg(5),v::bc<v::z>(v::reg(5))));
        v::setQ(v::sqrt(v::lane<v::x>(v::reg(5))));
        const float distance=v::q()-scale*load<float>(target+radius);
        ctx->f[20]=distance;
        if(load<uint32_t>(s+animation398)==0 && distance<=load<float>(s+range)) {
            store<uint32_t>(s+animation398,1); setAnimation398(s,1);
            const int32_t divisor=load<int32_t>(s+0x200);
            const int32_t numerator=static_cast<int32_t>(load<uint32_t>(s+targetHealth)*100u);
            if(!divisor) trap::breakAt(kAddr_CUnitCrest_vfn_8+(special?0xf8u:0xecu),kAddr_CUnitCrest_vfn_8+(special?0xf4u:0xe8u));
            const int32_t percent=trap::divLo(numerator,divisor);
            C01941(self,percent<31?16:15);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),s+0x190,self);
        }
        if(load<uint32_t>(s+animation398)==1 && animationReady398(s)!=1) {
            store<uint32_t>(s+animation398,2); setAnimation398(s,2);
            Game_QueueTreesOfKind9D_C01878(s);
        }
        if(load<uint32_t>(s+animation398)==2 && load<float>(s+range)*2.5f<distance) {
            store<uint32_t>(s+animation398,3); setAnimation398(s,3);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),s+0x190,self);
        }
        const uint32_t statusFlag=special?0x22c:0x220;
        if(load<uint32_t>(s+statusFlag) && load<uint32_t>(s+statusFlag+4) &&
           load<int32_t>(s+(special?0x228:0x21c))>=load<int32_t>(s+(special?0x224:0x218)) &&
           !load<uint32_t>(s+fallback)) {
            store<uint32_t>(s+status398,3); return;
        }
        if(load<uint32_t>(s+remaining) && load<uint32_t>(s+animation398)==2) {
            uint32_t cursor=load<uint32_t>(s+effects);
            for(;;cursor+=4) {
                const uint32_t descriptor=load<uint32_t>(cursor);
                if(load<uint32_t>(descriptor)==3) break;
                C01926(dt,distance,gptr<void>(descriptor),self);
            }
        }
        Game_UnitAimUpdate_C01955(self,dt,distance);
        return;
    }
    if(load<uint32_t>(s+fallback)) {
        const uint32_t replacement=load<uint32_t>(s+targetOff+4);
        store<uint32_t>(s+status398,4); store<uint32_t>(s+targetOff,replacement);
        store<uint32_t>(s+reset,0); store<uint32_t>(s+auxiliary,0);
    } else {
        const uint32_t randomize=load<uint32_t>(s+pending);
        store<uint32_t>(s+status398,0); store<uint32_t>(s+stateAux,0);
        store<uint32_t>(s+auxiliary,0); store<uint32_t>(s+targetOff,s); store<uint32_t>(s+reset,0);
        if(randomize) Game_RandomizeFloatPair(self);
    }
}
#endif
GA2_END_DISC_NS
