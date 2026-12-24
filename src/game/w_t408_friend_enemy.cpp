#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
struct SavedEnemy408 {
    uint32_t frame;
    ~SavedEnemy408() {
        auto *ctx=::ga2::g_env.ctx;
        ctx->f[20]=load<float>(frame+0x10);
        ::ga2::abi::setScalarReg(ctx->r[16],load<uint64_t>(frame));
    }
};
#endif
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1878a0, eigou-2 0x1883c0; cluster C07296
// Forward the update when the friend unit is active.
void Game_UnitFriendUpdate_C07296(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x10); w114::save(frame,0,31);
    if(load<uint32_t>(self.addr+0x330)==1) CUnit_vfn_4(self,dt);
}
#endif
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x18bd20; cluster C02119
// Dispatch friend motion, model collision, or the two virtual actions.
void Game_UnitFriendUpdate_C02119(gptr<void> self,float dt)
{
    auto *ctx=::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx->r[5],::ga2::abi::toRaw(self));
    ctx->f[0]=dt;
    const uint32_t s=self.addr;
    uint32_t state=0;
    {
        ::ga2::GuestFrame frame(0x10); w114::save(frame,0,31);
        if(load<uint32_t>(s+0x350)!=1) return;
        state=load<uint32_t>(s+0x354);
        if(state==4 || state==5) {
            const uint32_t entry=load<uint32_t>(s+8)+(state==4?0x50u:0x58u);
            const uint32_t adjusted=s+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
            ::ga2::call<void(gptr<void>,gptr<void>,float)>(load<uint32_t>(entry+4),gptr<void>(adjusted),self,dt);
            return;
        }
    }
    if(state==3) Game_StepModelCollision_C02114(self,dt);
    else CUnit_vfn_4(self,dt);
}

// orig eigou-1 0x18d318; cluster C02134
// Dispatch enemy motion unless the selected linked unit requires a swing reset.
void Game_UnitEnemyUpdate_C02134(gptr<void> self,float dt)
{
    bool reset=false;
    {
        ::ga2::GuestFrame frame(0x20); w114::save(frame,0,16); w114::save(frame,8,31);
        auto *ctx=::ga2::g_env.ctx;
        store<float>(frame.addr()+0x10,ctx->f[20]); SavedEnemy408 saved{frame.addr()};
        ::ga2::abi::setScalarReg(ctx->r[16],::ga2::abi::toRaw(self));
        ctx->f[20]=dt;
        const uint32_t s=self.addr;
        if(load<uint32_t>(s+0x350)!=1) return;
        const uint32_t game=load<uint32_t>(0x2f7070);
        const int32_t index=load<int32_t>(game+0x5fc);
        const uint32_t selected=index>0?Game_GetTableWord174(gptr<void>(game),index):0;
        if(selected && load<uint32_t>(selected+0x360)==s && load<int32_t>(selected+0x720)>=6) {
            store<uint32_t>(s+0x264,0); store<uint32_t>(s+0x1b8,0); reset=true;
        } else {
            if(load<uint32_t>(s+0x354)==3) C02127(dt,self);
            else CUnit_vfn_4(self,dt);
        }
    }
    if(reset) Game_ResetSwingAndStep(self,dt);
}
#endif
GA2_END_DISC_NS
