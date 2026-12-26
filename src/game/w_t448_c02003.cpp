#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t targetOff=0x360, validOff=0x3ec, healthOff=0x208, remainingOff=0x21c;
constexpr uint32_t fallbackOff=0xb7c, stateOff=0x354, stateAuxOff=0x35c, auxiliaryOff=0x720;
constexpr uint32_t resetOff=0x240, pendingOff=0x238, radiusOff=0x968;
constexpr uint32_t firstFlagOff=0x22c, secondFlagOff=0x230, compareAOff=0x228, compareBOff=0x224;
#else
constexpr uint32_t targetOff=0x340, validOff=0x3bc, healthOff=0x204, remainingOff=0x210;
constexpr uint32_t fallbackOff=0xa7c, stateOff=0x334, stateAuxOff=0x33c, auxiliaryOff=0x648;
constexpr uint32_t resetOff=0x234, pendingOff=0x22c, radiusOff=0x860;
constexpr uint32_t firstFlagOff=0x220, secondFlagOff=0x224, compareAOff=0x21c, compareBOff=0x218;
#endif
struct RestoreC02003 {
    uint32_t sp;
    ~RestoreC02003() {
        auto *ctx=::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16],load<uint64_t>(sp));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+8));
        ctx->f[20]=load<float>(sp+0x10);
        ctx->f[21]=load<float>(sp+0x18);
    }
};
}

// orig mugen-1 0x1815d0, eigou-1 0x1854b0, eigou-2 0x1820f0; cluster C02003
// Validate the linked unit, update distance and aim, or reset the old crest state.
void CUnitOldCrest_vfn_8(gptr<void> self,float dt)
{
    const uint32_t s=self.addr;
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t sp=frame.addr();
    auto *ctx=::ga2::g_env.ctx;
    w114::save(frame,0,16); w114::save(frame,8,31);
    store<float>(sp+0x10,ctx->f[20]); store<float>(sp+0x18,ctx->f[21]);
    RestoreC02003 restore{sp};
    ::ga2::abi::setScalarReg(ctx->r[16],static_cast<int64_t>(static_cast<int32_t>(s)));
    ctx->f[21]=dt;

    uint32_t target=load<uint32_t>(s+targetOff);
    bool valid=target!=0;
#if GA2_DISC_IS(EIGOU_1)
    valid=valid && load<uint32_t>(target+0x184)!=0;
#endif
    if(valid) valid=load<uint32_t>(target+validOff)!=0;
    if(valid) valid=load<int32_t>(target+healthOff)>0;
    if(valid) valid=load<int32_t>(s+remainingOff)>0;
    if(valid) valid=target!=s;

    if(!valid) {
        if(load<uint32_t>(s+fallbackOff)!=0) {
            const uint32_t replacement=load<uint32_t>(s+targetOff+4u);
            store<uint32_t>(s+stateOff,4);
            store<uint32_t>(s+targetOff,replacement);
            store<uint32_t>(s+resetOff,0);
            store<uint32_t>(s+auxiliaryOff,0);
        } else {
            const bool randomize=load<uint32_t>(s+pendingOff)!=0;
            store<uint32_t>(s+stateOff,0);
            store<uint32_t>(s+stateAuxOff,0);
            store<uint32_t>(s+auxiliaryOff,0);
            store<uint32_t>(s+targetOff,s);
            if(!randomize) store<uint32_t>(s+resetOff,0);
            else Game_RandomizeFloatPair(self);
        }
        return;
    }

    const float ownScale=Game_GetFloatByState16C(gptr<void>(s+0x190));
    // The original reloads the link after C02220 before reading its radius and position.
    target=load<uint32_t>(s+targetOff);
    auto vf4=vu::lqc2(s+0x190);
    auto vf5=vu::lqc2(target+0x190);
    vf5=vu::sub<vu::XYZ>(vf5,vf4,vf5);
    vf5=vu::mul<vu::XYZ>(vf5,vf5,vf5);
    vf5=vu::add<vu::X>(vf5,vf5,vu::bc<vu::y>(vf5));
    vf5=vu::add<vu::X>(vf5,vf5,vu::bc<vu::z>(vf5));
    vu::set(4,vf4); vu::set(5,vf5);
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
    const float distance=vu::q()-ownScale*load<float>(target+radiusOff);
    ctx->f[20]=distance;

    if(load<uint32_t>(s+firstFlagOff)==0 || load<uint32_t>(s+secondFlagOff)==0 ||
       load<int32_t>(s+compareAOff)<load<int32_t>(s+compareBOff) ||
       load<uint32_t>(s+fallbackOff)!=0) {
        C02164(dt,self);
        Game_UnitAimUpdate_C01955(self,dt,distance);
        return;
    }
    store<uint32_t>(s+stateOff,3);
}
#endif
GA2_END_DISC_NS
