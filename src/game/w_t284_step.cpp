// t284: indexed model placement and its moving transform.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t budget284=0x2cd8f0u, mode284=0x2cd8f4u, reset284=0x2cd900u, value284=0x2cd910u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t budget284=0x2cf410u, mode284=0x2cf414u, reset284=0x2cf420u, value284=0x2cf430u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t budget284=0x2e9ef0u, mode284=0x2e9ef4u, reset284=0x2e9f00u, value284=0x2e9f10u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t budget284=0x2f7fe0u, mode284=0x2f7fe4u, reset284=0x2f7ff0u, value284=0x2f8000u;
#else
constexpr uint32_t budget284=0x2eafa0u, mode284=0x2eafa4u, reset284=0x2eafb0u, value284=0x2eafc0u;
#endif
uint64_t sx284(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
vu::Vec transform284(uint32_t matrix, vu::Vec v)
{
    const auto a=vu::lqc2(matrix), b=vu::lqc2(matrix+16u), c=vu::lqc2(matrix+32u), d=vu::lqc2(matrix+48u);
    auto acc=vu::mula<vu::XYZW>(vu::acc(),a,vu::bc<0>(v));
    acc=vu::madda<vu::XYZW>(acc,b,vu::bc<1>(v));
    acc=vu::madda<vu::XYZW>(acc,c,vu::bc<2>(v));
    auto out=vu::madd<vu::XYZW>(vu::reg(9),acc,d,vu::bc<3>(v));
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d); vu::set(8,v); vu::set(9,out); vu::setAcc(acc);
    return out;
}
}
// orig zettai 0x1c6800, mugen-1 0x1cae80, mugen-2 0x1c82a0, eigou-1 0x1d24e0, eigou-2 0x1cba18; cluster C03041
void Game_StepPlacedModel_C03041(float delta, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x18u,ctx->f[20u]);
    store<float>(frame.addr()+0x20u,ctx->f[21u]);
    store<float>(frame.addr()+0x28u,ctx->f[22u]);
    struct Restore284
    {
        R5900Context *ctx;
        uint32_t sp;
        ~Restore284()
        {
            for (unsigned i=0;i<3;++i)
                ctx->f[20u+i]=::ga2::floatFromBits(load<uint32_t>(sp+0x18u+8u*i));
            ::ga2::abi::setScalarReg(ctx->r[16],load<uint64_t>(sp));
            ::ga2::abi::setScalarReg(ctx->r[17],load<uint64_t>(sp+8u));
            ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+0x10u));
        }
    } restore{ctx,frame.addr()};
    ctx->f[12]=delta;
    const uint32_t s=self.addr, src=load<uint32_t>(s+0x50u);
    ::ga2::abi::setScalarReg(ctx->r[16],sx284(s+0x60u));
    ::ga2::abi::setScalarReg(ctx->r[17],sx284(s));
    const __m128i q0=::ga2::load128(src+0x70u), q1=::ga2::load128(src+0x80u);
    const __m128i q2=::ga2::load128(src+0x90u), q3=::ga2::load128(src+0xa0u);
    ::ga2::setGpr128(8u,q0); ::ga2::setGpr128(9u,q1);
    ::ga2::setGpr128(10u,q2); ::ga2::setGpr128(11u,q3);
    ::ga2::store128(s+0x60u,q0); ::ga2::store128(s+0x70u,q1);
    ::ga2::store128(s+0x80u,q2); ::ga2::store128(s+0x90u,q3);
    if (load<uint32_t>(s+0xb0u))
    {
        ctx->f[0]=load<float>(s+0xacu)+delta;
        ctx->f[1]=1.0f;
        store<float>(s+0xacu,ctx->f[0]); // bc1t delay slot runs on either outcome
        if (ctx->f[0]<1.0f) return;
    }
    const uint32_t link=load<uint32_t>(s+0x4cu);
    store<uint32_t>(s+0xa0u,2u); store<uint32_t>(s+0xacu,0u);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t valid=0x364u, health=0x1d0u, cost=0x1dcu, pos=0x180u, receiver=0x624u;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t valid=0x3ecu, health=0x208u, cost=0x21cu;
#else
    constexpr uint32_t valid=0x3bcu, health=0x204u, cost=0x210u;
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pos=0x190u, receiver=0x764u;
#else
    constexpr uint32_t pos=0x190u, receiver=0x684u;
#endif
#endif
    ctx->f[22]=300.0f;
    if(link && load<uint32_t>(link+valid) && load<int32_t>(link+health)>0)
    {
#if GA2_FAMILY_IS(A)
        ctx->f[0]=Game_GetFloatByRange168(gptr<void>(link));
        ctx->f[22]=ctx->f[0];
#else
        ctx->f[0]=Game_GetFloatByState16C(gptr<void>(link));
        ctx->f[22]=ctx->f[0];
#endif
    }
    const uint32_t owner=load<uint32_t>(s+0x48u);
    store<uint32_t>(owner+cost,load<uint32_t>(owner+cost)-load<uint32_t>(budget284));
#if GA2_FAMILY_IS(A)
    ctx->f[21]=0.0f; ctx->f[20]=0.5f;
    ctx->f[12]=ctx->f[21];
    (void)Game_CreateIndexedModelTask_C06979(0x36,gptr<void>(load<uint32_t>(s+0x50u)+0x70u),ctx->f[21]);
    ctx->f[12]=ctx->f[21];
    (void)Game_CreateIndexedModelTask_C06979(0x36,gptr<void>(s+0x60u),ctx->f[21]);
#else
    ctx->f[20]=0.0f;
    ctx->f[12]=ctx->f[13]=ctx->f[14]=ctx->f[20];
    (void)Game_NewIndexedCloneSprite_C02404(0x31,sx284(load<uint32_t>(s+0x50u)+0x70u),1u,0u,
                                           ctx->f[12],ctx->f[13],ctx->f[14]);
    ctx->f[12]=ctx->f[13]=ctx->f[14]=ctx->f[20];
    (void)Game_NewIndexedCloneSprite_C02404(0x31,sx284(s+0x60u),1u,0u,
                                           ctx->f[12],ctx->f[13],ctx->f[14]);
#endif
    Game_EnsureShotObject_C03046(self);
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(gptr<void>(0x2cu),sx284(s+0x90u));
#else
    ctx->f[21]=0.5f;
    Game_UpdateVoiceReference_C01873(gptr<void>(0x2cu),sx284(s+0x90u));
#endif
    store<uint32_t>(s+0xb8u,Game_CreatePlacedModelTask_C02503(gptr<void>(s+0x60u)).addr);
    const unsigned halfReg = GA2_FAMILY_IS(A) ? 20u : 21u;
    const float half=ctx->f[halfReg];
    ctx->f[0]=Game_C03052()*half;
    if(!load<uint32_t>(s+0xb0u)) ctx->f[0]=-ctx->f[0];
    store<float>(s+0xd0u,ctx->f[0]);
    ::ga2::abi::setScalarReg(ctx->r[16],sx284(s+0xd0u));
    const float second=Game_C03052();
    ctx->f[0]=-(half-second)*half;
    store<float>(s+0xd4u,ctx->f[0]);
    ctx->f[0]=-(Game_C03052()*half);
    store<float>(s+0xd8u,ctx->f[0]);
    auto v=vu::lqc2(s+0xd0u);
    vu::set(4u,v);
    auto len=t35vu::squaredLength(vu::reg(5),v);
    auto tmpv=vu::reg(6);
    v=t35vu::normalise(v,len,tmpv);
    vu::set(5u,len); vu::set(6u,tmpv);
    vu::sqc2(s+0xd0u,v);
    ctx->f[0]=ctx->f[22]*5.0f;
    const auto scaleReg=t35vu::mfc1Qmtc2(25u,ctx->f[0]);
    vu::set(4u,v); vu::set(5u,scaleReg);
    v=vu::mul<vu::XYZW>(v,v,vu::bc<0>(scaleReg));
    vu::set(4u,v);
    vu::sqc2(s+0xd0u,v);
    const uint32_t liveOwner=load<uint32_t>(s+0x48u);
    const uint32_t r=load<uint32_t>(liveOwner+receiver), vt=load<uint32_t>(r);
    const int32_t adj=load<int16_t>(vt+0x78u);
    const uint32_t matrix=::ga2::call<uint32_t(gptr<void>)>(load<uint32_t>(vt+0x7cu),gptr<void>(r+static_cast<uint32_t>(adj)));
    const float zero=ctx->f[GA2_FAMILY_IS(A) ? 21u : 20u];
    for(uint32_t off : {0x38u,0x30u,0x34u}) store<float>(matrix+off,zero);
    vu::sqc2(s+0xd0u,transform284(matrix,vu::lqc2(s+0xd0u)));
    const auto base=::ga2::load128(load<uint32_t>(s+0x50u)+0xa0u);
    ::ga2::setGpr128(25u,base);
    ::ga2::store128(s+0xe0u,base);
    const auto row=::ga2::load128(matrix+0x20u);
    ::ga2::setGpr128(25u,row);
    ::ga2::store128(s+0xf0u,row);
    // The two positions are reloaded after the virtual call.
    const auto from=vu::lqc2(load<uint32_t>(s+0x48u)+pos);
    const auto to=vu::lqc2(load<uint32_t>(s+0x4cu)+pos);
    auto target=vu::sub<vu::XYZ>(to,from,to);
    len=t35vu::squaredLength(target,target);
    const float dist=vu::sqrt(vu::lane<vu::x>(len));
    vu::setQ(dist);
    ctx->f[1]=3.0f;
    ctx->f[0]=::ga2::fdivS(dist,ctx->f[1]);
    const auto scaleReg2=t35vu::mfc1Qmtc2(25u,ctx->f[0]);
    auto p=vu::lqc2(s+0xf0u);
    p=vu::mul<vu::XYZ>(p,p,vu::bc<0>(scaleReg2));
    vu::sqc2(s+0xf0u,p);
    vu::set(5u,p); // The scaled row remains live after the position store.
    const auto origin=vu::lqc2(s+0xe0u);
    p=vu::add<vu::XYZW>(origin,origin,p);
    vu::sqc2(s+0xf0u,p);
    vu::set(4u,p);
    ctx->f[0]=load<float>(value284);
    store<float>(s+0xa8u,ctx->f[0]);
    store<uint32_t>(s+0xb4u,load<uint32_t>(load<uint32_t>(s+0xb0u)?reset284:mode284));
}
GA2_END_DISC_NS
