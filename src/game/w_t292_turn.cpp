#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
namespace vu=::ga2::vu0;
void rows292(uint32_t basis,uint32_t src,uint32_t dst)
{
    const auto a=vu::lqc2(basis), b=vu::lqc2(basis+16u), c=vu::lqc2(basis+32u), d=vu::lqc2(basis+48u);
    for(unsigned i=0;i<4;++i)
    {
        const auto v=vu::lqc2(src+16u*i);
        auto acc=vu::mula<vu::XYZW>(vu::acc(),a,vu::bc<0>(v));
        acc=vu::madda<vu::XYZW>(acc,b,vu::bc<1>(v));
        acc=vu::madda<vu::XYZW>(acc,c,vu::bc<2>(v));
        const auto out=vu::madd<vu::XYZW>(vu::reg(9),acc,d,vu::bc<3>(v));
        vu::sqc2(dst+16u*i,out);
        vu::set(8,v); vu::set(9,out); vu::setAcc(acc);
    }
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d);
}
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t limit292=0x2cd914u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t limit292=0x2e9f14u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t limit292=0x2cf434u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t limit292=0x2f8004u;
#else
constexpr uint32_t limit292=0x2eafc4u;
#endif
}
// orig zettai 0x1c78d0, mugen-1 0x1cbf70, mugen-2 0x1c9370, eigou-1 0x1d35f0, eigou-2 0x1ccb08; cluster C03044
// Rotate the model, steer toward the linked position, then finish after the time limit.
void Game_UpdateTurningModel_C03044(float dt,gptr<void> self)
{
    ::ga2::GuestFrame f(0xf0u);
    for(unsigned i=0;i<5;++i) w114::save(f,0xb0u+8u*i,16u+i);
    w114::save(f,0xd8u,w114::kRa);
    const uint32_t sp=f.addr(), s=self.addr;
    store<float>(sp+0xe0u,::ga2::g_env.ctx->f[20]);
    // The alignment uses the old third row as its starting direction.
    ::ga2::store128(sp+0x10u,::ga2::load128(s+0x80u));
    store<float>(s+0xacu,load<float>(s+0xacu)+dt);
    t35vu::makeIdentity(sp+0x20u);
    float angle=dt*::ga2::floatFromBits(0x41c90fdau);
    if(!load<uint32_t>(s+0xb0u)) angle=-angle;
    sceVu0RotMatrixZ(gptr<float>(sp+0x20u),gptr<float>(sp+0x20u),angle);
    rows292(sp+0x20u,s+0x60u,s+0x60u);
    const uint32_t target=load<uint32_t>(s+0x48u);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t valid=0x364u,hp=0x1d0u;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t valid=0x3ecu,hp=0x208u;
#else
    constexpr uint32_t valid=0x3bcu,hp=0x204u;
#endif
#endif
    if(target && load<uint32_t>(target+valid) && load<int32_t>(target+hp)>0)
    {
        auto v=vu::sub<vu::XYZW>(vu::reg(4),vu::lqc2(s+0x90u),vu::lqc2(load<uint32_t>(s+0x50u)+0xa0u));
        vu::sqc2(sp,v);
        auto len=t35vu::squaredLength(vu::reg(5),v), tmp=vu::reg(6);
        v=t35vu::normalise(v,len,tmp); vu::sqc2(sp,v);
        t35vu::makeIdentity(sp+0x60u);
        (void)Common_BuildAlignRotation_C00067(gptr<float>(sp+0x60u),gptr<float>(sp+0x10u),gptr<float>(sp),dt*::ga2::floatFromBits(0x3fc90fdau));
        rows292(s+0x60u,sp+0x60u,s+0x60u);
        // Interpolate from the saved position using total elapsed time.
        const uint32_t destination=load<uint32_t>(s+0x50u)+0xa0u;
        const auto start=vu::lqc2(s+0xc0u);
        const auto delta=vu::sub<vu::XYZW>(vu::reg(4),vu::lqc2(destination),start);
        vu::sqc2(sp+0xa0u,delta);
        const auto squared=t35vu::squaredLength(delta,delta);
        const float distance=vu::sqrt(vu::lane<vu::x>(squared));
        vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0)),distance));
        auto direction=vu::mulq<vu::XYZ>(delta,delta,vu::q());
        const float fraction=::ga2::fdivS(distance,load<float>(limit292))*load<float>(s+0xacu);
        const auto scale=t35vu::mfc1Qmtc2(25,fraction);
        direction=vu::mul<vu::XYZW>(direction,direction,vu::bc<vu::x>(scale));
        const auto position=vu::add<vu::XYZW>(start,start,direction);
        vu::sqc2(sp+0xa0u,direction); vu::sqc2(s+0x90u,position);
        vu::set(4,position); vu::set(5,direction);
    }
    if(!(load<float>(limit292)<load<float>(s+0xacu))) return;
    store<uint32_t>(s+0xa0u,0u); store<uint32_t>(s+0xacu,0u);
    (void)Game_CreateIndexedModelTask_C02445(gptr<void>(load<uint32_t>(s+0x50u)+0xa0u),
#if GA2_FAMILY_IS(A)
        0xc
#else
        0xb
#endif
    );
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(gptr<void>(0x2du),static_cast<uint64_t>(s+0x90u));
#else
    Game_UpdateVoiceReference_C01873(gptr<void>(0x2du),static_cast<uint64_t>(s+0x90u));
#endif
    const uint32_t shot=load<uint32_t>(s+0xb8u);
    if(shot) { Common_QueueTreeOfWord30_C00090(gptr<void>(shot)); store<uint32_t>(s+0xb8u,0u); }
    Game_QueueTreeAt58AndClear_C03054(self);
}
GA2_END_DISC_NS
