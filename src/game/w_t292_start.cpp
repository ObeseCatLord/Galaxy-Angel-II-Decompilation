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
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t scale=0x2cd00cu, cost=0x2ccfecu, total=0x2cd120u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t scale=0x2e9594u, cost=0x2e9574u, total=0x2e96a8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t scale=0x2ceb2cu, cost=0x2ceb0cu, total=0x2cec40u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t scale=0x2f7644u, cost=0x2f7624u, total=0x2f7758u;
#else
constexpr uint32_t scale=0x2ea644u, cost=0x2ea624u, total=0x2ea758u;
#endif
void transformRows292(uint32_t basis,uint32_t src,uint32_t dst)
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
}
 // orig zettai 0x177b38, mugen-1 0x1827e0, mugen-2 0x1795d8, eigou-1 0x186700, eigou-2 0x183300; cluster C02017
// Initialize the offset shot from the user frame once its timer expires.
void Game_StartOffsetShot_C02017(float dt,gptr<void> self)
{
    ::ga2::GuestFrame f(0x90u);
    const uint32_t sp=f.addr(), s=self.addr;
    for(unsigned i=0;i<5;++i) w114::save(f,0x40u+8u*i,16u+i);
    w114::save(f,0x68u,w114::kRa);
    for(unsigned i=0;i<3;++i) store<float>(sp+0x70u+8u*i,::ga2::g_env.ctx->f[20u+i]);
    const float time=load<float>(s+0xfcu);
    if(!(time<=0.0f)) { store<float>(s+0xfcu,time-dt); return; }
    store<uint32_t>(s+0xfcu,0u);
    const uint32_t part=Game_GetUserIdFramePart_C02040(self).addr;
    for(unsigned i=0;i<4;++i) ::ga2::store128(s+0x70u+16u*i,::ga2::load128(part+16u*i));
    t35vu::makeIdentity(sp);
    const float denom=::ga2::floatFromBits(0x4effffffu);
    float angle=load<float>(scale)*(::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Axl_NextRandomFromGlobalState())),denom)-0.5f);
    sceVu0RotMatrixX(gptr<float>(sp),gptr<float>(sp),angle);
    angle=load<float>(scale)*(::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Axl_NextRandomFromGlobalState())),denom)-0.5f);
    sceVu0RotMatrixY(gptr<float>(sp),gptr<float>(sp),angle);
    transformRows292(s+0x70u,sp,s+0x70u);
    ::ga2::store128(s+0xa0u,::ga2::load128(part+0x30u));
    ::ga2::store128(s+0xc0u,::ga2::load128(s+0x90u));
    store<uint32_t>(s+0xf0u,0u);
    ::ga2::store128(s+0xb0u,::ga2::load128(s+0xa0u));
    store<uint32_t>(load<uint32_t>(s+0x58u)+0xd0u,1u);
    Game_CreateOffsetShot_C02027(self);
#if GA2_FAMILY_IS(A)
    (void)Game_CreateIndexedModelTask_C06979(0x31,gptr<void>(part),0.0f);
    Game_UpdateModelVoice_C06833(gptr<void>(0x2eu),s+0xa0u);
    (void)Game_CreateIndexedModelTask_C06979(0x36,gptr<void>(s+0x70u),0.0f);
#else
    (void)Game_NewIndexedCloneSprite_C02404(0x2c,part,1u,0u,0.0f,0.0f,0.0f);
    Game_UpdateVoiceReference_C01873(gptr<void>(0x2eu),s+0xa0u);
    (void)Game_NewIndexedCloneSprite_C02404(0x31,s+0x70u,1u,0u,0.0f,0.0f,0.0f);
#endif
    const uint32_t owner=load<uint32_t>(s+0x54u);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t debit=0x1dcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t debit=0x21cu;
#else
    constexpr uint32_t debit=0x210u;
#endif
    store<uint32_t>(owner+debit,load<uint32_t>(owner+debit)-load<uint32_t>(cost));
    store<uint32_t>(total,load<uint32_t>(total)+load<uint32_t>(cost));
    store<uint32_t>(s+0x48u,5u);
}
GA2_END_DISC_NS
