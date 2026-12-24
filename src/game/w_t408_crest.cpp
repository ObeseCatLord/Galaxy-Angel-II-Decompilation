#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t active408=0x350,state408=0x354,health408=0x21c,enabled408=0x238;
constexpr uint32_t motion408=0x3f8,animator408=0x764,animation408=0xb50;
#else
constexpr uint32_t active408=0x330,state408=0x334,health408=0x210,enabled408=0x22c;
constexpr uint32_t motion408=0x3c8,animator408=0x684,animation408=0xa50;
#endif
struct SavedCrest408 {
    uint32_t frame;
    ~SavedCrest408() {
        auto *ctx=::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16],load<uint64_t>(frame));
        ::ga2::abi::setScalarReg(ctx->r[17],load<uint64_t>(frame+8));
    }
};
gptr<void> adjusted408(uint32_t object,uint32_t entry) {
    return gptr<void>(object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry))));
}
void setAnimation408(uint32_t unit,uint64_t value) {
    const uint32_t object=load<uint32_t>(unit+animator408),entry=load<uint32_t>(object)+0x28;
    ::ga2::call<void(gptr<void>,uint64_t,gptr<void>)>(load<uint32_t>(entry+4),adjusted408(object,entry),value,gptr<void>(object));
}
uint64_t animationReady408(uint32_t unit) {
    const uint32_t object=load<uint32_t>(unit+animator408),entry=load<uint32_t>(object)+0x38;
    return ::ga2::call<uint64_t(gptr<void>,gptr<void>)>(load<uint32_t>(entry+4),adjusted408(object,entry),gptr<void>(object));
}
}
// orig mugen-1 0x17eff8, eigou-1 0x182e88, eigou-2 0x17fb18; cluster C01974
// Dispatch the active crest PC unit, then update its animation state.
void Game_UnitCrestPCUpdate_C01974(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    SavedCrest408 saved{frame.addr()};
    auto *ctx=::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx->r[16],::ga2::abi::toRaw(self));
    ctx->f[0]=dt;
    const uint32_t unit=self.addr;
    if(load<uint32_t>(unit+active408)!=1) return;
    const uint32_t state=load<uint32_t>(unit+state408);
    if(state>=3 && state<=5) {
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t slot=state==3?0x70u:state==4?0x50u:0x58u;
#else
        const uint32_t slot=state==3?0x60u:state==4?0x48u:0x50u;
#endif
        const uint32_t entry=load<uint32_t>(unit+8)+slot;
        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),adjusted408(unit,entry),dt);
    } else if(state==6) C01960(self,dt);
    else if(state==7) C01961(self,dt);
    else CUnit_vfn_4(self,dt);
    if(load<int32_t>(unit+health408)<=0) return;
    const uint32_t current=load<uint32_t>(unit+state408);
    if(current!=2 && current!=3 && current!=5) {
        if(current==0 && load<uint32_t>(unit+enabled408) && load<float>(unit+motion408)!=0.f) return;
        ::ga2::abi::setScalarReg(ctx->r[17],2);
        if(load<uint32_t>(unit+animation408)==2) {
            store<uint32_t>(unit+animation408,3); setAnimation408(unit,3);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),unit+0x190,self);
        }
        if(load<uint32_t>(unit+animation408)==1 && animationReady408(unit)==0) {
            store<uint32_t>(unit+animation408,2); setAnimation408(unit,2);
            Game_QueueTreesOfKind9D_C01878(::ga2::abi::toRaw(self));
        }
    }
    if(load<uint32_t>(unit+animation408)==3 && animationReady408(unit)!=1) {
        store<uint32_t>(unit+animation408,0); setAnimation408(unit,0);
        Game_QueueTreesOfKind9D_C01878(::ga2::abi::toRaw(self));
    }
}
#endif
GA2_END_DISC_NS
