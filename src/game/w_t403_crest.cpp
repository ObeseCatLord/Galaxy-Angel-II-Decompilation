#include "ga2gen.h"
#include "ga2/vu0.h"
#include "ga2/assert_trap.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
void animation403(uint32_t self,uint32_t state,bool first)
{
    const uint32_t object=load<uint32_t>(self+0x624), entry=load<uint32_t>(object)+0x28;
    const uint32_t function=load<uint32_t>(entry+4);
    const uint32_t adjusted=object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    const uint32_t third=first?function:object;
    ::ga2::call<void(gptr<void>,uint32_t,uint32_t)>(function,gptr<void>(adjusted),state,third);
}
uint64_t animationState403(uint32_t self)
{
    const uint32_t object=load<uint32_t>(self+0x624), entry=load<uint32_t>(object)+0x38;
    const uint32_t adjusted=object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    return ::ga2::call<uint64_t(gptr<void>,gptr<void>)>(load<uint32_t>(entry+4),gptr<void>(adjusted),gptr<void>(object));
}
void voice403(uint32_t self)
{
    const uint64_t position=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self+0x180)));
    (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),position,gptr<void>(self));
}
}
// orig zettai 0x172bb0, mugen-2 0x174650; cluster C06856
// Update crest targeting, animation and collision effects.
void C06856(gptr<void> self,float dt)
{
    namespace vu=::ga2::vu0;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x20,ctx->f[20]); store<float>(frame.addr()+0x28,ctx->f[21]);
    struct Saved { uint32_t sp; ~Saved(){ auto *c=::ga2::g_env.ctx; c->f[20]=load<float>(sp+0x20); c->f[21]=load<float>(sp+0x28); } } saved{frame.addr()};
    ctx->f[21]=dt;
    const uint32_t p=self.addr;
    uint32_t target=load<uint32_t>(p+0x2fc);
    if(target && load<uint32_t>(target+0x364) && load<int32_t>(target+0x1d0)>0 && load<int32_t>(p+0x1dc)>0) {
        const float scale=Game_GetFloatByRange168(gptr<void>(target));
        target=load<uint32_t>(p+0x2fc);
        vu::set(4,vu::lqc2(p+0x180)); vu::set(5,vu::lqc2(target+0x180));
        vu::set(5,vu::sub<vu::XYZ>(vu::reg(5),vu::reg(4),vu::reg(5)));
        vu::set(5,vu::mul<vu::XYZ>(vu::reg(5),vu::reg(5),vu::reg(5)));
        vu::set(5,vu::add<vu::X>(vu::reg(5),vu::reg(5),vu::bc<vu::y>(vu::reg(5))));
        vu::set(5,vu::add<vu::X>(vu::reg(5),vu::reg(5),vu::bc<vu::z>(vu::reg(5))));
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5))));
        const float distance=vu::q()-scale*load<float>(target+0x7f0);
        ctx->f[20]=distance;
        if(load<uint32_t>(p+0x970)==0 && distance<=load<float>(p+0x34c)) {
            store<uint32_t>(p+0x970,1); animation403(p,1,true);
            const int32_t denominator=load<int32_t>(p+0x1cc);
            const int32_t numerator=static_cast<int32_t>(load<uint32_t>(p+0x1d0)*100u);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t breakPc=0x172c94, branchPc=0x172c90;
#else
            constexpr uint32_t breakPc=0x174734, branchPc=0x174730;
#endif
            if(!denominator) trap::breakAt(breakPc,branchPc);
            Game_ClaimCurrentSceneRecord_C06848(self,trap::divLo(numerator,denominator)<31?0x10:0xf);
            voice403(p);
        }
        if(load<uint32_t>(p+0x970)==1 && animationState403(p)!=1) {
            store<uint32_t>(p+0x970,2); animation403(p,2,false);
            Game_QueueTreesOfKind9D_C01878(p);
        }
        if(load<uint32_t>(p+0x970)==2 && load<float>(p+0x34c)*2.5f<distance) {
            store<uint32_t>(p+0x970,3); animation403(p,3,false); voice403(p);
        }
        if(load<uint32_t>(p+0x1ec) && load<uint32_t>(p+0x1f0) &&
           load<uint32_t>(p+0x1e8)==load<uint32_t>(p+0x1e4) && !load<uint32_t>(p+0x99c)) {
            store<uint32_t>(p+0x2f4,3); return;
        }
        if(load<uint32_t>(p+0x1dc) && load<uint32_t>(p+0x970)==2) {
            for(uint32_t cursor=load<uint32_t>(p+0x340);;cursor+=4) {
                const uint32_t info=load<uint32_t>(cursor);
                if(load<uint32_t>(info)==3) break;
                Game_AdvanceCollisionEffect_C06844(dt,distance,gptr<void>(info),self);
            }
        }
        Game_UnitAimUpdate_C06855(self,dt,distance);
        return;
    }
    if(load<uint32_t>(p+0x99c)) {
        const uint32_t next=load<uint32_t>(p+0x300);
        store<uint32_t>(p+0x2f4,4); store<uint32_t>(p+0x2fc,next);
        store<uint32_t>(p+0x1fc,0); store<uint32_t>(p+0x5ec,0);
    } else {
        const uint32_t randomize=load<uint32_t>(p+0x1f4);
        store<uint32_t>(p+0x2f4,0); store<uint32_t>(p+0x2f8,0);
        store<uint32_t>(p+0x5ec,0); store<uint32_t>(p+0x2fc,p); store<uint32_t>(p+0x1fc,0);
        if(randomize) Game_RandomizeFloatPair(self);
    }
}
#endif
GA2_END_DISC_NS
